#include "ContractDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace {

// Un combo cu părțile salvate. Primul element, „(fără)”, nu are cale.
QComboBox *partyBox(const QList<PartyFile::Info> &parties, const QString &name)
{
    QComboBox *box = new QComboBox;
    box->setObjectName(name);
    box->addItem(QStringLiteral("(fără)"), QString());
    for (const PartyFile::Info &info : parties) {
        const QString label = info.kind == QLatin1String("companie")
            ? QStringLiteral("%1 (companie)").arg(info.name)
            : QStringLiteral("%1 (persoană)").arg(info.name);
        box->addItem(label, info.path);
    }
    return box;
}

} // namespace

ContractDialog::ContractDialog(const QList<PartyFile::Info> &parties, const QString &defaultTitle, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Contract nou"));
    titleEdit = new QLineEdit(defaultTitle);
    titleEdit->setObjectName(QStringLiteral("contractTitleEdit"));
    arendatorBox = partyBox(parties, QStringLiteral("arendatorBox"));
    arendasBox = partyBox(parties, QStringLiteral("arendasBox"));

    QFormLayout *form = new QFormLayout;
    form->addRow(QStringLiteral("Titlul contractului:"), titleEdit);
    form->addRow(QStringLiteral("Arendator:"), arendatorBox);
    form->addRow(QStringLiteral("Arendaș:"), arendasBox);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
}

QString ContractDialog::title() const
{
    return titleEdit->text().trimmed();
}

QString ContractDialog::arendatorPath() const
{
    return arendatorBox->currentData().toString();
}

QString ContractDialog::arendasPath() const
{
    return arendasBox->currentData().toString();
}
