#ifndef BACKUPMANAGER_H
#define BACKUPMANAGER_H

#include <QDateTime>
#include <QList>
#include <QString>

// Un fișier de șablon care are backup: locul lui inițial și versiunile salvate.
struct BackupEntry
{
    QString originalPath;         // locul fișierului .db
    QString folder;               // folderul cu versiunile lui, în folderul de backup
    QDateTime lastBackup;         // data ultimei versiuni
    bool originalExists = false;  // fișierul mai există la locul lui?
};

// Backup-ul automat al fișierelor .db. Fiecare fișier are un folder, cu un nume derivat din calea lui.
// În folder stau copiile (versiunile) făcute la salvare. Se păstrează ultimele `versionsToKeep`.
// Fișierele originale nu se modifică niciodată aici, doar copiile din folderul de backup.
class BackupManager
{
public:
    explicit BackupManager(const QString &folderPath, int versionsToKeep = 5);

    // Copiază fișierul ca o versiune nouă. Întoarce false dacă nu a reușit.
    bool backup(const QString &originalPath);

    // Toate fișierele cu backup, cele mai recente primele.
    QList<BackupEntry> entries() const;

    // Cel mult `limit` fișiere care nu mai există la locul lor, cele mai recente primele.
    QList<BackupEntry> deletedEntries(int limit) const;

    // Copiază ultima versiune la targetPath. Targetul trebuie să nu existe.
    bool restore(const BackupEntry &entry, const QString &targetPath) const;

    // Șterge definitiv toate versiunile fișierului. Fișierul original nu se atinge.
    bool removeEntry(const BackupEntry &entry) const;

private:
    QString folder;
    int keep;
};

#endif // BACKUPMANAGER_H
