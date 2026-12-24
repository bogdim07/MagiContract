#include "core/Contract.h"
#include "core/ContractHtml.h"
#include "core/TemplateEngine.h"

#include <QTest>

class TstContractHtml : public QObject
{
    Q_OBJECT
private slots:
    void escapeProtectsHtmlCharacters();
    void valuesReplaceVariablesAndAreEscaped();
    void missingVariablesBecomeBlanks();
    void titleIsNotPrinted();
    void headingsAreBoldAndLeftAligned();
    void boldMarkersBecomeBold();
    void lettersRestartAfterAnotherLine();
    void numbersRestartAfterAnotherLine();
    void signatureRowBecomesTable();
    void diacriticsAreKept();
    void emptyBodyStillMakesADocument();
};

void TstContractHtml::escapeProtectsHtmlCharacters()
{
    QCOMPARE(ContractHtml::escape(QStringLiteral("a < b & \"c\" > d")),
             QStringLiteral("a &lt; b &amp; &quot;c&quot; &gt; d"));
}

void TstContractHtml::valuesReplaceVariablesAndAreEscaped()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("Nume: {{NUME}}, adresa {{ADRESA}}."));
    contract.setValue(QStringLiteral("NUME"), QStringLiteral("Ion Popescu"));
    contract.setValue(QStringLiteral("ADRESA"), QStringLiteral("Strada A & B <nr. 3>"));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<p align=\"justify\">Nume: Ion Popescu, adresa Strada A &amp; B &lt;nr. 3&gt;.</p>")));
    QVERIFY(!html.contains(QStringLiteral("{{NUME}}")));
}

void TstContractHtml::missingVariablesBecomeBlanks()
{
    const QString dots = TemplateEngine::blankPlaceholder();
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("Suprafața {{SUPRAFATA}} hectare."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("Suprafața %1 hectare.").arg(dots)));
    QVERIFY(!html.contains(QStringLiteral("{{SUPRAFATA}}")));
}

void TstContractHtml::titleIsNotPrinted()
{
    Contract contract(QStringLiteral("Titlu de dosar"), QStringLiteral("Text."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(!html.contains(QStringLiteral("Titlu de dosar")));
    QVERIFY(!html.contains(QStringLiteral("<h1>")));
    QVERIFY(!html.contains(QStringLiteral("<h2>")));
}

void TstContractHtml::headingsAreBoldAndLeftAligned()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("## CAPITOLUL I. PĂRȚILE\nArt. 1."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<h2>CAPITOLUL I. PĂRȚILE</h2>")));
    QVERIFY(!html.contains(QStringLiteral("text-align: center")));
    QVERIFY(html.contains(QStringLiteral("<p align=\"justify\">Art. 1.</p>")));
}

void TstContractHtml::boldMarkersBecomeBold()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("Text **important** și **alt** aici."));
    QVERIFY(ContractHtml::build(contract).contains(
        QStringLiteral("<p align=\"justify\">Text <b>important</b> și <b>alt</b> aici.</p>")));
}

void TstContractHtml::lettersRestartAfterAnotherLine()
{
    Contract contract(QStringLiteral("Contract 1"),
                      QStringLiteral("Art. 7.\n- primul\n- al doilea\nText liber.\n- din nou"));
    const QString html = ContractHtml::build(contract);
    // Fiecare element e un rând de tabel: eticheta în prima celulă, textul în a doua.
    QCOMPARE(html.count(QStringLiteral(">a)</td>")), 2);
    QCOMPARE(html.count(QStringLiteral(">b)</td>")), 1);
    QVERIFY(!html.contains(QStringLiteral(">c)</td>")));
    QVERIFY(html.contains(QStringLiteral(">primul</p>")));
    QVERIFY(html.contains(QStringLiteral(">din nou</p>")));
}

void TstContractHtml::numbersRestartAfterAnotherLine()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("# Terenul 1\n# Terenul 2\n\n# Terenul 3"));
    const QString html = ContractHtml::build(contract);
    QCOMPARE(html.count(QStringLiteral(">1.</td>")), 2);
    QCOMPARE(html.count(QStringLiteral(">2.</td>")), 1);
    QVERIFY(html.contains(QStringLiteral(">Terenul 3</p>")));
}

void TstContractHtml::signatureRowBecomesTable()
{
    Contract contract(QStringLiteral("Contract 1"), QStringLiteral("| ARENDATOR | ARENDAȘ |"));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<table")));
    QVERIFY(html.contains(QStringLiteral("<td width=\"50%\" align=\"center\">ARENDATOR</td>")));
    QVERIFY(html.contains(QStringLiteral("<td width=\"50%\" align=\"center\">ARENDAȘ</td>")));
    QVERIFY(!html.contains(QStringLiteral("Prima parte")));
}

void TstContractHtml::diacriticsAreKept()
{
    const QString text = QStringLiteral("Ș ț ă Â î");
    Contract contract(QStringLiteral("Contract 1"), text);
    QVERIFY(ContractHtml::build(contract).contains(text));
}

void TstContractHtml::emptyBodyStillMakesADocument()
{
    Contract contract(QStringLiteral("Gol"), QString());
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<body>")));
    QVERIFY(html.contains(QStringLiteral("</body>")));
    QVERIFY(!html.contains(QStringLiteral("<h1>")));
}

QTEST_MAIN(TstContractHtml)
#include "tst_contracthtml.moc"
