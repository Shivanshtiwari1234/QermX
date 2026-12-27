#pragma once

#include <QWidget>
#include <QSocketNotifier>
#include <QByteArray>

#include <vterm.h>

#include <sys/types.h>

class QKeyEvent;
class QResizeEvent;

class TerminalWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalWidget(QWidget *parent = nullptr);
    ~TerminalWidget() override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void startShell();
    void readPty();
    void sendInput(const QByteArray &data);
    void resizeTerminal();

    QString cellText(const VTermScreenCell &cell) const;
    QColor cellColor(VTermColor color) const;

    VTerm *terminal = nullptr;
    VTermScreen *screen = nullptr;
    VTermState *state = nullptr;

    QSocketNotifier *ptyNotifier = nullptr;

    int masterFd = -1;
    pid_t childPid = -1;

    int rows = 24;
    int columns = 80;
};