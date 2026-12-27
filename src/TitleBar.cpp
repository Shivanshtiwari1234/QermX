#include "TitleBar.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QMouseEvent>
#include <QEvent>
#include <QWindow>
#include <QFont>

TitleBar::TitleBar(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(42);
    setObjectName("TitleBar");

    setStyleSheet(R"(
        #TitleBar {
            background-color: #252526;
            border-bottom: 1px solid #383838;
        }

        QLabel {
            color: #cccccc;
            background: transparent;
        }

        QToolButton {
            background: transparent;
            color: #d4d4d4;
            border: none;
            border-radius: 5px;
            min-width: 44px;
            max-width: 44px;
            min-height: 34px;
            max-height: 34px;
            font-size: 23px;
            font-weight: 400;
            padding: 0px;
        }

        QToolButton:hover {
            background-color: #414141;
            color: #ffffff;
        }

        QToolButton:pressed {
            background-color: #505050;
        }

        QToolButton#CloseButton:hover {
            background-color: #c42b1c;
            color: #ffffff;
        }

        QToolButton#CloseButton:pressed {
            background-color: #a32116;
        }
    )");

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 0, 8, 0);
    layout->setSpacing(5);

    // Application title
    titleLabel = new QLabel(">_  QermX", this);

    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(10);
    titleFont.setWeight(QFont::DemiBold);

    titleLabel->setFont(titleFont);
    titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    layout->addWidget(titleLabel);
    layout->addStretch();

    // Minimize
    minimizeButton = new QToolButton(this);
    minimizeButton->setText("−");
    minimizeButton->setToolTip("Minimize");

    layout->addWidget(minimizeButton);

    connect(
        minimizeButton,
        &QToolButton::clicked,
        this,
        &TitleBar::minimizeWindow
    );

    // Maximize / Restore
    maximizeButton = new QToolButton(this);
    maximizeButton->setToolTip("Maximize");

    layout->addWidget(maximizeButton);

    connect(
        maximizeButton,
        &QToolButton::clicked,
        this,
        &TitleBar::toggleMaximize
    );

    // Close
    closeButton = new QToolButton(this);
    closeButton->setObjectName("CloseButton");
    closeButton->setText("×");
    closeButton->setToolTip("Close");

    layout->addWidget(closeButton);

    connect(
        closeButton,
        &QToolButton::clicked,
        this,
        &TitleBar::closeWindow
    );

    if (parent) {
        parent->installEventFilter(this);
    }

    updateMaximizeButton();
}

void TitleBar::minimizeWindow()
{
    window()->showMinimized();
}

void TitleBar::toggleMaximize()
{
    if (window()->isMaximized()) {
        window()->showNormal();
    } else {
        window()->showMaximized();
    }

    updateMaximizeButton();
}

void TitleBar::closeWindow()
{
    window()->close();
}

void TitleBar::updateMaximizeButton()
{
    if (!maximizeButton)
        return;

    if (window()->isMaximized()) {
        maximizeButton->setText("❐");
        maximizeButton->setToolTip("Restore");
    } else {
        maximizeButton->setText("□");
        maximizeButton->setToolTip("Maximize");
    }
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == window() &&
        event->type() == QEvent::WindowStateChange) {
        updateMaximizeButton();
    }

    return QWidget::eventFilter(watched, event);
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWindow *handle = window()->windowHandle();

        if (handle && handle->startSystemMove()) {
            event->accept();
            return;
        }
    }

    QWidget::mousePressEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        toggleMaximize();
        event->accept();
        return;
    }

    QWidget::mouseDoubleClickEvent(event);
}