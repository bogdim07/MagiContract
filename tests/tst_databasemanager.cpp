#include "core/Clause.h"
#include "core/Contract.h"
#include "core/DatabaseManager.h"
#include "core/SavedClient.h"
#include "core/Template.h"

#include <QFile>
#include <QMap>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

// Șablonul de test: două clauze, un contract cu valori (inclusiv text cu apostrof și SQL)
// și un client salvat.
static Template sampleTemplate()
{
    Template tpl;
    tpl.setName(QStringLiteral("Arendare Ion"));

    Clause parti;
    parti.title = QString::fromUtf8("Părțile contractante");
    parti.body = QStringLiteral("Arendatorul: {{NUME_ARENDATOR}}");
    parti.sourceFile = QStringLiteral("01_parti.txt");
    tpl.addClause(parti);

    Clause plata;
    plata.title = QString::fromUtf8("Arenda și plata");
    plata.body = QStringLiteral("Arenda: {{ARENDA}} lei");
    plata.sourceFile = QStringLiteral("04_plata.txt");
    tpl.addClause(plata);

    tpl.createContract(QStringLiteral("Contract 1"));
    tpl.setContractValue(0, QStringLiteral("NUME_ARENDATOR"),
                         QStringLiteral("Ion's \"test\"'); DROP TABLE Contracts; --"));
    tpl.setContractValue(0, QStringLiteral("ARENDA"), QStringLiteral("1500"));

    const QMap<QString, QString> values{
        {QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu")},
        {QStringLiteral("CUI_ARENDATOR"), QStringLiteral("123")}};
    tpl.addClient(SavedClient(QStringLiteral("Ion Popescu"), values));
    return tpl;
}

// Compară două șabloane câmp cu câmp.
static void compareTemplates(const Template &expected, const Template &actual)
{
    QCOMPARE(actual.name(), expected.name());
    QCOMPARE(actual.createdAt(), expected.createdAt());

    QCOMPARE(actual.clauses().size(), expected.clauses().size());
    for (qsizetype i = 0; i < expected.clauses().size(); ++i) {
        QCOMPARE(actual.clauses().at(i).title, expected.clauses().at(i).title);
        QCOMPARE(actual.clauses().at(i).body, expected.clauses().at(i).body);
        QCOMPARE(actual.clauses().at(i).sourceFile, expected.clauses().at(i).sourceFile);
    }

    QCOMPARE(actual.contracts().size(), expected.contracts().size());
    for (qsizetype i = 0; i < expected.contracts().size(); ++i) {
        const Contract &e = expected.contracts().at(i);
        const Contract &a = actual.contracts().at(i);
        QCOMPARE(a.title(), e.title());
        QCOMPARE(a.body(), e.body());
        QCOMPARE(a.createdAt(), e.createdAt());
        QCOMPARE(a.values().size(), e.values().size());
        QVERIFY(a.values() == e.values());
    }

    QCOMPARE(actual.clients().size(), expected.clients().size());
    for (qsizetype i = 0; i < expected.clients().size(); ++i) {
        const SavedClient &e = expected.clients().at(i);
        const SavedClient &a = actual.clients().at(i);
        QCOMPARE(a.name(), e.name());
        QCOMPARE(a.createdAt(), e.createdAt());
        QVERIFY(a.values() == e.values());
    }
}

// Numără rândurile unui tabel, printr-o conexiune separată, ca un test independent.
static int countRows(const QString &path, const QString &table)
{
    const QString name = QUuid::createUuid().toString();
    int count = -1;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        if (db.open()) {
            QSqlQuery query(db);
            if (query.exec(QStringLiteral("SELECT count(*) FROM ") + table) && query.next()) {
                count = query.value(0).toInt();
            }
        }
    }
    QSqlDatabase::removeDatabase(name);
    return count;
}

// Execută o instrucțiune SQL printr-o conexiune separată (folosim asta pentru un trigger de test).
static bool execRaw(const QString &path, const QString &sql)
{
    const QString name = QUuid::createUuid().toString();
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        if (db.open()) {
            QSqlQuery query(db);
            ok = query.exec(sql);
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

class TstDatabaseManager : public QObject
{
    Q_OBJECT

private slots:
    void saveAndLoadRestoresEverything();
    void reopenedFileHasSameContent();
    void valuesWithQuotesAreStoredAsData();
    void savingAgainReplacesContentAndKeepsCreationDate();
    void removingContractRemovesItsValues();
    void failedSaveRollsBackEverything();
    void openRejectsNonDatabaseFile();
    void openNewFileGivesEmptyTemplate();
    void saveWithoutOpenFails();
    void movedConnectionBelongsToNewOwner();
};

void TstDatabaseManager::saveAndLoadRestoresEverything()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const Template original = sampleTemplate();

    DatabaseManager db;
    QVERIFY(db.open(dir.filePath(QStringLiteral("arendare.db"))));
    QVERIFY(db.saveTemplate(original));

    Template loaded;
    QVERIFY(db.loadTemplate(&loaded));
    compareTemplates(original, loaded);
    QVERIFY(!loaded.isModified());
}

void TstDatabaseManager::reopenedFileHasSameContent()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("arendare.db"));
    const Template original = sampleTemplate();

    {
        DatabaseManager writer;
        QVERIFY(writer.open(path));
        QVERIFY(writer.saveTemplate(original));
        writer.close();
        QVERIFY(!writer.isOpen());
    }

    DatabaseManager reader;
    QVERIFY(reader.open(path));
    Template loaded;
    QVERIFY(reader.loadTemplate(&loaded));
    compareTemplates(original, loaded);
}

