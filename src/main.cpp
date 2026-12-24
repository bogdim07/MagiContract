#include <QApplication>
#include <QIcon>
#include <QStandardPaths>

#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    // QApplication pornește sistemul de evenimente Qt (event loop).
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MagicContract"));
#ifdef MAGIC_HAS_ICON
    // Pictograma ferestrei și a barei de activități, din fișierul de resurse.
    app.setWindowIcon(QIcon(QStringLiteral(":/magicontract.png")));
#endif

    // Biblioteca de clauze: folderul templates/ din proiect.
    // Folderul de date: setările, recentele și backup-urile (pe Linux, în ~/.local/share/MagicContract).
    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    MainWindow window(QStringLiteral(MAGIC_TEMPLATES_DIR), dataPath);
    window.show();

    // exec() rulează bucla de evenimente până se închide fereastra.
    return app.exec();
}
