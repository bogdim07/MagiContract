#ifndef TEMPLATEENGINE_H
#define TEMPLATEENGINE_H

#include <QList>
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
    // Cu blankForEmpty, în locul lor apare o linie de puncte, cum se vede în PDF.
    // Înlocuirea se face într-o singură trecere: valorile inserate nu sunt scanate din nou.
    static QString render(const QString &text, const QMap<QString, QString> &values, bool blankForEmpty = false);

    // Modelul unei variabile, {{NUME}}. Îl folosește și evidențierea din editor, deci regula e una singură.
    static QRegularExpression variablePattern();

    // Punctele care țin locul unui câmp gol, ca să-l poată completa cineva de mână.
    static QString blankPlaceholder();

    // Blocul {{#NUME}} ... {{/NUME}} (fiecare marcaj pe un rând separat) se repetă pentru fiecare rând.
    // keys sunt câmpurile unui rând. Fiecare {{CHEIE}} din bloc ia valoarea rândului, iar un câmp gol
    // devine puncte. Fără niciun rând, blocul apare o singură dată, cu puncte în locul câmpurilor.
    static QString expandBlock(const QString &text, const QString &block, const QStringList &keys,
                               const QList<QMap<QString, QString>> &rows);
};

#endif // TEMPLATEENGINE_H
