#include "DatabaseManager.h"

#include "Clause.h"
#include "Contract.h"
#include "SavedClient.h"
#include "Template.h"
#include "Timestamp.h"

#include <QMap>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUuid>
#include <QVariant>

#include <utility>

namespace {

// Tabelele, exact ca în docs/03_baza_date.md. TemplateClauses are și coloana title,
// fiindcă fișierul din templates/ poate să nu mai existe.
const QStringList &schemaStatements()
{
    static const QStringList statements{
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS Template (
            id         INTEGER PRIMARY KEY,
            name       TEXT    NOT NULL,
            created_at TEXT    NOT NULL,
            updated_at TEXT    NOT NULL))"),
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS TemplateClauses (
            id          INTEGER PRIMARY KEY,
            position    INTEGER NOT NULL UNIQUE,
            title       TEXT    NOT NULL,
            body        TEXT    NOT NULL,
            source_file TEXT    NOT NULL))"),
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS Contracts (
            id         INTEGER PRIMARY KEY,
            title      TEXT    NOT NULL,
            body       TEXT    NOT NULL,
            created_at TEXT    NOT NULL,
            updated_at TEXT    NOT NULL))"),
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS FormValues (
            id            INTEGER PRIMARY KEY,
            contract_id   INTEGER NOT NULL REFERENCES Contracts (id) ON DELETE CASCADE,
            variable_name TEXT    NOT NULL,
            value         TEXT    NOT NULL,
            UNIQUE (contract_id, variable_name)))"),
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS SavedClients (
            id         INTEGER PRIMARY KEY,
            name       TEXT    NOT NULL,
            created_at TEXT    NOT NULL))"),
        QStringLiteral(R"(CREATE TABLE IF NOT EXISTS SavedClientValues (
            id            INTEGER PRIMARY KEY,
            client_id     INTEGER NOT NULL REFERENCES SavedClients (id) ON DELETE CASCADE,
            variable_name TEXT    NOT NULL,
            value         TEXT    NOT NULL,
            UNIQUE (client_id, variable_name)))"),
    };
    return statements;
}

// Pregătește și rulează o interogare. Valorile din params se leagă una câte una:
// ele sunt date, nu parte din textul interogării.
bool run(QSqlQuery &query, const QString &sql, const QVariantList &params = {})
{
    query.prepare(sql);
    for (const QVariant &param : params) {
        // Un șir „null" (de exemplu un câmp nesetat) devine șir gol: coloanele sunt NOT NULL.
        if (param.typeId() == QMetaType::QString && param.toString().isNull()) {
            query.addBindValue(QStringLiteral(""));
        } else {
            query.addBindValue(param);
        }
    }
    return query.exec();
}

// Activează cheile străine și creează tabelele care lipsesc.
// Dacă fișierul nu este o bază SQLite (de exemplu un .txt), eșuează la primul SELECT.
bool prepareSchema(QSqlDatabase &db, QString *error)
{
    QSqlQuery query(db);
    // Cheile străine se activează la fiecare conexiune. Altfel ON DELETE CASCADE nu funcționează.
    bool ready = run(query, QStringLiteral("PRAGMA foreign_keys = ON"))
                 && run(query, QStringLiteral("SELECT count(*) FROM sqlite_master"))
                 && query.next();
    for (const QString &sql : schemaStatements()) {
        ready = ready && run(query, sql);
    }
    if (!ready) {
        *error = query.lastError().text();
    }
    return ready;
}

// UPDATE pe fișa șablonului. Dacă nu există încă (fișier nou), o creăm cu INSERT.
bool writeTemplateRow(QSqlQuery &query, const Template &tpl, const QString &now)
{
    if (!run(query, QStringLiteral("UPDATE Template SET name = ?, updated_at = ? WHERE id = 1"),
             {tpl.name(), now})) {
        return false;
    }
    if (query.numRowsAffected() > 0) {
        return true;
    }
    return run(query,
               QStringLiteral("INSERT INTO Template (id, name, created_at, updated_at) "
                              "VALUES (1, ?, ?, ?)"),
               {tpl.name(), tpl.createdAt(), now});
}

