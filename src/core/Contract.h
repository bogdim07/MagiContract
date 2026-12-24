#ifndef CONTRACT_H
#define CONTRACT_H

#include <QMap>
#include <QString>
#include <QStringList>

// Un contract generat dintr-un șablon. Are textul lui propriu și valorile din formular.
class Contract
{
public:
    Contract(const QString &title, const QString &body);

    QString title() const;
    QString body() const;
    void setBody(const QString &newBody);

    // Data creării, în formatul din baza de date. Se păstrează la fiecare salvare.
    QString createdAt() const;
    void setCreatedAt(const QString &timestamp);

    QMap<QString, QString> values() const;
    // Schimbarea datei de început sau a duratei recalculează DATA_SFARSIT: începutul plus durata, în ani.
    void setValue(const QString &name, const QString &value);

    // Variabilele din text, fiecare o singură dată. Formularul afișează câte un câmp pentru ele.
    QStringList variables() const;
    // Variabilele din text care nu au încă o valoare nevidă, în ordinea din text.
    QStringList missingVariables() const;

    // Copiază din sursă valorile variabilelor contractului. O valoare goală din sursă nu șterge
    // ce a scris deja utilizatorul.
    void fillFrom(const QMap<QString, QString> &source);

    // Textul cu valorile puse. Variabilele fără valoare rămân în text, ca în preview.
    // Cu blankForEmpty, ele devin linii de puncte, ca în PDF.
    QString render(bool blankForEmpty = false) const;

    // Data de sfârșit: începutul plus durata, în ani, în formatul zz.ll.aaaa. Goală dacă lipsește
    // una dintre valori sau nu se înțelege.
    static QString endDate(const QString &startText, const QString &durationText);

private:
    void updateEndDate();

    QString contractTitle;
    QString contractBody;
    QString contractCreatedAt;
    QMap<QString, QString> contractValues;
};

#endif // CONTRACT_H
