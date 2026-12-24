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
    // extractVariables
    void findsVariablesOnceInOrder();
    void findsAdjacentVariables();
    void acceptsDigitsAndUnderscores();
    void ignoresUnclosedTags();
    void ignoresSpacesAndLowerCase();
    void ignoresNamesStartingWithDigitOrEmpty();
    void ignoresNonAsciiNames();
    void outerBracesStayAsText();
    void emptyOrPlainTextHasNoVariables();

    // render
    void replacesAllOccurrences();
    void valueWithTagIsNotReplacedAgain();
    void emptyOrMissingValueKeepsTag();
    void replacesDiacriticsInValues();
    void unclosedTagStaysText();
    void textWithoutVariablesIsUnchanged();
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

void TstTemplateEngine::replacesAllOccurrences()
{
    const QMap<QString, QString> values{{QStringLiteral("NUME"), QStringLiteral("Ion")}};
    QCOMPARE(TemplateEngine::render(QStringLiteral("{{NUME}} si {{NUME}}"), values),
             QStringLiteral("Ion si Ion"));
}

void TstTemplateEngine::valueWithTagIsNotReplacedAgain()
{
    // Valoarea lui A conține {{B}}. Nu trebuie înlocuit din nou, deci rămâne literal.
    const QMap<QString, QString> values{{QStringLiteral("A"), QStringLiteral("{{B}}")},
                                        {QStringLiteral("B"), QStringLiteral("x")}};
    QCOMPARE(TemplateEngine::render(QStringLiteral("{{A}} {{B}}"), values),
             QStringLiteral("{{B}} x"));
}

void TstTemplateEngine::emptyOrMissingValueKeepsTag()
{
    // A are valoare goală, B lipsește din dicționar. Ambele rămân ca etichete.
    const QMap<QString, QString> values{{QStringLiteral("A"), QString()}};
    QCOMPARE(TemplateEngine::render(QStringLiteral("{{A}} {{B}}"), values),
             QStringLiteral("{{A}} {{B}}"));
}

void TstTemplateEngine::replacesDiacriticsInValues()
{
    const QMap<QString, QString> values{{QStringLiteral("NUME"), QString::fromUtf8("Ștefan Țăran")}};
    QCOMPARE(TemplateEngine::render(QString::fromUtf8("Domnul {{NUME}}, ăâîșț"), values),
             QString::fromUtf8("Domnul Ștefan Țăran, ăâîșț"));
}

void TstTemplateEngine::unclosedTagStaysText()
{
    // Primul {{NUME fără închidere rămâne text. Al doilea {{NUME}} se înlocuiește.
    const QMap<QString, QString> values{{QStringLiteral("NUME"), QStringLiteral("Ion")}};
    QCOMPARE(TemplateEngine::render(QStringLiteral("{{NUME fara inchidere {{NUME}}"), values),
             QStringLiteral("{{NUME fara inchidere Ion"));
}

void TstTemplateEngine::textWithoutVariablesIsUnchanged()
{
    const QMap<QString, QString> values{{QStringLiteral("NUME"), QStringLiteral("Ion")}};
    QCOMPARE(TemplateEngine::render(QStringLiteral("Fara variabile {{ nume }}"), values),
             QStringLiteral("Fara variabile {{ nume }}"));
    QCOMPARE(TemplateEngine::render(QString(), values), QString());
}

QTEST_APPLESS_MAIN(TstTemplateEngine)
#include "tst_templateengine.moc"