// DELETE: golește conținutul vechi. Clienții și contractele își șterg valorile prin cascadă.
bool clearContent(QSqlQuery &query)
{
    return run(query, QStringLiteral("DELETE FROM SavedClients"))
        && run(query, QStringLiteral("DELETE FROM Contracts"))
        && run(query, QStringLiteral("DELETE FROM TemplateClauses"));
}

bool insertClauses(QSqlQuery &query, const Template &tpl)
{
    int position = 1;
    for (const Clause &clause : tpl.clauses()) {
        if (!run(query,
                 QStringLiteral("INSERT INTO TemplateClauses (position, title, body, source_file) "
                                "VALUES (?, ?, ?, ?)"),
                 {position, clause.title, clause.body, clause.sourceFile})) {
            return false;
        }
        ++position;
    }
    return true;
}

bool insertContracts(QSqlQuery &query, const Template &tpl, const QString &now)
{
    for (const Contract &contract : tpl.contracts()) {
        if (!run(query,
                 QStringLiteral("INSERT INTO Contracts (title, body, created_at, updated_at) "
                                "VALUES (?, ?, ?, ?)"),
                 {contract.title(), contract.body(), contract.createdAt(), now})) {
            return false;
        }

        // Id-ul contractului nou: valorile din formular se leagă de el.
        const QVariant contractId = query.lastInsertId();
        const QMap<QString, QString> values = contract.values();
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            if (!run(query,
                     QStringLiteral("INSERT INTO FormValues (contract_id, variable_name, value) "
                                    "VALUES (?, ?, ?)"),
                     {contractId, it.key(), it.value()})) {
                return false;
            }
        }
    }
    return true;
}

bool insertClients(QSqlQuery &query, const Template &tpl)
{
    for (const SavedClient &client : tpl.clients()) {
        if (!run(query,
                 QStringLiteral("INSERT INTO SavedClients (name, created_at) VALUES (?, ?)"),
                 {client.name(), client.createdAt()})) {
            return false;
        }

        const QVariant clientId = query.lastInsertId();
        const QMap<QString, QString> values = client.values();
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            if (!run(query,
                     QStringLiteral("INSERT INTO SavedClientValues (client_id, variable_name, value) "
                                    "VALUES (?, ?, ?)"),
                     {clientId, it.key(), it.value()})) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &path)
{
    close();

    // Fiecare deschidere are propria conexiune, cu nume unic.
    connectionName = QUuid::createUuid().toString();
    QString error;
    bool ready = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);
        if (db.open()) {
            ready = prepareSchema(db, &error);
        } else {
            error = db.lastError().text();
        }
    } // handle-ul bazei se închide aici, înainte să scoatem conexiunea

    if (!ready) {
        errorText = error;
        close();
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (connectionName.isEmpty()) {
        return;
    }
    QSqlDatabase::database(connectionName, false).close();
    QSqlDatabase::removeDatabase(connectionName);
    connectionName.clear();
}

bool DatabaseManager::isOpen() const
{
    return !connectionName.isEmpty() && QSqlDatabase::database(connectionName, false).isOpen();
}

bool DatabaseManager::saveTemplate(const Template &tpl)
{
    if (!isOpen()) {
        errorText = QStringLiteral("Nu este deschis niciun fișier.");
        return false;
    }
    QSqlDatabase db = QSqlDatabase::database(connectionName, false);

    // Toate scrierile sunt într-o tranzacție: ori se scrie tot, ori nimic.
    if (!db.transaction()) {
        errorText = db.lastError().text();
        return false;
    }

    const QString now = currentTimestamp();
    bool written = false;
    {
        QSqlQuery query(db);
        written = writeTemplateRow(query, tpl, now) && clearContent(query)
                  && insertClauses(query, tpl) && insertContracts(query, tpl, now)
                  && insertClients(query, tpl);
        if (!written) {
            errorText = query.lastError().text();
        }
    }

    if (written && db.commit()) {
        return true;
    }
    if (written) {
        errorText = db.lastError().text(); // scrierea a reușit, dar confirmarea a eșuat
    }
    db.rollback(); // anulăm tot ce s-a scris în tranzacție
    return false;
}

