#include "MainWindow.h"

#include "core/ClauseLibrary.h"
#include "core/ContractHtml.h"
#include "core/PdfExporter.h"
#include "VariableHighlighter.h"
#include "core/Contract.h"
#include "core/TemplateEngine.h"
#include "core/TextFile.h"
#include "ui/VariablesForm.h"
#include "ui/ContractDialog.h"
#include "ui/PartyPanel.h"
#include "core/Party.h"
#include "core/PartyFile.h"

#include <QAction>
#include <QCloseEvent>
#include <QDialog>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include <utility>

namespace {

// Folderul de date există înainte să deschidem setările din el.
QString ensureFolder(const QString &path)
{
    QDir().mkpath(path);
    return path;
}

// Dialog pentru fișierele .db. Sufixul .db se adaugă singur dacă utilizatorul nu îl scrie.
// Întoarce calea aleasă, sau un șir gol dacă utilizatorul a renunțat.
QString askDatabasePath(QWidget *parent, const QString &title, const QString &suggestedName,
                        QFileDialog::AcceptMode mode)
{
    QFileDialog dialog(parent, title);
    dialog.setAcceptMode(mode);
    dialog.setNameFilter(QStringLiteral("Șabloane (*.db)"));
    dialog.setDefaultSuffix(QStringLiteral("db"));
    if (mode == QFileDialog::AcceptOpen) {
        dialog.setFileMode(QFileDialog::ExistingFile);
    } else if (!suggestedName.isEmpty()) {
        dialog.selectFile(suggestedName + QStringLiteral(".db"));
    }
    if (dialog.exec() != QDialog::Accepted) {
        return QString();
    }
    const QStringList files = dialog.selectedFiles();
    return files.isEmpty() ? QString() : files.first();
}

} // namespace

