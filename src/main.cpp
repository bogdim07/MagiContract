#include <QApplication>
#include <QStandardPaths>

#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    // QApplication pornește sistemul de evenimente Qt (event loop).
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MagicContract"));

    // Biblioteca de clauze: folderul templates/ din proiect.
    // Folderul de date: setările, recentele și backup-urile (pe Linux, în ~/.local/share/MagicContract).
    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    MainWindow window(QStringLiteral(MAGIC_TEMPLATES_DIR), dataPath);
    window.show();

    // exec() rulează bucla de evenimente până se închide fereastra.
    return app.exec();
}
