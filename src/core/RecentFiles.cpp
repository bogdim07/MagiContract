#include "RecentFiles.h"

#include <QFileInfo>
#include <QMetaType>
#include <QSettings>
#include <QVariant>

namespace {

const QString kKey = QStringLiteral("recentFiles");

} // namespace

RecentFiles::RecentFiles(QSettings *settingsObject, int limit)
    : settings(settingsObject)
    , maxCount(limit)
{
}

QStringList RecentFiles::stored() const
{
    // Când lista are un singur element, QSettings o poate întoarce ca șir simplu.
    const QVariant value = settings->value(kKey);
    QStringList list;
    if (value.typeId() == QMetaType::QString) {
        list = QStringList{value.toString()};
    } else {
        list = value.toStringList();
    }
    list.removeAll(QString());
    return list;
}

void RecentFiles::add(const QString &path)
{
    QStringList list = stored();
    list.removeAll(path);
    list.prepend(path);
    while (list.size() > maxCount) {
        list.removeLast();
    }
    settings->setValue(kKey, list);
}

QStringList RecentFiles::paths()
{
    QStringList existing;
    const QStringList all = stored();
    for (const QString &path : all) {
        if (QFileInfo::exists(path)) {
            existing.append(path);
        }
    }
    if (existing != all) {
        settings->setValue(kKey, existing);
    }
    return existing;
}
