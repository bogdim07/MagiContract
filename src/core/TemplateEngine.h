#ifndef TEMPLATEENGINE_H
#define TEMPLATEENGINE_H

#include <QStringList>

// Logica șabloanelor. Nu depinde de nicio fereastră, deci poate fi testată fără interfață.
class TemplateEngine
{
public:
    // Întoarce numele variabilelor din text, de forma {{NUME_VARIABILA}}.
    // Fiecare nume apare o singură dată, în ordinea primei apariții în text.
    static QStringList extractVariables(const QString &text);
};

#endif // TEMPLATEENGINE_H
