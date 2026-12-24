#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <QString>

// Rezultatul unei operații cu fișierul. Interfața alege mesajul pentru utilizator.
enum class FileStatus
{
    Ok,          // operația a reușit
    CannotRead,  // fișierul lipsește sau nu poate fi citit
    CannotWrite, // fișierul nu poate fi scris (folder inexistent sau fără permisiune)
    NotUtf8      // conținutul nu este UTF-8 valid
};

// Citirea și scrierea fișierelor text. Aici sunt regulile de codificare:
// fișierul trebuie să fie UTF-8, \r\n devine \n, iar la scriere se folosește UTF-8.
class TextFile
{
public:
    // Citește fișierul în text. La eroare, textul nu se modifică.
    static FileStatus read(const QString &path, QString *text);

    // Scrie textul în fișier, în UTF-8.
    static FileStatus write(const QString &path, const QString &text);
};

#endif // TEXTFILE_H
