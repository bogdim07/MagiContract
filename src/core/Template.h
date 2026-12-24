#ifndef TEMPLATE_H
#define TEMPLATE_H

#include "Clause.h"
#include "Contract.h"
#include "SavedClient.h"

#include <QList>
#include <QString>
#include <QStringList>

// Șablonul: clauzele în ordine, contractele generate din el și clienții salvați.
// Contractele și clienții se identifică prin index, pentru că listele se pot modifica.
class Template
{
public:
    // Clauzele
    const QList<Clause> &clauses() const;
    void addClause(const Clause &clause);            // copie, la sfârșitul listei
    bool removeClause(int index);
    bool moveClause(int index, int step);            // step -1: în sus, +1: în jos
    bool setClauseBody(int index, const QString &body);

    // Textul șablonului: titlul fiecărei clauze, urmat de corp. Clauzele sunt separate printr-o linie goală.
    QString text() const;
    QStringList variables() const;

    // Contractele
    int createContract(const QString &title);        // copie a textului; întoarce indexul
    const QList<Contract> &contracts() const;
    bool setContractBody(int index, const QString &body);
    bool setContractValue(int index, const QString &name, const QString &value);

    // Clienții
    void addClient(const SavedClient &client);
    const QList<SavedClient> &clients() const;
    bool applyClient(int contractIndex, int clientIndex);

    // true dacă s-a schimbat ceva de la crearea șablonului. Fișierul .db (Faza 4) va reseta asta.
    bool isModified() const;

private:
    QList<Clause> clauseList;
    QList<Contract> contractList;
    QList<SavedClient> clientList;
    bool modified = false;
};

#endif // TEMPLATE_H
