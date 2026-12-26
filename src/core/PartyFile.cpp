#include "PartyFile.h"

#include "Party.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUuid>
#include <QVariant>

#include <algorithm>

namespace {

// Un text gol, dar nenul. Un QString nul s-ar scrie NULL, iar coloanele nu admit NULL.
QString nonNull(const QString &text)
{
    return text.isNull() ? QStringLiteral("") : text;
}

// Fiecare operație are o conexiune cu nume unic, ca să nu se amestece două operații.
QString uniqueConnectionName()
{
    return QStringLiteral("party_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
}

// Tabelele unei părți. Party are un singur rând, cu id = 1.
const QStringList kSchema = {
    QStringLiteral("CREATE TABLE IF NOT EXISTS Party ("
                   "id INTEGER PRIMARY KEY CHECK (id = 1), "
                   "kind TEXT NOT NULL, "
                   "name TEXT NOT NULL, "
                   "created_at TEXT NOT NULL)"),
    QStringLiteral("CREATE TABLE IF NOT EXISTS PartyValues ("
                   "variable_name TEXT PRIMARY KEY, "
                   "value TEXT NOT NULL)"),
    QStringLiteral("CREATE TABLE IF NOT EXISTS PartyParcels ("
                   "position INTEGER PRIMARY KEY, "
                   "tarla TEXT NOT NULL, "
                   "parcela TEXT NOT NULL, "
                   "suprafata REAL NOT NULL, "
                   "vecin_nord TEXT NOT NULL, "
                   "vecin_sud TEXT NOT NULL, "
                   "vecin_est TEXT NOT NULL, "
                   "vecin_vest TEXT NOT NULL)"),
    QStringLiteral("CREATE TABLE IF NOT EXISTS PartyActs ("
                   "position INTEGER PRIMARY KEY, "
                   "tip TEXT NOT NULL, "
                   "numar TEXT NOT NULL, "
                   "data TEXT NOT NULL)"),
};

// Pregătește și rulează o comandă cu parametri legați. La eroare, pune mesajul în errorText.
bool execute(QSqlQuery &query, const QString &sql, const QVariantList &values, QString *errorText)
{
    if (!query.prepare(sql)) {
        *errorText = query.lastError().text();
        return false;
    }
    for (const QVariant &value : values) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        *errorText = query.lastError().text();
        return false;
    }
    return true;
}

// Înlocuiește toate datele părții. Rulează în tranzacția deschisă de writeParty.
bool writeTables(QSqlDatabase &db, const Party &party, QString *errorText)
{
    QSqlQuery query(db);
    for (const QString &sql : kSchema) {
        if (!execute(query, sql, {}, errorText)) {
            return false;
        }
    }
    if (!execute(query, QStringLiteral("DELETE FROM Party"), {}, errorText)
        || !execute(query,
                    QStringLiteral("INSERT INTO Party (id, kind, name, created_at) VALUES (1, ?, ?, ?)"),
                    {Party::kindToText(party.kind()), nonNull(party.name()), nonNull(party.createdAt())}, errorText)) {
        return false;
    }
    if (!execute(query, QStringLiteral("DELETE FROM PartyValues"), {}, errorText)) {
        return false;
    }
    const QMap<QString, QString> values = party.values();
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        if (!execute(query, QStringLiteral("INSERT INTO PartyValues (variable_name, value) VALUES (?, ?)"),
                     {nonNull(it.key()), nonNull(it.value())}, errorText)) {
            return false;
        }
    }
    if (!execute(query, QStringLiteral("DELETE FROM PartyParcels"), {}, errorText)) {
        return false;
    }
    int position = 0;
    for (const ParcelRow &row : party.parcels()) {
        if (!execute(query,
                     QStringLiteral("INSERT INTO PartyParcels (position, tarla, parcela, suprafata, "
                                    "vecin_nord, vecin_sud, vecin_est, vecin_vest) "
                                    "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"),
                     {position, nonNull(row.tarla), nonNull(row.parcela), row.suprafata, nonNull(row.vecinNord),
                      nonNull(row.vecinSud), nonNull(row.vecinEst), nonNull(row.vecinVest)},
                     errorText)) {
            return false;
        }
        ++position;
    }
    if (!execute(query, QStringLiteral("DELETE FROM PartyActs"), {}, errorText)) {
        return false;
    }
    position = 0;
    for (const ActRow &act : party.acts()) {
        if (!execute(query,
                     QStringLiteral("INSERT INTO PartyActs (position, tip, numar, data) VALUES (?, ?, ?, ?)"),
                     {position, nonNull(act.tip), nonNull(act.numar), nonNull(act.data)}, errorText)) {
            return false;
        }
        ++position;
    }
    return true;
}

