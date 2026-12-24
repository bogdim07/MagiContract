#ifndef PARTYFILE_H
#define PARTYFILE_H

#include <QList>
#include <QString>

class Party;

// Fișierul .db al unei părți: datele ei, parcelele și actele. Un fișier, o parte.
// Scrierea e într-o singură tranzacție: dacă apare o eroare, fișierul rămâne cum era.
class PartyFile
{
public:
    // Ce afișăm în listă, citit din fișierul părții.
    struct Info
    {
        QString path;
        QString name;
        QString kind;  // „persoana” sau „companie”
    };

    // Salvează partea. Creează fișierul și tabelele, dacă lipsesc.
    static bool save(const QString &path, const Party &party, QString *error = nullptr);
    // Citește partea din fișier. Nu creează fișiere: dacă fișierul nu există, întoarce false.
    static bool load(const QString &path, Party *party, QString *error = nullptr);
    // Părțile din folder, sortate după nume. Sar peste fișierele care nu sunt părți.
    static QList<Info> listFolder(const QString &folder);
    // Un cale nouă, în folder, pentru o parte cu numele dat. Nu suprascrie un fișier existent.
    static QString newPathFor(const QString &folder, const QString &name);
    // Numele fișierului din numele părții: „Ion Popescu” devine „ion_popescu”, fără diacritice.
    static QString fileNameFor(const QString &name);
};

#endif // PARTYFILE_H
