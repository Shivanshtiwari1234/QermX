#include "TerminalWidget.hpp"

#include <QKeyEvent>
#include <QResizeEvent>
#include <QFont>
#include <QFontMetrics>
#include <QSocketNotifier>

#include <pty.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <signal.h>

#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <algorithm>

// ==================================================
// TERMINAL WIDGET
// ==================================================

TerminalWidget::TerminalWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);

    QFont terminalFont("DejaVu Sans Mono", 11);
    terminalFont.setStyleHint(QFont::Monospace);
    terminalFont.setFixedPitch(true);
    terminalFont.setLetterSpacing(QFont::PercentageSpacing, 100);

    setFont(terminalFont);

    // Initialize libvterm.
    terminal = vterm_new(rows, columns);

    if (!terminal) {
        qWarning("QermX: Failed to initialize libvterm.");
        return;
    }

    vterm_set_utf8(terminal, 1);

    state = vterm_obtain_state(terminal);
    screen = vterm_obtain_screen(terminal);

    if (!state || !screen) {
        qWarning("QermX: Failed to initialize libvterm state.");

        vterm_free(terminal);
        terminal = nullptr;
        state = nullptr;
        screen = nullptr;
        return;
    }

    // Register scrollback callbacks.
    // Keep screenCallbacks as a class member because
    // libvterm retains the pointer.
    screenCallbacks.sb_pushline =
        &TerminalWidget::scrollbackPushLine;

    screenCallbacks.sb_popline =
        &TerminalWidget::scrollbackPopLine;

    vterm_screen_set_callbacks(
        screen,
        &screenCallbacks,
        this
    );

    vterm_screen_reset(screen, 1);
    vterm_screen_enable_altscreen(screen, 1);

    startShell();
}

// ==================================================
// DESTRUCTOR
// ==================================================

TerminalWidget::~TerminalWidget()
{
    if (ptyNotifier) {
        ptyNotifier->setEnabled(false);
        delete ptyNotifier;
        ptyNotifier = nullptr;
    }

    if (ptyWriteNotifier) {
        ptyWriteNotifier->setEnabled(false);
        delete ptyWriteNotifier;
        ptyWriteNotifier = nullptr;
    }

    pendingInput.clear();

    if (childPid > 0) {
        kill(childPid, SIGHUP);

        while (waitpid(childPid, nullptr, 0) < 0 &&
               errno == EINTR) {
        }

        childPid = -1;
    }

    if (masterFd >= 0) {
        ::close(masterFd);
        masterFd = -1;
    }

    if (terminal) {
        vterm_free(terminal);
        terminal = nullptr;
        screen = nullptr;
        state = nullptr;
    }
}

// ==================================================
// SHELL / PTY
// ==================================================

