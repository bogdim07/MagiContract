#ifndef PARTYPANEL_H
#define PARTYPANEL_H

#include "core/Party.h"

#include <QMap>
#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QTableWidget;

// Panoul părților: lista arendatorilor, arendașilor și companiilor, cu datele, parcelele și actele
// fiecăreia. Fiecare parte are propriul fișier .db, în folderul dat cu setFolder().
class PartyPanel : public QWidget
{
    Q_OBJECT
public:
    explicit PartyPanel(QWidget *parent = nullptr);

    // Folderul cu fișierele părților. Lista se citește din el.
    void setFolder(const QString &folder);
    // Reîncarcă lista din folder. Partea deschisă rămâne selectată, dacă mai există.
    void refresh();

    // Deschide partea din fișier în editor. Întoarce false dacă fișierul nu e o parte validă.
    bool openParty(const QString &path);
    // Creează o parte nouă, cu numele și tipul dați, o salvează în folder și o deschide.
    bool createParty(const QString &name, PartyKind kind);
    // Salvează ce e în editor. Întoarce false dacă datele nu sunt valide sau fișierul nu se scrie;
    // motivul e în errorMessage().
    bool saveCurrent();
    // Calea părții din editor. Goală dacă nu e deschisă nicio parte.
    QString currentPath() const;
    // Adevărat dacă editorul are modificări nesalvate.
    bool isModified() const;
    // Dacă editorul are modificări nesalvate, întreabă: salvează, renunță sau anulează.
    // Întoarce false dacă utilizatorul a anulat.
    bool confirmDiscard();
    // Ultimul motiv de eroare, pentru mesajul către utilizator.
    QString errorMessage() const;

private slots:
    void onRowChanged(int row);
    void onNewClicked();
    void onSaveClicked();
    void onAddParcelClicked();
    void onRemoveParcelClicked();
    void onAddActClicked();
    void onRemoveActClicked();
    void markModified();
    void refreshTotal();

private:
    void fillEditor(const Party &party);
    bool readEditor(Party *party);
    void setModified(bool value);

    QString folderPath;
    QString filePath;
    Party current{QString(), PartyKind::Persoana};
    bool modified = false;
    QString error;

    QListWidget *list = nullptr;
    QLineEdit *nameEdit = nullptr;
    QLabel *kindLabel = nullptr;
    QWidget *personFields = nullptr;
    QWidget *companyFields = nullptr;
    QLabel *totalLabel = nullptr;
    QTableWidget *parcelsTable = nullptr;
    QTableWidget *actsTable = nullptr;
    QMap<QString, QLineEdit *> fieldEdits;  // cheia este numele variabilei din șablon
};

#endif // PARTYPANEL_H
