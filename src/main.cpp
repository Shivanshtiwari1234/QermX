#include <QApplication>
#include <QMainWindow>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;

    // Window configuration
    window.setWindowTitle("QermX");
    window.resize(900, 550);
    window.setMinimumSize(500, 300);

    // Central terminal widget (placeholder for now)
    QWidget *terminal = new QWidget(&window);
    window.setCentralWidget(terminal);

    window.show();

    return app.exec();
}