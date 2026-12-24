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

    // Reconstruiește câmpurile pentru variabilele date. Valorile deja scrise rămân
    // pentru variabilele care există și în lista nouă.
    void setVariables(const QStringList &names);

    // Valorile din câmpuri, cu numele variabilei drept cheie.
    QMap<QString, QString> values() const;

private:
    QFormLayout *formLayout;               // rândurile: etichetă + câmp
    QMap<QString, QLineEdit *> fields;     // numele variabilei -> câmpul ei
};

#endif // VARIABLESFORM_H