MainWindow::MainWindow(const QString &libraryPath, const QString &dataPath, QWidget *parent)
    : QMainWindow(parent)
    , settings(ensureFolder(dataPath) + QStringLiteral("/settings.ini"), QSettings::IniFormat)
    , recent(&settings)
    , backups(QDir(dataPath).filePath(QStringLiteral("backup")))
{
    partiesPath = dataPath + QStringLiteral("/parti");
    library = ClauseLibrary::load(libraryPath);

    // Stânga: biblioteca, clauzele șablonului și contractele.
    libraryList = new QListWidget;
    libraryList->setObjectName(QStringLiteral("libraryList"));
    librarySearch = new QLineEdit;
    librarySearch->setObjectName(QStringLiteral("librarySearch"));
    librarySearch->setPlaceholderText(QStringLiteral("Caută clauză după titlu"));
    addClauseButton = new QPushButton(QStringLiteral("Adaugă în șablon"));
    addClauseButton->setObjectName(QStringLiteral("addClauseButton"));

    clauseList = new QListWidget;
    clauseList->setObjectName(QStringLiteral("clauseList"));
    removeClauseButton = new QPushButton(QStringLiteral("Șterge"));
    removeClauseButton->setObjectName(QStringLiteral("removeClauseButton"));
    moveUpButton = new QPushButton(QStringLiteral("Mută sus"));
    moveUpButton->setObjectName(QStringLiteral("moveUpButton"));
    moveDownButton = new QPushButton(QStringLiteral("Mută jos"));
    moveDownButton->setObjectName(QStringLiteral("moveDownButton"));

    contractList = new QListWidget;
    contractList->setObjectName(QStringLiteral("contractList"));
    newContractButton = new QPushButton(QStringLiteral("Contract nou"));
    newContractButton->setObjectName(QStringLiteral("newContractButton"));

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(new QLabel(QStringLiteral("Biblioteca de clauze")));
    leftLayout->addWidget(librarySearch);
    leftLayout->addWidget(libraryList);
    leftLayout->addWidget(addClauseButton);
    leftLayout->addWidget(new QLabel(QStringLiteral("Clauzele șablonului")));
    leftLayout->addWidget(clauseList);
    QHBoxLayout *clauseButtons = new QHBoxLayout;
    clauseButtons->addWidget(removeClauseButton);
    clauseButtons->addWidget(moveUpButton);
    clauseButtons->addWidget(moveDownButton);
    leftLayout->addLayout(clauseButtons);
    leftLayout->addWidget(new QLabel(QStringLiteral("Contracte")));
    leftLayout->addWidget(contractList);
    leftLayout->addWidget(newContractButton);

    QWidget *leftContent = new QWidget;
    leftContent->setLayout(leftLayout);
    QDockWidget *leftDock = new QDockWidget(QStringLiteral("Șablon și clauze"), this);
    leftDock->setObjectName(QStringLiteral("leftDock"));
    leftDock->setWidget(leftContent);
    addDockWidget(Qt::LeftDockWidgetArea, leftDock);

    // Centru: editorul și preview-ul, în două taburi.
    editor = new QPlainTextEdit;
    editor->setObjectName(QStringLiteral("editor"));
    // Variabilele {{NUME}} din editor se colorează. Documentul e părintele, deci highlighter-ul
    // se șterge odată cu el.
    new VariableHighlighter(editor->document());
    preview = new QPlainTextEdit;
    preview->setObjectName(QStringLiteral("preview"));
    preview->setReadOnly(true);
    tabs = new QTabWidget;
    tabs->setObjectName(QStringLiteral("tabs"));
    tabs->addTab(editor, QStringLiteral("Editor"));
    tabs->addTab(preview, QStringLiteral("Preview"));
    setCentralWidget(tabs);

    // Dreapta: formularul contractului și panoul părților.
    form = new VariablesForm;
    form->setObjectName(QStringLiteral("form"));
    exportPdfButton = new QPushButton(QStringLiteral("Exportă PDF"));
    exportPdfButton->setObjectName(QStringLiteral("exportPdfButton"));
    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->addWidget(form);
    rightLayout->addWidget(exportPdfButton);
    rightLayout->addStretch();
    QWidget *rightContent = new QWidget;
    rightContent->setLayout(rightLayout);
    QDockWidget *rightDock = new QDockWidget(QStringLiteral("Formular"), this);
    rightDock->setObjectName(QStringLiteral("rightDock"));
    rightDock->setWidget(rightContent);
    addDockWidget(Qt::RightDockWidgetArea, rightDock);
    partyPanel = new PartyPanel;
    partyPanel->setObjectName(QStringLiteral("partyPanel"));
    partyPanel->setFolder(partiesPath);
    QDockWidget *partyDock = new QDockWidget(QStringLiteral("Părți"), this);
    partyDock->setObjectName(QStringLiteral("partyDock"));
    partyDock->setWidget(partyPanel);
    addDockWidget(Qt::RightDockWidgetArea, partyDock);

    // Semnal -> slot: fiecare clic, schimbare de selecție, de text sau de valoare apelează o funcție.
    connect(libraryList, &QListWidget::currentRowChanged, this, &MainWindow::onLibraryRowChanged);
    connect(clauseList, &QListWidget::currentRowChanged, this, &MainWindow::onClauseRowChanged);
    connect(contractList, &QListWidget::currentRowChanged, this, &MainWindow::onContractRowChanged);
    connect(editor, &QPlainTextEdit::textChanged, this, &MainWindow::onEditorTextChanged);
    connect(form, &VariablesForm::valuesChanged, this, &MainWindow::onFormValuesChanged);
    connect(addClauseButton, &QPushButton::clicked, this, &MainWindow::addLibraryClause);
    connect(removeClauseButton, &QPushButton::clicked, this, &MainWindow::removeTemplateClause);
    connect(moveUpButton, &QPushButton::clicked, this, &MainWindow::moveTemplateClauseUp);
    connect(moveDownButton, &QPushButton::clicked, this, &MainWindow::moveTemplateClauseDown);
    connect(newContractButton, &QPushButton::clicked, this, &MainWindow::newContract);
    connect(exportPdfButton, &QPushButton::clicked, this, &MainWindow::exportPdf);
    connect(librarySearch, &QLineEdit::textChanged, this, &MainWindow::filterLibrary);

    for (const Clause &clause : library) {
        libraryList->addItem(clause.title);
    }

    // Bara de stare: câmpurile necompletate ale contractului selectat. Eticheta există înainte de
    // prima afișare, fiindcă selectElement() actualizează preview-ul și eticheta.
    missingLabel = new QLabel;
    missingLabel->setObjectName(QStringLiteral("missingLabel"));
    statusBar()->addPermanentWidget(missingLabel);

    createMenus();
    rebuildLists();
    selectElement(Selection::None, -1);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&File"));

    QAction *newAction = fileMenu->addAction(QStringLiteral("&New..."));
    newAction->setObjectName(QStringLiteral("newAction"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::newFile);

    QAction *openAction = fileMenu->addAction(QStringLiteral("&Open..."));
    openAction->setObjectName(QStringLiteral("openAction"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    // Recente, iar în ele submenul backup: fișierele șterse care au backup.
    recentMenu = fileMenu->addMenu(QStringLiteral("Open &recent"));
    recentMenu->setObjectName(QStringLiteral("recentMenu"));
    connect(recentMenu, &QMenu::aboutToShow, this, &MainWindow::refreshRecentMenu);

    backupMenu = new QMenu(QStringLiteral("backup"), recentMenu);
    backupMenu->setObjectName(QStringLiteral("backupMenu"));
    deleteMenu = new QMenu(QStringLiteral("Șterge backup"), backupMenu);
    deleteMenu->setObjectName(QStringLiteral("deleteMenu"));

    fileMenu->addSeparator();

    QAction *saveAction = fileMenu->addAction(QStringLiteral("&Save"));
    saveAction->setObjectName(QStringLiteral("saveAction"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);

    QAction *saveAsAction = fileMenu->addAction(QStringLiteral("Save &As..."));
    saveAsAction->setObjectName(QStringLiteral("saveAsAction"));
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);

    fileMenu->addSeparator();

    QAction *importAction = fileMenu->addAction(QStringLiteral("&Import clause (.txt)..."));
    importAction->setObjectName(QStringLiteral("importAction"));
    connect(importAction, &QAction::triggered, this, &MainWindow::importClause);

    exportAction = fileMenu->addAction(QStringLiteral("&Export selection (.txt)..."));
    exportAction->setObjectName(QStringLiteral("exportAction"));
    connect(exportAction, &QAction::triggered, this, &MainWindow::exportSelection);

    refreshRecentMenu();
}

void MainWindow::refreshRecentMenu()
{
    recentMenu->clear();

    const QStringList paths = recent.paths();
    if (paths.isEmpty()) {
        QAction *none = recentMenu->addAction(QStringLiteral("Niciun fișier recent"));
        none->setEnabled(false);
    }
    for (const QString &path : paths) {
        QAction *action = recentMenu->addAction(QDir::toNativeSeparators(path));
        connect(action, &QAction::triggered, this, [this, path]() { openTemplateAt(path); });
    }

    recentMenu->addSeparator();
    refreshBackupMenu();
    recentMenu->addMenu(backupMenu);
}

void MainWindow::refreshBackupMenu()
{
    // Restaurare: cele mai recente cinci fișiere șterse care au backup.
    backupMenu->clear();
    const QList<BackupEntry> deleted = backups.deletedEntries(5);
    if (deleted.isEmpty()) {
        QAction *none = backupMenu->addAction(QStringLiteral("Niciun fișier șters"));
        none->setEnabled(false);
    }
    for (const BackupEntry &entry : deleted) {
        QAction *action = backupMenu->addAction(QStringLiteral("Restaurează %1").arg(describe(entry)));
        connect(action, &QAction::triggered, this, [this, entry]() { restoreBackup(entry); });
    }

    // Ștergere: toate fișierele cu backup, ca să poți șterge definitiv orice.
    backupMenu->addSeparator();
    deleteMenu->clear();
    const QList<BackupEntry> all = backups.entries();
    if (all.isEmpty()) {
        QAction *none = deleteMenu->addAction(QStringLiteral("Niciun backup"));
        none->setEnabled(false);
    }
    for (const BackupEntry &entry : all) {
        QAction *action = deleteMenu->addAction(describe(entry));
        connect(action, &QAction::triggered, this, [this, entry]() { deleteBackup(entry); });
    }
    backupMenu->addMenu(deleteMenu);
}

QString MainWindow::describe(const BackupEntry &entry) const
{
    const QString name = QFileInfo(entry.originalPath).completeBaseName();
    const QString date = entry.lastBackup.toString(QStringLiteral("dd.MM.yyyy HH:mm"));
    const QString state = entry.originalExists ? QStringLiteral("există") : QStringLiteral("șters");
    return QStringLiteral("%1, ultimul backup %2 (%3)").arg(name, date, state);
}

void MainWindow::restoreBackup(const BackupEntry &entry)
{
    QString target = entry.originalPath;
    if (QFileInfo::exists(target)) {
        // Locul inițial e ocupat: utilizatorul alege altul. Nu suprascriem nimic.
        target = askDatabasePath(this, QStringLiteral("Restaurează backup-ul în"),
                                 QFileInfo(target).completeBaseName(), QFileDialog::AcceptSave);
        if (target.isEmpty()) {
            return;
        }
        if (QFileInfo::exists(target)) {
            showError(QStringLiteral("Există deja un fișier cu acest nume. Alege alt nume."));
            return;
        }
    }
    restoreBackupTo(entry, target);
}

bool MainWindow::restoreBackupTo(const BackupEntry &entry, const QString &target)
{
    if (!confirmDiscardChanges()) {
        return false;
    }
    if (!backups.restore(entry, target)) {
        showError(QStringLiteral("Nu am putut restaura backup-ul în:\n%1").arg(target));
        return false;
    }
    return openTemplateNow(target);
}

void MainWindow::deleteBackup(const BackupEntry &entry)
{
    // Ștergerea e definitivă. Confirmăm înainte, fiindcă nu se mai poate anula.
    const QString name = QFileInfo(entry.originalPath).completeBaseName();
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(QStringLiteral("Șterge backup"));
    box.setText(QStringLiteral("Ștergi definitiv toate versiunile de backup ale fișierului „%1”?\n\n"
                               "Fișierul original nu se șterge, dar backup-ul nu se mai poate recupera.")
                    .arg(name));
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    box.setDefaultButton(QMessageBox::No);
    box.button(QMessageBox::Yes)->setText(QStringLiteral("Șterge definitiv"));
    box.button(QMessageBox::No)->setText(QStringLiteral("Anulează"));
    if (static_cast<QMessageBox::StandardButton>(box.exec()) != QMessageBox::Yes) {
        return;
    }

    if (!backups.removeEntry(entry)) {
        showError(QStringLiteral("Nu am putut șterge backup-ul pentru „%1”.").arg(name));
    }
}

bool MainWindow::openTemplateAt(const QString &path)
{
    if (!confirmDiscardChanges()) {
        return false;
    }
    return openTemplateNow(path);
}

bool MainWindow::openTemplateNow(const QString &path)
{
    // Deschidem și încărcăm întâi în obiecte noi. Starea curentă rămâne intactă dacă ceva pică.
    DatabaseManager opened;
    Template loaded;
    if (!opened.open(path) || !opened.loadTemplate(&loaded)) {
        showError(QStringLiteral("Nu am putut deschide șablonul:\n%1\n\n%2").arg(path, opened.lastError()));
        return false;
    }

    db = std::move(opened);
    tpl = loaded;
    currentPath = path;
    recent.add(path);
    refreshAfterTemplateChange();
    migrateLegacyClients();
    return true;
}

bool MainWindow::newTemplateAt(const QString &path)
{
    if (!confirmDiscardChanges()) {
        return false;
    }
    if (QFileInfo::exists(path)) {
        showError(QStringLiteral("Există deja un fișier cu acest nume. Alege alt nume."));
        return false;
    }

    Template fresh;
    fresh.setName(QFileInfo(path).completeBaseName());
    DatabaseManager created;
    if (!created.open(path) || !created.saveTemplate(fresh)) {
        const QString message = created.lastError();
        created.close();
        QFile::remove(path); // fișierul a fost creat abia acum, deci îl putem șterge
        showError(QStringLiteral("Nu am putut crea șablonul:\n%1\n\n%2").arg(path, message));
        return false;
    }

    db = std::move(created);
    tpl = fresh;
    tpl.markSaved();
    currentPath = path;
    makeBackup(path);
    recent.add(path);
    refreshAfterTemplateChange();
    return true;
}

bool MainWindow::saveTo(const QString &path)
{
    // Fișierul deschis există încă: îl rescriem prin conexiunea deschisă. Dacă a fost șters din
    // afara aplicației, conexiunea ar scrie într-un fișier fără nume, deci îl creăm din nou.
    if (path == currentPath && QFileInfo::exists(path)) {
        if (!db.saveTemplate(tpl)) {
            showError(QStringLiteral("Nu am putut salva șablonul:\n%1\n\n%2").arg(path, db.lastError()));
            return false;
        }
        tpl.markSaved();
        makeBackup(path);
        recent.add(path);
        updateTitle();
        return true;
    }

    // Destinație nouă, sau fișierul deschis, dacă lipsește de pe disc. Dacă fișierul există deja,
    // conținutul lui intră întâi în backup.
    if (QFileInfo::exists(path) && !backups.backup(path)) {
        showError(QStringLiteral("Nu am putut face backup fișierului existent. Salvarea a fost oprită."));
        return false;
    }

    Template target = tpl;
    target.setName(QFileInfo(path).completeBaseName());
    DatabaseManager written;
    if (!written.open(path) || !written.saveTemplate(target)) {
        showError(QStringLiteral("Nu am putut salva șablonul:\n%1\n\n%2").arg(path, written.lastError()));
        return false;
    }

    db = std::move(written);
    target.markSaved();
    tpl = target;
    currentPath = path;
    makeBackup(path);
    recent.add(path);
    updateTitle();
    return true;
}

bool MainWindow::saveCurrent()
{
    return currentPath.isEmpty() ? chooseAndSave() : saveTo(currentPath);
}

bool MainWindow::chooseAndSave()
{
    const QString suggested = tpl.name().isEmpty() ? QStringLiteral("Șablon nou") : tpl.name();
    const QString path = askDatabasePath(this, QStringLiteral("Salvează șablonul"), suggested,
                                         QFileDialog::AcceptSave);
    return !path.isEmpty() && saveTo(path);
}

void MainWindow::makeBackup(const QString &path)
{
    if (!backups.backup(path)) {
        showError(QStringLiteral("Șablonul a fost salvat, dar nu am putut face backup-ul automat."));
    }
}

void MainWindow::refreshAfterTemplateChange()
{
    rebuildLists();
    selectElement(Selection::None, -1); // afișează și titlul
}

void MainWindow::updateTitle()
{
    QString title = QStringLiteral("MagicContract");
    if (!tpl.name().isEmpty()) {
        title += QStringLiteral(" - ") + tpl.name();
    }
    if (tpl.isModified()) {
        title += QStringLiteral(" *");
    }
    setWindowTitle(title);
}

void MainWindow::newFile()
{
    const QString path = askDatabasePath(this, QStringLiteral("Șablon nou"), QStringLiteral("Șablon nou"),
                                         QFileDialog::AcceptSave);
    if (!path.isEmpty()) {
        newTemplateAt(path);
    }
}

void MainWindow::openFile()
{
    const QString path = askDatabasePath(this, QStringLiteral("Deschide șablonul"), QString(),
                                         QFileDialog::AcceptOpen);
    if (!path.isEmpty()) {
        openTemplateAt(path);
    }
}

void MainWindow::saveFile()
{
    saveCurrent();
}

void MainWindow::saveFileAs()
{
    chooseAndSave();
}

void MainWindow::importClause()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Importă clauză din fișier text"),
                                                      QString(), QStringLiteral("Fișiere text (*.txt)"));
    if (!path.isEmpty()) {
        addClauseFromFile(path);
    }
}

void MainWindow::exportSelection()
{
    QString title;
    QString body;
    if (!selectedElement(&title, &body)) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Exportă în fișier text"),
                                                      title + QStringLiteral(".txt"),
                                                      QStringLiteral("Fișiere text (*.txt)"));
    if (!path.isEmpty()) {
        saveSelectedTo(path);
    }
}

