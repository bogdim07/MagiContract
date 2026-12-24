#include "TemplateEngine.h"

#include <QRegularExpression>

QStringList TemplateEngine::extractVariables(const QString &text)
{
    // Modelul căutat: {{, apoi un nume care începe cu literă mare și continuă cu litere
    // mari, cifre sau underscore, apoi }}. Fără spații între acolade.
    // Textul {{NUME fără }} nu se potrivește, deci rămâne text obișnuit.
    static const QRegularExpression pattern(
        QStringLiteral(R"(\{\{([A-Z][A-Z0-9_]*)\}\})"));

    QStringList variables;

    // globalMatch găsește pe rând toate potrivirile din text.
    QRegularExpressionMatchIterator it = pattern.globalMatch(text);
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
