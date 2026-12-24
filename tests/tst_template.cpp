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

class TstTemplate : public QObject
{
    Q_OBJECT

private slots:
    void addClauseAppendsCopy();
    void removeClauseRemovesOnlyThatOne();
    void badIndexesDoNothing();
    void moveClauseSwapsWithNeighbour();
    void moveClauseAtEdgeFails();
    void setClauseBodyChangesOnlyBody();
    void textJoinsTitlesAndBodies();
    void emptyTemplateHasEmptyText();
    void variablesComeFromText();
    void clientsAreStoredInTemplate();
    void isModifiedOnlyAfterRealChanges();
    void nameCreationTimeAndSavedStateAreKept();
};

void TstTemplate::addClauseAppendsCopy()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Textul 1")));
    tpl.addClause(makeClause(QStringLiteral("Obiect"), QStringLiteral("Textul 2")));

    QCOMPARE(tpl.clauses().size(), qsizetype(2));
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("Parti"));
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("Obiect"));
}

void TstTemplate::removeClauseRemovesOnlyThatOne()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("x")));
    tpl.addClause(makeClause(QStringLiteral("B"), QStringLiteral("x")));
    tpl.addClause(makeClause(QStringLiteral("C"), QStringLiteral("x")));

    QVERIFY(tpl.removeClause(1));
    QCOMPARE(tpl.clauses().size(), qsizetype(2));
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("A"));
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("C"));
}

void TstTemplate::badIndexesDoNothing()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("x")));

    QVERIFY(!tpl.removeClause(-1));
    QVERIFY(!tpl.removeClause(1));
    QVERIFY(!tpl.setClauseBody(5, QStringLiteral("y")));
    QVERIFY(!tpl.moveClause(0, 1)); // o singură clauză: nu are unde să se mute

    QCOMPARE(tpl.clauses().size(), qsizetype(1));
    QCOMPARE(tpl.clauses().at(0).body, QStringLiteral("x"));
}

void TstTemplate::moveClauseSwapsWithNeighbour()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("x")));
    tpl.addClause(makeClause(QStringLiteral("B"), QStringLiteral("x")));
    tpl.addClause(makeClause(QStringLiteral("C"), QStringLiteral("x")));

    QVERIFY(tpl.moveClause(1, -1)); // B în sus: B, A, C
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("B"));
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("A"));

    QVERIFY(tpl.moveClause(2, -1)); // C în sus: B, C, A
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("C"));
    QCOMPARE(tpl.clauses().at(2).title, QStringLiteral("A"));

    QVERIFY(tpl.moveClause(0, 1));  // B în jos: C, B, A
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("C"));
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("B"));
}

void TstTemplate::moveClauseAtEdgeFails()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("x")));
    tpl.addClause(makeClause(QStringLiteral("B"), QStringLiteral("x")));

    QVERIFY(!tpl.moveClause(0, -1)); // prima clauză, în sus
    QVERIFY(!tpl.moveClause(1, 1));  // ultima clauză, în jos
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("A"));
    QCOMPARE(tpl.clauses().at(1).title, QStringLiteral("B"));
}

void TstTemplate::setClauseBodyChangesOnlyBody()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("veche")));

    QVERIFY(tpl.setClauseBody(0, QStringLiteral("nouă")));
    QCOMPARE(tpl.clauses().at(0).title, QStringLiteral("A"));
    QCOMPARE(tpl.clauses().at(0).body, QStringLiteral("nouă"));
}

void TstTemplate::textJoinsTitlesAndBodies()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Arendatorul X.")));
    tpl.addClause(makeClause(QStringLiteral("Durata"), QString())); // fără corp: doar titlul
    tpl.addClause(makeClause(QStringLiteral("Plata"), QStringLiteral("Arenda 100.")));

    QCOMPARE(tpl.text(), QStringLiteral("Parti\nArendatorul X.\n\nDurata\n\nPlata\nArenda 100."));
}

void TstTemplate::emptyTemplateHasEmptyText()
{
    Template tpl;
    QCOMPARE(tpl.text(), QString());
    QVERIFY(tpl.variables().isEmpty());
}

void TstTemplate::variablesComeFromText()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("{{NUME}} si {{DATA}}")));
    tpl.addClause(makeClause(QStringLiteral("B"), QStringLiteral("din nou {{NUME}}, {{SUMA}}")));

    const QStringList expected{QStringLiteral("NUME"), QStringLiteral("DATA"), QStringLiteral("SUMA")};
    QCOMPARE(tpl.variables(), expected);
}

void TstTemplate::clientsAreStoredInTemplate()
{
    Template tpl;
    const QMap<QString, QString> values{{QStringLiteral("NUME_CLIENT"), QStringLiteral("Ion")}};
    tpl.addClient(SavedClient(QStringLiteral("Ion Popescu"), values));

    QCOMPARE(tpl.clients().size(), qsizetype(1));
    QCOMPARE(tpl.clients().at(0).name(), QStringLiteral("Ion Popescu"));
    QCOMPARE(tpl.clients().at(0).values().value(QStringLiteral("NUME_CLIENT")), QStringLiteral("Ion"));
}

void TstTemplate::isModifiedOnlyAfterRealChanges()
{
    Template tpl;
    QVERIFY(!tpl.isModified());

    // Operațiile care eșuează nu schimbă nimic.
    QVERIFY(!tpl.setClauseBody(0, QStringLiteral("x")));
    QVERIFY(!tpl.removeClause(0));
    QVERIFY(!tpl.setContractValue(0, QStringLiteral("NUME"), QStringLiteral("Ion")));
    QVERIFY(!tpl.isModified());

    tpl.addClause(makeClause(QStringLiteral("A"), QStringLiteral("x")));
    QVERIFY(tpl.isModified());
}

void TstTemplate::nameCreationTimeAndSavedStateAreKept()
{
    Template tpl;
    QVERIFY(!tpl.createdAt().isEmpty());
    QVERIFY(!tpl.isModified());

    tpl.setName(QStringLiteral("Arendare"));
    QCOMPARE(tpl.name(), QStringLiteral("Arendare"));
    QVERIFY(tpl.isModified());

    tpl.markSaved();
    QVERIFY(!tpl.isModified());

    // Încărcarea din fișier pune data creării și nu marchează modificări.
    tpl.setCreatedAt(QStringLiteral("2020-01-02 03:04:05"));
    QCOMPARE(tpl.createdAt(), QStringLiteral("2020-01-02 03:04:05"));
    QVERIFY(!tpl.isModified());

    // Un contract încărcat se adaugă așa cum e: cu text și valori.
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("text"));
    contract.setValue(QStringLiteral("NUME"), QStringLiteral("Ion"));
    tpl.addContract(contract);
    QCOMPARE(tpl.contracts().at(0).body(), QStringLiteral("text"));
    QCOMPARE(tpl.contracts().at(0).values().value(QStringLiteral("NUME")), QStringLiteral("Ion"));
    QVERIFY(tpl.isModified());
}

QTEST_APPLESS_MAIN(TstTemplate)
#include "tst_template.moc"
