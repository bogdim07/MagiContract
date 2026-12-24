#include "core/BackupManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

// Scrie un text UTF-8 într-un fișier.
static void writeText(const QString &path, const QString &text)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text.toUtf8());
}

// Citește un fișier ca text UTF-8.
static QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

class TstBackupManager : public QObject
{
    Q_OBJECT

private slots:
    void backupCreatesVersionAndKeepsFive();
    void backupOfMissingFileFails();
    void entriesListNewestFirst();
    void deletedEntriesOnlyListMissingFilesWithLimit();
    void restoreCopiesLatestVersion();
    void restoreRefusesExistingTarget();
    void removeEntryDeletesVersionsButNotOriginal();
    void removeEntryRefusesFolderOutsideBackup();
    void folderWithoutOriginalTxtIsIgnored();
};

void TstBackupManager::backupCreatesVersionAndKeepsFive()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString original = dir.filePath(QStringLiteral("contract.db"));
    BackupManager backups(dir.filePath(QStringLiteral("backup")));

    // Șapte salvări: se păstrează doar ultimele cinci versiuni.
    for (int i = 0; i < 7; ++i) {
        writeText(original, QStringLiteral("versiunea %1").arg(i));
        QVERIFY(backups.backup(original));
    }

    const QList<BackupEntry> list = backups.entries();
    QCOMPARE(list.size(), qsizetype(1));
    QCOMPARE(list.at(0).originalPath, original);
    QVERIFY(list.at(0).originalExists);
    QCOMPARE(QDir(list.at(0).folder).entryList(QStringList{QStringLiteral("*.db")}, QDir::Files).size(),
             qsizetype(5));
}

void TstBackupManager::backupOfMissingFileFails()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    QVERIFY(!backups.backup(dir.filePath(QStringLiteral("nu_exista.db"))));
    QVERIFY(backups.entries().isEmpty());
}

void TstBackupManager::entriesListNewestFirst()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    const QString a = dir.filePath(QStringLiteral("a.db"));
    const QString b = dir.filePath(QStringLiteral("b.db"));

    writeText(a, QStringLiteral("a"));
    QVERIFY(backups.backup(a));
    QTest::qWait(5); // ca datele să fie diferite
    writeText(b, QStringLiteral("b"));
    QVERIFY(backups.backup(b));

    const QList<BackupEntry> list = backups.entries();
    QCOMPARE(list.size(), qsizetype(2));
    QCOMPARE(list.at(0).originalPath, b);
    QCOMPARE(list.at(1).originalPath, a);
}

void TstBackupManager::deletedEntriesOnlyListMissingFilesWithLimit()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));

    // Șase fișiere cu backup. Trei dintre ele sunt șterse.
    for (int i = 0; i < 6; ++i) {
        const QString path = dir.filePath(QStringLiteral("f%1.db").arg(i));
        writeText(path, QStringLiteral("x"));
        QVERIFY(backups.backup(path));
        QTest::qWait(2);
    }
    for (int i = 0; i < 3; ++i) {
        QVERIFY(QFile::remove(dir.filePath(QStringLiteral("f%1.db").arg(i))));
    }

    QCOMPARE(backups.deletedEntries(5).size(), qsizetype(3));
    QCOMPARE(backups.deletedEntries(2).size(), qsizetype(2));
    for (const BackupEntry &entry : backups.deletedEntries(5)) {
        QVERIFY(!entry.originalExists);
    }
}

void TstBackupManager::restoreCopiesLatestVersion()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    const QString original = dir.filePath(QStringLiteral("contract.db"));

    writeText(original, QStringLiteral("prima"));
    QVERIFY(backups.backup(original));
    QTest::qWait(2);
    writeText(original, QStringLiteral("a doua"));
    QVERIFY(backups.backup(original));

    // Fișierul dispare. Restaurăm ultima versiune, nu prima.
    const BackupEntry entry = backups.entries().first();
    QVERIFY(QFile::remove(original));
    const QString target = dir.filePath(QStringLiteral("restaurat.db"));
    QVERIFY(backups.restore(entry, target));
    QCOMPARE(readText(target), QStringLiteral("a doua"));
}

void TstBackupManager::restoreRefusesExistingTarget()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    const QString original = dir.filePath(QStringLiteral("contract.db"));
    writeText(original, QStringLiteral("x"));
    QVERIFY(backups.backup(original));

    const BackupEntry entry = backups.entries().first();
    const QString target = dir.filePath(QStringLiteral("liber_nu.db"));
    writeText(target, QStringLiteral("ocupat"));
    QVERIFY(!backups.restore(entry, target));
    QCOMPARE(readText(target), QStringLiteral("ocupat")); // nu s-a suprascris nimic
}

void TstBackupManager::removeEntryDeletesVersionsButNotOriginal()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    const QString original = dir.filePath(QStringLiteral("contract.db"));
    writeText(original, QStringLiteral("x"));
    QVERIFY(backups.backup(original));
    QVERIFY(backups.backup(original));

    QVERIFY(backups.removeEntry(backups.entries().first()));
    QVERIFY(backups.entries().isEmpty());
    QVERIFY(QFileInfo::exists(original)); // fișierul utilizatorului rămâne
}

void TstBackupManager::removeEntryRefusesFolderOutsideBackup()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString keep = dir.filePath(QStringLiteral("nu_se_sterge.db"));
    writeText(keep, QStringLiteral("x"));

    // Un „backup" care indică folderul părinte: trebuie refuzat.
    BackupEntry wrong;
    wrong.folder = dir.path();
    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    QVERIFY(!backups.removeEntry(wrong));
    QVERIFY(QFileInfo::exists(keep));
}

void TstBackupManager::folderWithoutOriginalTxtIsIgnored()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("backup/abc"))));
    writeText(dir.filePath(QStringLiteral("backup/abc/20260101-000000-000.db")), QStringLiteral("x"));

    BackupManager backups(dir.filePath(QStringLiteral("backup")));
    QVERIFY(backups.entries().isEmpty());
}

// Qt Test cu QCoreApplication: qWait are nevoie de bucla de evenimente.
QTEST_GUILESS_MAIN(TstBackupManager)
#include "tst_backupmanager.moc"