bool DatabaseManager::loadTemplate(Template *tpl)
{
    if (!isOpen()) {
        errorText = QStringLiteral("Nu este deschis niciun fișier.");
        return false;
    }
    QSqlDatabase db = QSqlDatabase::database(connectionName, false);
    Template loaded;

    // Fișa șablonului. Dacă lipsește (fișier nou), șablonul rămâne gol.
    QSqlQuery head(db);
    if (!run(head, QStringLiteral("SELECT name, created_at FROM Template WHERE id = 1"))) {
        errorText = head.lastError().text();
        return false;
    }
    if (head.next()) {
        loaded.setName(head.value(0).toString());
        loaded.setCreatedAt(head.value(1).toString());
    }

    // Clauzele, în ordinea poziției.
    QSqlQuery clauses(db);
    if (!run(clauses, QStringLiteral("SELECT title, body, source_file FROM TemplateClauses ORDER BY position"))) {
        errorText = clauses.lastError().text();
        return false;
    }
    while (clauses.next()) {
        Clause clause;
        clause.title = clauses.value(0).toString();
        clause.body = clauses.value(1).toString();
        clause.sourceFile = clauses.value(2).toString();
        loaded.addClause(clause);
    }

    // Contractele, cu valorile lor din formular.
    QSqlQuery contracts(db);
    if (!run(contracts, QStringLiteral("SELECT id, title, body, created_at FROM Contracts ORDER BY id"))) {
        errorText = contracts.lastError().text();
        return false;
    }
    while (contracts.next()) {
        Contract contract(contracts.value(1).toString(), contracts.value(2).toString());
        contract.setCreatedAt(contracts.value(3).toString());

        QSqlQuery values(db);
        if (!run(values,
                 QStringLiteral("SELECT variable_name, value FROM FormValues WHERE contract_id = ?"),
                 {contracts.value(0)})) {
            errorText = values.lastError().text();
            return false;
        }
        while (values.next()) {
            contract.setValue(values.value(0).toString(), values.value(1).toString());
        }
        loaded.addContract(contract);
    }

    // Clienții salvați, cu valorile lor.
    QSqlQuery clients(db);
    if (!run(clients, QStringLiteral("SELECT id, name, created_at FROM SavedClients ORDER BY id"))) {
        errorText = clients.lastError().text();
        return false;
    }
    while (clients.next()) {
        QSqlQuery values(db);
        if (!run(values,
                 QStringLiteral("SELECT variable_name, value FROM SavedClientValues WHERE client_id = ?"),
                 {clients.value(0)})) {
            errorText = values.lastError().text();
            return false;
        }
        QMap<QString, QString> clientValues;
        while (values.next()) {
            clientValues.insert(values.value(0).toString(), values.value(1).toString());
        }

        SavedClient client(clients.value(1).toString(), clientValues);
        client.setCreatedAt(clients.value(2).toString());
        loaded.addClient(client);
    }

    loaded.markSaved();
    *tpl = loaded;
    return true;
}

QString DatabaseManager::lastError() const
{
    return errorText;
}

QString DatabaseManager::path() const
{
    return isOpen() ? QSqlDatabase::database(connectionName, false).databaseName() : QString();
}

DatabaseManager::DatabaseManager(DatabaseManager &&other) noexcept
    : connectionName(std::move(other.connectionName))
    , errorText(std::move(other.errorText))
{
    other.connectionName.clear(); // conexiunea a trecut la noul obiect
}

DatabaseManager &DatabaseManager::operator=(DatabaseManager &&other) noexcept
{
    if (this != &other) {
        close(); // închidem fișierul vechi, apoi preluăm pe cel nou
        connectionName = std::move(other.connectionName);
        errorText = std::move(other.errorText);
        other.connectionName.clear();
    }
    return *this;
}
