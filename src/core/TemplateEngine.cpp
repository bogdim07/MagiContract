#include "TemplateEngine.h"

#include <QRegularExpression>

namespace {

// Modelul unei variabile: {{, apoi un nume care începe cu literă mare și continuă cu litere
// mari, cifre sau _, apoi }}. Fără spații între acolade.
// Textul {{NUME fără }} nu se potrivește, deci rămâne text obișnuit.
// Modelul e într-o singură funcție, ca extractVariables și render să folosească aceeași regulă.
const QRegularExpression &variablePattern()
{
    static const QRegularExpression pattern(QStringLiteral(R"(\{\{([A-Z][A-Z0-9_]*)\}\})"));
    return pattern;
}

} // namespace

QStringList TemplateEngine::extractVariables(const QString &text)
{
    QStringList variables;

    // globalMatch găsește pe rând toate potrivirile din text.
    QRegularExpressionMatchIterator it = variablePattern().globalMatch(text);
    while (it.hasNext()) {
        // captured(1) este numele dintre acolade, fără {{ și }}.
        const QString name = it.next().captured(1);

        // Eliminăm duplicatele: adăugăm numele doar dacă nu e deja în listă.
        if (!variables.contains(name)) {
            variables.append(name);
        }
    }

    return variables;
}

QString TemplateEngine::render(const QString &text, const QMap<QString, QString> &values)
{
    QString result;
    qsizetype copiedUpTo = 0; // până unde am copiat deja textul original

    QRegularExpressionMatchIterator it = variablePattern().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();

        // Copiem neschimbat textul dintre variabila precedentă și cea curentă.
        result += text.mid(copiedUpTo, match.capturedStart() - copiedUpTo);

        // values.value() întoarce un șir gol dacă cheia lipsește.
        const QString value = values.value(match.captured(1));
        if (value.isEmpty()) {
            result += match.captured(0); // fără valoare: rămâne {{NUME}}
        } else {
            result += value;
        }

        copiedUpTo = match.capturedEnd();
    }

    // Copiem restul textului, de după ultima variabilă.
    result += text.mid(copiedUpTo);
    return result;
}
