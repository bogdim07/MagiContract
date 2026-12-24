#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <QString>

// Rezultatul unei operații cu fișierul. Interfața alege mesajul pentru utilizator.
enum class FileStatus
{
    Ok,          // operația a reușit
    CannotRead,  // fișierul lipsește sau nu poate fi citit
    CannotWrite, // fișierul nu poate fi scris (folder inexistent sau fără permisiune)
    NotUtf8      // conținutul nu este UTF-8 valid, deci nu se deschide
};

// Un document text: ce scrie utilizatorul, fișierul asociat și dacă are modificări nesalvate.
// Nu depinde de nicio fereastră, deci poate fi testat automat.
class Document
{
public:
    QString text() const;
    void setText(const QString &newText);

    QString path() const;      // goală dacă documentul nu are încă fișier
    bool isModified() const;   // true dacă textul diferă de ultima încărcare sau salvare

    FileStatus load(const QString &pathToLoad);
    FileStatus save(const QString &pathToSave);

private:
    QString currentText;  // textul din editor
    QString savedText;    // textul de la ultima încărcare sau salvare
    QString filePath;     // fișierul asociat
};

#endif // DOCUMENT_H
