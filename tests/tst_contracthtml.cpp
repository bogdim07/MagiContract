#include "core/Contract.h"
#include "core/ContractHtml.h"

#include <QTest>

// Testele documentului HTML al contractului. Nu au nevoie de fereastră, deci rulează fără ecran.
class TstContractHtml : public QObject
{
    Q_OBJECT

private slots:
    void escapeProtectsHtmlCharacters();
    void titleIsEscapedAndUsedAsHeading();
    void valuesReplaceVariablesAndAreEscaped();
    void missingVariablesStayInText();
    void clauseTitlesBecomeHeadings();
    void diacriticsAreKept();
    void signatureBlockIsAlwaysThere();
    void emptyBodyStillMakesADocument();
    void longVariablesCanBreakAfterUnderscore();
};

void TstContractHtml::escapeProtectsHtmlCharacters()
{
    QCOMPARE(ContractHtml::escape(QStringLiteral("a < b & \"c\" > d")),
             QStringLiteral("a &lt; b &amp; &quot;c&quot; &gt; d"));
}

void TstContractHtml::titleIsEscapedAndUsedAsHeading()
{
    const Contract contract(QStringLiteral("Arendă & <test>"), QStringLiteral("Text"));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<h1>Arendă &amp; &lt;test&gt;</h1>")));
}

void TstContractHtml::valuesReplaceVariablesAndAreEscaped()
{
    Contract contract(QStringLiteral("T"), QStringLiteral("Nume: {{NUME}}, adresa {{ADRESA}}"));
    contract.setValue(QStringLiteral("NUME"), QStringLiteral("Ion Popescu"));
    contract.setValue(QStringLiteral("ADRESA"), QStringLiteral("Strada A & B <nr. 3>"));

    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("Nume: Ion Popescu, adresa Strada A &amp; B &lt;nr. 3&gt;")));
    QVERIFY(!html.contains(QStringLiteral("{{NUME}}")));
}

void TstContractHtml::missingVariablesStayInText()
{
    Contract contract(QStringLiteral("T"), QStringLiteral("Suprafața {{SUPRAFATA}} hectare."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("Suprafața {{SUPRAFATA}} hectare.")));
}

void TstContractHtml::clauseTitlesBecomeHeadings()
{
    const Contract contract(QStringLiteral("T"),
                            QStringLiteral("Părțile contractante\nArendatorul este X.\n\n"
                                           "Obiectul arendării\nTerenul este Y."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<h2>Părțile contractante</h2>")));
    QVERIFY(html.contains(QStringLiteral("<p align=\"justify\">Arendatorul este X.</p>")));
    QVERIFY(html.contains(QStringLiteral("<h2>Obiectul arendării</h2>")));
    QVERIFY(html.contains(QStringLiteral("<p align=\"justify\">Terenul este Y.</p>")));
}

void TstContractHtml::diacriticsAreKept()
{
    // Diacriticele românești, cu sedilă și virgulă dedesubt, trebuie să ajungă neschimbate în HTML.
    const QString text = QString::fromUtf8("ARENDAȘUL plătește ȚARA ăîâ");
    const Contract contract(QStringLiteral("T"), text);
    QVERIFY(ContractHtml::build(contract).contains(text));
}

void TstContractHtml::signatureBlockIsAlwaysThere()
{
    const Contract contract(QStringLiteral("T"), QStringLiteral("Text"));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("Prima parte")));
    QVERIFY(html.contains(QStringLiteral("A doua parte")));
}

void TstContractHtml::emptyBodyStillMakesADocument()
{
    const Contract contract(QStringLiteral("Gol"), QString());
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QStringLiteral("<h1>Gol</h1>")));
    QVERIFY(html.contains(QStringLiteral("A doua parte")));
    // Fără text, nu există paragrafe de text. Spațiul dinaintea semnăturilor e făcut cu <p>&nbsp;</p>.
    QVERIFY(!html.contains(QStringLiteral("<p align=\"justify\">")));
}

void TstContractHtml::longVariablesCanBreakAfterUnderscore()
{
    // Rândul poate fi rupt după „_" în numele variabilei, ca bucata de sus să umple spațiul gol.
    const Contract contract(QStringLiteral("T"), QStringLiteral("Clauza\nAdresa {{ADRESA_ARENDAS}}."));
    const QString html = ContractHtml::build(contract);
    QVERIFY(html.contains(QString::fromUtf8("<p align=\"justify\">Adresa {{ADRESA_\u200BARENDAS}}.</p>")));
}

QTEST_GUILESS_MAIN(TstContractHtml)
#include "tst_contracthtml.moc"
