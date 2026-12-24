#include "PartyPanel.h"

#include "core/PartyFile.h"

#include <QDir>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QListWidgetItem>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <utility>

namespace {

// Un câmp din editor: numele variabilei din șablon și eticheta de pe ecran.
struct FieldSpec
{
    QString variable;
    QString label;
};

QList<FieldSpec> personFieldSpecs()
{
    return {{QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Nume și prenume")},
            {QStringLiteral("LOCALITATE"), QStringLiteral("Domiciliu: localitatea")},
            {QStringLiteral("JUDET"), QStringLiteral("Domiciliu: județul")},
            {QStringLiteral("CI_SERIE"), QStringLiteral("C.I.: seria")},
            {QStringLiteral("CI_NR"), QStringLiteral("C.I.: numărul")},
            {QStringLiteral("CI_ELIBERAT"), QStringLiteral("C.I.: eliberată de")},
            {QStringLiteral("CI_DATA"), QStringLiteral("C.I.: data eliberării")},
            {QStringLiteral("CNP"), QStringLiteral("CNP")}};
}

QList<FieldSpec> companyFieldSpecs()
{
    return {{QStringLiteral("NUME_ASOCIATIE"), QStringLiteral("Denumire, cu forma juridică")},
            {QStringLiteral("ADRESA_ASOCIATIE"), QStringLiteral("Sediul social")},
            {QStringLiteral("CUI"), QStringLiteral("CUI")},
            {QStringLiteral("NUMAR_REG_COM"), QStringLiteral("Nr. în Registrul Comerțului")},
            {QStringLiteral("NUME_REPREZENTANT"), QStringLiteral("Reprezentant")}};
}

// Un grup de câmpuri, cu o linie de text pentru fiecare variabilă.
QWidget *fieldGroup(const QList<FieldSpec> &specs, QMap<QString, QLineEdit *> *edits)
{
    QWidget *group = new QWidget;
    QFormLayout *layout = new QFormLayout(group);
    for (const FieldSpec &spec : specs) {
        QLineEdit *edit = new QLineEdit;
        edit->setObjectName(spec.variable);
        layout->addRow(spec.label, edit);
        edits->insert(spec.variable, edit);
    }
    return group;
}

QString cellText(const QTableWidget *table, int row, int column)
{
    const QTableWidgetItem *item = table->item(row, column);
    return item ? item->text().trimmed() : QString();
}

void setCell(QTableWidget *table, int row, int column, const QString &text)
{
    table->setItem(row, column, new QTableWidgetItem(text));
}

QTableWidget *makeTable(const QStringList &headers, const QString &name)
{
    QTableWidget *table = new QTableWidget(0, headers.size());
    table->setObjectName(name);
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return table;
}

} // namespace

PartyPanel::PartyPanel(QWidget *parent)
    : QWidget(parent)
{
    list = new QListWidget;
    list->setObjectName(QStringLiteral("partyList"));
    QPushButton *newButton = new QPushButton(QStringLiteral("Parte nouă"));
    newButton->setObjectName(QStringLiteral("newPartyButton"));
    QPushButton *saveButton = new QPushButton(QStringLiteral("Salvează partea"));
    saveButton->setObjectName(QStringLiteral("savePartyButton"));

    nameEdit = new QLineEdit;
    nameEdit->setObjectName(QStringLiteral("partyNameEdit"));
    kindLabel = new QLabel;
    kindLabel->setObjectName(QStringLiteral("partyKindLabel"));
    QFormLayout *head = new QFormLayout;
    head->addRow(QStringLiteral("Nume în listă:"), nameEdit);
    head->addRow(QStringLiteral("Tip:"), kindLabel);

    personFields = fieldGroup(personFieldSpecs(), &fieldEdits);
    companyFields = fieldGroup(companyFieldSpecs(), &fieldEdits);

    parcelsTable = makeTable({QStringLiteral("Tarla"), QStringLiteral("Parcela"),
                              QStringLiteral("Suprafața (ha)"), QStringLiteral("Vecin nord"),
                              QStringLiteral("Vecin sud"), QStringLiteral("Vecin est"),
                              QStringLiteral("Vecin vest")},
                             QStringLiteral("parcelsTable"));
    actsTable = makeTable({QStringLiteral("Tip act"), QStringLiteral("Număr"), QStringLiteral("Data")},
                          QStringLiteral("actsTable"));
    totalLabel = new QLabel;
    totalLabel->setObjectName(QStringLiteral("totalAreaLabel"));
    QPushButton *addParcel = new QPushButton(QStringLiteral("Adaugă parcelă"));
    addParcel->setObjectName(QStringLiteral("addParcelButton"));
    QPushButton *removeParcel = new QPushButton(QStringLiteral("Șterge parcela selectată"));
    removeParcel->setObjectName(QStringLiteral("removeParcelButton"));
    QPushButton *addAct = new QPushButton(QStringLiteral("Adaugă act"));
    addAct->setObjectName(QStringLiteral("addActButton"));
    QPushButton *removeAct = new QPushButton(QStringLiteral("Șterge actul selectat"));
    removeAct->setObjectName(QStringLiteral("removeActButton"));

    QHBoxLayout *parcelButtons = new QHBoxLayout;
    parcelButtons->addWidget(addParcel);
    parcelButtons->addWidget(removeParcel);
    QHBoxLayout *actButtons = new QHBoxLayout;
    actButtons->addWidget(addAct);
    actButtons->addWidget(removeAct);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(newButton);
    top->addWidget(saveButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(list);
    layout->addLayout(head);
    layout->addWidget(personFields);
    layout->addWidget(companyFields);
    layout->addWidget(new QLabel(QStringLiteral("Parcele")));
    layout->addWidget(parcelsTable);
    layout->addLayout(parcelButtons);
    layout->addWidget(totalLabel);
    layout->addWidget(new QLabel(QStringLiteral("Acte de proprietate")));
    layout->addWidget(actsTable);
    layout->addLayout(actButtons);
    layout->addStretch();

    connect(list, &QListWidget::currentRowChanged, this, &PartyPanel::onRowChanged);
    connect(newButton, &QPushButton::clicked, this, &PartyPanel::onNewClicked);
    connect(saveButton, &QPushButton::clicked, this, &PartyPanel::onSaveClicked);
    connect(addParcel, &QPushButton::clicked, this, &PartyPanel::onAddParcelClicked);
    connect(removeParcel, &QPushButton::clicked, this, &PartyPanel::onRemoveParcelClicked);
    connect(addAct, &QPushButton::clicked, this, &PartyPanel::onAddActClicked);
    connect(removeAct, &QPushButton::clicked, this, &PartyPanel::onRemoveActClicked);
    connect(nameEdit, &QLineEdit::textEdited, this, &PartyPanel::markModified);
    for (QLineEdit *edit : std::as_const(fieldEdits)) {
        connect(edit, &QLineEdit::textEdited, this, &PartyPanel::markModified);
    }
    connect(parcelsTable, &QTableWidget::itemChanged, this, [this]() {
        markModified();
        refreshTotal();
    });
    connect(actsTable, &QTableWidget::itemChanged, this, &PartyPanel::markModified);

    fillEditor(current);
}

void PartyPanel::setFolder(const QString &folder)
{
    folderPath = folder;
    QDir().mkpath(folder);
    refresh();
}

void PartyPanel::refresh()
{
    QSignalBlocker blocker(list);
    list->clear();
    for (const PartyFile::Info &info : PartyFile::listFolder(folderPath)) {
        const QString label = info.kind == QLatin1String("companie")
            ? QStringLiteral("%1 (companie)").arg(info.name)
            : QStringLiteral("%1 (persoană)").arg(info.name);
        QListWidgetItem *item = new QListWidgetItem(label);
        item->setData(Qt::UserRole, info.path);
        list->addItem(item);
        if (info.path == filePath) {
            list->setCurrentItem(item);
        }
    }
}

bool PartyPanel::openParty(const QString &path)
{
    Party loaded(QString(), PartyKind::Persoana);
    if (!PartyFile::load(path, &loaded, &error)) {
        error = QStringLiteral("Nu am putut deschide partea:\n%1\n\n%2").arg(path, error);
        return false;
    }
    current = loaded;
    filePath = path;
    fillEditor(current);
    setModified(false);
    refresh();
    return true;
}

bool PartyPanel::createParty(const QString &name, PartyKind kind)
{
    if (folderPath.isEmpty()) {
        error = QStringLiteral("Nu este ales folderul părților.");
        return false;
    }
    const QString path = PartyFile::newPathFor(folderPath, name);
    Party party(name, kind);
    if (!PartyFile::save(path, party, &error)) {
        error = QStringLiteral("Nu am putut crea partea:\n%1").arg(error);
        return false;
    }
    return openParty(path);
}

bool PartyPanel::saveCurrent()
{
    if (filePath.isEmpty()) {
        error = QStringLiteral("Nu este deschisă nicio parte.");
        return false;
    }
    Party updated(QString(), current.kind());
    if (!readEditor(&updated)) {
        return false;
    }
    if (!PartyFile::save(filePath, updated, &error)) {
        error = QStringLiteral("Nu am putut salva partea:\n%1").arg(error);
        return false;
    }
    current = updated;
    setModified(false);
    refresh();
    return true;
}

QString PartyPanel::currentPath() const
{
    return filePath;
}

bool PartyPanel::isModified() const
{
    return modified;
}

bool PartyPanel::confirmDiscard()
{
    if (!modified) {
        return true;
    }
    QMessageBox question(this);
    question.setIcon(QMessageBox::Question);
    question.setText(QStringLiteral("Partea are modificări nesalvate. Le salvez?"));
    question.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    question.setDefaultButton(QMessageBox::Save);
    const int answer = question.exec();
    if (answer == QMessageBox::Save) {
        if (!saveCurrent()) {
            QMessageBox::warning(this, QStringLiteral("Salvare"), error);
            return false;
        }
        return true;
    }
    return answer == QMessageBox::Discard;
}

QString PartyPanel::errorMessage() const
{
    return error;
}

void PartyPanel::onRowChanged(int row)
{
    if (row < 0) {
        return;
    }
    const QString path = list->item(row)->data(Qt::UserRole).toString();
    if (path == filePath) {
        return;
    }
    if (!confirmDiscard()) {
        // Anulat: lista revine la partea deschisă.
        QSignalBlocker blocker(list);
        for (int i = 0; i < list->count(); ++i) {
            if (list->item(i)->data(Qt::UserRole).toString() == filePath) {
                list->setCurrentRow(i);
            }
        }
        return;
    }
    if (!openParty(path)) {
        QMessageBox::warning(this, QStringLiteral("Deschidere"), error);
    }
}

void PartyPanel::onNewClicked()
{
    if (!confirmDiscard()) {
        return;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("Parte nouă"),
                                               QStringLiteral("Numele părții, așa cum apare în listă:"),
                                               QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || name.isEmpty()) {
        return;
    }
    const QStringList kinds{QStringLiteral("Persoană fizică"), QStringLiteral("Companie")};
    const QString kind = QInputDialog::getItem(this, QStringLiteral("Parte nouă"),
                                               QStringLiteral("Tipul părții:"), kinds, 0, false, &ok);
    if (!ok) {
        return;
    }
    const PartyKind chosen = kind == QLatin1String("Companie") ? PartyKind::Companie : PartyKind::Persoana;
    if (!createParty(name, chosen)) {
        QMessageBox::warning(this, QStringLiteral("Parte nouă"), error);
    }
}

void PartyPanel::onSaveClicked()
{
    if (!saveCurrent()) {
        QMessageBox::warning(this, QStringLiteral("Salvare"), error);
    }
}

void PartyPanel::onAddParcelClicked()
{
    QSignalBlocker blocker(parcelsTable);
    parcelsTable->insertRow(parcelsTable->rowCount());
    setModified(true);
}

void PartyPanel::onRemoveParcelClicked()
{
    const int row = parcelsTable->currentRow();
    if (row >= 0) {
        parcelsTable->removeRow(row);
        setModified(true);
        refreshTotal();
    }
}

void PartyPanel::onAddActClicked()
{
    actsTable->insertRow(actsTable->rowCount());
    setModified(true);
}

void PartyPanel::onRemoveActClicked()
{
    const int row = actsTable->currentRow();
    if (row >= 0) {
        actsTable->removeRow(row);
        setModified(true);
    }
}

void PartyPanel::markModified()
{
    setModified(true);
}

void PartyPanel::refreshTotal()
{
    double total = 0.0;
    for (int row = 0; row < parcelsTable->rowCount(); ++row) {
        if (const std::optional<double> area = Party::parseArea(cellText(parcelsTable, row, 2))) {
            total += *area;
        }
    }
    totalLabel->setText(QStringLiteral("Suprafața totală: %1 ha").arg(Party::formatArea(total)));
}

void PartyPanel::fillEditor(const Party &party)
{
    const bool isCompany = party.kind() == PartyKind::Companie;
    nameEdit->setText(party.name());
    kindLabel->setText(isCompany ? QStringLiteral("companie") : QStringLiteral("persoană fizică"));
    personFields->setVisible(!isCompany);
    companyFields->setVisible(isCompany);
    const QMap<QString, QString> values = party.values();
    for (auto it = fieldEdits.cbegin(); it != fieldEdits.cend(); ++it) {
        it.value()->setText(values.value(it.key()));
    }
    {
        QSignalBlocker blocker(parcelsTable);
        parcelsTable->setRowCount(0);
        for (const ParcelRow &row : party.parcels()) {
            const int at = parcelsTable->rowCount();
            parcelsTable->insertRow(at);
            setCell(parcelsTable, at, 0, row.tarla);
            setCell(parcelsTable, at, 1, row.parcela);
            setCell(parcelsTable, at, 2, Party::formatArea(row.suprafata));
            setCell(parcelsTable, at, 3, row.vecinNord);
            setCell(parcelsTable, at, 4, row.vecinSud);
            setCell(parcelsTable, at, 5, row.vecinEst);
            setCell(parcelsTable, at, 6, row.vecinVest);
        }
    }
    {
        QSignalBlocker blocker(actsTable);
        actsTable->setRowCount(0);
        for (const ActRow &act : party.acts()) {
            const int at = actsTable->rowCount();
            actsTable->insertRow(at);
            setCell(actsTable, at, 0, act.tip);
            setCell(actsTable, at, 1, act.numar);
            setCell(actsTable, at, 2, act.data);
        }
    }
    refreshTotal();
}

bool PartyPanel::readEditor(Party *party)
{
    const QString name = nameEdit->text().trimmed();
    if (name.isEmpty()) {
        error = QStringLiteral("Partea trebuie să aibă un nume.");
        return false;
    }
    party->setName(name);
    party->setCreatedAt(current.createdAt());
    for (auto it = fieldEdits.cbegin(); it != fieldEdits.cend(); ++it) {
        party->setValue(it.key(), it.value()->text().trimmed());
    }

    QList<ParcelRow> parcels;
    for (int row = 0; row < parcelsTable->rowCount(); ++row) {
        const QStringList cells{cellText(parcelsTable, row, 0), cellText(parcelsTable, row, 1),
                                cellText(parcelsTable, row, 2), cellText(parcelsTable, row, 3),
                                cellText(parcelsTable, row, 4), cellText(parcelsTable, row, 5),
                                cellText(parcelsTable, row, 6)};
        if (cells.join(QString()).isEmpty()) {
            continue; // rând gol
        }
        const std::optional<double> area = Party::parseArea(cells.at(2));
        if (!area) {
            error = QStringLiteral("Rândul %1 din parcele: suprafața trebuie să fie un număr pozitiv, în hectare.")
                        .arg(row + 1);
            return false;
        }
        ParcelRow parcel;
        parcel.tarla = cells.at(0);
        parcel.parcela = cells.at(1);
        parcel.suprafata = *area;
        parcel.vecinNord = cells.at(3);
        parcel.vecinSud = cells.at(4);
        parcel.vecinEst = cells.at(5);
        parcel.vecinVest = cells.at(6);
        parcels.append(parcel);
    }
    party->setParcels(parcels);

    QList<ActRow> acts;
    for (int row = 0; row < actsTable->rowCount(); ++row) {
        const QString tip = cellText(actsTable, row, 0);
        const QString numar = cellText(actsTable, row, 1);
        const QString data = cellText(actsTable, row, 2);
        if (tip.isEmpty() && numar.isEmpty() && data.isEmpty()) {
            continue; // rând gol
        }
        if (tip.isEmpty() || numar.isEmpty() || data.isEmpty()) {
            error = QStringLiteral("Rândul %1 din acte: completați tipul, numărul și data.").arg(row + 1);
            return false;
        }
        acts.append(ActRow{tip, numar, data});
    }
    party->setActs(acts);
    return true;
}

void PartyPanel::setModified(bool value)
{
    modified = value;
}
