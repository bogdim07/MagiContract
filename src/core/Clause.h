#ifndef CLAUSE_H
#define CLAUSE_H

#include <QString>

// O clauză din biblioteca templates/: un fișier .txt, cu titlul pe prima linie.
struct Clause
{
    QString title;       // prima linie a fișierului
    QString body;        // restul fișierului, fără spațiile și rândurile goale de la început și sfârșit
    QString sourceFile;  // numele fișierului, de exemplu 01_parti.txt
};

#endif // CLAUSE_H
