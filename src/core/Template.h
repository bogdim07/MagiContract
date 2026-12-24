#ifndef TEMPLATE_H
#define TEMPLATE_H

#include "Clause.h"
#include "Contract.h"
#include "SavedClient.h"

#include <QList>
#include <QString>
#include <QStringList>

class Party;

// Șablonul: clauzele în ordine, contractele generate din el și clienții salvați.
// Contractele și clienții se identifică prin index, pentru că listele se pot modifica.
class Template
{
public:
    Template();

    // Numele șablonului (numele fișierului, fără .db) și data creării.
    QString name() const;
    void setName(const QString &newName);
    QString createdAt() const;
    void setCreatedAt(const QString &timestamp);

    // Clauzele
    const QList<Clause> &clauses() const;
    void addClause(const Clause &clause);            // copie, la sfârșitul listei
    bool removeClause(int index);
    bool moveClause(int index, int step);            // step -1: în sus, +1: în jos
    bool setClauseBody(int index, const QString &body);

    // Textul șablonului: corpurile clauzelor, în ordine, separate printr-o linie goală.
    // Titlurile clauzelor sunt doar în bibliotecă, nu apar în contract.
    QString text() const;
    QStringList variables() const;

    // Contractele
    // Contract nou din text. Blocul parcelelor se scrie cu rândurile arendatorului, iar valorile
    // părților se copiază în formular. Fără părți, blocul apare cu puncte. Întoarce indexul.
    int createContract(const QString &title, const Party *arendator = nullptr, const Party *arendas = nullptr);
    void addContract(const Contract &contract);      // așa cum e, de exemplu la încărcare
    const QList<Contract> &contracts() const;
    bool setContractBody(int index, const QString &body);
    bool setContractValue(int index, const QString &name, const QString &value);

    // Clienții
    void addClient(const SavedClient &client);
    const QList<SavedClient> &clients() const;
    // Scoate clienții din șablon, după ce au fost mutați în fișiere de părți.
    void clearClients();
    bool applyClient(int contractIndex, int clientIndex);

    // Starea de modificări: true dacă s-a schimbat ceva de la ultima salvare sau încărcare.
    bool isModified() const;
    void markSaved();

private:
    QString templateName;
    QString templateCreatedAt;
    QList<Clause> clauseList;
    QList<Contract> contractList;
    QList<SavedClient> clientList;
    bool modified = false;
};

#endif // TEMPLATE_H