void TstDatabaseManager::valuesWithQuotesAreStoredAsData()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("arendare.db"));

    DatabaseManager db;
    QVERIFY(db.open(path));
    QVERIFY(db.saveTemplate(sampleTemplate()));

    // Textul cu apostrof și comanda SQL din valoare rămâne text. Nu se execută.
    Template loaded;
    QVERIFY(db.loadTemplate(&loaded));
    QCOMPARE(loaded.contracts().at(0).values().value(QStringLiteral("NUME_ARENDATOR")),
             QStringLiteral("Ion's \"test\"'); DROP TABLE Contracts; --"));
    QCOMPARE(countRows(path, QStringLiteral("Contracts")), 1);
}

void TstDatabaseManager::savingAgainReplacesContentAndKeepsCreationDate()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("arendare.db"));
    const Template original = sampleTemplate();

    DatabaseManager db;
    QVERIFY(db.open(path));
    QVERIFY(db.saveTemplate(original));

    // A doua salvare: alt nume, o singură clauză, fără contracte și clienți.
    Template smaller;
    smaller.setName(QStringLiteral("Redus"));
    Clause only;
    only.title = QStringLiteral("Singura");
    only.body = QStringLiteral("text");
    only.sourceFile = QStringLiteral("singura.txt");
    smaller.addClause(only);
    QVERIFY(db.saveTemplate(smaller));

    Template loaded;
    QVERIFY(db.loadTemplate(&loaded));
    QCOMPARE(loaded.name(), QStringLiteral("Redus"));
    QCOMPARE(loaded.clauses().size(), qsizetype(1));
    QCOMPARE(loaded.contracts().size(), qsizetype(0));
    QCOMPARE(loaded.clients().size(), qsizetype(0));
    // Data creării rămâne cea din prima salvare.
    QCOMPARE(loaded.createdAt(), original.createdAt());
}

void TstDatabaseManager::removingContractRemovesItsValues()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("arendare.db"));

    DatabaseManager db;
    QVERIFY(db.open(path));
    QVERIFY(db.saveTemplate(sampleTemplate()));
    QCOMPARE(countRows(path, QStringLiteral("FormValues")), 2);

    // Salvăm același șablon fără contracte: valorile lor trebuie să dispară (ON DELETE CASCADE).
    Template withoutContracts;
    Clause clause;
    clause.title = QStringLiteral("Singura");
    clause.body = QStringLiteral("{{NUME_ARENDATOR}}");
    withoutContracts.addClause(clause);
    QVERIFY(db.saveTemplate(withoutContracts));

    QCOMPARE(countRows(path, QStringLiteral("FormValues")), 0);
    QCOMPARE(countRows(path, QStringLiteral("SavedClientValues")), 0);
}

void TstDatabaseManager::failedSaveRollsBackEverything()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("arendare.db"));
    const Template original = sampleTemplate();

    DatabaseManager db;
    QVERIFY(db.open(path));
    QVERIFY(db.saveTemplate(original));

    // Simulăm o eroare reală în mijlocul salvării: orice client nou este refuzat.
    QVERIFY(execRaw(path, QStringLiteral(
        "CREATE TRIGGER refuza_clienti BEFORE INSERT ON SavedClients "
        "BEGIN SELECT RAISE(ABORT, 'simulare'); END")));

    // Schimbăm tot: nume, clauze, contract, client. Clienții ajung la trigger, după restul.
    Template changed = sampleTemplate();
    changed.setName(QStringLiteral("Modificat"));
    Clause extra;
    extra.title = QStringLiteral("Nou");
    extra.body = QStringLiteral("text nou");
    changed.addClause(extra);
    QVERIFY(!db.saveTemplate(changed));
    QVERIFY(!db.lastError().isEmpty());

    // Fișierul trebuie să conțină exact versiunea dinainte: nimic din salvarea eșuată.
    Template loaded;
    QVERIFY(db.loadTemplate(&loaded));
    compareTemplates(original, loaded);
}

void TstDatabaseManager::openRejectsNonDatabaseFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("text.db"));
    const QByteArray content("Nu sunt o baza de date\n");
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write(content) == content.size());
    }

    DatabaseManager db;
    QVERIFY(!db.open(path));
    QVERIFY(!db.isOpen());
    QVERIFY(!db.lastError().isEmpty());

    // Fișierul nu a fost modificat.
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), content);
}

void TstDatabaseManager::openNewFileGivesEmptyTemplate()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    DatabaseManager db;
    QVERIFY(db.open(dir.filePath(QStringLiteral("nou.db"))));

    Template tpl;
    QVERIFY(db.loadTemplate(&tpl));
    QVERIFY(tpl.name().isEmpty());
    QVERIFY(tpl.clauses().isEmpty());
    QVERIFY(tpl.contracts().isEmpty());
    QVERIFY(tpl.clients().isEmpty());
    QVERIFY(!tpl.isModified());
}

void TstDatabaseManager::saveWithoutOpenFails()
{
    DatabaseManager db;
    QVERIFY(!db.saveTemplate(sampleTemplate()));
    QVERIFY(!db.lastError().isEmpty());
}

void TstDatabaseManager::movedConnectionBelongsToNewOwner()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("mutat.db"));

    DatabaseManager first;
    QVERIFY(first.open(path));
    QCOMPARE(first.path(), path);

    // După mutare, noul obiect deschide fișierul, iar cel vechi nu mai deschide nimic.
    DatabaseManager second = std::move(first);
    QVERIFY(second.isOpen());
    QCOMPARE(second.path(), path);
    QVERIFY(!first.isOpen());
    QVERIFY(first.path().isEmpty());
}

// Qt SQL cere un QCoreApplication. QTEST_GUILESS_MAIN îl creează, fără ferestre.
QTEST_GUILESS_MAIN(TstDatabaseManager)
#include "tst_databasemanager.moc"
