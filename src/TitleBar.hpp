#pragma once

#include <QWidget>

class QLabel;
class QToolButton;
class QMouseEvent;
class QEvent;

class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *parent = nullptr);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void minimizeWindow();
    void toggleMaximize();
    void closeWindow();
    void updateMaximizeButton();

    QLabel *titleLabel = nullptr;

    QToolButton *minimizeButton = nullptr;
    QToolButton *maximizeButton = nullptr;
    QToolButton *closeButton = nullptr;
};