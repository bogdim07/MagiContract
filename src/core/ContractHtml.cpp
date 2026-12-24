#include "ContractHtml.h"

#include "Contract.h"
#include "TemplateEngine.h"

#include <QChar>
#include <QRegularExpression>
#include <QString>

namespace {

// Stilul documentului. Qt citește un subset de CSS: font, dimensiune, centrare și spațiere merg.
// Justificarea nu merge din CSS, deci paragrafele o primesc prin atributul align (vezi bodyHtml).
// Marginile paginii nu sunt aici, ci în PdfExporter, fiindcă țin de foaia de hârtie.
const QString kStyle = QStringLiteral(
    "body { font-family: 'Liberation Serif', 'DejaVu Serif', serif; font-size: 11pt; }"
    "h1 { text-align: center; font-size: 16pt; font-weight: bold; margin-bottom: 18pt; }"
    "h2 { text-align: center; font-size: 11pt; font-weight: bold; margin-top: 14pt; margin-bottom: 4pt; }"
    "p { margin-top: 0pt; margin-bottom: 6pt; }");

// Blocul de semnături: două coloane, fiecare cu o linie de semnătură. Spațiul de deasupra
// se face cu două rânduri goale, fiindcă Qt nu aplică marginea de sus pe tabel.
QString signaturesHtml()
{
    return QStringLiteral(
        "<p>&nbsp;</p><p>&nbsp;</p>"
        "<table width=\"100%\"><tr>"
        "<td width=\"50%\" align=\"center\">Prima parte<br><br>______________________________</td>"
        "<td width=\"50%\" align=\"center\">A doua parte<br><br>______________________________</td>"
        "</tr></table>");
}

// Într-un nume lung de variabilă, rândul se poate rupe după fiecare „_". Caracterul de lățime zero
// U+200B marchează locul de rupere și nu se vede. Așa, bucata de sus a numelui umple spațiul gol de pe
// rândul de sus, iar restul merge pe rândul următor.
QString allowBreaksInVariables(const QString &escapedText)
{
    QString result;
    qsizetype copiedUpTo = 0;
    QRegularExpressionMatchIterator it = TemplateEngine::variablePattern().globalMatch(escapedText);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        result += escapedText.mid(copiedUpTo, match.capturedStart() - copiedUpTo);
        QString variable = match.captured(0);
        variable.replace(QLatin1Char('_'), QStringLiteral("_\u200B"));
        result += variable;
        copiedUpTo = match.capturedEnd();
    }
    result += escapedText.mid(copiedUpTo);
    return result;
}

// Textul împărțit în blocuri, despărțite de rânduri goale. Primul rând al fiecărui bloc
// este titlul clauzei, iar restul rândurilor sunt paragrafe.
QString bodyHtml(const QString &body)
{
    QString html;
    bool expectTitle = true;
    for (const QString &rawLine : body.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            expectTitle = true;
        } else if (expectTitle) {
            html += QStringLiteral("<h2>%1</h2>").arg(allowBreaksInVariables(ContractHtml::escape(line)));
            expectTitle = false;
        } else {
            html += QStringLiteral("<p align=\"justify\">%1</p>").arg(allowBreaksInVariables(ContractHtml::escape(line)));
        }
    }
    return html;
}

} // namespace

QString ContractHtml::build(const Contract &contract)
{
    // render() pune valorile în text. Textul rezultat se scapă pe rând, în bodyHtml.
    return QStringLiteral("<html><head><meta charset=\"utf-8\"><style>%1</style></head><body>"
                          "<h1>%2</h1>%3%4</body></html>")
        .arg(kStyle, escape(contract.title()), bodyHtml(contract.render()), signaturesHtml());
}

QString ContractHtml::escape(const QString &text)
{
    QString result = text;
    // & trebuie înlocuit primul, altfel ar strica înlocuirile de după el.
    result.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
    result.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
    result.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
    result.replace(QLatin1Char('"'), QStringLiteral("&quot;"));
    return result;
}
