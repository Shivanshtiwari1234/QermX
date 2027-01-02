#pragma once

#include <QWidget>
#include <QSocketNotifier>
#include <QByteArray>
#include <QColor>
#include <QString>
#include <QVector>
#include <QPoint>
#include <QPointF>

#include <vterm.h>

#include <sys/types.h>

class QKeyEvent;
class QResizeEvent;
class QWheelEvent;
class QPaintEvent;
class QMouseEvent;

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
    void wheelEvent(QWheelEvent *event) override;

    // Text selection
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    // Shell and PTY
    void startShell();
    void readPty();
    void sendInput(const QByteArray &data);
    void flushPendingInput();

    // Terminal management
    void resizeTerminal();

    // Rendering helpers
    QString cellText(const VTermScreenCell &cell) const;
    QColor cellColor(VTermColor color) const;

    // Text selection and clipboard
    QPoint mouseToCell(const QPointF &position) const;

    bool getCellAtVirtualPosition(
        int row,
        int column,
        VTermScreenCell &cell
    ) const;

    bool isCellSelected(int row, int column) const;

    QString selectedText() const;

    void selectWord(const QPoint &position);
    void copySelection();
    void pasteClipboard();
    void clearSelection();

    // Scrollback callbacks
    static int scrollbackPushLine(
        int columns,
        const VTermScreenCell *cells,
        void *user
    );

    static int scrollbackPopLine(
        int columns,
        VTermScreenCell *cells,
        void *user
    );

    // libvterm
    VTerm *terminal = nullptr;
    VTermScreen *screen = nullptr;
    VTermState *state = nullptr;

    // Must remain alive while libvterm uses the callbacks.
    VTermScreenCallbacks screenCallbacks{};

    // PTY
    QSocketNotifier *ptyNotifier = nullptr;
    QSocketNotifier *ptyWriteNotifier = nullptr;

    int masterFd = -1;
    pid_t childPid = -1;

    // Pending PTY input
    QByteArray pendingInput;

    // Scrollback
    QVector<QVector<VTermScreenCell>> scrollback;

    int scrollOffset = 0;
    int maxScrollbackLines = 10000;

    // Text selection
    QPoint selectionAnchor;
    QPoint selectionEnd;

    bool selecting = false;
    bool hasSelection = false;

    // Terminal dimensions
    int rows = 24;
    int columns = 80;
};