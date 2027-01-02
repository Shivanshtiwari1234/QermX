
#include "TerminalWidget.hpp"

#include <QPainter>
#include <QWheelEvent>
#include <QFontMetrics>
#include <QColor>
#include <QPen>
#include <QMouseEvent>
#include <QApplication>
#include <QClipboard>
#include <QMenu>
#include <QAction>

#include <algorithm>
#include <cstdlib>
#include <utility>

// ==================================================
// NORD COLOURS
// ==================================================

namespace Nord
{
    const QColor Background("#2E3440");
    const QColor Foreground("#D8DEE9");
    const QColor Cursor("#88C0D0");

    const QColor Selection("#4C566A");
    const QColor SelectionForeground("#ECEFF4");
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

        // Adjust selection coordinates after history trimming.
        if (widget->hasSelection) {
            widget->selectionAnchor.ry()--;
            widget->selectionEnd.ry()--;

            if (widget->selectionAnchor.y() < 0 ||
                widget->selectionEnd.y() < 0) {
                widget->clearSelection();
            }
        }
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
    if (VTERM_COLOR_IS_DEFAULT_FG(&color))
        return Nord::Foreground;

    if (VTERM_COLOR_IS_DEFAULT_BG(&color))
        return Nord::Background;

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

    constexpr int PADDING_X = 16;
    constexpr int PADDING_Y = 16;

    VTermPos cursor {};

    vterm_state_get_cursorpos(state, &cursor);

    const int historySize =
        static_cast<int>(scrollback.size());

    const int firstVirtualRow =
        historySize - scrollOffset;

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

            // Apply selection highlighting.
            if (isCellSelected(virtualRow, col)) {
                background = Nord::Selection;
                foreground = Nord::SelectionForeground;
            }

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

