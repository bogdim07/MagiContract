#ifndef PDFEXPORTER_H
#define PDFEXPORTER_H

#include <QString>

// Scrie un document HTML într-un fișier PDF, pe foaie A4. QTextDocument aranjează textul,
// iar QPrinter în format PDF scrie paginile în fișier. Nu depinde de nicio fereastră.
class PdfExporter
{
public:
    // Întoarce false dacă fișierul nu poate fi creat sau scris. QPrinter nu raportează erorile,
    // deci verificăm singuri rezultatul.
    static bool write(const QString &html, const QString &path);
};

#endif // PDFEXPORTER_H
