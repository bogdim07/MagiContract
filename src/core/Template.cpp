#include "Template.h"

#include "Party.h"
#include "TemplateEngine.h"
#include "Timestamp.h"

#include <utility>

namespace {

// Câmpurile unei parcele, așa cum apar în blocul {{#PARCELE}} din șablon.
QStringList parcelKeys()
{
    return {QStringLiteral("TARLA"), QStringLiteral("PARCELA"), QStringLiteral("SUPRAFATA"),
            QStringLiteral("VECIN_N"), QStringLiteral("VECIN_S"), QStringLiteral("VECIN_E"),
            QStringLiteral("VECIN_V")};
}

QMap<QString, QString> parcelValues(const ParcelRow &row)
{
    QMap<QString, QString> values;
    values.insert(QStringLiteral("TARLA"), row.tarla);
    values.insert(QStringLiteral("PARCELA"), row.parcela);
    values.insert(QStringLiteral("SUPRAFATA"), Party::formatArea(row.suprafata));
    values.insert(QStringLiteral("VECIN_N"), row.vecinNord);
    values.insert(QStringLiteral("VECIN_S"), row.vecinSud);
    values.insert(QStringLiteral("VECIN_E"), row.vecinEst);
    values.insert(QStringLiteral("VECIN_V"), row.vecinVest);
    return values;
}

} // namespace

Template::Template()
    : templateCreatedAt(currentTimestamp())
{
}

QString Template::name() const
{
    return templateName;
}

void Template::setName(const QString &newName)
{
    if (templateName != newName) {
        templateName = newName;
        modified = true;
    }
}

QString Template::createdAt() const
{
    return templateCreatedAt;
}

void Template::setCreatedAt(const QString &timestamp)
{
    templateCreatedAt = timestamp;
}

const QList<Clause> &Template::clauses() const
{
    return clauseList;
}

void Template::addClause(const Clause &clause)
{
    clauseList.append(clause);
    modified = true;
}

bool Template::removeClause(int index)
{
    if (index < 0 || index >= clauseList.size()) {
        return false;
    }
    clauseList.removeAt(index);
    modified = true;
    return true;
}

bool Template::moveClause(int index, int step)
{
    const int target = index + step;
    if (index < 0 || index >= clauseList.size() || target < 0 || target >= clauseList.size()) {
        return false; // nu există loc în direcția cerută
    }
    std::swap(clauseList[index], clauseList[target]);
    modified = true;
    return true;
}

bool Template::setClauseBody(int index, const QString &body)
{
    if (index < 0 || index >= clauseList.size()) {
        return false;
    }
    if (clauseList[index].body != body) {
        clauseList[index].body = body;
        modified = true;
    }
    return true;
}

QString Template::text() const
{
    // Corpurile clauzelor, în ordine. Titlul clauzei rămâne în bibliotecă, nu în contract.
    QStringList parts;
    for (const Clause &clause : clauseList) {
        if (!clause.body.isEmpty()) {
            parts.append(clause.body);
        }
    }
    return parts.join(QStringLiteral("\n\n"));
}

QStringList Template::variables() const
{
    return TemplateEngine::extractVariables(text());
}

int Template::createContract(const QString &title, const Party *arendator, const Party *arendas)
{
    // Rândurile parcelelor se iau de la arendator. Fără arendator, blocul apare cu puncte.
    QList<QMap<QString, QString>> rows;
    if (arendator) {
        for (const ParcelRow &row : arendator->parcels()) {
            rows.append(parcelValues(row));
        }
    }
    // Contractul primește o copie a textului, cu parcelele scrise în el. Modificările ulterioare
    // ale șablonului sau ale părții nu-l ating.
    Contract contract(title, TemplateEngine::expandBlock(text(), QStringLiteral("PARCELE"), parcelKeys(), rows));
    if (arendator) {
        contract.fillFrom(arendator->values());
        contract.setValue(QStringLiteral("LISTA_ACTE"), arendator->actsText());
        contract.setValue(QStringLiteral("SUPRAFATA_TOTALA"),
                          arendator->parcels().isEmpty() ? QString() : Party::formatArea(arendator->totalArea()));
    }
    if (arendas) {
        contract.fillFrom(arendas->values());
    }
    contractList.append(contract);
    modified = true;
    return contractList.size() - 1;
}

void Template::addContract(const Contract &contract)
{
    contractList.append(contract);
    modified = true;
}

const QList<Contract> &Template::contracts() const
{
    return contractList;
}

bool Template::setContractBody(int index, const QString &body)
{
    if (index < 0 || index >= contractList.size()) {
        return false;
    }
    if (contractList[index].body() != body) {
        contractList[index].setBody(body);
        modified = true;
    }
    return true;
}

bool Template::setContractValue(int index, const QString &name, const QString &value)
{
    if (index < 0 || index >= contractList.size()) {
        return false;
    }
    if (contractList[index].values().value(name) != value) {
        contractList[index].setValue(name, value);
        modified = true;
    }
    return true;
}

void Template::addClient(const SavedClient &client)
{
    clientList.append(client);
    modified = true;
}

const QList<SavedClient> &Template::clients() const
{
    return clientList;
}

void Template::clearClients()
{
    clientList.clear();
    modified = true;
}

bool Template::applyClient(int contractIndex, int clientIndex)
{
    if (contractIndex < 0 || contractIndex >= contractList.size()) {
        return false;
    }
    if (clientIndex < 0 || clientIndex >= clientList.size()) {
        return false;
    }

    const QMap<QString, QString> before = contractList[contractIndex].values();
    contractList[contractIndex].fillFrom(clientList.at(clientIndex).values());
    if (contractList[contractIndex].values() != before) {
        modified = true;
    }
    return true;
}

bool Template::isModified() const
{
    return modified;
}

void Template::markSaved()
{
    modified = false;
}