    // Draw cursor only on the live screen.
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
// MOUSE POSITION CONVERSION
// ==================================================

QPoint TerminalWidget::mouseToCell(
    const QPointF &position
) const
{
    QFontMetrics metrics(font());

    const int cellWidth = std::max(
        1,
        metrics.horizontalAdvance(QLatin1Char('M'))
    );

    const int cellHeight = std::max(
        1,
        metrics.height()
    );

    constexpr int PADDING_X = 16;
    constexpr int PADDING_Y = 16;

    const int col = std::clamp(
        static_cast<int>(position.x() - PADDING_X) / cellWidth,
        0,
        columns - 1
    );

    const int visibleRow = std::clamp(
        static_cast<int>(position.y() - PADDING_Y) / cellHeight,
        0,
        rows - 1
    );

    const int virtualRow =
        static_cast<int>(scrollback.size())
        - scrollOffset
        + visibleRow;

    return QPoint(col, virtualRow);
}

// ==================================================
// GET CELL FROM HISTORY OR LIVE SCREEN
// ==================================================

bool TerminalWidget::getCellAtVirtualPosition(
    int row,
    int column,
    VTermScreenCell &cell
) const
{
    if (column < 0 || column >= columns || row < 0)
        return false;

    const int historySize =
        static_cast<int>(scrollback.size());

    if (row < historySize) {
        const auto &line = scrollback[row];

        if (column >= line.size())
            return false;

        cell = line[column];
        return true;
    }

    const int screenRow = row - historySize;

    if (!screen || screenRow < 0 || screenRow >= rows)
        return false;

    const VTermPos position {
        screenRow,
        column
    };

    return vterm_screen_get_cell(
        screen,
        position,
        &cell
    );
}

// ==================================================
// SELECTION TEST
// ==================================================

bool TerminalWidget::isCellSelected(
    int row,
    int column
) const
{
    if (!hasSelection)
        return false;

    QPoint start = selectionAnchor;
    QPoint end = selectionEnd;

    if (start.y() > end.y() ||
        (start.y() == end.y() && start.x() > end.x())) {
        std::swap(start, end);
    }

    if (row < start.y() || row > end.y())
        return false;

    if (row == start.y() && column < start.x())
        return false;

    if (row == end.y() && column > end.x())
        return false;

    return true;
}

// ==================================================
// EXTRACT SELECTED TEXT
// ==================================================

QString TerminalWidget::selectedText() const
{
    if (!hasSelection)
        return {};

    QPoint start = selectionAnchor;
    QPoint end = selectionEnd;

    if (start.y() > end.y() ||
        (start.y() == end.y() && start.x() > end.x())) {
        std::swap(start, end);
    }

    QString result;

    for (int row = start.y(); row <= end.y(); ++row) {
        const int firstColumn =
            row == start.y() ? start.x() : 0;

        const int lastColumn =
            row == end.y() ? end.x() : columns - 1;

        QString line;

        for (int col = firstColumn; col <= lastColumn; ++col) {
            VTermScreenCell cell {};

            if (!getCellAtVirtualPosition(row, col, cell))
                continue;

            if (cell.width == 0)
                continue;

            const QString character = cellText(cell);

            if (character.isEmpty())
                line.append(QLatin1Char(' '));
            else
                line.append(character);
        }

        while (line.endsWith(QLatin1Char(' ')))
            line.chop(1);

        result.append(line);

        if (row < end.y())
            result.append(QLatin1Char('\n'));
    }

    return result;
}

// ==================================================
// SELECT WORD
// ==================================================

void TerminalWidget::selectWord(const QPoint &position)
{
    const int row = position.y();
    const int clickedColumn = position.x();

    auto isWordCharacter = [](const QString &text) {
        if (text.isEmpty())
            return false;

        const QChar character = text.front();

        return character.isLetterOrNumber() ||
               character == QLatin1Char('_');
    };

    VTermScreenCell clickedCell {};

    if (!getCellAtVirtualPosition(
            row,
            clickedColumn,
            clickedCell
        )) {
        return;
    }

    const QString clickedText = cellText(clickedCell);

    if (!isWordCharacter(clickedText)) {
        selectionAnchor = position;
        selectionEnd = position;
        hasSelection = true;
        update();
        return;
    }

    int first = clickedColumn;
    int last = clickedColumn;

    while (first > 0) {
        VTermScreenCell cell {};

        if (!getCellAtVirtualPosition(row, first - 1, cell))
            break;

        if (!isWordCharacter(cellText(cell)))
            break;

        --first;
    }

    while (last + 1 < columns) {
        VTermScreenCell cell {};

        if (!getCellAtVirtualPosition(row, last + 1, cell))
            break;

        if (!isWordCharacter(cellText(cell)))
            break;

        ++last;
    }

    selectionAnchor = QPoint(first, row);
    selectionEnd = QPoint(last, row);

    hasSelection = true;
    update();
}

// ==================================================
// COPY SELECTION
// ==================================================

void TerminalWidget::copySelection()
{
    if (!hasSelection)
        return;

    const QString text = selectedText();

    if (!text.isEmpty())
        QApplication::clipboard()->setText(text);
}

// ==================================================
// PASTE CLIPBOARD
// ==================================================

void TerminalWidget::pasteClipboard()
{
    const QString text =
        QApplication::clipboard()->text();

    if (text.isEmpty())
        return;

    clearSelection();

    sendInput(text.toUtf8());
}

// ==================================================
// CLEAR SELECTION
// ==================================================

void TerminalWidget::clearSelection()
{
    hasSelection = false;
    selecting = false;

    update();
}

// ==================================================
// MOUSE PRESS
// ==================================================

void TerminalWidget::mousePressEvent(QMouseEvent *event)
{
    const QPoint position = mouseToCell(event->position());

    if (event->button() == Qt::RightButton) {
        QMenu menu(this);

        QAction *copyAction = menu.addAction("Copy");
        QAction *pasteAction = menu.addAction("Paste");

        copyAction->setEnabled(hasSelection);

        QAction *chosen = menu.exec(
            event->globalPosition().toPoint()
        );

        if (chosen == copyAction)
            copySelection();
        else if (chosen == pasteAction)
            pasteClipboard();

        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        setFocus();

        selectionAnchor = position;
        selectionEnd = position;

        hasSelection = false;
        selecting = true;

        update();

        event->accept();
        return;
    }

    QWidget::mousePressEvent(event);
}

// ==================================================
// MOUSE MOVE
// ==================================================

void TerminalWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!selecting ||
        !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    selectionEnd = mouseToCell(event->position());

    hasSelection = selectionAnchor != selectionEnd;

    update();

    event->accept();
}

// ==================================================
// MOUSE RELEASE
// ==================================================

void TerminalWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && selecting) {
        selectionEnd = mouseToCell(event->position());

        hasSelection = selectionAnchor != selectionEnd;
        selecting = false;

        update();

        event->accept();
        return;
    }

    QWidget::mouseReleaseEvent(event);
}

// ==================================================
// DOUBLE CLICK
// ==================================================

void TerminalWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        selecting = false;

        selectWord(mouseToCell(event->position()));

        event->accept();
        return;
    }

    QWidget::mouseDoubleClickEvent(event);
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
