#ifndef CLAUSELIBRARY_H
#define CLAUSELIBRARY_H

#include "Clause.h"

#include <QList>
#include <QString>

// Biblioteca de clauze: fiecare fișier .txt dintr-un folder este o clauză.
class ClauseLibrary
{
public:
    // Întoarce clauzele în ordinea numelor de fișier. Sar peste fișierele care nu sunt .txt,
    // nu pot fi citite, nu sunt UTF-8 sau nu au titlu.
    static QList<Clause> load(const QString &folderPath);

    // Împarte textul unui fișier: prima linie este titlul, restul este corpul.
    // Întoarce false dacă textul nu are titlu.
    static bool parse(const QString &text, Clause *clause);
};

#endif // CLAUSELIBRARY_H
