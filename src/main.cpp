#include <QApplication>

#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    // QApplication pornește sistemul de evenimente Qt (event loop).
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // exec() rulează bucla de evenimente până se închide fereastra.
    return app.exec();
}
