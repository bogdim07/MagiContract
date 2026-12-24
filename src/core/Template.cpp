#include "Template.h"

#include "TemplateEngine.h"
#include "Timestamp.h"

#include <utility>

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
    QStringList parts;
    for (const Clause &clause : clauseList) {
        // Titlul clauzei devine rândul de titlu din contract. Corpul, dacă există, vine după el.
        QString part = clause.title;
        if (!clause.body.isEmpty()) {
            part += QStringLiteral("\n") + clause.body;
        }
        parts.append(part);
    }
    return parts.join(QStringLiteral("\n\n"));
}

QStringList Template::variables() const
{
    return TemplateEngine::extractVariables(text());
}

int Template::createContract(const QString &title)
{
    // Contractul primește o copie a textului. Modificările ulterioare ale șablonului nu-l ating.
    contractList.append(Contract(title, text()));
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

bool Template::applyClient(int contractIndex, int clientIndex)
{
    if (contractIndex < 0 || contractIndex >= contractList.size()) {
        return false;
    }
    if (clientIndex < 0 || clientIndex >= clientList.size()) {
        return false;
    }

    const QMap<QString, QString> before = contractList[contractIndex].values();
    contractList[contractIndex].fillFrom(clientList.at(clientIndex));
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
