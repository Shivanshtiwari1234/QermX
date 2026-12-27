#pragma once

#include <QWidget>
#include <QTimer>
#include <QString>
#include <QSocketNotifier>
#include <QByteArray>

#include <sys/types.h>

class QKeyEvent;

class TerminalWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalWidget(QWidget *parent = nullptr);
    ~TerminalWidget() override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void startShell();
    void readPty();
    void sendInput(const QByteArray &data);

    QString text;

    QTimer cursorTimer;
    bool cursorVisible = true;

    int masterFd = -1;
    pid_t childPid = -1;

    QSocketNotifier *ptyNotifier = nullptr;
};