#include "MainWindow.h"

#include "core/ClauseLibrary.h"
#include "core/Contract.h"
#include "core/TemplateEngine.h"
#include "core/TextFile.h"
#include "ui/VariablesForm.h"

#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString &libraryPath, QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("MagicContract");
    resize(1200, 700);

    library = ClauseLibrary::load(libraryPath);

    // Stânga: biblioteca, clauzele șablonului și contractele.
    libraryList = new QListWidget;
    libraryList->setObjectName("libraryList");
    addClauseButton = new QPushButton("Adaugă în șablon");
    addClauseButton->setObjectName("addClauseButton");

    clauseList = new QListWidget;
    clauseList->setObjectName("clauseList");
    removeClauseButton = new QPushButton("Șterge");
    removeClauseButton->setObjectName("removeClauseButton");
    moveUpButton = new QPushButton("Mută sus");
    moveUpButton->setObjectName("moveUpButton");
    moveDownButton = new QPushButton("Mută jos");
    moveDownButton->setObjectName("moveDownButton");

    contractList = new QListWidget;
    contractList->setObjectName("contractList");
    newContractButton = new QPushButton("Contract nou");
    newContractButton->setObjectName("newContractButton");

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(new QLabel("Biblioteca de clauze"));
    leftLayout->addWidget(libraryList);
    leftLayout->addWidget(addClauseButton);
    leftLayout->addWidget(new QLabel("Clauzele șablonului"));
    leftLayout->addWidget(clauseList);
    QHBoxLayout *clauseButtons = new QHBoxLayout;
    clauseButtons->addWidget(removeClauseButton);
    clauseButtons->addWidget(moveUpButton);
    clauseButtons->addWidget(moveDownButton);
    leftLayout->addLayout(clauseButtons);
    leftLayout->addWidget(new QLabel("Contracte"));
    leftLayout->addWidget(contractList);
    leftLayout->addWidget(newContractButton);

    QWidget *leftContent = new QWidget;
    leftContent->setLayout(leftLayout);
    QDockWidget *leftDock = new QDockWidget("Șablon și clauze", this);
    leftDock->setObjectName("leftDock");
    leftDock->setWidget(leftContent);
    addDockWidget(Qt::LeftDockWidgetArea, leftDock);

    // Centru: editorul și preview-ul, în două taburi.
    editor = new QPlainTextEdit;
    editor->setObjectName("editor");
    preview = new QPlainTextEdit;
    preview->setObjectName("preview");
    preview->setReadOnly(true);
    tabs = new QTabWidget;
    tabs->setObjectName("tabs");
    tabs->addTab(editor, "Editor");
    tabs->addTab(preview, "Preview");
    setCentralWidget(tabs);

    // Dreapta: formularul contractului și clienții salvați.
    form = new VariablesForm;
    form->setObjectName("form");
    clientList = new QListWidget;
    clientList->setObjectName("clientList");
    saveClientButton = new QPushButton("Salvează client");
    saveClientButton->setObjectName("saveClientButton");
    fillFormButton = new QPushButton("Completează formularul");
    fillFormButton->setObjectName("fillFormButton");

    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->addWidget(form);
    rightLayout->addWidget(new QLabel("Clienți salvați"));
    rightLayout->addWidget(clientList);
    rightLayout->addWidget(saveClientButton);
    rightLayout->addWidget(fillFormButton);
    rightLayout->addStretch();

    QWidget *rightContent = new QWidget;
    rightContent->setLayout(rightLayout);
    QDockWidget *rightDock = new QDockWidget("Formular și clienți", this);
    rightDock->setObjectName("rightDock");
    rightDock->setWidget(rightContent);
    addDockWidget(Qt::RightDockWidgetArea, rightDock);

    // Semnal -> slot: fiecare clic, schimbare de selecție, de text sau de valoare apelează o funcție.
    connect(libraryList, &QListWidget::currentRowChanged, this, &MainWindow::onLibraryRowChanged);
    connect(clauseList, &QListWidget::currentRowChanged, this, &MainWindow::onClauseRowChanged);
    connect(contractList, &QListWidget::currentRowChanged, this, &MainWindow::onContractRowChanged);
    connect(clientList, &QListWidget::currentRowChanged, this, &MainWindow::onClientRowChanged);
    connect(editor, &QPlainTextEdit::textChanged, this, &MainWindow::onEditorTextChanged);
    connect(form, &VariablesForm::valuesChanged, this, &MainWindow::onFormValuesChanged);
    connect(addClauseButton, &QPushButton::clicked, this, &MainWindow::addLibraryClause);
    connect(removeClauseButton, &QPushButton::clicked, this, &MainWindow::removeTemplateClause);
    connect(moveUpButton, &QPushButton::clicked, this, &MainWindow::moveTemplateClauseUp);
    connect(moveDownButton, &QPushButton::clicked, this, &MainWindow::moveTemplateClauseDown);
    connect(newContractButton, &QPushButton::clicked, this, &MainWindow::newContract);
    connect(saveClientButton, &QPushButton::clicked, this, &MainWindow::saveClient);
    connect(fillFormButton, &QPushButton::clicked, this, &MainWindow::fillFormFromClient);

    for (const Clause &clause : library) {
        libraryList->addItem(clause.title);
    }

    createMenus();
    rebuildLists();
    refreshClients();
    selectElement(Selection::None, -1);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu("&File");

    QAction *openAction = fileMenu->addAction("&Open...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    saveAction = fileMenu->addAction("&Save...");
    saveAction->setObjectName("saveAction");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFileAs);
}

