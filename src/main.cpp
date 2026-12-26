#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QStandardPaths>

#include "ui/MainWindow.h"

namespace {

// Clauzele instalate stau în share/MagiContract/templates, față de folderul executabilului (bin/).
// Dacă nu există, pornim din folderul templates/ al proiectului, cum se face la rularea din build.
QString templatesFolder()
{
    const QString installed = QCoreApplication::applicationDirPath()
                              + QStringLiteral("/../share/MagiContract/templates");
    if (QFileInfo(installed).isDir()) {
        return QDir::cleanPath(installed);
    }
    return QStringLiteral(MAGIC_TEMPLATES_DIR);
}

} // namespace

int main(int argc, char *argv[])
{
    // QApplication pornește sistemul de evenimente Qt (event loop).
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MagiContract"));
#ifdef MAGIC_HAS_ICON
    // Pictograma ferestrei și a barei de activități, din fișierul de resurse.
    app.setWindowIcon(QIcon(QStringLiteral(":/magicontract.png")));
#endif

    // Biblioteca de clauze: folderul instalat sau templates/ din proiect.
    // Folderul de date: setările, recentele și backup-urile. Pe Linux este ~/.local/share/MagiContract,
    // pe Windows %APPDATA%\MagiContract.
    const QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    MainWindow window(templatesFolder(), dataPath);
    window.show();

    // exec() rulează bucla de evenimente până se închide fereastra.
    return app.exec();
}
