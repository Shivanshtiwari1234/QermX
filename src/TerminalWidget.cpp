#include "TerminalWidget.hpp"

#include <QPainter>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QColor>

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

    if (!terminal)
        return;

    vterm_set_utf8(terminal, 1);

    state = vterm_obtain_state(terminal);
    screen = vterm_obtain_screen(terminal);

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

    if (masterFd >= 0) {
        ::close(masterFd);
        masterFd = -1;
    }

    if (childPid > 0) {
        kill(childPid, SIGHUP);

        while (waitpid(childPid, nullptr, 0) < 0 &&
               errno == EINTR) {
        }

        childPid = -1;
    }

    if (terminal) {
        vterm_free(terminal);
        terminal = nullptr;
    }
}

// ==================================================
// SHELL / PTY
// ==================================================

void TerminalWidget::startShell()
{
    struct winsize windowSize {};

    windowSize.ws_row = static_cast<unsigned short>(rows);
    windowSize.ws_col = static_cast<unsigned short>(columns);

    childPid = forkpty(
        &masterFd,
        nullptr,
        nullptr,
        &windowSize
    );

    if (childPid < 0) {
        perror("QermX: forkpty");
        return;
    }

    if (childPid == 0) {
        const char *shell = std::getenv("SHELL");

        if (!shell || !*shell)
            shell = "/bin/sh";

        setenv("TERM", "xterm-256color", 1);

        execl(shell, shell, "-l", static_cast<char *>(nullptr));

        perror("QermX: exec");
        _exit(127);
    }

    int flags = fcntl(masterFd, F_GETFL, 0);

    if (flags >= 0)
        fcntl(masterFd, F_SETFL, flags | O_NONBLOCK);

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
}

// ==================================================
// PTY OUTPUT
// ==================================================

void TerminalWidget::readPty()
{
    if (masterFd < 0 || !terminal)
        return;

    char buffer[4096];

    while (true) {
        ssize_t bytesRead = ::read(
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

            // Send any terminal-generated responses back
            // to the shell.
            char output[4096];

            while (true) {
                size_t outputSize = vterm_output_read(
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
        }
        else if (bytesRead < 0 &&
                 (errno == EAGAIN || errno == EWOULDBLOCK)) {
            break;
        }
        else if (bytesRead < 0 && errno == EINTR) {
            continue;
        }
        else {
            ptyNotifier->setEnabled(false);
            break;
        }
    }
}

// ==================================================
// PTY INPUT
// ==================================================

void TerminalWidget::sendInput(const QByteArray &data)
{
    if (masterFd < 0 || data.isEmpty())
        return;

    const char *buffer = data.constData();
    qsizetype remaining = data.size();

    while (remaining > 0) {
        ssize_t written = ::write(
            masterFd,
            buffer,
            static_cast<size_t>(remaining)
        );

        if (written > 0) {
            buffer += written;
            remaining -= written;
        }
        else if (written < 0 && errno == EINTR) {
            continue;
        }
        else {
            break;
        }
    }
}

// ==================================================
// COLOUR CONVERSION
// ==================================================

QColor TerminalWidget::cellColor(VTermColor color) const
{
    vterm_screen_convert_color_to_rgb(screen, &color);

    return QColor(
        color.rgb.red,
        color.rgb.green,
        color.rgb.blue
    );
}

// ==================================================
// UNICODE CONVERSION
// ==================================================

QString TerminalWidget::cellText(
    const VTermScreenCell &cell
) const
{
    int length = 0;

    while (length < VTERM_MAX_CHARS_PER_CELL &&
        cell.chars[length] != 0) {
        ++length;
    }

    return QString::fromUcs4(
    reinterpret_cast<const char32_t *>(cell.chars),
    length
);
}

// ==================================================
// TERMINAL RENDERING
// ==================================================

void TerminalWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor("#1e1e1e"));

    if (!screen || !state)
        return;

    const QFont terminalFont = font();
    const QFontMetrics metrics(terminalFont);

    const int cellWidth = std::max(
        1,
        metrics.horizontalAdvance(QLatin1Char('M'))
    );

    const int cellHeight = std::max(1, metrics.height());

    const int offsetX = 8;
    const int offsetY = 8;

    VTermPos cursor {};
    vterm_state_get_cursorpos(state, &cursor);

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            VTermScreenCell cell {};

            VTermPos position { row, col };

            if (!vterm_screen_get_cell(screen, position, &cell))
                continue;

            if (cell.width == 0)
                continue;

            const int characterWidth =
                std::max(1, static_cast<int>(cell.width));

            const QRect cellRect(
                offsetX + col * cellWidth,
                offsetY + row * cellHeight,
                cellWidth * characterWidth,
                cellHeight
            );

            QColor foreground = cellColor(cell.fg);
            QColor background = cellColor(cell.bg);

            if (cell.attrs.reverse)
                std::swap(foreground, background);

            const bool isCursor =
                cursor.row == row && cursor.col == col;

            if (isCursor)
                std::swap(foreground, background);

            painter.fillRect(cellRect, background);

            QFont drawFont = terminalFont;
            drawFont.setBold(cell.attrs.bold != 0);
            drawFont.setItalic(cell.attrs.italic != 0);
            drawFont.setUnderline(cell.attrs.underline != 0);
            drawFont.setStrikeOut(cell.attrs.strike != 0);

            painter.setFont(drawFont);
            painter.setPen(foreground);

            const QString character = cellText(cell);

            if (!character.isEmpty()) {
                painter.drawText(
                    cellRect,
                    Qt::AlignLeft | Qt::AlignVCenter,
                    character
                );
            }
        }
    }

    if (cursor.row >= 0 && cursor.row < rows &&
        cursor.col >= 0 && cursor.col < columns) {

        const QRect cursorRect(
            offsetX + cursor.col * cellWidth,
            offsetY + cursor.row * cellHeight,
            cellWidth,
            cellHeight
        );

        painter.setPen(QPen(QColor("#d4d4d4"), 1));
        painter.drawRect(cursorRect.adjusted(0, 0, -1, -1));
    }
}

// ==================================================
// KEYBOARD INPUT
// ==================================================

void TerminalWidget::keyPressEvent(QKeyEvent *event)
{
    if (!terminal || !state)
        return;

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
        if (event->text().isEmpty())
            return;

        const auto codepoints = event->text().toUcs4();

        for (uint codepoint : codepoints) {
            vterm_keyboard_unichar(
                terminal,
                codepoint,
                modifiers
            );
        }
    }

    // libvterm generates keyboard sequences in its
    // output buffer. Forward them to the PTY.
    char output[4096];

    while (true) {
        size_t outputSize = vterm_output_read(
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

    const int newColumns = std::max(
        1,
        (width() - 16) / cellWidth
    );

    const int newRows = std::max(
        1,
        (height() - 16) / cellHeight
    );

    if (newColumns == columns && newRows == rows)
        return;

    columns = newColumns;
    rows = newRows;

    vterm_set_size(terminal, rows, columns);

    if (masterFd >= 0) {
        struct winsize windowSize {};

        windowSize.ws_row =
            static_cast<unsigned short>(rows);

        windowSize.ws_col =
            static_cast<unsigned short>(columns);

        ioctl(masterFd, TIOCSWINSZ, &windowSize);
    }

    update();
}

void TerminalWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    resizeTerminal();
}