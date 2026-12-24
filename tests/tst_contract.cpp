#include "core/Contract.h"
#include "core/Template.h"

#include <QTest>

// Ajutor: o clauză cu titlu și corp.
static Clause makeClause(const QString &title, const QString &body)
{
    Clause clause;
    clause.title = title;
    clause.body = body;
    clause.sourceFile = title + QStringLiteral(".txt");
    return clause;
}

class TstContract : public QObject
{
    Q_OBJECT

private slots:
    void createdContractCopiesTemplateText();
    void templateChangesDoNotChangeContract();
    void contractEditsDoNotChangeTemplate();
    void renderFillsValuesAndKeepsEmptyTags();
    void variablesAreListedOnce();
    void applyClientFillsOnlyContractVariables();
    void applyClientKeepsValueWhenClientFieldIsEmpty();
    void applyClientWithBadIndexFails();
    void newContractGetsCreationTime();
    void missingVariablesAreTheEmptyOnes();
};

void TstContract::createdContractCopiesTemplateText()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Corp")));

    const int index = tpl.createContract(QStringLiteral("Contract 1"));
    QCOMPARE(index, 0);
    QCOMPARE(tpl.contracts().at(index).title(), QStringLiteral("Contract 1"));
    QCOMPARE(tpl.contracts().at(index).body(), tpl.text());
}

void TstContract::templateChangesDoNotChangeContract()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Corp")));
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(tpl.setClauseBody(0, QStringLiteral("Corp nou")));

    QCOMPARE(tpl.contracts().at(0).body(), QStringLiteral("Parti\nCorp"));
}

void TstContract::contractEditsDoNotChangeTemplate()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Corp")));
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(tpl.setContractBody(0, QStringLiteral("Text propriu")));

    QCOMPARE(tpl.contracts().at(0).body(), QStringLiteral("Text propriu"));
    QCOMPARE(tpl.clauses().at(0).body, QStringLiteral("Corp"));
    QCOMPARE(tpl.text(), QStringLiteral("Parti\nCorp"));
}

void TstContract::renderFillsValuesAndKeepsEmptyTags()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("{{NUME}} si {{DATA}}")));
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(tpl.setContractValue(0, QStringLiteral("NUME"), QStringLiteral("Ion")));

    QCOMPARE(tpl.contracts().at(0).render(), QStringLiteral("Parti\nIon si {{DATA}}"));
}

void TstContract::variablesAreListedOnce()
{
    const Contract contract(QStringLiteral("C"), QStringLiteral("{{NUME}} {{NUME}} {{DATA}}"));

    const QStringList expected{QStringLiteral("NUME"), QStringLiteral("DATA")};
    QCOMPARE(contract.variables(), expected);
}

void TstContract::applyClientFillsOnlyContractVariables()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("{{NUME}} la {{ADRESA}}")));
    tpl.createContract(QStringLiteral("Contract 1"));

    // Clientul are și TELEFON, dar contractul nu are câmpul ăsta, deci nu-l preia.
    const QMap<QString, QString> values{
        {QStringLiteral("NUME"), QStringLiteral("Ion")},
        {QStringLiteral("ADRESA"), QStringLiteral("Str. Florilor 4")},
        {QStringLiteral("TELEFON"), QStringLiteral("0700000000")}};
    tpl.addClient(SavedClient(QStringLiteral("Ion Popescu"), values));

    QVERIFY(tpl.applyClient(0, 0));

    const QMap<QString, QString> filled = tpl.contracts().at(0).values();
    QCOMPARE(filled.value(QStringLiteral("NUME")), QStringLiteral("Ion"));
    QCOMPARE(filled.value(QStringLiteral("ADRESA")), QStringLiteral("Str. Florilor 4"));
    QVERIFY(!filled.contains(QStringLiteral("TELEFON")));
}

void TstContract::applyClientKeepsValueWhenClientFieldIsEmpty()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("{{NUME}} si {{DATA}}")));
    tpl.createContract(QStringLiteral("Contract 1"));
    QVERIFY(tpl.setContractValue(0, QStringLiteral("NUME"), QStringLiteral("Maria")));

    // Clientul are câmpul NUME, dar gol. Valoarea scrisă de utilizator rămâne.
    const QMap<QString, QString> values{{QStringLiteral("NUME"), QString()}};
    tpl.addClient(SavedClient(QStringLiteral("Client fără nume"), values));

    QVERIFY(tpl.applyClient(0, 0));
    QCOMPARE(tpl.contracts().at(0).values().value(QStringLiteral("NUME")), QStringLiteral("Maria"));
}

void TstContract::applyClientWithBadIndexFails()
{
    Template tpl;
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(!tpl.applyClient(0, 0));  // nu există niciun client
    QVERIFY(!tpl.applyClient(1, 0));  // nu există contractul 1
}

void TstContract::newContractGetsCreationTime()
{
    Contract contract(QStringLiteral("C"), QStringLiteral("text"));

    // Formatul AAAA-LL-ZZ HH:MM:SS are 19 caractere.
    QCOMPARE(contract.createdAt().size(), qsizetype(19));

    contract.setCreatedAt(QStringLiteral("2020-01-02 03:04:05"));
    QCOMPARE(contract.createdAt(), QStringLiteral("2020-01-02 03:04:05"));
}

void TstContract::missingVariablesAreTheEmptyOnes()
{
    Contract contract(QStringLiteral("T"), QStringLiteral("{{A}} și {{B}} și {{C}}"));
    QCOMPARE(contract.missingVariables().join(QStringLiteral(",")), QStringLiteral("A,B,C"));

    // O valoare nevidă înseamnă completat. O valoare goală înseamnă încă lipsă.
    contract.setValue(QStringLiteral("A"), QStringLiteral("1"));
    contract.setValue(QStringLiteral("B"), QString());
    QCOMPARE(contract.missingVariables().join(QStringLiteral(",")), QStringLiteral("B,C"));

    contract.setValue(QStringLiteral("B"), QStringLiteral("2"));
    contract.setValue(QStringLiteral("C"), QStringLiteral("3"));
    QVERIFY(contract.missingVariables().isEmpty());
}

QTEST_APPLESS_MAIN(TstContract)
#include "tst_contract.moc"
