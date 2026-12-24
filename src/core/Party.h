#ifndef PARTY_H
#define PARTY_H

#include <QList>
#include <QMap>
#include <QString>

#include <optional>

// Tipul părții. Persoana are CI și CNP, compania are CUI, sediu și reprezentant.
enum class PartyKind { Persoana, Companie };

// Un rând din tabelul de parcele: tarla, parcela, suprafața în hectare și cei patru vecini.
struct ParcelRow
{
    QString tarla;
    QString parcela;
    double suprafata = 0.0;
    QString vecinNord;
    QString vecinSud;
    QString vecinEst;
    QString vecinVest;
};

// Un act de proprietate: tipul, numărul și data, ca text, în formatul zz.ll.aaaa.
struct ActRow
{
    QString tip;
    QString numar;
    QString data;
};

// O parte salvată: arendatorul, arendașul sau o companie. Ține datele ei, parcelele și actele.
// Fiecare parte are propriul fișier .db, vezi PartyFile.
class Party
{
public:
    Party(const QString &name, PartyKind kind);

    QString name() const;
    void setName(const QString &newName);
    PartyKind kind() const;
    QString createdAt() const;
    void setCreatedAt(const QString &timestamp);

    // Valorile câmpurilor, cu numele variabilelor din șablon, de exemplu CNP sau NUME_ARENDATOR.
    // O valoare goală șterge câmpul.
    QMap<QString, QString> values() const;
    void setValue(const QString &name, const QString &value);
    QString value(const QString &name) const;

    const QList<ParcelRow> &parcels() const;
    void setParcels(const QList<ParcelRow> &rows);
    const QList<ActRow> &acts() const;
    void setActs(const QList<ActRow> &rows);

    // Suma suprafețelor parcelelor, în hectare.
    double totalArea() const;
    // Actele dintr-un singur text: „Tip nr. Număr / data”, separate prin „; ”.
    QString actsText() const;

    // Suprafața ca text, cu două zecimale și virgulă, de exemplu „2,50”.
    static QString formatArea(double hectares);
    // Citește o suprafață scrisă cu virgulă sau cu punct. Nu întoarce nimic dacă nu e un număr pozitiv.
    static std::optional<double> parseArea(const QString &text);
    // Tipul în text, cum se scrie în fișier: „persoana” sau „companie”.
    static QString kindToText(PartyKind kind);
    static std::optional<PartyKind> kindFromText(const QString &text);

private:
    QString partyName;
    PartyKind partyKind;
    QString partyCreatedAt;
    QMap<QString, QString> partyValues;
    QList<ParcelRow> partyParcels;
    QList<ActRow> partyActs;
};

#endif // PARTY_H
