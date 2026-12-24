#include "core/TemplateEngine.h"

#include <QString>
#include <QStringList>
#include <QTest>

// Ajutor: primește textul ca șir UTF-8 și întoarce variabilele găsite în el.
static QStringList variablesIn(const char *text)
{
    return TemplateEngine::extractVariables(QString::fromUtf8(text));
}

class TstTemplateEngine : public QObject
{
    Q_OBJECT

private slots:
    void findsVariablesOnceInOrder();
    void findsAdjacentVariables();
    void acceptsDigitsAndUnderscores();
    void ignoresUnclosedTags();
    void ignoresSpacesAndLowerCase();
    void ignoresNamesStartingWithDigitOrEmpty();
    void ignoresNonAsciiNames();
    void outerBracesStayAsText();
    void emptyOrPlainTextHasNoVariables();
};

void TstTemplateEngine::findsVariablesOnceInOrder()
{
    const QStringList expected{QStringLiteral("NUME_CLIENT"), QStringLiteral("DATA")};
    QCOMPARE(variablesIn("Contract {{NUME_CLIENT}} si {{NUME_CLIENT}}, data {{DATA}}."), expected);
}

void TstTemplateEngine::findsAdjacentVariables()
{
    const QStringList expected{QStringLiteral("A"), QStringLiteral("B")};
    QCOMPARE(variablesIn("{{A}}{{B}}"), expected);
}

void TstTemplateEngine::acceptsDigitsAndUnderscores()
{
    const QStringList expected{QStringLiteral("A1_B2")};
    QCOMPARE(variablesIn("{{A1_B2}}"), expected);
}

void TstTemplateEngine::ignoresUnclosedTags()
{
    QCOMPARE(variablesIn("{{NUME"), QStringList());
    QCOMPARE(variablesIn("text {{NUME_CLIENT}"), QStringList());
}

void TstTemplateEngine::ignoresSpacesAndLowerCase()
{
    QCOMPARE(variablesIn("{{ NUME }}"), QStringList());
    QCOMPARE(variablesIn("{{nume}}"), QStringList());
}

void TstTemplateEngine::ignoresNamesStartingWithDigitOrEmpty()
{
    QCOMPARE(variablesIn("{{1ABC}}"), QStringList());
    QCOMPARE(variablesIn("{{}}"), QStringList());
}

void TstTemplateEngine::ignoresNonAsciiNames()
{
    QCOMPARE(variablesIn("{{ȘTIINȚĂ}}"), QStringList());
}

void TstTemplateEngine::outerBracesStayAsText()
{
    // Acoladele de afară rămân text. Între ele, {{NUME}} este o variabilă validă.
    const QStringList expected{QStringLiteral("NUME")};
    QCOMPARE(variablesIn("{{{NUME}}}"), expected);
}

void TstTemplateEngine::emptyOrPlainTextHasNoVariables()
{
    QCOMPARE(variablesIn(""), QStringList());
    QCOMPARE(variablesIn("Fara nicio variabila"), QStringList());
}

QTEST_APPLESS_MAIN(TstTemplateEngine)
#include "tst_templateengine.moc"
