#include "TerminalWidget.hpp"

#include <QPainter>
#include <QKeyEvent>
#include <QFontDatabase>

TerminalWidget::TerminalWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSize(11);

    setFont(font);

    text = "QermX Terminal\n\n$ ";

    cursorTimer.setInterval(500);

    connect(&cursorTimer, &QTimer::timeout, this, [this]() {
        cursorVisible = !cursorVisible;
        update();
    });

    cursorTimer.start();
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
            firstBaseline + (i * lineHeight),
            lines[i]
        );
    }

    if (cursorVisible && !lines.isEmpty()) {
        const QString &lastLine = lines.last();

        const int cursorX = x + metrics.horizontalAdvance(lastLine);
        const int cursorY = firstBaseline +
                            ((lines.size() - 1) * lineHeight);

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
    if (event->key() == Qt::Key_Backspace) {
        if (!text.isEmpty())
            text.chop(1);
    }
    else if (event->key() == Qt::Key_Return ||
             event->key() == Qt::Key_Enter) {
        text += "\n$ ";
    }
    else {
        QString input = event->text();

        if (!input.isEmpty() && !event->modifiers().testFlag(Qt::ControlModifier))
            text += input;
    }

    cursorVisible = true;
    update();
}