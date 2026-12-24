#include "core/Contract.h"
#include "core/Party.h"
#include "core/Template.h"
#include "core/TemplateEngine.h"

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
    void endDateAddsDurationYears();
    void changingStartOrDurationUpdatesEndDate();
    void renderCanShowBlanksAsDots();
    void contractTakesPartiesAndParcelRows();
    void contractWithoutPartiesShowsParcelLineAsBlanks();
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

    QCOMPARE(tpl.contracts().at(0).body(), QStringLiteral("Corp"));
}

void TstContract::contractEditsDoNotChangeTemplate()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("Corp")));
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(tpl.setContractBody(0, QStringLiteral("Text propriu")));

    QCOMPARE(tpl.contracts().at(0).body(), QStringLiteral("Text propriu"));
    QCOMPARE(tpl.clauses().at(0).body, QStringLiteral("Corp"));
    QCOMPARE(tpl.text(), QStringLiteral("Corp"));
}

void TstContract::renderFillsValuesAndKeepsEmptyTags()
{
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Parti"), QStringLiteral("{{NUME}} si {{DATA}}")));
    tpl.createContract(QStringLiteral("Contract 1"));

    QVERIFY(tpl.setContractValue(0, QStringLiteral("NUME"), QStringLiteral("Ion")));

    QCOMPARE(tpl.contracts().at(0).render(), QStringLiteral("Ion si {{DATA}}"));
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

// Ajutor: un rând de parcelă, cu suprafața în hectare și vecinul de nord.
static ParcelRow makeParcel(const QString &tarla, const QString &parcela, double suprafata,
                            const QString &vecinNord)
{
    ParcelRow row;
    row.tarla = tarla;
    row.parcela = parcela;
    row.suprafata = suprafata;
    row.vecinNord = vecinNord;
    row.vecinSud = QStringLiteral("canal");
    row.vecinEst = QStringLiteral("parcela 2");
    row.vecinVest = QStringLiteral("parcela 4");
    return row;
}

void TstContract::endDateAddsDurationYears()
{
    QCOMPARE(Contract::endDate(QStringLiteral("15.03.2026"), QStringLiteral("10")), QStringLiteral("15.03.2036"));
    QCOMPARE(Contract::endDate(QStringLiteral("29.02.2028"), QStringLiteral("1")), QStringLiteral("28.02.2029"));
    QCOMPARE(Contract::endDate(QStringLiteral("1.4.2026"), QStringLiteral(" 5 ")), QStringLiteral("01.04.2031"));
    QVERIFY(Contract::endDate(QString(), QStringLiteral("10")).isEmpty());
    QVERIFY(Contract::endDate(QStringLiteral("15.03.2026"), QString()).isEmpty());
    QVERIFY(Contract::endDate(QStringLiteral("15.03.2026"), QStringLiteral("0")).isEmpty());
    QVERIFY(Contract::endDate(QStringLiteral("31.02.2026"), QStringLiteral("10")).isEmpty());
    QVERIFY(Contract::endDate(QStringLiteral("15.03.2026"), QStringLiteral("zece")).isEmpty());
}

void TstContract::changingStartOrDurationUpdatesEndDate()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("{{DATA_INCEPUT}} {{DURATA}}"));
    contract.setValue(QStringLiteral("DATA_INCEPUT"), QStringLiteral("01.04.2026"));
    QVERIFY(contract.values().value(QStringLiteral("DATA_SFARSIT")).isEmpty());
    contract.setValue(QStringLiteral("DURATA"), QStringLiteral("5"));
    QCOMPARE(contract.values().value(QStringLiteral("DATA_SFARSIT")), QStringLiteral("01.04.2031"));
    contract.setValue(QStringLiteral("DATA_INCEPUT"), QStringLiteral("15.06.2026"));
    QCOMPARE(contract.values().value(QStringLiteral("DATA_SFARSIT")), QStringLiteral("15.06.2031"));
    contract.setValue(QStringLiteral("DATA_INCEPUT"), QString());
    QVERIFY(contract.values().value(QStringLiteral("DATA_SFARSIT")).isEmpty());
}

