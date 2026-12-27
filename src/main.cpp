#include <QApplication>
#include <QMainWindow>

#include "TerminalWidget.hpp"
#include "TitleBar.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;

    window.setWindowTitle("QermX");
    window.resize(900, 550);
    window.setMinimumSize(500, 300);

    window.setWindowFlags(
        Qt::Window |
        Qt::FramelessWindowHint
    );

    auto *titleBar = new TitleBar(&window);
    window.setMenuWidget(titleBar);

    auto *terminal = new TerminalWidget(&window);
    window.setCentralWidget(terminal);

    window.show();

    terminal->setFocus();

    return app.exec();
}