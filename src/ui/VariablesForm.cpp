#include "VariablesForm.h"

#include <QFormLayout>
#include <QLineEdit>
#include <QSignalBlocker>

VariablesForm::VariablesForm(QWidget *parent)
    : QWidget(parent)
    , formLayout(new QFormLayout(this))
{
}

void VariablesForm::setVariables(const QStringList &names)
{
    // Aceleași variabile în aceeași ordine: păstrăm câmpurile, ca să nu pierdem focusul.
    if (names == shownNames) {
        return;
    }

    // Ținem minte valorile scrise până acum, înainte să ștergem câmpurile vechi.
    const QMap<QString, QString> previous = values();

    // removeRow șterge rândul și widgeturile din el.
    while (formLayout->rowCount() > 0) {
        formLayout->removeRow(0);
    }
    fields.clear();
    shownNames.clear();

    for (const QString &name : names) {
        if (fields.contains(name)) {
            continue; // același nume de două ori: un singur câmp
        }

        QLineEdit *field = new QLineEdit(this);
        field->setObjectName(name);           // testele găsesc câmpul după nume
        field->setText(previous.value(name)); // înainte de conectare: nu emite valuesChanged
        // Data de sfârșit se calculează din data de început și durată, deci nu se scrie de mână.
        if (name == QLatin1String("DATA_SFARSIT")) {
            field->setReadOnly(true);
            field->setToolTip(QStringLiteral("Se calculează din data de început și durată."));
        }
        connect(field, &QLineEdit::textChanged, this, &VariablesForm::valuesChanged);
        formLayout->addRow(name, field);
        fields.insert(name, field);
        shownNames.append(name);
    }
}

void VariablesForm::setValues(const QMap<QString, QString> &newValues)
{
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
        // Oprim semnalele câmpului, ca setarea din model să nu pară o editare.
        QSignalBlocker blocker(it.value());
        it.value()->setText(newValues.value(it.key()));
    }
}

void VariablesForm::setFieldValue(const QString &name, const QString &value)
{
    if (QLineEdit *field = fields.value(name, nullptr)) {
        QSignalBlocker blocker(field);
        field->setText(value);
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
