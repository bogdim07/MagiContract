#ifndef CONTRACTDIALOG_H
#define CONTRACTDIALOG_H

#include "core/PartyFile.h"

#include <QDialog>
#include <QList>
#include <QString>

class QComboBox;
class QLineEdit;

// Dialogul „Contract nou”: titlul contractului și părțile lui, alese din părțile salvate.
// Arendatorul și arendașul sunt opționale. Fără ele, contractul se creează gol.
class ContractDialog : public QDialog
{
    Q_OBJECT
public:
    ContractDialog(const QList<PartyFile::Info> &parties, const QString &defaultTitle, QWidget *parent = nullptr);

    QString title() const;
    // Calea fișierului părții alese, sau gol dacă nu e aleasă nicio parte.
    QString arendatorPath() const;
    QString arendasPath() const;

private:
    QLineEdit *titleEdit = nullptr;
    QComboBox *arendatorBox = nullptr;
    QComboBox *arendasBox = nullptr;
};

#endif // CONTRACTDIALOG_H
