#pragma once

#include <QWidget>
#include <QTimer>
#include <QString>

class TerminalWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalWidget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QString text;
    QTimer cursorTimer;
    bool cursorVisible = true;
};