void TstContract::renderCanShowBlanksAsDots()
{
    const QString dots = TemplateEngine::blankPlaceholder();
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("Data {{DATA_INCEPUT}}, nume {{NUME}}."));
    QCOMPARE(contract.render(), QStringLiteral("Data {{DATA_INCEPUT}}, nume {{NUME}}."));
    QCOMPARE(contract.render(true), QStringLiteral("Data %1, nume %1.").arg(dots));
}

void TstContract::contractTakesPartiesAndParcelRows()
{
    Party arendator(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    arendator.setValue(QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu"));
    arendator.setValue(QStringLiteral("CNP"), QStringLiteral("1234567890123"));
    arendator.setParcels({makeParcel(QStringLiteral("12"), QStringLiteral("45"), 2.5, QStringLiteral("drum")),
                          makeParcel(QStringLiteral("13"), QStringLiteral("7"), 1.25, QStringLiteral("sat"))});
    arendator.setActs({ActRow{QStringLiteral("Contract"), QStringLiteral("1"), QStringLiteral("01.01.2020")}});
    Party arendas(QStringLiteral("Firma"), PartyKind::Companie);
    arendas.setValue(QStringLiteral("NUME_ASOCIATIE"), QStringLiteral("Firma SRL"));

    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Obiect"),
                             QStringLiteral("Art. 3.\n{{#PARCELE}}\n# Terenul de {{SUPRAFATA}} ha, tarla {{TARLA}}, "
                                            "parcela {{PARCELA}}, vecini N: {{VECIN_N}}.\n{{/PARCELE}}\n"
                                            "Total {{SUPRAFATA_TOTALA}} ha.")));
    tpl.addClause(makeClause(QStringLiteral("Părți"),
                             QStringLiteral("{{NUME_ARENDATOR}} și {{NUME_ASOCIATIE}}, CNP {{CNP}}, "
                                            "conform {{LISTA_ACTE}}.")));
    const int index = tpl.createContract(QStringLiteral("Contract 1"), &arendator, &arendas);
    const Contract &contract = tpl.contracts().at(index);
    QCOMPARE(contract.body(),
             QStringLiteral("Art. 3.\n# Terenul de 2,50 ha, tarla 12, parcela 45, vecini N: drum.\n"
                            "# Terenul de 1,25 ha, tarla 13, parcela 7, vecini N: sat.\n"
                            "Total {{SUPRAFATA_TOTALA}} ha.\n\n"
                            "{{NUME_ARENDATOR}} și {{NUME_ASOCIATIE}}, CNP {{CNP}}, conform {{LISTA_ACTE}}."));
    QCOMPARE(contract.values().value(QStringLiteral("NUME_ARENDATOR")), QStringLiteral("Ion Popescu"));
    QCOMPARE(contract.values().value(QStringLiteral("NUME_ASOCIATIE")), QStringLiteral("Firma SRL"));
    QCOMPARE(contract.values().value(QStringLiteral("LISTA_ACTE")), QStringLiteral("Contract nr. 1 / 01.01.2020"));
    QCOMPARE(contract.values().value(QStringLiteral("SUPRAFATA_TOTALA")), QStringLiteral("3,75"));
    QVERIFY(contract.render().contains(QStringLiteral("Total 3,75 ha.")));
}

void TstContract::contractWithoutPartiesShowsParcelLineAsBlanks()
{
    const QString dots = TemplateEngine::blankPlaceholder();
    Template tpl;
    tpl.addClause(makeClause(QStringLiteral("Obiect"),
                             QStringLiteral("{{#PARCELE}}\nTerenul de {{SUPRAFATA}} ha, tarla {{TARLA}}.\n{{/PARCELE}}")));
    const int index = tpl.createContract(QStringLiteral("Contract 1"));
    QCOMPARE(tpl.contracts().at(index).body(), QStringLiteral("Terenul de %1 ha, tarla %1.").arg(dots));
}

QTEST_APPLESS_MAIN(TstContract)
#include "tst_contract.moc"