bool writeParty(QSqlDatabase &db, const Party &party, QString *errorText)
{
    if (!db.transaction()) {
        *errorText = db.lastError().text();
        return false;
    }
    if (!writeTables(db, party, errorText)) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        *errorText = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

// Citește partea din baza deschisă. Întoarce false, cu un mesaj, dacă fișierul nu e o parte.
bool readParty(QSqlDatabase &db, Party *party, QString *errorText)
{
    if (!db.tables().contains(QStringLiteral("Party"))) {
        *errorText = QStringLiteral("Fișierul nu este o parte salvată de MagiContract.");
        return false;
    }
    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT kind, name, created_at FROM Party WHERE id = 1"))) {
        *errorText = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        *errorText = QStringLiteral("Fișierul nu are datele părții.");
        return false;
    }
    const std::optional<PartyKind> kind = Party::kindFromText(query.value(0).toString());
    if (!kind) {
        *errorText = QStringLiteral("Tipul părții nu este cunoscut.");
        return false;
    }
    Party result(query.value(1).toString(), *kind);
    result.setCreatedAt(query.value(2).toString());

    if (!query.exec(QStringLiteral("SELECT variable_name, value FROM PartyValues"))) {
        *errorText = query.lastError().text();
        return false;
    }
    while (query.next()) {
        result.setValue(query.value(0).toString(), query.value(1).toString());
    }

    if (!query.exec(QStringLiteral("SELECT tarla, parcela, suprafata, vecin_nord, vecin_sud, vecin_est, "
                                   "vecin_vest FROM PartyParcels ORDER BY position"))) {
        *errorText = query.lastError().text();
        return false;
    }
    QList<ParcelRow> parcels;
    while (query.next()) {
        ParcelRow row;
        row.tarla = query.value(0).toString();
        row.parcela = query.value(1).toString();
        row.suprafata = query.value(2).toDouble();
        row.vecinNord = query.value(3).toString();
        row.vecinSud = query.value(4).toString();
        row.vecinEst = query.value(5).toString();
        row.vecinVest = query.value(6).toString();
        parcels.append(row);
    }
    result.setParcels(parcels);

    if (!query.exec(QStringLiteral("SELECT tip, numar, data FROM PartyActs ORDER BY position"))) {
        *errorText = query.lastError().text();
        return false;
    }
    QList<ActRow> acts;
    while (query.next()) {
        acts.append(ActRow{query.value(0).toString(), query.value(1).toString(), query.value(2).toString()});
    }
    result.setActs(acts);

    *party = result;
    return true;
}

} // namespace

bool PartyFile::save(const QString &path, const Party &party, QString *error)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    const QString connection = uniqueConnectionName();
    QString errorText;
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
        db.setDatabaseName(path);
        if (db.open()) {
            ok = writeParty(db, party, &errorText);
            db.close();
        } else {
            errorText = db.lastError().text();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    if (!ok && error) {
        *error = errorText;
    }
    return ok;
}

bool PartyFile::load(const QString &path, Party *party, QString *error)
{
    // Verificăm întâi, fiindcă SQLite ar crea un fișier gol la deschiderea unei căi inexistente.
    if (!QFileInfo::exists(path)) {
        if (error) {
            *error = QStringLiteral("Fișierul nu există.");
        }
        return false;
    }
    const QString connection = uniqueConnectionName();
    QString errorText;
    Party loaded(QString(), PartyKind::Persoana);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
        db.setDatabaseName(path);
        if (db.open()) {
            ok = readParty(db, &loaded, &errorText);
            db.close();
        } else {
            errorText = db.lastError().text();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    if (ok) {
        *party = loaded;
    } else if (error) {
        *error = errorText;
    }
    return ok;
}

QList<PartyFile::Info> PartyFile::listFolder(const QString &folder)
{
    QList<Info> infos;
    const QFileInfoList files = QDir(folder).entryInfoList(QStringList{QStringLiteral("*.db")},
                                                           QDir::Files, QDir::Name);
    for (const QFileInfo &file : files) {
        Party party(QString(), PartyKind::Persoana);
        if (load(file.absoluteFilePath(), &party)) {
            infos.append(Info{file.absoluteFilePath(), party.name(), Party::kindToText(party.kind())});
        }
    }
    std::sort(infos.begin(), infos.end(), [](const Info &a, const Info &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    return infos;
}

QString PartyFile::newPathFor(const QString &folder, const QString &name)
{
    const QString base = QDir(folder).filePath(fileNameFor(name));
    QString candidate = base + QStringLiteral(".db");
    for (int number = 2; QFileInfo::exists(candidate); ++number) {
        candidate = QStringLiteral("%1_%2.db").arg(base).arg(number);
    }
    return candidate;
}

QString PartyFile::fileNameFor(const QString &name)
{
    // Descompunem literele cu diacritice (NFD): „ș” devine „s” și un semn separat, pe care îl ignorăm.
    QString result;
    const QString decomposed = name.normalized(QString::NormalizationForm_D);
    for (const QChar ch : decomposed) {
        if (ch.category() == QChar::Mark_NonSpacing) {
            continue;
        }
        if (ch.isLetterOrNumber() && ch.unicode() < 128) {
            result.append(ch.toLower());
        } else {
            result.append(QLatin1Char('_'));
        }
    }
    result.replace(QRegularExpression(QStringLiteral("_+")), QStringLiteral("_"));
    while (result.startsWith(QLatin1Char('_'))) {
        result.remove(0, 1);
    }
    while (result.endsWith(QLatin1Char('_'))) {
        result.chop(1);
    }
    if (result.isEmpty()) {
        return QStringLiteral("parte");
    }
    // Windows nu acceptă fișiere numite CON, NUL, COM1 etc., nici cu extensie (nul.db).
    // Prefixul le face valabile. Îl aplicăm și pe Linux, ca același nume să dea același fișier peste tot.
    static const QRegularExpression reserved(QStringLiteral("^(con|prn|aux|nul|com[0-9]|lpt[0-9])$"));
    if (reserved.match(result).hasMatch()) {
        return QStringLiteral("parte_") + result;
    }
    return result;
}