void TerminalWidget::startShell()
{
    struct winsize windowSize {};

    windowSize.ws_row =
        static_cast<unsigned short>(rows);

    windowSize.ws_col =
        static_cast<unsigned short>(columns);

    childPid = forkpty(
        &masterFd,
        nullptr,
        nullptr,
        &windowSize
    );

    if (childPid < 0) {
        perror("QermX: forkpty");
        masterFd = -1;
        return;
    }

    if (childPid == 0) {
        const char *shell = std::getenv("SHELL");

        if (!shell || !*shell)
            shell = "/bin/sh";

        setenv("TERM", "xterm-256color", 1);

        execl(
            shell,
            shell,
            "-l",
            static_cast<char *>(nullptr)
        );

        perror("QermX: exec");
        _exit(127);
    }

    // Set the PTY to non-blocking mode.
    const int flags = fcntl(masterFd, F_GETFL, 0);

    if (flags < 0 ||
        fcntl(masterFd, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("QermX: fcntl");

        kill(childPid, SIGHUP);
        ::close(masterFd);

        masterFd = -1;
        childPid = -1;
        return;
    }

    // Monitor incoming terminal output.
    ptyNotifier = new QSocketNotifier(
        masterFd,
        QSocketNotifier::Read,
        this
    );

    connect(
        ptyNotifier,
        &QSocketNotifier::activated,
        this,
        [this](QSocketDescriptor, QSocketNotifier::Type) {
            readPty();
        }
    );

    // Monitor outgoing terminal input.
    // This notifier is enabled only when data is waiting.
    ptyWriteNotifier = new QSocketNotifier(
        masterFd,
        QSocketNotifier::Write,
        this
    );

    ptyWriteNotifier->setEnabled(false);

    connect(
        ptyWriteNotifier,
        &QSocketNotifier::activated,
        this,
        [this](QSocketDescriptor, QSocketNotifier::Type) {
            flushPendingInput();
        }
    );
}

// ==================================================
// PTY OUTPUT
// ==================================================

void TerminalWidget::readPty()
{
    if (masterFd < 0 || !terminal || !screen)
        return;

    char buffer[4096];

    while (true) {
        const ssize_t bytesRead = ::read(
            masterFd,
            buffer,
            sizeof(buffer)
        );

        if (bytesRead > 0) {
            vterm_input_write(
                terminal,
                buffer,
                static_cast<size_t>(bytesRead)
            );

            // Forward terminal-generated responses.
            char output[4096];

            while (true) {
                const size_t outputSize = vterm_output_read(
                    terminal,
                    output,
                    sizeof(output)
                );

                if (outputSize == 0)
                    break;

                sendInput(QByteArray(
                    output,
                    static_cast<qsizetype>(outputSize)
                ));
            }

            vterm_screen_flush_damage(screen);

            update();
            continue;
        }

        if (bytesRead < 0 && errno == EINTR)
            continue;

        if (bytesRead < 0 &&
            (errno == EAGAIN || errno == EWOULDBLOCK)) {
            break;
        }

        // A PTY commonly reports EIO after its child exits.
        if (bytesRead == 0 ||
            (bytesRead < 0 && errno == EIO)) {
            if (ptyNotifier)
                ptyNotifier->setEnabled(false);

            break;
        }

        perror("QermX: PTY read");

        if (ptyNotifier)
            ptyNotifier->setEnabled(false);

        break;
    }
}

// ==================================================
// PTY INPUT
// ==================================================

void TerminalWidget::sendInput(const QByteArray &data)
{
    if (masterFd < 0 || data.isEmpty())
        return;

    pendingInput.append(data);

    flushPendingInput();
}

// ==================================================
// FLUSH PENDING INPUT
// ==================================================

void TerminalWidget::flushPendingInput()
{
    if (masterFd < 0 || pendingInput.isEmpty()) {
        if (ptyWriteNotifier)
            ptyWriteNotifier->setEnabled(false);

        return;
    }

    while (!pendingInput.isEmpty()) {
        const ssize_t written = ::write(
            masterFd,
            pendingInput.constData(),
            static_cast<size_t>(pendingInput.size())
        );

        if (written > 0) {
            pendingInput.remove(0, written);
            continue;
        }

        if (written < 0 && errno == EINTR)
            continue;

        if (written < 0 &&
            (errno == EAGAIN || errno == EWOULDBLOCK)) {
            // Wait until the PTY becomes writable.
            if (ptyWriteNotifier)
                ptyWriteNotifier->setEnabled(true);

            return;
        }

        perror("QermX: PTY write");

        pendingInput.clear();

        if (ptyWriteNotifier)
            ptyWriteNotifier->setEnabled(false);

        return;
    }

    if (ptyWriteNotifier)
        ptyWriteNotifier->setEnabled(false);
}

// ==================================================
// KEYBOARD INPUT
// ==================================================

void TerminalWidget::keyPressEvent(QKeyEvent *event)
{
    if (!terminal || !state) {
        event->ignore();
        return;
    }

    // Clipboard shortcuts.
    if (event->modifiers().testFlag(Qt::ControlModifier) &&
        event->modifiers().testFlag(Qt::ShiftModifier)) {

        if (event->key() == Qt::Key_C) {
            copySelection();
            event->accept();
            return;
        }

        if (event->key() == Qt::Key_V) {
            pasteClipboard();
            event->accept();
            return;
        }
    }

    // Modifier-only key presses must not clear the selection.
    if (event->key() != Qt::Key_Control &&
        event->key() != Qt::Key_Shift &&
        event->key() != Qt::Key_Alt &&
        event->key() != Qt::Key_Meta) {
        clearSelection();
    }

    VTermModifier modifiers = VTERM_MOD_NONE;

    if (event->modifiers() & Qt::ShiftModifier) {
        modifiers = static_cast<VTermModifier>(
            modifiers | VTERM_MOD_SHIFT
        );
    }

    if (event->modifiers() & Qt::ControlModifier) {
        modifiers = static_cast<VTermModifier>(
            modifiers | VTERM_MOD_CTRL
        );
    }

    if (event->modifiers() & Qt::AltModifier) {
        modifiers = static_cast<VTermModifier>(
            modifiers | VTERM_MOD_ALT
        );
    }

    VTermKey key;
    bool specialKey = true;

    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        key = VTERM_KEY_ENTER;
        break;

    case Qt::Key_Backspace:
        key = VTERM_KEY_BACKSPACE;
        break;

    case Qt::Key_Tab:
        key = VTERM_KEY_TAB;
        break;

    case Qt::Key_Escape:
        key = VTERM_KEY_ESCAPE;
        break;

    case Qt::Key_Up:
        key = VTERM_KEY_UP;
        break;

    case Qt::Key_Down:
        key = VTERM_KEY_DOWN;
        break;

    case Qt::Key_Left:
        key = VTERM_KEY_LEFT;
        break;

    case Qt::Key_Right:
        key = VTERM_KEY_RIGHT;
        break;

    case Qt::Key_Home:
        key = VTERM_KEY_HOME;
        break;

    case Qt::Key_End:
        key = VTERM_KEY_END;
        break;

    case Qt::Key_Delete:
        key = VTERM_KEY_DEL;
        break;

    case Qt::Key_Insert:
        key = VTERM_KEY_INS;
        break;

    case Qt::Key_PageUp:
        key = VTERM_KEY_PAGEUP;
        break;

    case Qt::Key_PageDown:
        key = VTERM_KEY_PAGEDOWN;
        break;

    default:
        specialKey = false;
        break;
    }

    if (specialKey) {
        vterm_keyboard_key(
            terminal,
            key,
            modifiers
        );
    }
    else {
        if (event->text().isEmpty()) {
            event->ignore();
            return;
        }

        const auto codepoints = event->text().toUcs4();

        for (uint codepoint : codepoints) {
            vterm_keyboard_unichar(
                terminal,
                codepoint,
                modifiers
            );
        }
    }

    // Forward libvterm-generated sequences to the PTY.
    char output[4096];

    while (true) {
        const size_t outputSize = vterm_output_read(
            terminal,
            output,
            sizeof(output)
        );

        if (outputSize == 0)
            break;

        sendInput(QByteArray(
            output,
            static_cast<qsizetype>(outputSize)
        ));
    }

    event->accept();
}

// ==================================================
// TERMINAL RESIZING
// ==================================================

void TerminalWidget::resizeTerminal()
{
    if (!terminal)
        return;

    QFontMetrics metrics(font());

    const int cellWidth = std::max(
        1,
        metrics.horizontalAdvance(QLatin1Char('M'))
    );

    const int cellHeight = std::max(
        1,
        metrics.height()
    );

    // Keep 16px padding on every side.
    const int newColumns = std::max(
        1,
        (width() - 32) / cellWidth
    );

    const int newRows = std::max(
        1,
        (height() - 32) / cellHeight
    );

    if (newColumns == columns && newRows == rows)
        return;

    columns = newColumns;
    rows = newRows;

    vterm_set_size(
        terminal,
        rows,
        columns
    );

    if (masterFd >= 0) {
        struct winsize windowSize {};

        windowSize.ws_row =
            static_cast<unsigned short>(rows);

        windowSize.ws_col =
            static_cast<unsigned short>(columns);

        if (ioctl(masterFd, TIOCSWINSZ, &windowSize) < 0)
            perror("QermX: TIOCSWINSZ");
    }

    update();
}

void TerminalWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    resizeTerminal();
}