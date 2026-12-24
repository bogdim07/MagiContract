#ifndef CONTRACT_H
#define CONTRACT_H

#include "SavedClient.h"

#include <QMap>
#include <QString>
#include <QStringList>

// Un contract generat dintr-un șablon. Are textul lui propriu și valorile din formular.
class Contract
{
public:
    Contract(const QString &title, const QString &body);

    QString title() const;
    QString body() const;
    void setBody(const QString &newBody);

    // Data creării, în formatul din baza de date. Se păstrează la fiecare salvare.
    QString createdAt() const;
    void setCreatedAt(const QString &timestamp);

    QMap<QString, QString> values() const;
    void setValue(const QString &name, const QString &value);

    // Variabilele din text, fiecare o singură dată. Formularul afișează câte un câmp pentru ele.
    QStringList variables() const;
    // Variabilele din text care nu au încă o valoare nevidă, în ordinea din text.
    QStringList missingVariables() const;

    // Completează din client variabilele contractului pentru care clientul are o valoare nevidă.
    void fillFrom(const SavedClient &client);

    // Textul cu valorile puse. Variabilele fără valoare rămân în text.
    QString render() const;

private:
    QString contractTitle;
    QString contractBody;
    QString contractCreatedAt;
    QMap<QString, QString> contractValues;
};

#endif // CONTRACT_H
