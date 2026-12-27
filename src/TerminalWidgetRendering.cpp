#include "TerminalWidget.hpp"

#include <QPainter>
#include <QWheelEvent>
#include <QFontMetrics>
#include <QColor>
#include <QPen>

#include <algorithm>
#include <cstdlib>

// ==================================================
// NORD COLOURS
// ==================================================

namespace Nord
{
    const QColor Background("#2E3440");
    const QColor Foreground("#D8DEE9");
    const QColor Cursor("#88C0D0");
}

// ==================================================
// SCROLLBACK CALLBACKS
// ==================================================

int TerminalWidget::scrollbackPushLine(
    int lineColumns,
    const VTermScreenCell *cells,
    void *user
)
{
    auto *widget = static_cast<TerminalWidget *>(user);

    if (!widget || !cells || lineColumns <= 0)
        return 0;

    QVector<VTermScreenCell> line;
    line.reserve(lineColumns);

    for (int col = 0; col < lineColumns; ++col)
        line.append(cells[col]);

    widget->scrollback.append(std::move(line));

    if (widget->scrollOffset > 0)
        ++widget->scrollOffset;

    if (widget->scrollback.size() > widget->maxScrollbackLines) {
        widget->scrollback.removeFirst();

        if (widget->scrollOffset > 0)
            --widget->scrollOffset;
    }

    widget->scrollOffset = std::min(
        widget->scrollOffset,
        static_cast<int>(widget->scrollback.size())
    );

    return 1;
}

int TerminalWidget::scrollbackPopLine(
    int lineColumns,
    VTermScreenCell *cells,
    void *user
)
{
    auto *widget = static_cast<TerminalWidget *>(user);

    if (!widget || !cells || lineColumns <= 0)
        return 0;

    if (widget->scrollback.isEmpty())
        return 0;

    const QVector<VTermScreenCell> line =
        widget->scrollback.takeLast();

    std::fill(
        cells,
        cells + lineColumns,
        VTermScreenCell{}
    );

    const int copyColumns = std::min(
        lineColumns,
        static_cast<int>(line.size())
    );

    for (int col = 0; col < copyColumns; ++col)
        cells[col] = line[col];

    if (widget->scrollOffset > 0)
        --widget->scrollOffset;

    return 1;
}

// ==================================================
// COLOUR CONVERSION
// ==================================================

QColor TerminalWidget::cellColor(VTermColor color) const
{
    // Use Nord colours for the terminal's default colours.
    if (VTERM_COLOR_IS_DEFAULT_FG(&color))
        return Nord::Foreground;

    if (VTERM_COLOR_IS_DEFAULT_BG(&color))
        return Nord::Background;

    // Preserve explicitly requested ANSI colours.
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

    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.fillRect(rect(), Nord::Background);

    if (!screen || !state)
        return;

    const QFont terminalFont = font();
    const QFontMetrics metrics(terminalFont);

    const int cellWidth = std::max(
        1,
        metrics.horizontalAdvance(QLatin1Char('M'))
    );

    const int cellHeight = std::max(
        1,
        metrics.height()
    );

    // Breathing room around the terminal contents.
    constexpr int PADDING_X = 16;
    constexpr int PADDING_Y = 16;

    VTermPos cursor {};

    vterm_state_get_cursorpos(state, &cursor);

    const int historySize = static_cast<int>(scrollback.size());

    // Offset 0 displays the live screen.
    const int firstVirtualRow = historySize - scrollOffset;

    for (int row = 0; row < rows; ++row) {
        const int virtualRow = firstVirtualRow + row;

        const QVector<VTermScreenCell> *historyLine = nullptr;
        int screenRow = -1;

        if (virtualRow < historySize) {
            historyLine = &scrollback[virtualRow];
        }
        else {
            screenRow = virtualRow - historySize;
        }

        for (int col = 0; col < columns; ++col) {
            VTermScreenCell cell {};

            if (historyLine) {
                if (col >= historyLine->size())
                    continue;

                cell = (*historyLine)[col];
            }
            else {
                if (screenRow < 0 || screenRow >= rows)
                    continue;

                VTermPos position {
                    screenRow,
                    col
                };

                if (!vterm_screen_get_cell(
                        screen,
                        position,
                        &cell
                    )) {
                    continue;
                }
            }

            // Skip the second half of wide characters.
            if (cell.width == 0)
                continue;

            const int characterWidth = std::max(
                1,
                static_cast<int>(cell.width)
            );

            const QRect cellRect(
                PADDING_X + col * cellWidth,
                PADDING_Y + row * cellHeight,
                cellWidth * characterWidth,
                cellHeight
            );

            QColor foreground = cellColor(cell.fg);
            QColor background = cellColor(cell.bg);

            if (cell.attrs.reverse)
                std::swap(foreground, background);

            const bool isCursor =
                scrollOffset == 0 &&
                screenRow >= 0 &&
                cursor.row == screenRow &&
                cursor.col == col;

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
                    cellRect.left(),
                    cellRect.top() + metrics.ascent(),
                    character
                );
            }
        }
    }

    // Draw the cursor only on the live screen.
    if (scrollOffset == 0 &&
        cursor.row >= 0 && cursor.row < rows &&
        cursor.col >= 0 && cursor.col < columns) {

        const QRect cursorRect(
            PADDING_X + cursor.col * cellWidth,
            PADDING_Y + cursor.row * cellHeight,
            cellWidth,
            cellHeight
        );

        painter.setPen(QPen(Nord::Cursor, 1.5));
        painter.drawRect(cursorRect.adjusted(0, 0, -1, -1));
    }
}

// ==================================================
// MOUSE-WHEEL SCROLLING
// ==================================================

void TerminalWidget::wheelEvent(QWheelEvent *event)
{
    if (scrollback.isEmpty()) {
        event->ignore();
        return;
    }

    const int delta = event->angleDelta().y();

    if (delta == 0) {
        event->ignore();
        return;
    }

    const int notches = std::max(
        1,
        std::abs(delta) / 120
    );

    const int lines = notches * 3;

    if (delta > 0)
        scrollOffset += lines;
    else
        scrollOffset -= lines;

    scrollOffset = std::clamp(
        scrollOffset,
        0,
        static_cast<int>(scrollback.size())
    );

    update();

    event->accept();
}