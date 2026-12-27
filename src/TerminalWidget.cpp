#include "TerminalWidget.hpp"

#include <QPainter>
#include <QKeyEvent>
#include <QFontDatabase>
#include <QByteArray>
#include <QStringList>

#include <pty.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <signal.h>

#include <cerrno>
#include <cstdlib>
#include <cstdio>

TerminalWidget::TerminalWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    QFont terminalFont =
        QFontDatabase::systemFont(QFontDatabase::FixedFont);

    terminalFont.setPointSize(11);
    setFont(terminalFont);

    cursorTimer.setInterval(500);

    connect(&cursorTimer, &QTimer::timeout, this, [this]() {
        cursorVisible = !cursorVisible;
        update();
    });

    cursorTimer.start();

    startShell();
}

TerminalWidget::~TerminalWidget()
{
    if (ptyNotifier) {
        ptyNotifier->setEnabled(false);
        delete ptyNotifier;
    }

    if (masterFd >= 0) {
        ::close(masterFd);
    }

    if (childPid > 0) {
        kill(childPid, SIGHUP);
        waitpid(childPid, nullptr, 0);
    }
}

void TerminalWidget::startShell()
{
    masterFd = -1;

    childPid = forkpty(&masterFd, nullptr, nullptr, nullptr);

    if (childPid < 0) {
        text = "QermX: Failed to create PTY.\n";
        update();
        return;
    }

    if (childPid == 0) {
        const char *shell = std::getenv("SHELL");

        if (!shell || !*shell)
            shell = "/bin/sh";

        setenv("TERM", "dumb", 1);

        execl(shell, shell, "-l", static_cast<char *>(nullptr));

        perror("QermX: Failed to start shell");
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

void TerminalWidget::readPty()
{
    char buffer[4096];

    while (true) {
        ssize_t bytesRead = read(
            masterFd,
            buffer,
            sizeof(buffer)
        );

        if (bytesRead > 0) {
            text += QString::fromUtf8(buffer, bytesRead);
            update();
        }
        else if (bytesRead < 0 &&
                 (errno == EAGAIN || errno == EWOULDBLOCK)) {
            break;
        }
        else {
            ptyNotifier->setEnabled(false);
            break;
        }
    }
}

void TerminalWidget::sendInput(const QByteArray &data)
{
    if (masterFd < 0 || data.isEmpty())
        return;

    const char *buffer = data.constData();
    qsizetype remaining = data.size();

    while (remaining > 0) {
        ssize_t written = write(masterFd, buffer, remaining);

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

void TerminalWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);

    painter.fillRect(rect(), QColor("#1e1e1e"));

    painter.setFont(font());
    painter.setPen(QColor("#d4d4d4"));

    QFontMetrics metrics(font());

    const int lineHeight = metrics.height();
    const int x = 12;
    const int firstBaseline = 12 + metrics.ascent();

    QStringList lines = text.split('\n');

    for (int i = 0; i < lines.size(); ++i) {
        painter.drawText(
            x,
            firstBaseline + i * lineHeight,
            lines[i]
        );
    }

    if (cursorVisible) {
        const QString &lastLine = lines.last();

        const int cursorX =
            x + metrics.horizontalAdvance(lastLine);

        const int cursorY =
            firstBaseline + (lines.size() - 1) * lineHeight;

        painter.fillRect(
            cursorX,
            cursorY - metrics.ascent(),
            2,
            metrics.height(),
            QColor("#d4d4d4")
        );
    }
}

void TerminalWidget::keyPressEvent(QKeyEvent *event)
{
    QByteArray input;

    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        input = "\r";
        break;

    case Qt::Key_Backspace:
        input = "\x7f";
        break;

    case Qt::Key_Tab:
        input = "\t";
        break;

    case Qt::Key_Up:
        input = "\x1b[A";
        break;

    case Qt::Key_Down:
        input = "\x1b[B";
        break;

    case Qt::Key_Right:
        input = "\x1b[C";
        break;

    case Qt::Key_Left:
        input = "\x1b[D";
        break;

    case Qt::Key_Home:
        input = "\x1b[H";
        break;

    case Qt::Key_End:
        input = "\x1b[F";
        break;

    case Qt::Key_Delete:
        input = "\x1b[3~";
        break;

    default:
        if (event->modifiers() & Qt::ControlModifier) {
            int key = event->key();

            if (key >= Qt::Key_A && key <= Qt::Key_Z) {
                input.append(static_cast<char>(
                    key - Qt::Key_A + 1
                ));
            }
        }
        else {
            input = event->text().toUtf8();
        }

        break;
    }

    if (!input.isEmpty())
        sendInput(input);

    cursorVisible = true;
    update();
}