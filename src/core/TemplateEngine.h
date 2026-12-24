#ifndef TEMPLATEENGINE_H
#define TEMPLATEENGINE_H

#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

// Logica șabloanelor. Nu depinde de nicio fereastră, deci poate fi testată fără interfață.
class TemplateEngine
{
public:
    // Întoarce numele variabilelor din text, de forma {{NUME_VARIABILA}}.
    // Fiecare nume apare o singură dată, în ordinea primei apariții în text.
    static QStringList extractVariables(const QString &text);

    // Înlocuiește fiecare {{NUME}} cu valoarea din values.
    // Variabilele fără valoare (lipsă sau goală) rămân în text, ca să se vadă ce lipsește.
    // Înlocuirea se face într-o singură trecere: valorile inserate nu sunt scanate din nou.
    static QString render(const QString &text, const QMap<QString, QString> &values);

    // Modelul unei variabile, {{NUME}}. Îl folosește și evidențierea din editor, deci regula e una singură.
    static QRegularExpression variablePattern();
};

#endif // TEMPLATEENGINE_H
