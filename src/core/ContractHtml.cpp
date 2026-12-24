#include "ContractHtml.h"

#include "Contract.h"

#include <QChar>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace {

// Stilul documentului. Qt citește un subset de CSS: fontul, dimensiunea și spațierea merg.
// Justificarea nu merge din CSS, deci paragrafele o primesc prin atributul align.
// Marginile paginii nu sunt aici, ci în PdfExporter, fiindcă țin de foaia de hârtie.
const QString kStyle = QStringLiteral(
    "body { font-family: 'Times New Roman', 'Liberation Serif', serif; font-size: 10pt; }"
    "p { margin-top: 0pt; margin-bottom: 4pt; }"
    "h2 { font-size: 10pt; font-weight: bold; text-align: left; margin-top: 10pt; margin-bottom: 4pt; }");

// Textul unui rând, scapat, cu **...** îngroșat.
QString inlineHtml(const QString &text)
{
    static const QRegularExpression boldPattern(QStringLiteral(R"(\*\*(.+?)\*\*)"));
    QString html = ContractHtml::escape(text);
    html.replace(boldPattern, QStringLiteral("<b>\\1</b>"));
    return html;
}

QString headingHtml(const QString &text)
{
    // <h2> îi spune PdfExporter că e titlu, ca să nu rămână singur la baza unei pagini.
    return QStringLiteral("<h2>%1</h2>").arg(inlineHtml(text));
}

QString paragraphHtml(const QString &text)
{
    return QStringLiteral("<p align=\"justify\">%1</p>").arg(inlineHtml(text));
}

// Un element de listă: eticheta (a), 1.) într-o coloană îngustă, textul în alta. Rândurile următoare
// ale elementului se aliniază sub text, nu sub etichetă.
QString itemHtml(const QString &label, const QString &text)
{
    return QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" border=\"0\"><tr>"
                          "<td width=\"7%\" valign=\"top\">%1</td>"
                          "<td valign=\"top\"><p align=\"justify\">%2</p></td>"
                          "</tr></table>")
        .arg(label, inlineHtml(text));
}

// Un rând „| A | B |” devine un tabel cu o coloană pe fiecare celulă, centrate.
QString tableRowHtml(const QString &line)
{
    QStringList cells;
    for (const QString &cell : line.split(QLatin1Char('|'))) {
        const QString trimmed = cell.trimmed();
        if (!trimmed.isEmpty()) {
            cells.append(trimmed);
        }
    }
    if (cells.isEmpty()) {
        return QString();
    }
    const int width = 100 / cells.size();
    QString html = QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>");
    for (const QString &cell : cells) {
        html += QStringLiteral("<td width=\"%1%\" align=\"center\">%2</td>").arg(width).arg(inlineHtml(cell));
    }
    html += QStringLiteral("</tr></table>");
    return html;
}

// Textul contractului, rând cu rând, după marcaje. Un rând care nu e element de listă
// închide lista de dinainte, deci literele și numerele încep de la capăt.
QString bodyHtml(const QString &body)
{
    QString html;
    QChar listKind;   // '-' pentru litere, '#' pentru numere, nul dacă nu suntem într-o listă
    int position = 0; // câte elemente are lista curentă
    for (const QString &rawLine : body.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.startsWith(QLatin1String("- ")) || line.startsWith(QLatin1String("# "))) {
            const QChar kind = line.at(0);
            if (kind != listKind) {
                listKind = kind;
                position = 0;
            }
            const QString label = kind == QLatin1Char('-')
                ? QString(QChar(static_cast<char16_t>('a' + position))) + QLatin1Char(')')
                : QString::number(position + 1) + QLatin1Char('.');
            html += itemHtml(label, line.mid(2));
            ++position;
            continue;
        }
        listKind = QChar();
        position = 0;
        if (line.isEmpty()) {
            html += QStringLiteral("<p>&nbsp;</p>");
        } else if (line.startsWith(QLatin1String("## "))) {
            html += headingHtml(line.mid(3));
        } else if (line.startsWith(QLatin1Char('|'))) {
            html += tableRowHtml(line);
        } else {
            html += paragraphHtml(line);
        }
    }
    return html;
}

} // namespace

QString ContractHtml::build(const Contract &contract)
{
    // Valorile sunt puse în text, iar câmpurile goale devin puncte, ca să fie completate de mână.
    return QStringLiteral("<html><head><meta charset=\"utf-8\"><style>%1</style></head><body>%2</body></html>")
        .arg(kStyle, bodyHtml(contract.render(true)));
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