// Selecția: fiecare listă are cel mult o linie activă, iar editorul arată elementul selectat.

void MainWindow::onLibraryRowChanged(int row)
{
    if (row >= 0) {
        selectElement(Selection::LibraryClause, row);
    }
}

void MainWindow::onClauseRowChanged(int row)
{
    if (row >= 0) {
        selectElement(Selection::TemplateClause, row);
    }
}

void MainWindow::onContractRowChanged(int row)
{
    if (row >= 0) {
        selectElement(Selection::Contract, row);
    }
}

void MainWindow::onClientRowChanged(int)
{
    refreshButtons();
}

void MainWindow::selectElement(Selection kind, int index)
{
    selection = kind;
    selectedIndex = index;
    syncListSelection();
    showSelection();
}

void MainWindow::rebuildLists()
{
    // Refacem listele după o schimbare în șablon. Semnalele se opresc, ca reconstruirea să nu
    // pornească o nouă selecție.
    {
        QSignalBlocker blocker(clauseList);
        clauseList->clear();
        for (const Clause &clause : tpl.clauses()) {
            clauseList->addItem(clause.title);
        }
    }
    {
        QSignalBlocker blocker(contractList);
        contractList->clear();
        for (const Contract &contract : tpl.contracts()) {
            contractList->addItem(contract.title());
        }
    }
    syncListSelection();
}

void MainWindow::syncListSelection()
{
    const auto sync = [this](QListWidget *list, Selection kind) {
        QSignalBlocker blocker(list);
        list->setCurrentRow(selection == kind ? selectedIndex : -1);
    };
    sync(libraryList, Selection::LibraryClause);
    sync(clauseList, Selection::TemplateClause);
    sync(contractList, Selection::Contract);
}

void MainWindow::showSelection()
{
    // Textul pus în editor nu este o editare a utilizatorului. Steagul oprește reacția la el.
    updatingEditor = true;
    switch (selection) {
    case Selection::None:
        editor->clear();
        editor->setReadOnly(true);
        break;
    case Selection::LibraryClause:
        editor->setPlainText(library.at(selectedIndex).body);
        editor->setReadOnly(true); // clauza din bibliotecă se citește doar
        break;
    case Selection::TemplateClause:
        editor->setPlainText(tpl.clauses().at(selectedIndex).body);
        editor->setReadOnly(false);
        break;
    case Selection::Contract:
        editor->setPlainText(tpl.contracts().at(selectedIndex).body());
        editor->setReadOnly(false);
        break;
    }
    updatingEditor = false;

    refreshForm();
    refreshPreview();
    refreshButtons();
}

void MainWindow::refreshForm()
{
    if (selection != Selection::Contract) {
        form->setVariables(QStringList());
        return;
    }

    // Valorile vin din contract, nu din formularul anterior.
    const Contract &contract = tpl.contracts().at(selectedIndex);
    form->setVariables(contract.variables());
    form->setValues(contract.values());
}

