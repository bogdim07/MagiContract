#include "Party.h"
#include "Timestamp.h"

#include <QLatin1Char>
#include <QStringList>

#include <cmath>

Party::Party(const QString &name, PartyKind kind)
    : partyName(name)
    , partyKind(kind)
    , partyCreatedAt(currentTimestamp())
{
}

QString Party::name() const
{
    return partyName;
}

void Party::setName(const QString &newName)
{
    partyName = newName;
}

PartyKind Party::kind() const
{
    return partyKind;
}

QString Party::createdAt() const
{
    return partyCreatedAt;
}

void Party::setCreatedAt(const QString &timestamp)
{
    partyCreatedAt = timestamp;
}

QMap<QString, QString> Party::values() const
{
    return partyValues;
}

void Party::setValue(const QString &name, const QString &value)
{
    if (value.isEmpty()) {
        partyValues.remove(name);
    } else {
        partyValues.insert(name, value);
    }
}

QString Party::value(const QString &name) const
{
    return partyValues.value(name);
}

const QList<ParcelRow> &Party::parcels() const
{
    return partyParcels;
}

void Party::setParcels(const QList<ParcelRow> &rows)
{
    partyParcels = rows;
}

const QList<ActRow> &Party::acts() const
{
    return partyActs;
}

void Party::setActs(const QList<ActRow> &rows)
{
    partyActs = rows;
}

double Party::totalArea() const
{
    double total = 0.0;
    for (const ParcelRow &row : partyParcels) {
        total += row.suprafata;
    }
    return total;
}

QString Party::actsText() const
{
    QStringList parts;
    for (const ActRow &act : partyActs) {
        parts.append(act.tip + QStringLiteral(" nr. ") + act.numar + QStringLiteral(" / ") + act.data);
    }
    return parts.join(QStringLiteral("; "));
}

QString Party::formatArea(double hectares)
{
    // QString::number folosește punctul, indiferent de limbă. În română se scrie cu virgulă.
    return QString::number(hectares, 'f', 2).replace(QLatin1Char('.'), QLatin1Char(','));
}

std::optional<double> Party::parseArea(const QString &text)
{
    QString cleaned = text.trimmed();
    cleaned.replace(QLatin1Char(','), QLatin1Char('.'));
    if (cleaned.isEmpty()) {
        return std::nullopt;
    }
    bool ok = false;
    const double value = cleaned.toDouble(&ok);
    if (!ok || !std::isfinite(value) || value <= 0.0) {
        return std::nullopt;
    }
    return value;
}

QString Party::kindToText(PartyKind kind)
{
    return kind == PartyKind::Companie ? QStringLiteral("companie") : QStringLiteral("persoana");
}

std::optional<PartyKind> Party::kindFromText(const QString &text)
{
    if (text == QLatin1String("persoana")) {
        return PartyKind::Persoana;
    }
    if (text == QLatin1String("companie")) {
        return PartyKind::Companie;
    }
    return std::nullopt;
}
