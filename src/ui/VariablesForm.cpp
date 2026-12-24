#include "VariablesForm.h"

#include <QFormLayout>
#include <QLineEdit>

VariablesForm::VariablesForm(QWidget *parent)
    : QWidget(parent)
    , formLayout(new QFormLayout(this))
{
}

void VariablesForm::setVariables(const QStringList &names)
{
    // Ținem minte valorile scrise până acum, înainte să ștergem câmpurile vechi.
    const QMap<QString, QString> previous = values();

    // removeRow șterge rândul și widgeturile din el.
    while (formLayout->rowCount() > 0) {
        formLayout->removeRow(0);
    }
    fields.clear();

    for (const QString &name : names) {
        if (fields.contains(name)) {
            continue; // același nume de două ori: un singur câmp
        }

        QLineEdit *field = new QLineEdit(this);
        field->setObjectName(name);           // testele găsesc câmpul după nume
        field->setText(previous.value(name)); // păstrăm ce a scris utilizatorul
        formLayout->addRow(name, field);
        fields.insert(name, field);
    }
}

QMap<QString, QString> VariablesForm::values() const
{
    QMap<QString, QString> result;
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
        result.insert(it.key(), it.value()->text());
    }
    return result;
}
