#include "BackupManager.h"

#include "TextFile.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <algorithm>

namespace {

// Formatul numelui unei versiuni: data și ora, cu milisecunde. Sortarea pe nume e sortarea pe timp.
const QString kVersionFormat = QStringLiteral("yyyyMMdd-HHmmss-zzz");
const QString kVersionSuffix = QStringLiteral(".db");
const QString kOriginalFile = QStringLiteral("original.txt");

// Numele folderului unui fișier: un rezumat al căii lui. Aceeași cale dă mereu același nume.
QString entryFolderName(const QString &originalPath)
{
    const QByteArray digest = QCryptographicHash::hash(originalPath.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toHex().left(16));
}

// Versiunile unui folder, de la cea mai veche la cea mai nouă.
QStringList versionFiles(const QString &entryFolder)
{
    return QDir(entryFolder).entryList(QStringList{QStringLiteral("*") + kVersionSuffix},
                                       QDir::Files, QDir::Name);
}

// Șterge cele mai vechi versiuni, până rămân cel mult `keep`.
void pruneVersions(const QString &entryFolder, int keep)
{
    QStringList versions = versionFiles(entryFolder);
    while (versions.size() > keep) {
        QFile::remove(QDir(entryFolder).filePath(versions.takeFirst()));
    }
}

// Data unei versiuni, citită din numele ei.
QDateTime timeOfVersion(const QString &fileName)
{
    QString stamp = fileName;
    stamp.chop(kVersionSuffix.size());
    return QDateTime::fromString(stamp, kVersionFormat);
}

} // namespace

BackupManager::BackupManager(const QString &folderPath, int versionsToKeep)
    : folder(folderPath)
    , keep(versionsToKeep)
{
}

bool BackupManager::backup(const QString &originalPath)
{
    if (!QFileInfo::exists(originalPath)) {
        return false;
    }

    const QString entryFolder = QDir(folder).filePath(entryFolderName(originalPath));
    if (!QDir().mkpath(entryFolder)) {
        return false;
    }

    // Numele versiunii e data curentă. Dacă există deja o versiune cu același nume, adăugăm un milisecond.
    QDateTime when = QDateTime::currentDateTime();
    QString target = QDir(entryFolder).filePath(when.toString(kVersionFormat) + kVersionSuffix);
    while (QFileInfo::exists(target)) {
        when = when.addMSecs(1);
        target = QDir(entryFolder).filePath(when.toString(kVersionFormat) + kVersionSuffix);
    }

    if (!QFile::copy(originalPath, target)) {
        return false;
    }

    // Păstrăm calea originală în folder, ca să știm la ce fișier aparțin versiunile.
    if (TextFile::write(QDir(entryFolder).filePath(kOriginalFile), originalPath) != FileStatus::Ok) {
        return false;
    }

    pruneVersions(entryFolder, keep);
    return true;
}

QList<BackupEntry> BackupManager::entries() const
{
    QList<BackupEntry> result;
    const QDir root(folder);
    const QStringList names = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString &name : names) {
        const QString entryFolder = root.filePath(name);

        // Un folder fără calea originală sau fără versiuni nu aparține nimănui.
        QString original;
        if (TextFile::read(QDir(entryFolder).filePath(kOriginalFile), &original) != FileStatus::Ok) {
            continue;
        }
        const QStringList versions = versionFiles(entryFolder);
        if (versions.isEmpty()) {
            continue;
        }

        BackupEntry entry;
        entry.originalPath = original;
        entry.folder = entryFolder;
        entry.lastBackup = timeOfVersion(versions.last());
        entry.originalExists = QFileInfo::exists(original);
        result.append(entry);
    }

    std::sort(result.begin(), result.end(), [](const BackupEntry &a, const BackupEntry &b) {
        return a.lastBackup > b.lastBackup;
    });
    return result;
}

QList<BackupEntry> BackupManager::deletedEntries(int limit) const
{
    QList<BackupEntry> deleted;
    for (const BackupEntry &entry : entries()) {
        if (!entry.originalExists && deleted.size() < limit) {
            deleted.append(entry);
        }
    }
    return deleted;
}

bool BackupManager::restore(const BackupEntry &entry, const QString &targetPath) const
{
    const QStringList versions = versionFiles(entry.folder);
    if (versions.isEmpty() || QFileInfo::exists(targetPath)) {
        return false;
    }
    return QFile::copy(QDir(entry.folder).filePath(versions.last()), targetPath);
}

bool BackupManager::removeEntry(const BackupEntry &entry) const
{
    // Ștergem doar în folderul de backup: folderul trebuie să fie un subfolder al lui.
    const QString root = QDir(folder).absolutePath() + QLatin1Char('/');
    if (!QDir(entry.folder).absolutePath().startsWith(root)) {
        return false;
    }
    return QDir(entry.folder).removeRecursively();
}
