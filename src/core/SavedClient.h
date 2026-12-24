#ifndef SAVEDCLIENT_H
#define SAVEDCLIENT_H

#include <QMap>
#include <QString>

// Un client salvat în șablon: un nume și valorile lui, de exemplu NUME_CLIENT și ADRESA_CLIENT.
class SavedClient
{
public:
    SavedClient(const QString &name, const QMap<QString, QString> &values);

    QString name() const;
    QMap<QString, QString> values() const;

private:
    QString clientName;
    QMap<QString, QString> clientValues;
};

#endif // SAVEDCLIENT_H