void MainWindow::refreshPreview()
{
    if (selection == Selection::Contract) {
        preview->setPlainText(tpl.contracts().at(selectedIndex).render());
    } else {
        preview->clear();
    }
}

void MainWindow::refreshClients()
{
    QSignalBlocker blocker(clientList);
    clientList->clear();
    for (const SavedClient &client : tpl.clients()) {
        clientList->addItem(client.name());
    }
}

void MainWindow::refreshButtons()
{
    const bool clauseSelected = selection == Selection::TemplateClause;
    const bool contractSelected = selection == Selection::Contract;
    const int lastClause = static_cast<int>(tpl.clauses().size()) - 1;

    addClauseButton->setEnabled(libraryList->currentRow() >= 0);
    removeClauseButton->setEnabled(clauseSelected);
    moveUpButton->setEnabled(clauseSelected && selectedIndex > 0);
    moveDownButton->setEnabled(clauseSelected && selectedIndex < lastClause);
    saveClientButton->setEnabled(contractSelected);
    fillFormButton->setEnabled(contractSelected && clientList->currentRow() >= 0);
    saveAction->setEnabled(selection != Selection::None);
}

// Editarea: textul din editor se scrie imediat în model.

void MainWindow::onEditorTextChanged()
{
    if (updatingEditor) {
        return;
    }

    const QString text = editor->toPlainText();
    switch (selection) {
    case Selection::TemplateClause:
        tpl.setClauseBody(selectedIndex, text);
        break;
    case Selection::Contract:
        tpl.setContractBody(selectedIndex, text);
        refreshForm();    // variabilele pot fi altele acum
        refreshPreview();
        break;
    case Selection::None:
    case Selection::LibraryClause:
        break; // nu se editează aici
    }
}

void MainWindow::onFormValuesChanged()
{
    if (selection != Selection::Contract) {
        return;
    }

    const QMap<QString, QString> values = form->values();
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        tpl.setContractValue(selectedIndex, it.key(), it.value());
    }
    refreshPreview();
}

// Operațiile pe șablon.

void MainWindow::addLibraryClause()
{
    const int row = libraryList->currentRow();
    if (row < 0) {
        return;
    }

    // Clauza ajunge în șablon ca o copie. Biblioteca rămâne neschimbată.
    tpl.addClause(library.at(row));
    rebuildLists();
    selectElement(Selection::TemplateClause, static_cast<int>(tpl.clauses().size()) - 1);
}

void MainWindow::removeTemplateClause()
{
    if (selection != Selection::TemplateClause) {
        return;
    }
    tpl.removeClause(selectedIndex);
    rebuildLists();
    selectElement(Selection::None, -1);
}

void MainWindow::moveTemplateClauseUp()
{
    moveSelectedClause(-1);
}

void MainWindow::moveTemplateClauseDown()
{
    moveSelectedClause(1);
}

void MainWindow::moveSelectedClause(int step)
{
    if (selection != Selection::TemplateClause || !tpl.moveClause(selectedIndex, step)) {
        return;
    }
    // Selecția urmărește clauza mutată.
    const int newIndex = selectedIndex + step;
    rebuildLists();
    selectElement(Selection::TemplateClause, newIndex);
}

void MainWindow::newContract()
{
    const QString title = QStringLiteral("Contract %1").arg(tpl.contracts().size() + 1);
    const int index = tpl.createContract(title);
    rebuildLists();
    selectElement(Selection::Contract, index);
}

// Clienții salvați și formularul.

void MainWindow::saveClient()
{
    if (selection != Selection::Contract) {
        return;
    }

    // Numele clientului: prima valoare nevidă dintre variabilele care încep cu NUME_,
    // în ordinea în care apar în contract. Așa funcționează și pentru NUME_ARENDATOR.
    const Contract &contract = tpl.contracts().at(selectedIndex);
    const QMap<QString, QString> values = form->values();
    QString name;
    for (const QString &variable : contract.variables()) {
        if (variable.startsWith(QStringLiteral("NUME_")) && !values.value(variable).isEmpty()) {
            name = values.value(variable);
            break;
        }
    }
    if (name.isEmpty()) {
        name = QStringLiteral("Client %1").arg(tpl.clients().size() + 1);
    }

    tpl.addClient(SavedClient(name, values));
    refreshClients();
    refreshButtons();
}

