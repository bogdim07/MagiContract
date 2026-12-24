#ifndef RECENTFILES_H
#define RECENTFILES_H

#include <QString>
#include <QStringList>

class QSettings;

// Lista fișierelor deschise recent, păstrată în setările aplicației.
class RecentFiles
{
public:
    explicit RecentFiles(QSettings *settings, int maxCount = 5);

    // Pune fișierul pe primul loc, fără duplicate. Se păstrează cel mult maxCount.
    void add(const QString &path);

    // Fișierele care încă există, cel mai recent primul. Cele care lipsesc se scot din listă.
    QStringList paths();

private:
    QStringList stored() const;

    QSettings *settings;
    int maxCount;
};

#endif // RECENTFILES_H
