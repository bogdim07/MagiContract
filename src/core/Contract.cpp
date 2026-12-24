#include "Contract.h"

#include "TemplateEngine.h"
#include "Timestamp.h"

#include <QDate>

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
    if (name == QLatin1String("DATA_INCEPUT") || name == QLatin1String("DURATA")) {
        updateEndDate();
    }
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

void Contract::fillFrom(const QMap<QString, QString> &source)
{
    // O valoare goală din sursă nu șterge ce a scris deja utilizatorul.
    for (const QString &name : variables()) {
        const QString value = source.value(name);
        if (!value.isEmpty()) {
            setValue(name, value);
        }
    }
}

QString Contract::render(bool blankForEmpty) const
{
    return TemplateEngine::render(contractBody, contractValues, blankForEmpty);
}

QString Contract::endDate(const QString &startText, const QString &durationText)
{
    QDate start = QDate::fromString(startText.trimmed(), QStringLiteral("dd.MM.yyyy"));
    if (!start.isValid()) {
        start = QDate::fromString(startText.trimmed(), QStringLiteral("d.M.yyyy"));
    }
    bool ok = false;
    const int years = durationText.trimmed().toInt(&ok);
    if (!start.isValid() || !ok || years <= 0) {
        return QString();
    }
    return start.addYears(years).toString(QStringLiteral("dd.MM.yyyy"));
}

void Contract::updateEndDate()
{
    contractValues.insert(QStringLiteral("DATA_SFARSIT"),
                          endDate(contractValues.value(QStringLiteral("DATA_INCEPUT")),
                                  contractValues.value(QStringLiteral("DURATA"))));
}
