#include "core/RecentFiles.h"

#include <QFile>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

// Creează un fișier gol, ca să existe la locul lui.
static void makeFile(const QString &path)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
}

class TstRecentFiles : public QObject
{
    Q_OBJECT

private slots:
    void addPutsNewestFirstWithoutDuplicates();
    void keepsAtMostFive();
    void missingFilesAreRemoved();
    void singleEntryIsReadBack();
};

void TstRecentFiles::addPutsNewestFirstWithoutDuplicates()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QSettings settings(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
    RecentFiles recent(&settings);
    const QString a = dir.filePath(QStringLiteral("a.db"));
    const QString b = dir.filePath(QStringLiteral("b.db"));
    makeFile(a);
    makeFile(b);

    recent.add(a);
    recent.add(b);
    recent.add(a); // a devine primul, fără duplicat

    QCOMPARE(recent.paths(), (QStringList{a, b}));
}

void TstRecentFiles::keepsAtMostFive()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QSettings settings(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
    RecentFiles recent(&settings);

    QString last;
    for (int i = 0; i < 7; ++i) {
        last = dir.filePath(QStringLiteral("f%1.db").arg(i));
        makeFile(last);
        recent.add(last);
    }

    const QStringList paths = recent.paths();
    QCOMPARE(paths.size(), qsizetype(5));
    QCOMPARE(paths.first(), last);
}

void TstRecentFiles::missingFilesAreRemoved()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString settingsPath = dir.filePath(QStringLiteral("settings.ini"));
    const QString a = dir.filePath(QStringLiteral("a.db"));
    const QString b = dir.filePath(QStringLiteral("b.db"));
    makeFile(a);
    makeFile(b);
    {
        QSettings settings(settingsPath, QSettings::IniFormat);
        RecentFiles recent(&settings);
        recent.add(a);
        recent.add(b);
    }

    QVERIFY(QFile::remove(a));

    // Lista citită din nou nu mai conține fișierul șters.
    QSettings settings(settingsPath, QSettings::IniFormat);
    RecentFiles recent(&settings);
    QCOMPARE(recent.paths(), (QStringList{b}));
}

void TstRecentFiles::singleEntryIsReadBack()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString settingsPath = dir.filePath(QStringLiteral("settings.ini"));
    const QString a = dir.filePath(QStringLiteral("a.db"));
    makeFile(a);
    {
        QSettings settings(settingsPath, QSettings::IniFormat);
        RecentFiles recent(&settings);
        recent.add(a);
    }

    QSettings settings(settingsPath, QSettings::IniFormat);
    RecentFiles recent(&settings);
    QCOMPARE(recent.paths(), (QStringList{a}));
}

QTEST_APPLESS_MAIN(TstRecentFiles)
#include "tst_recentfiles.moc"
