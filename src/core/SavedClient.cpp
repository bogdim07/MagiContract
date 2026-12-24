#include "SavedClient.h"

SavedClient::SavedClient(const QString &name, const QMap<QString, QString> &values)
    : clientName(name)
    , clientValues(values)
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
