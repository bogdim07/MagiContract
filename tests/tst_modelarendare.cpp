#include "core/ClauseLibrary.h"
#include "core/Contract.h"
#include "core/Party.h"
#include "core/Template.h"
#include "core/TemplateEngine.h"

#include <QRegularExpression>
#include <QTest>

// Modelul contractului de arendare din templates/. Testul citește fișierele reale, deci dacă
// cineva schimbă un nume de variabilă sau o clauză, testul spune exact ce s-a schimbat.

// Câmpurile unei parcele, așa cum apar în blocul {{#PARCELE}}.
static QStringList parcelFields()
{
    return {QStringLiteral("TARLA"), QStringLiteral("PARCELA"), QStringLiteral("SUPRAFATA"),
            QStringLiteral("VECIN_N"), QStringLiteral("VECIN_S"), QStringLiteral("VECIN_E"),
            QStringLiteral("VECIN_V")};
}

// Variabilele contractului, fără câmpurile parcelelor. Lista completă, în ordine alfabetică.
static QStringList expectedVariables()
{
    QStringList names = {
        QStringLiteral("COMUNA"), QStringLiteral("JUDET_COMUNA"), QStringLiteral("NR_INREG"),
        QStringLiteral("DATA_INREG"), QStringLiteral("NR_CONTRACT"), QStringLiteral("DATA_CONTRACT"),
        QStringLiteral("NUME_ARENDATOR"), QStringLiteral("LOCALITATE"), QStringLiteral("JUDET"),
        QStringLiteral("CI_SERIE"), QStringLiteral("CI_NR"), QStringLiteral("CI_ELIBERAT"),
        QStringLiteral("CI_DATA"), QStringLiteral("CNP"), QStringLiteral("LISTA_ACTE"),
        QStringLiteral("NUME_ASOCIATIE"), QStringLiteral("ADRESA_ASOCIATIE"), QStringLiteral("CUI"),
        QStringLiteral("NUMAR_REG_COM"), QStringLiteral("NUME_REPREZENTANT"), QStringLiteral("SUPRAFATA_TOTALA"),
        QStringLiteral("DATA_INCEPUT"), QStringLiteral("DATA_SFARSIT"), QStringLiteral("DURATA"),
    };
    names.sort();
    return names;
}

class TstModelArendare : public QObject
{
    Q_OBJECT
private slots:
    void clausesAreInOrder();
    void everyClauseHasTitleAndBody();
    void chaptersAndArticlesAreComplete();
    void lettersAndNumbersAreWritten();
    void variablesAreTheExpectedOnes();
    void parcelBlockIsWrittenOnce();
    void noBracketPlaceholdersAreLeft();
    void filledContractHasNoVariablesLeft();
};

// Biblioteca din templates/, în ordinea fișierelor, ca într-un șablon nou.
static Template loadModel()
{
    Template tpl;
    for (const Clause &clause : ClauseLibrary::load(QStringLiteral(MAGIC_TEMPLATES_DIR))) {
        tpl.addClause(clause);
    }
    return tpl;
}

void TstModelArendare::clausesAreInOrder()
{
    const QList<Clause> clauses = ClauseLibrary::load(QStringLiteral(MAGIC_TEMPLATES_DIR));
    QStringList files;
    for (const Clause &clause : clauses) {
        files.append(clause.sourceFile);
    }
    QCOMPARE(files, QStringList({QStringLiteral("00_antet.txt"), QStringLiteral("01_parti.txt"),
                                 QStringLiteral("02_obiect.txt"), QStringLiteral("03_scop.txt"),
                                 QStringLiteral("04_durata.txt"), QStringLiteral("05_arenda.txt"),
                                 QStringLiteral("06_drepturi_obligatii.txt"),
                                 QStringLiteral("07_raspundere.txt"), QStringLiteral("08_incetare.txt"),
                                 QStringLiteral("09_alte_clauze.txt")}));
}

void TstModelArendare::everyClauseHasTitleAndBody()
{
    for (const Clause &clause : ClauseLibrary::load(QStringLiteral(MAGIC_TEMPLATES_DIR))) {
        QVERIFY2(!clause.title.isEmpty(), qPrintable(clause.sourceFile));
        QVERIFY2(!clause.body.isEmpty(), qPrintable(clause.sourceFile));
    }
}

void TstModelArendare::chaptersAndArticlesAreComplete()
{
    const QString text = loadModel().text();
    // Nouă capitole, de la CAPITOLUL I la CAPITOLUL IX, și douăsprezece articole.
    QCOMPARE(text.count(QStringLiteral("## CAPITOLUL ")), 9);
    const QRegularExpression article(QStringLiteral(R"((?m)^Art\. \d+\.)"));
    QCOMPARE(text.count(article), 12);
}

void TstModelArendare::lettersAndNumbersAreWritten()
{
    const QString text = loadModel().text();
    // Articolul 7 are cinci puncte, articolul 8 are opt. Părțile din articolul 2 și parcela din articolul 3
    // sunt numerotate cu 1., 2. și apoi 1., 2., 3. în contract.
    const QRegularExpression letterItem(QStringLiteral(R"((?m)^- )"));
    const QRegularExpression numberItem(QStringLiteral(R"((?m)^# )"));
    QCOMPARE(text.count(letterItem), 13);
    QCOMPARE(text.count(numberItem), 3);
}

