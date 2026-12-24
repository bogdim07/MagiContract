#ifndef VARIABLESFORM_H
#define VARIABLESFORM_H

#include <QMap>
#include <QString>
#include <QStringList>
#include <QWidget>

class QFormLayout;
class QLineEdit;

// Formularul cu câte un câmp pentru fiecare variabilă din text.
class VariablesForm : public QWidget
{
    Q_OBJECT

public:
    explicit VariablesForm(QWidget *parent = nullptr);

    // Reconstruiește câmpurile pentru variabilele date. Dacă lista nu s-a schimbat, nu face nimic.
    // Valorile deja scrise rămân pentru variabilele care există și în lista nouă.
    void setVariables(const QStringList &names);

    // Pune în fiecare câmp valoarea din dicționar, sau text gol dacă nu există.
    // Nu emite valuesChanged: schimbarea vine din model, nu de la utilizator.
    void setValues(const QMap<QString, QString> &values);

    // Pune valoarea într-un singur câmp, fără să emită valuesChanged. Dacă nu există câmpul, nu face nimic.
    void setFieldValue(const QString &name, const QString &value);
    // Valorile din câmpuri, cu numele variabilei drept cheie.
    QMap<QString, QString> values() const;

signals:
    // Emis când utilizatorul scrie într-un câmp.
    void valuesChanged();

private:
    QFormLayout *formLayout;            // rândurile: etichetă + câmp
    QMap<QString, QLineEdit *> fields;  // numele variabilei -> câmpul ei
    QStringList shownNames;             // numele afișate, în ordinea lor
};

#endif // VARIABLESFORM_H
