#ifndef CONTRACTHTML_H
#define CONTRACTHTML_H

#include <QString>

class Contract;

// Documentul HTML al unui contract, pentru o foaie A4: titlul, clauzele ca paragrafe și blocul de semnături.
// Nu depinde de nicio fereastră. PdfExporter scrie PDF-ul din acest HTML.
class ContractHtml
{
public:
    // HTML-ul contractului, cu valorile puse. Variabilele fără valoare rămân în text, ca în preview.
    static QString build(const Contract &contract);

    // Scapă caracterele <, >, & și ghilimelele, ca textul să apară exact așa cum e scris.
    static QString escape(const QString &text);
};

#endif // CONTRACTHTML_H
