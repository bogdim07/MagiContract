#include "TemplateEngine.h"

#include <QChar>
#include <QRegularExpression>

// Modelul unei variabile: {{, apoi un nume care începe cu literă mare și continuă cu litere
// mari, cifre sau _, apoi }}. Fără spații între acolade.
// Textul {{NUME fără }} nu se potrivește, deci rămâne text obișnuit.
// Modelul e într-o singură funcție, ca extractVariables și render să folosească aceeași regulă.
QRegularExpression TemplateEngine::variablePattern()
{
    static const QRegularExpression pattern(QStringLiteral(R"(\{\{([A-Z][A-Z0-9_]*)\}\})"));
    return pattern;
}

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

QString TemplateEngine::render(const QString &text, const QMap<QString, QString> &values, bool blankForEmpty)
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
        if (!value.isEmpty()) {
            result += value;
        } else if (blankForEmpty) {
            result += blankPlaceholder();
        } else {
            result += match.captured(0); // fără valoare: rămâne {{NUME}}
        }
        copiedUpTo = match.capturedEnd();
    }
    // Copiem restul textului, de după ultima variabilă.
    result += text.mid(copiedUpTo);
    return result;
}

QString TemplateEngine::blankPlaceholder()
{
    // Douăsprezece puncte de suspensie: destul de lungi cât să se completeze de mână.
    return QString(12, QChar(0x2026));
}

QString TemplateEngine::expandBlock(const QString &text, const QString &block, const QStringList &keys,
                                    const QList<QMap<QString, QString>> &rows)
{
    const QString opening = QStringLiteral("{{#%1}}").arg(block);
    const QString closing = QStringLiteral("{{/%1}}").arg(block);
    const QStringList lines = text.split(QLatin1Char('\n'));

    // Marcajele trebuie să fie singure pe rând. Luăm primul bloc închis după deschidere.
    qsizetype start = -1;
    qsizetype end = -1;
    for (qsizetype i = 0; i < lines.size() && end < 0; ++i) {
        const QString line = lines.at(i).trimmed();
        if (start < 0 && line == opening) {
            start = i;
        } else if (start >= 0 && line == closing) {
            end = i;
        }
    }
    if (start < 0 || end < 0) {
        return text; // fără bloc, textul rămâne cum e
    }

    const QStringList blockLines = lines.mid(start + 1, end - start - 1);
    QStringList result = lines.mid(0, start);
    auto appendRow = [&](const QMap<QString, QString> &row) {
        for (const QString &templateLine : blockLines) {
            QString filled = templateLine;
            for (const QString &key : keys) {
                const QString value = row.value(key);
                filled.replace(QStringLiteral("{{%1}}").arg(key),
                               value.isEmpty() ? blankPlaceholder() : value);
            }
            result.append(filled);
        }
    };
    if (rows.isEmpty()) {
        appendRow(QMap<QString, QString>()); // fără rânduri: punctele apar o singură dată
    } else {
        for (const QMap<QString, QString> &row : rows) {
            appendRow(row);
        }
    }
    result += lines.mid(end + 1);
    return result.join(QLatin1Char('\n'));
}