// Căutarea în biblioteca de clauze: ascunde clauzele al căror titlu nu conține textul scris.
// Majusculele nu contează, nici diacriticele. Dacă selecția a rămas ascunsă, selectăm primul
// rând vizibil, ca „Adaugă în șablon" să lucreze pe clauza pe care o vede utilizatorul.
void MainWindow::filterLibrary(const QString &text)
{
    int firstVisible = -1;
    for (int row = 0; row < libraryList->count(); ++row) {
        QListWidgetItem *item = libraryList->item(row);
        const bool visible = item->text().contains(text, Qt::CaseInsensitive);
        item->setHidden(!visible);
        if (visible && firstVisible < 0) {
            firstVisible = row;
        }
    }

    QListWidgetItem *current = libraryList->currentItem();
    if (current && current->isHidden()) {
        libraryList->setCurrentRow(firstVisible); // -1 dacă nimic nu se potrivește
        if (firstVisible < 0) {
            refreshButtons(); // fără clauză selectată, „Adaugă în șablon" trebuie oprit
        }
    }
}

void MainWindow::exportPdf()
{
    if (selection != Selection::Contract) {
        return;
    }
    // Copie, ca să nu depindem de lista de contracte cât timp sunt deschise dialogurile.
    const Contract contract = tpl.contracts().at(selectedIndex);

    // Câmpurile goale rămân în PDF ca {{NUME}}. Întrebăm înainte, ca să nu exportăm din greșeală.
    const int missing = contract.missingVariables().size();
    if (missing > 0) {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(QStringLiteral("Exportă PDF"));
        box.setText((missing == 1 ? QStringLiteral("Mai este un câmp necompletat.")
                                  : QStringLiteral("Mai sunt %1 câmpuri necompletate.").arg(missing))
                    + QStringLiteral(" Exporți PDF-ul oricum?"));
        box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        box.setDefaultButton(QMessageBox::No);
        box.button(QMessageBox::Yes)->setText(QStringLiteral("Exportă"));
        box.button(QMessageBox::No)->setText(QStringLiteral("Anulează"));
        if (static_cast<QMessageBox::StandardButton>(box.exec()) != QMessageBox::Yes) {
            return;
        }
    }

    // Același tip de dialog ca la Save As: instanță proprie, cu sufixul .pdf adăugat automat.
    QFileDialog dialog(this, QStringLiteral("Exportă contractul în PDF"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilter(QStringLiteral("PDF (*.pdf)"));
    dialog.setDefaultSuffix(QStringLiteral("pdf"));
    dialog.selectFile(contract.title() + QStringLiteral(".pdf"));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return;
    }
    const QString path = dialog.selectedFiles().first();
    if (PdfExporter::write(ContractHtml::build(contract), path)) {
        statusBar()->showMessage(QStringLiteral("PDF exportat: %1").arg(path), 5000);
    } else {
        showError(QStringLiteral("Nu am putut scrie PDF-ul:\n%1").arg(path));
    }
}

bool MainWindow::confirmDiscardChanges()
{
    if (!tpl.isModified()) {
        return true; // nu avem ce pierde
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(QStringLiteral("Modificări nesalvate"));
    box.setText(QStringLiteral("Șablonul are modificări care nu sunt salvate. Vrei să le salvezi?"));
    box.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Save);
    box.button(QMessageBox::Save)->setText(QStringLiteral("Salvează"));
    box.button(QMessageBox::Discard)->setText(QStringLiteral("Nu salva"));
    box.button(QMessageBox::Cancel)->setText(QStringLiteral("Anulează"));

    switch (static_cast<QMessageBox::StandardButton>(box.exec())) {
    case QMessageBox::Save:
        return saveCurrent(); // continuăm doar dacă salvarea a reușit
    case QMessageBox::Discard:
        return true;
    default:
        return false; // Anulează: rămânem în șablonul curent
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscardChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::showError(const QString &message)
{
    QMessageBox::warning(this, QStringLiteral("Eroare"), message);
}

void MainWindow::showFileError(FileStatus status, const QString &path)
{
    QString message;
    switch (status) {
    case FileStatus::CannotRead:
        message = QStringLiteral("Nu am putut citi fișierul:\n%1").arg(path);
        break;
    case FileStatus::CannotWrite:
        message = QStringLiteral("Nu am putut salva fișierul:\n%1").arg(path);
        break;
    case FileStatus::NotUtf8:
        message = QStringLiteral("Fișierul nu este în UTF-8, deci nu îl deschid:\n%1").arg(path);
        break;
    case FileStatus::Ok:
        return;
    }
    showError(message);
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
    updateTitle();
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
    refreshMissingLabel(); // preview-ul și câmpurile goale se schimbă împreună
}

void MainWindow::refreshMissingLabel()
{
    if (selection != Selection::Contract) {
        missingLabel->clear();
        return;
    }
    const int missing = tpl.contracts().at(selectedIndex).missingVariables().size();
    if (missing == 0) {
        missingLabel->setStyleSheet(QString());
        missingLabel->setText(QString::fromUtf8("Toate câmpurile sunt completate"));
    } else {
        // Roșu, ca să se vadă că mai lipsesc date.
        missingLabel->setStyleSheet(QStringLiteral("color: #b00020; font-weight: bold;"));
        missingLabel->setText(QString::fromUtf8("Câmpuri necompletate: %1").arg(missing));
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
    exportAction->setEnabled(selection != Selection::None);
    exportPdfButton->setEnabled(contractSelected);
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
    updateTitle();
}

void MainWindow::onFormValuesChanged()
{
    if (selection != Selection::Contract) {
        return;
    }

    const QMap<QString, QString> values = form->values();
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        // Data de sfârșit se calculează din început și durată, deci nu o luăm din câmpul ei.
        if (it.key() == QLatin1String("DATA_SFARSIT")) {
            continue;
        }
        tpl.setContractValue(selectedIndex, it.key(), it.value());
    }
    // Afișăm data de sfârșit calculată acum, nu cea de dinainte.
    form->setFieldValue(QStringLiteral("DATA_SFARSIT"),
                        tpl.contracts().at(selectedIndex).values().value(QStringLiteral("DATA_SFARSIT")));
    refreshPreview();
    updateTitle();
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
    // Părțile din editor trebuie salvate, altfel contractul ia datele vechi din fișiere.
    if (!partyPanel->confirmDiscard()) {
        return;
    }
    const QString defaultTitle = QStringLiteral("Contract %1").arg(tpl.contracts().size() + 1);
    ContractDialog dialog(PartyFile::listFolder(partiesPath), defaultTitle, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    createContractWith(dialog.title().isEmpty() ? defaultTitle : dialog.title(),
                       dialog.arendatorPath(), dialog.arendasPath());
}

bool MainWindow::createContractWith(const QString &title, const QString &arendatorPath, const QString &arendasPath)
{
    Party arendator(QString(), PartyKind::Persoana);
    Party arendas(QString(), PartyKind::Companie);
    const Party *arendatorPart = nullptr;
    const Party *arendasPart = nullptr;
    QString error;
    if (!arendatorPath.isEmpty()) {
        if (!PartyFile::load(arendatorPath, &arendator, &error)) {
            showError(QStringLiteral("Nu am putut citi arendatorul:\n%1\n\n%2").arg(arendatorPath, error));
            return false;
        }
        arendatorPart = &arendator;
    }
    if (!arendasPath.isEmpty()) {
        if (!PartyFile::load(arendasPath, &arendas, &error)) {
            showError(QStringLiteral("Nu am putut citi arendașul:\n%1\n\n%2").arg(arendasPath, error));
            return false;
        }
        arendasPart = &arendas;
    }
    const int index = tpl.createContract(title, arendatorPart, arendasPart);
    rebuildLists();
    selectElement(Selection::Contract, index);
    return true;
}

void MainWindow::migrateLegacyClients()
{
    // Clienții salvați în șablonul vechi devin fișiere de părți, cu datele lor. Șablonul se salvează
    // după aceea, ca să nu se mute clienții a doua oară.
    if (tpl.clients().isEmpty()) {
        return;
    }
    for (const SavedClient &client : tpl.clients()) {
        Party party(client.name(), PartyKind::Persoana);
        party.setCreatedAt(client.createdAt());
        const QMap<QString, QString> values = client.values();
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            party.setValue(it.key(), it.value());
        }
        QString error;
        if (!PartyFile::save(PartyFile::newPathFor(partiesPath, client.name()), party, &error)) {
            showError(QStringLiteral("Nu am putut muta clientul „%1” într-un fișier de parte.\n\n%2")
                          .arg(client.name(), error));
            return;
        }
    }
    const int moved = tpl.clients().size();
    tpl.clearClients();
    partyPanel->refresh();
    if (!currentPath.isEmpty()) {
        saveTo(currentPath);
    }
    statusBar()->showMessage(QStringLiteral("Am mutat %1 clienți salvați în fișierele de părți.").arg(moved), 8000);
}


// Clauze și text (.txt): importul adaugă o clauză, exportul scrie elementul selectat.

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
        showError(QStringLiteral("Fișierul nu are titlu pe prima linie:\n%1").arg(path));
        return false;
    }

    clause.sourceFile = QFileInfo(path).fileName();
    tpl.addClause(clause);
    rebuildLists();
    selectElement(Selection::TemplateClause, static_cast<int>(tpl.clauses().size()) - 1);
    return true;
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
