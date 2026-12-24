#include <QApplication>

#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    // QApplication pornește sistemul de evenimente Qt (event loop).
    QApplication app(argc, argv);

    // Biblioteca de clauze: folderul templates/ din proiect.
    MainWindow window(QStringLiteral(MAGIC_TEMPLATES_DIR));
    window.show();

    // exec() rulează bucla de evenimente până se închide fereastra.
    return app.exec();
}
