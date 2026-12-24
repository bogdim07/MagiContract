#ifndef CONTRACTHTML_H
#define CONTRACTHTML_H

#include <QString>

class Contract;

// Documentul HTML al unui contract, pentru o foaie A4. Textul contractului se transformă după marcaje:
//   ## Titlu       titlu de capitol, îngroșat, la stânga
//   - text         element cu litere a), b), c)..., care începe de la a) după orice alt rând
//   # text         element numerotat 1., 2., 3..., care începe de la 1 după orice alt rând
//   | A | B |      rând de tabel (de exemplu semnăturile), cu o celulă pe coloană
//   **text**       text îngroșat
//   rând gol       spațiu
// Câmpurile fără valoare apar ca puncte. Nu depinde de nicio fereastră. PdfExporter scrie PDF-ul din acest HTML.
class ContractHtml
{
public:
    // HTML-ul contractului, cu valorile puse și câmpurile goale ca puncte.
    static QString build(const Contract &contract);
    // Scapă caracterele <, >, & și ghilimelele, ca textul să apară exact așa cum e scris.
    static QString escape(const QString &text);
};

#endif // CONTRACTHTML_H
