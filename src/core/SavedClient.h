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

    // Data salvării clientului, în formatul din baza de date.
    QString createdAt() const;
    void setCreatedAt(const QString &timestamp);

private:
    QString clientName;
    QMap<QString, QString> clientValues;
    QString clientCreatedAt;
};

#endif // SAVEDCLIENT_H
