#include "SavedClient.h"

#include "Timestamp.h"

SavedClient::SavedClient(const QString &name, const QMap<QString, QString> &values)
    : clientName(name)
    , clientValues(values)
    , clientCreatedAt(currentTimestamp())
{
}

QString SavedClient::name() const
{
    return clientName;
}

QMap<QString, QString> SavedClient::values() const
{
    return clientValues;
}

QString SavedClient::createdAt() const
{
    return clientCreatedAt;
}

void SavedClient::setCreatedAt(const QString &timestamp)
{
    clientCreatedAt = timestamp;
}