void TstModelArendare::variablesAreTheExpectedOnes()
{
    const Template tpl = loadModel();
    // Blocul parcelelor se desface mai întâi, ca să nu apară câmpurile lui printre variabile.
    const QString expanded = TemplateEngine::expandBlock(tpl.text(), QStringLiteral("PARCELE"), parcelFields(), {});
    QStringList variables = TemplateEngine::extractVariables(expanded);
    variables.sort();
    QCOMPARE(variables.size(), 24);
    QCOMPARE(variables, expectedVariables());
}

void TstModelArendare::parcelBlockIsWrittenOnce()
{
    const QString text = loadModel().text();
    QCOMPARE(text.count(QStringLiteral("{{#PARCELE}}")), 1);
    QCOMPARE(text.count(QStringLiteral("{{/PARCELE}}")), 1);
}

void TstModelArendare::noBracketPlaceholdersAreLeft()
{
    // Modelul vechi folosea [NUME]. În șablon, variabilele sunt {{NUME}}.
    const QString text = loadModel().text();
    QVERIFY(!text.contains(QLatin1Char('[')));
    QVERIFY(!text.contains(QLatin1Char(']')));
}

void TstModelArendare::filledContractHasNoVariablesLeft()
{
    Party arendator(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    arendator.setValue(QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu"));
    arendator.setValue(QStringLiteral("LOCALITATE"), QStringLiteral("Localitatea A"));
    arendator.setValue(QStringLiteral("JUDET"), QStringLiteral("Județul B"));
    arendator.setValue(QStringLiteral("CI_SERIE"), QStringLiteral("XX"));
    arendator.setValue(QStringLiteral("CI_NR"), QStringLiteral("123456"));
    arendator.setValue(QStringLiteral("CI_ELIBERAT"), QStringLiteral("SPCLEP A"));
    arendator.setValue(QStringLiteral("CI_DATA"), QStringLiteral("01.02.2015"));
    arendator.setValue(QStringLiteral("CNP"), QStringLiteral("1800101000000"));
    arendator.setActs({ActRow{QStringLiteral("Contract de vânzare-cumpărare"), QStringLiteral("12"),
                              QStringLiteral("03.04.2010")}});
    ParcelRow parcela;
    parcela.tarla = QStringLiteral("12");
    parcela.parcela = QStringLiteral("45");
    parcela.suprafata = 2.5;
    parcela.vecinNord = QStringLiteral("drum");
    parcela.vecinSud = QStringLiteral("canal");
    parcela.vecinEst = QStringLiteral("parcela 2");
    parcela.vecinVest = QStringLiteral("parcela 4");
    arendator.setParcels({parcela});

    Party arendas(QStringLiteral("Firma"), PartyKind::Companie);
    arendas.setValue(QStringLiteral("NUME_ASOCIATIE"), QStringLiteral("Firma SRL"));
    arendas.setValue(QStringLiteral("ADRESA_ASOCIATIE"), QStringLiteral("Strada C, nr. 1"));
    arendas.setValue(QStringLiteral("CUI"), QStringLiteral("12345678"));
    arendas.setValue(QStringLiteral("NUMAR_REG_COM"), QStringLiteral("J00/1/2010"));
    arendas.setValue(QStringLiteral("NUME_REPREZENTANT"), QStringLiteral("Maria Ionescu"));

    Template tpl = loadModel();
    const int index = tpl.createContract(QStringLiteral("Contract test"), &arendator, &arendas);
    const QList<QPair<QString, QString>> contractValues = {
        {QStringLiteral("NR_CONTRACT"), QStringLiteral("7")},
        {QStringLiteral("DATA_CONTRACT"), QStringLiteral("10.05.2026")},
        {QStringLiteral("NR_INREG"), QStringLiteral("55")},
        {QStringLiteral("DATA_INREG"), QStringLiteral("11.05.2026")},
        {QStringLiteral("COMUNA"), QStringLiteral("Comuna test")},
        {QStringLiteral("JUDET_COMUNA"), QStringLiteral("Județul test")},
        {QStringLiteral("DATA_INCEPUT"), QStringLiteral("01.06.2026")},
        {QStringLiteral("DURATA"), QStringLiteral("10")},
    };
    for (const auto &[name, value] : contractValues) {
        QVERIFY(tpl.setContractValue(index, name, value));
    }

    const Contract &contract = tpl.contracts().at(index);
    QVERIFY2(contract.missingVariables().isEmpty(), qPrintable(contract.missingVariables().join(QLatin1Char(' '))));
    const QString rendered = contract.render();
    QVERIFY(!rendered.contains(QStringLiteral("{{")));
    QVERIFY(rendered.contains(QStringLiteral("CONTRACT DE ARENDARE Nr. 7")));
    QVERIFY(rendered.contains(QStringLiteral("# Terenul în suprafață de 2,50 ha")));
    QVERIFY(rendered.contains(QStringLiteral("suprafața de 2,50 ha teren arabil")));
    QVERIFY(rendered.contains(QStringLiteral("01.06.2026 și până la data de 01.06.2036")));
    QVERIFY(rendered.contains(QStringLiteral("conform Contract de vânzare-cumpărare nr. 12 / 03.04.2010")));
}

QTEST_MAIN(TstModelArendare)
#include "tst_modelarendare.moc"
