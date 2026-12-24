#include "Contract.h"

#include "TemplateEngine.h"
#include "Timestamp.h"

Contract::Contract(const QString &title, const QString &body)
    : contractTitle(title)
    , contractBody(body)
    , contractCreatedAt(currentTimestamp())
{
}

QString Contract::title() const
{
    return contractTitle;
}

QString Contract::body() const
{
    return contractBody;
}

void Contract::setBody(const QString &newBody)
{
    contractBody = newBody;
}

QString Contract::createdAt() const
{
    return contractCreatedAt;
}

void Contract::setCreatedAt(const QString &timestamp)
{
    contractCreatedAt = timestamp;
}

QMap<QString, QString> Contract::values() const
{
    return contractValues;
}

void Contract::setValue(const QString &name, const QString &value)
{
    contractValues.insert(name, value);
}

QStringList Contract::variables() const
{
    return TemplateEngine::extractVariables(contractBody);
}

QStringList Contract::missingVariables() const
{
    QStringList missing;
    for (const QString &name : variables()) {
        if (contractValues.value(name).isEmpty()) {
            missing.append(name);
        }
    }
    return missing;
}

void Contract::fillFrom(const SavedClient &client)
{
    // O valoare goală din client nu șterge ce a scris deja utilizatorul.
    const QMap<QString, QString> clientValues = client.values();
    for (const QString &name : variables()) {
        const QString value = clientValues.value(name);
        if (!value.isEmpty()) {
            setValue(name, value);
        }
    }
}

QString Contract::render() const
{
    return TemplateEngine::render(contractBody, contractValues);
}