void MainWindow::fillFormFromClient()
{
    const int clientRow = clientList->currentRow();
    if (selection != Selection::Contract || clientRow < 0) {
        return;
    }

    tpl.applyClient(selectedIndex, clientRow);
    refreshForm();
    refreshPreview();
}

// Fișiere: Open adaugă o clauză, Save scrie elementul selectat.

void MainWindow::openFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Deschide fișier text", QString(),
                                                      "Fișiere text (*.txt)");
    if (path.isEmpty()) {
        return; // utilizatorul a apăsat Cancel
    }
    addClauseFromFile(path);
}

bool MainWindow::addClauseFromFile(const QString &path)
{
    QString text;
    const FileStatus status = TextFile::read(path, &text);
    if (status != FileStatus::Ok) {
        showFileError(status, path);
        return false;
    }

    Clause clause;
    if (!ClauseLibrary::parse(text, &clause)) {
        QMessageBox::warning(this, "Eroare",
                             QString("Fișierul nu are titlu pe prima linie:\n%1").arg(path));
        return false;
    }

    clause.sourceFile = QFileInfo(path).fileName();
    tpl.addClause(clause);
    rebuildLists();
    selectElement(Selection::TemplateClause, static_cast<int>(tpl.clauses().size()) - 1);
    return true;
}

void MainWindow::saveFileAs()
{
    QString title;
    QString body;
    if (!selectedElement(&title, &body)) {
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, "Salvează în fișier text",
                                                      title + QStringLiteral(".txt"),
                                                      "Fișiere text (*.txt)");
    if (path.isEmpty()) {
        return; // utilizatorul a apăsat Cancel
    }
    saveSelectedTo(path);
}

bool MainWindow::saveSelectedTo(const QString &path)
{
    QString title;
    QString body;
    if (!selectedElement(&title, &body)) {
        return false;
    }

    // Același format ca fișierele din templates/: titlul pe prima linie, apoi textul.
    const FileStatus status = TextFile::write(path, title + QStringLiteral("\n") + body);
    if (status != FileStatus::Ok) {
        showFileError(status, path);
        return false;
    }
    return true;
}

bool MainWindow::selectedElement(QString *title, QString *body) const
{
    switch (selection) {
    case Selection::LibraryClause:
        *title = library.at(selectedIndex).title;
        *body = library.at(selectedIndex).body;
        return true;
    case Selection::TemplateClause:
        *title = tpl.clauses().at(selectedIndex).title;
        *body = tpl.clauses().at(selectedIndex).body;
        return true;
    case Selection::Contract:
        *title = tpl.contracts().at(selectedIndex).title();
        *body = tpl.contracts().at(selectedIndex).body();
        return true;
    case Selection::None:
        break;
    }
    return false;
}

// Închiderea: dacă șablonul are modificări, întrebăm înainte.

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscardChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

bool MainWindow::confirmDiscardChanges()
{
    if (!tpl.isModified()) {
        return true; // nu avem ce pierde
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle("Modificări nesalvate");
    box.setText("Șablonul are modificări care nu sunt salvate. Dacă închizi acum, se pierd.");
    box.setStandardButtons(QMessageBox::Discard | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Cancel);
    box.button(QMessageBox::Discard)->setText("Închide");
    box.button(QMessageBox::Cancel)->setText("Anulează");
    return static_cast<QMessageBox::StandardButton>(box.exec()) == QMessageBox::Discard;
}

void MainWindow::showFileError(FileStatus status, const QString &path)
{
    QString message;
    switch (status) {
    case FileStatus::CannotRead:
        message = QString("Nu am putut citi fișierul:\n%1").arg(path);
        break;
    case FileStatus::CannotWrite:
        message = QString("Nu am putut salva fișierul:\n%1").arg(path);
        break;
    case FileStatus::NotUtf8:
        message = QString("Fișierul nu este în UTF-8, deci nu îl deschid:\n%1").arg(path);
        break;
    case FileStatus::Ok:
        return;
    }
    QMessageBox::warning(this, "Eroare", message);
}
