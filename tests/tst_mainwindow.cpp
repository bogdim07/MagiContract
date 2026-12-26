#include <QDialog>
#include "core/BackupManager.h"
#include "core/Clause.h"
#include "core/DatabaseManager.h"
#include "core/Party.h"
#include "core/PartyFile.h"
#include "core/SavedClient.h"
#include "core/Template.h"
#include "ui/MainWindow.h"
#include "ui/VariablesForm.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QColor>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QPointer>
#include <QTimer>

#include <memory>

// Câte dialoguri (mesaje sau alegerea unui fișier) au primit un răspuns automat. Testele verifică
// numărul, ca să fie sigure că dialogul chiar a apărut.
static int dialogsAnswered = 0;

// Numărul testului care rulează. Un răspuns automat pus de un test care a eșuat devreme nu are
// voie să apese un dialog din testul următor, așa că răspunsurile vechi se ignoră.
static int testNumber = 0;

// Când apare un QMessageBox, apasă butonul cerut. Dialogul rulează o buclă de evenimente
// proprie, iar timerul ajunge să ruleze în ea, deci nu blochează testul.
static void answerMessageBox(QMessageBox::StandardButton button)
{
    const int test = testNumber;
    QTimer::singleShot(0, [button, test]() {
        if (test != testNumber) {
            return;
        }
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            auto *box = qobject_cast<QMessageBox *>(widget);
            if (box && box->isVisible() && box->button(button)) {
                ++dialogsAnswered;
                box->button(button)->click();
                return;
            }
        }
    });
}

// Scrie calea completă în câmpul de nume al dialogului și apasă Accept, ca un utilizator care tastează
// calea și apasă Enter. Totul se întâmplă într-un singur pas, deci dialogul nu poate reseta numele între
// timp. accept() e protejat în QFileDialog, deci îl apelăm prin sistemul de meta-obiecte.
static void chooseFileNow(QFileDialog *dialog, const QString &path)
{
    QLineEdit *name = dialog->findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
    if (!name) {
        name = dialog->findChild<QLineEdit *>();
    }
    if (!name) {
        return;
    }
    name->setText(path);
    ++dialogsAnswered;
    QMetaObject::invokeMethod(dialog, "accept");
}

// La fel ca answerMessageBox, dar pentru dialogul de fișiere (Deschide, Salvează ca, Exportă PDF):
// alege calea și apasă Accept. Dialogul poate apărea abia după alt dialog, deci verificăm din când
// în când, până îl găsim (aproximativ 3 secunde).
static void answerFileDialogWhenShown(const QString &path, int attemptsLeft, int test, int delayMs)
{
    QTimer::singleShot(delayMs, [path, attemptsLeft, test]() {
        if (test != testNumber) {
            return;
        }
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            auto *dialog = qobject_cast<QFileDialog *>(widget);
            if (dialog && dialog->isVisible()) {
                chooseFileNow(dialog, path);
                return;
            }
        }
        if (attemptsLeft > 0) {
            answerFileDialogWhenShown(path, attemptsLeft - 1, test, 10);
        }
    });
}

static void answerFileDialog(const QString &path)
{
    answerFileDialogWhenShown(path, 300, testNumber, 0);
}

// Scrie un fișier text UTF-8.
static void writeTextFile(const QString &path, const QString &text)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray bytes = text.toUtf8();
    QVERIFY(file.write(bytes) == bytes.size());
}

// Folderul cu clauzele de arendare, din proiect.
static QString libraryDir()
{
    return QStringLiteral(MAGIC_TEMPLATES_DIR);
}

// Găsește un widget după numele lui.
template <typename T>
static T *find(MainWindow &window, const char *name)
{
    return window.findChild<T *>(QString::fromLatin1(name));
}

// Completează un câmp din formular, ca și cum l-ar scrie utilizatorul. Întoarce false dacă
// câmpul nu există. Apelantul pune QVERIFY pe rezultat, ca testul să se oprească acolo.
static bool typeInField(MainWindow &window, const char *name, const QString &value)
{
    auto *field = window.findChild<QLineEdit *>(QString::fromLatin1(name));
    if (!field) {
        return false;
    }
    field->setText(value);
    return true;
}

// Textul din câmpul formularului cu numele dat. Dacă lipsește, întoarce un șir gol, iar
// comparația din test arată diferența fără să se oprească programul.
static QString fieldText(const VariablesForm *form, const QString &name)
{
    auto *field = form->findChild<QLineEdit *>(name);
    return field ? field->text() : QString();
}

// Un șablon cu clauzele date. Fiecare clauză are titlul dat și un corp scurt.
static Template templateWithClauses(const QStringList &titles)
{
    Template tpl;
    for (const QString &title : titles) {
        tpl.addClause(Clause{title, QStringLiteral("Corp"), QStringLiteral("test.txt")});
    }
    return tpl;
}

// Scrie un șablon direct în fișierul .db, fără fereastră. Numele șablonului e numele fișierului,
// ca la fișierele create de aplicație.
static bool writeTemplateFile(const QString &path, Template tpl)
{
    tpl.setName(QFileInfo(path).completeBaseName());
    DatabaseManager db;
    return db.open(path) && db.saveTemplate(tpl);
}

// Citește un șablon direct din fișierul .db, ca să verificăm ce s-a scris pe disc.
static bool readTemplateFile(const QString &path, Template *tpl)
{
    DatabaseManager db;
    return db.open(path) && db.loadTemplate(tpl);
}

// Câți pixeli din widget au culoarea variabilelor din editor (vezi VariableHighlighter).
static int variablePixels(QWidget *widget)
{
    const QColor wanted(QStringLiteral("#0b5394"));
    const QImage image = widget->grab().toImage();
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (qAbs(pixel.red() - wanted.red()) < 8 && qAbs(pixel.green() - wanted.green()) < 8
                && qAbs(pixel.blue() - wanted.blue()) < 8) {
                ++count;
            }
        }
    }
    return count;
}

// Adevărat dacă o versiune din folderul de backup are o clauză cu titlul dat.
static bool hasVersionWithClause(const QString &folder, const QString &title)
{
    const QStringList versions = QDir(folder).entryList({QStringLiteral("*.db")}, QDir::Files);
    for (const QString &version : versions) {
        Template tpl;
        if (!readTemplateFile(QDir(folder).filePath(version), &tpl)) {
            continue;
        }
        for (const Clause &clause : tpl.clauses()) {
            if (clause.title == title) {
                return true;
            }
        }
    }
    return false;
}

// Acțiunea din meniu al cărei text începe cu prefixul dat, sau nullptr.
static QAction *actionStartingWith(QMenu *menu, const QString &prefix)
{
    for (QAction *action : menu->actions()) {
        if (action->text().startsWith(prefix)) {
            return action;
        }
    }
    return nullptr;
}

// Meniul „Open recent" se reconstruiește când se deschide. Aici îl deschidem direct, fără ecran.
static QMenu *openRecentMenu(MainWindow &window)
{
    QMenu *recentMenu = window.findChild<QMenu *>(QStringLiteral("recentMenu"));
    if (recentMenu) {
        QMetaObject::invokeMethod(recentMenu, "aboutToShow");
    }
    return recentMenu;
}

// Răspunde „OK” la dialogul „Contract nou”, care se deschide la clic. Dialogul se închide
// în bucla de evenimente, deci apelul nu blochează testul.
static void acceptNewContractDialog()
{
    QTimer::singleShot(0, [] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            dialog->accept();
        }
    });
}

class TstMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void layoutHasThreePanels();
    void libraryShowsClausesFromFolder();
    void addLibraryClauseCopiesIt();
    void moveAndRemoveTemplateClauses();
    void newContractShowsFormAndPreview();
    void editingContractLeavesTemplateAlone();
    void formChangesUpdatePreviewAutomatically();
    void switchingSelectionKeepsEdits();
    void contractsKeepTheirOwnValues();
    void addClauseFromFileAddsTitledClause();
    void openingFileWithoutTitleShowsErrorAndChangesNothing();
    void saveSelectionWritesTitleAndBody();
    void exportActionFollowsSelection();
    void exportPdfButtonFollowsContractSelection();
    void exportPdfAsksBeforeExportingIncompleteContract();
    void exportPdfWritesCompleteContract();
    void exportPdfCanExportIncompleteContractWhenConfirmed();
    void missingFieldsAreCountedInStatusBar();
    void highlightingDoesNotMarkTemplateModified();
    void librarySearchFiltersByTitleIgnoringCase();
    void librarySearchSelectsFirstVisibleClause();
    void librarySearchWithoutMatchesStopsAdding();

    void newTemplateCreatesFileAndRecordsIt();
    void newTemplateRefusesExistingFile();
    void openActionAsksForFile();
    void saveWithoutFileAsksForName();
    void saveAsCopiesTemplateToNewFile();
    void saveToExistingFileBacksUpItsContentFirst();
    void saveRecreatesFileDeletedOutside();
    void openingAnotherFileAsksBeforeDiscardingChanges();
    void recentMenuListsOpenedFilesNewestFirst();

    void backupMenuRestoresDeletedTemplate();
    void backupMenuDeleteRemovesBackupButKeepsFile();
    void backupDeleteCanBeCancelled();

    void closingWithoutChangesDoesNotAsk();
    void closingWithChangesCanBeDiscarded();
    void closingWithChangesCanBeCancelled();
    void closingSavesChangesWhenAsked();

private:
    QString dataPath() const;
    QString templatePath(const QString &name) const;

    std::unique_ptr<QTemporaryDir> workDir;  // fișierele testului; se șterg după fiecare test
    void contractFromPartiesFillsFormAndText();
    void migrationMovesSavedClientsToPartyFiles();
    void endDateFollowsFormFields();
};

void TstMainWindow::init()
{
    ++testNumber;
    // Fiecare test are propriul folder: fișierele .db, setările și backup-urile.
    // Testele nu ating datele reale ale aplicației.
    workDir = std::make_unique<QTemporaryDir>();
    QVERIFY(workDir->isValid());
}

void TstMainWindow::cleanup()
{
    workDir.reset();
}

QString TstMainWindow::dataPath() const
{
    return workDir->filePath(QStringLiteral("date"));
}

QString TstMainWindow::templatePath(const QString &name) const
{
    return workDir->filePath(name);
}

void TstMainWindow::layoutHasThreePanels()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    QVERIFY(find<QDockWidget>(window, "leftDock"));
    QVERIFY(find<QDockWidget>(window, "rightDock"));

    auto *tabs = find<QTabWidget>(window, "tabs");
    QVERIFY(tabs);
    QCOMPARE(tabs->count(), 2);
    QCOMPARE(tabs->tabText(0), QStringLiteral("Editor"));
    QCOMPARE(tabs->tabText(1), QStringLiteral("Preview"));
}

void TstMainWindow::libraryShowsClausesFromFolder()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    QVERIFY(library);
    QCOMPARE(library->count(), 5);
    QCOMPARE(library->item(0)->text(), QString::fromUtf8("Părțile contractante"));
}

void TstMainWindow::addLibraryClauseCopiesIt()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QVERIFY(library && clauses && addButton && editor);

    library->setCurrentRow(1);
    QTest::mouseClick(addButton, Qt::LeftButton);

    QCOMPARE(clauses->count(), 1);
    QCOMPARE(clauses->item(0)->text(), QString::fromUtf8("Obiectul arendării"));
    // Clauza nou adăugată este selectată, deci editorul arată textul ei și se poate edita.
    QVERIFY(editor->toPlainText().startsWith(QString::fromUtf8("ARENDATORUL dă")));
    QVERIFY(!editor->isReadOnly());
}

void TstMainWindow::moveAndRemoveTemplateClauses()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *removeButton = find<QPushButton>(window, "removeClauseButton");
    auto *moveUpButton = find<QPushButton>(window, "moveUpButton");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QVERIFY(library && clauses && addButton && removeButton && moveUpButton && editor);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    library->setCurrentRow(1);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QCOMPARE(clauses->count(), 2);

    // Mutăm a doua clauză în sus. Selecția urmărește clauza mutată.
    clauses->setCurrentRow(1);
    QTest::mouseClick(moveUpButton, Qt::LeftButton);
    QCOMPARE(clauses->item(0)->text(), QString::fromUtf8("Obiectul arendării"));
    QCOMPARE(clauses->item(1)->text(), QString::fromUtf8("Părțile contractante"));
    QCOMPARE(clauses->currentRow(), 0);

    // Ștergem clauza selectată. Fără selecție, editorul rămâne gol și fără text editabil.
    QTest::mouseClick(removeButton, Qt::LeftButton);
    QCOMPARE(clauses->count(), 1);
    QCOMPARE(clauses->item(0)->text(), QString::fromUtf8("Părțile contractante"));
    QVERIFY(editor->toPlainText().isEmpty());
    QVERIFY(editor->isReadOnly());
}

void TstMainWindow::newContractShowsFormAndPreview()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *contracts = find<QListWidget>(window, "contractList");
    auto *preview = find<QPlainTextEdit>(window, "preview");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(library && addButton && newContractButton && contracts && preview && form);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    QCOMPARE(contracts->count(), 1);
    QCOMPARE(contracts->item(0)->text(), QStringLiteral("Contract 1"));
    // Formularul are câte un câmp pentru fiecare variabilă a contractului.
    QVERIFY(form->findChild<QLineEdit *>(QStringLiteral("NUME_ARENDATOR")));
    // Fără valori, preview-ul păstrează variabilele.
    QVERIFY(preview->toPlainText().contains(QString::fromUtf8("Arendatorul: {{NUME_ARENDATOR}}")));
}

void TstMainWindow::editingContractLeavesTemplateAlone()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(library && clauses && addButton && newContractButton && editor && form);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    // Edităm contractul: apare o variabilă nouă, care trebuie să ajungă în formular.
    editor->setPlainText(QStringLiteral("Text propriu {{DATA_NOUA}}"));
    QVERIFY(form->findChild<QLineEdit *>(QStringLiteral("DATA_NOUA")));

    // Clauza din șablon rămâne cu textul original.
    clauses->setCurrentRow(0);
    QVERIFY(editor->toPlainText().startsWith(QString::fromUtf8("Arendatorul:")));
}

void TstMainWindow::formChangesUpdatePreviewAutomatically()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *preview = find<QPlainTextEdit>(window, "preview");
    QVERIFY(library && addButton && newContractButton && preview);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    // Nu apăsăm niciun buton: preview-ul trebuie să se actualizeze singur.
    QVERIFY(typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion Popescu")));
    QVERIFY(preview->toPlainText().contains(QString::fromUtf8("Arendatorul: Ion Popescu,")));
}

void TstMainWindow::switchingSelectionKeepsEdits()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *contracts = find<QListWidget>(window, "contractList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QVERIFY(library && clauses && contracts && addButton && newContractButton && editor);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    editor->setPlainText(QStringLiteral("Text editat"));

    // Creăm un contract: copia lui are doar corpul clauzei, fără titlu.
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text editat"));

    // Înapoi la clauză: textul editat e încă acolo.
    clauses->setCurrentRow(0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text editat"));

    // Și înapoi la contract: textul lui este cel copiat, fără titlu.
    contracts->setCurrentRow(0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text editat"));
}

void TstMainWindow::contractsKeepTheirOwnValues()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *contracts = find<QListWidget>(window, "contractList");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(library && addButton && newContractButton && contracts && form);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QVERIFY(typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion")));

    // Contractul 2 are același formular, dar fără valorile contractului 1.
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(fieldText(form, QStringLiteral("NUME_ARENDATOR")), QString());

    // Revenim la contractul 1: valoarea „Ion" trebuie să fie din nou acolo.
    contracts->setCurrentRow(0);
    QCOMPARE(fieldText(form, QStringLiteral("NUME_ARENDATOR")),
             QStringLiteral("Ion"));
}

void TstMainWindow::addClauseFromFileAddsTitledClause()
{
    const QString path = templatePath(QStringLiteral("clauza.txt"));
    writeTextFile(path, QStringLiteral("Clauza nouă\nText nou"));

    MainWindow window(libraryDir(), dataPath());
    window.show();

    QVERIFY(window.addClauseFromFile(path));

    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QCOMPARE(clauses->count(), 1);
    QCOMPARE(clauses->item(0)->text(), QString::fromUtf8("Clauza nouă"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text nou"));
}

void TstMainWindow::openingFileWithoutTitleShowsErrorAndChangesNothing()
{
    const QString path = templatePath(QStringLiteral("fara_titlu.txt"));
    writeTextFile(path, QStringLiteral("\nText fără titlu"));

    MainWindow window(libraryDir(), dataPath());
    window.show();

    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Ok);
    QVERIFY(!window.addClauseFromFile(path));
    QCOMPARE(dialogsAnswered, 1);

    auto *clauses = find<QListWidget>(window, "clauseList");
    QCOMPARE(clauses->count(), 0);
}

void TstMainWindow::saveSelectionWritesTitleAndBody()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QVERIFY(library && addButton && clauses && editor);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    const QString out = templatePath(QStringLiteral("iesire.txt"));
    QVERIFY(window.saveSelectedTo(out));

    // Fișierul conține titlul, pe prima linie, apoi textul clauzei.
    QFile file(out);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(file.readAll()),
             clauses->item(0)->text() + QStringLiteral("\n") + editor->toPlainText());
}

void TstMainWindow::exportActionFollowsSelection()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *action = find<QAction>(window, "exportAction");
    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *removeButton = find<QPushButton>(window, "removeClauseButton");
    QVERIFY(action && library && addButton && removeButton);

    // Fără nimic selectat, Export nu are ce exporta.
    QVERIFY(!action->isEnabled());

    library->setCurrentRow(0);
    QVERIFY(action->isEnabled());

    QTest::mouseClick(addButton, Qt::LeftButton);
    QVERIFY(action->isEnabled());

    QTest::mouseClick(removeButton, Qt::LeftButton);
    QVERIFY(!action->isEnabled());
}

void TstMainWindow::exportPdfButtonFollowsContractSelection()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *exportButton = find<QPushButton>(window, "exportPdfButton");
    QVERIFY(library && addButton && newContractButton && exportButton);

    // PDF-ul se exportă doar din contract. Fără selecție sau cu o clauză din șablon, butonul e oprit.
    QVERIFY(!exportButton->isEnabled());
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QVERIFY(!exportButton->isEnabled());
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QVERIFY(exportButton->isEnabled());
}

void TstMainWindow::exportPdfAsksBeforeExportingIncompleteContract()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *exportButton = find<QPushButton>(window, "exportPdfButton");
    QVERIFY(library && addButton && newContractButton && exportButton);

    // Clauza 01 are variabile, deci contractul are câmpuri goale.
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    // Răspundem „Anulează". Dialogul de fișier nu apare, deci nu se scrie nimic.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::No);
    QTest::mouseClick(exportButton, Qt::LeftButton);
    QCOMPARE(dialogsAnswered, 1);
}

void TstMainWindow::exportPdfWritesCompleteContract()
{
    // Clauza nu are variabile, deci contractul nu are câmpuri goale și nu se mai întreabă nimic.
    const QString clausePath = templatePath(QStringLiteral("fara_variabile.txt"));
    writeTextFile(clausePath, QStringLiteral("Clauza simplă\nText fără nicio variabilă."));

    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.addClauseFromFile(clausePath));

    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *exportButton = find<QPushButton>(window, "exportPdfButton");
    QVERIFY(newContractButton && exportButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    const QString path = templatePath(QStringLiteral("contract.pdf"));
    dialogsAnswered = 0;
    answerFileDialog(path);
    QTest::mouseClick(exportButton, Qt::LeftButton);
    QCOMPARE(dialogsAnswered, 1);

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.read(5), QByteArray("%PDF-"));
}

void TstMainWindow::exportPdfCanExportIncompleteContractWhenConfirmed()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *exportButton = find<QPushButton>(window, "exportPdfButton");
    QVERIFY(library && addButton && newContractButton && exportButton);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    // Răspundem „Exportă" la întrebare, apoi alegem calea în dialogul de fișier.
    const QString path = templatePath(QStringLiteral("cu_goluri.pdf"));
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Yes);
    answerFileDialog(path);
    QTest::mouseClick(exportButton, Qt::LeftButton);
    QCOMPARE(dialogsAnswered, 2);
    QVERIFY(QFileInfo::exists(path));
}

void TstMainWindow::missingFieldsAreCountedInStatusBar()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *status = find<QLabel>(window, "missingLabel");
    QVERIFY(library && addButton && newContractButton && status);

    // Fără contract selectat, bara de stare nu spune nimic.
    QVERIFY(status->text().isEmpty());
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QVERIFY(status->text().isEmpty());

    // Clauza 01 are șase variabile, deci contractul are șase câmpuri goale.
    acceptNewContractDialog();
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(status->text(), QString::fromUtf8("Câmpuri necompletate: 6"));

    // O valoare completată scade numărul, iar una goală îl mărește la loc.
    QVERIFY(typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion Popescu")));
    QCOMPARE(status->text(), QString::fromUtf8("Câmpuri necompletate: 5"));
    QVERIFY(typeInField(window, "NUME_ARENDATOR", QString()));
    QCOMPARE(status->text(), QString::fromUtf8("Câmpuri necompletate: 6"));

    // Cu toate câmpurile completate, bara spune că totul e gata.
    for (const char *name : {"NUME_ARENDATOR", "CUI_ARENDATOR", "ADRESA_ARENDATOR",
                             "NUME_ARENDAS", "CUI_ARENDAS", "ADRESA_ARENDAS"}) {
        QVERIFY(typeInField(window, name, QStringLiteral("x")));
    }
    QCOMPARE(status->text(), QString::fromUtf8("Toate câmpurile sunt completate"));
}

void TstMainWindow::highlightingDoesNotMarkTemplateModified()
{
    const QString path = templatePath(QStringLiteral("evidentiere.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QAction *save = find<QAction>(window, "saveAction");
    QVERIFY(library && addButton && clauses && editor && save);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    save->trigger();
    QVERIFY(!window.windowTitle().endsWith(QStringLiteral(" *")));

    // Clauza 01 începe cu variabila {{NUME_ARENDATOR}}. Editorul o colorează, dar șablonul rămâne nemodificat.
    clauses->setCurrentRow(0);
    QVERIFY(variablePixels(editor) > 0);
    QVERIFY(!window.windowTitle().endsWith(QStringLiteral(" *")));
}

void TstMainWindow::librarySearchFiltersByTitleIgnoringCase()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *search = find<QLineEdit>(window, "librarySearch");
    QVERIFY(library && search);

    // Fără majuscule, cu diacritice: „PĂRȚILE" găsește „Părțile contractante", și doar pe ea.
    search->setText(QString::fromUtf8("PĂRȚILE"));
    QVERIFY(!library->item(0)->isHidden());
    for (int row = 1; row < library->count(); ++row) {
        QVERIFY(library->item(row)->isHidden());
    }

    // Golirea câmpului arată din nou toate clauzele.
    search->clear();
    for (int row = 0; row < library->count(); ++row) {
        QVERIFY(!library->item(row)->isHidden());
    }
}

void TstMainWindow::librarySearchSelectsFirstVisibleClause()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *search = find<QLineEdit>(window, "librarySearch");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *clauses = find<QListWidget>(window, "clauseList");
    QVERIFY(library && search && addButton && clauses);

    // Selectăm prima clauză, apoi căutăm alta. Prima e ascunsă, deci selecția trece pe „Obiectul arendării".
    library->setCurrentRow(0);
    search->setText(QString::fromUtf8("obiect"));
    QCOMPARE(library->currentRow(), 1);
    QVERIFY(addButton->isEnabled());

    // „Adaugă în șablon" adaugă exact clauza vizibilă.
    QTest::mouseClick(addButton, Qt::LeftButton);
    QCOMPARE(clauses->count(), 1);
    QCOMPARE(clauses->item(0)->text(), QString::fromUtf8("Obiectul arendării"));
}

void TstMainWindow::librarySearchWithoutMatchesStopsAdding()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *search = find<QLineEdit>(window, "librarySearch");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && search && addButton);

    // Nicio clauză nu se potrivește, deci nu mai există nimic de adăugat.
    library->setCurrentRow(0);
    search->setText(QStringLiteral("nimic-de-gasit"));
    QVERIFY(!addButton->isEnabled());
}

void TstMainWindow::newTemplateCreatesFileAndRecordsIt()
{
    const QString path = templatePath(QStringLiteral("nou.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();

    QVERIFY(window.newTemplateAt(path));
    QVERIFY(QFileInfo::exists(path));
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - nou"));

    // Fișierul e un șablon gol, cu numele fișierului.
    Template tpl;
    QVERIFY(readTemplateFile(path, &tpl));
    QCOMPARE(tpl.name(), QStringLiteral("nou"));
    QVERIFY(tpl.clauses().isEmpty());
    QVERIFY(tpl.contracts().isEmpty());

    // Șablonul apare primul în „Open recent".
    QMenu *recentMenu = openRecentMenu(window);
    QVERIFY(recentMenu);
    QVERIFY(!recentMenu->actions().isEmpty());
    QCOMPARE(recentMenu->actions().first()->text(), QDir::toNativeSeparators(path));
}

void TstMainWindow::newTemplateRefusesExistingFile()
{
    const QString path = templatePath(QStringLiteral("exista.db"));
    QVERIFY(writeTemplateFile(path, templateWithClauses({QStringLiteral("Veche")})));

    MainWindow window(libraryDir(), dataPath());
    window.show();

    // Nu suprascriem un fișier existent: apare o eroare, iar fișierul rămâne cum era.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Ok);
    QVERIFY(!window.newTemplateAt(path));
    QCOMPARE(dialogsAnswered, 1);

    Template tpl;
    QVERIFY(readTemplateFile(path, &tpl));
    QCOMPARE(tpl.clauses().size(), qsizetype(1));
}

void TstMainWindow::openActionAsksForFile()
{
    const QString path = templatePath(QStringLiteral("deschis.db"));
    QVERIFY(writeTemplateFile(path, templateWithClauses({QStringLiteral("Unu"), QStringLiteral("Doi")})));

    MainWindow window(libraryDir(), dataPath());
    window.show();

    QAction *open = find<QAction>(window, "openAction");
    auto *clauses = find<QListWidget>(window, "clauseList");
    QVERIFY(open && clauses);

    dialogsAnswered = 0;
    answerFileDialog(path);
    open->trigger();

    QCOMPARE(dialogsAnswered, 1);
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - deschis"));
    QCOMPARE(clauses->count(), 2);
}

void TstMainWindow::saveWithoutFileAsksForName()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    // Șablon nou, fără fișier: Save cere unde să salveze.
    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QAction *save = find<QAction>(window, "saveAction");
    QVERIFY(library && addButton && save);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    const QString path = templatePath(QStringLiteral("fara_fisier.db"));
    dialogsAnswered = 0;
    answerFileDialog(path);
    save->trigger();

    QCOMPARE(dialogsAnswered, 1);
    Template tpl;
    QVERIFY(readTemplateFile(path, &tpl));
    QCOMPARE(tpl.clauses().size(), qsizetype(1));
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - fara_fisier"));
}

void TstMainWindow::saveAsCopiesTemplateToNewFile()
{
    const QString original = templatePath(QStringLiteral("initial.db"));
    const QString copy = templatePath(QStringLiteral("copie.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(original));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QAction *save = find<QAction>(window, "saveAction");
    QVERIFY(library && addButton && save);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    // Save As: copia primește tot șablonul, iar fișierul vechi rămâne neschimbat.
    QVERIFY(window.saveTo(copy));
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - copie"));

    Template fromCopy;
    QVERIFY(readTemplateFile(copy, &fromCopy));
    QCOMPARE(fromCopy.clauses().size(), qsizetype(1));
    Template fromOriginal;
    QVERIFY(readTemplateFile(original, &fromOriginal));
    QVERIFY(fromOriginal.clauses().isEmpty());

    // De acum, Save scrie în copie, nu în fișierul vechi.
    library->setCurrentRow(1);
    QTest::mouseClick(addButton, Qt::LeftButton);
    save->trigger();

    QVERIFY(readTemplateFile(copy, &fromCopy));
    QCOMPARE(fromCopy.clauses().size(), qsizetype(2));
    QVERIFY(readTemplateFile(original, &fromOriginal));
    QVERIFY(fromOriginal.clauses().isEmpty());
}

void TstMainWindow::saveToExistingFileBacksUpItsContentFirst()
{
    const QString existing = templatePath(QStringLiteral("vechi.db"));
    const QString other = templatePath(QStringLiteral("nou.db"));
    QVERIFY(writeTemplateFile(existing, templateWithClauses({QStringLiteral("Clauza veche")})));

    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(other));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && addButton);
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    // Salvăm peste un fișier existent. Conținutul lui vechi trebuie să ajungă în backup.
    QVERIFY(window.saveTo(existing));

    Template now;
    QVERIFY(readTemplateFile(existing, &now));
    QCOMPARE(now.clauses().size(), qsizetype(1));
    QCOMPARE(now.clauses().first().title, QString::fromUtf8("Părțile contractante"));

    QString folder;
    const BackupManager backups(dataPath() + QStringLiteral("/backup"));
    for (const BackupEntry &entry : backups.entries()) {
        if (entry.originalPath == existing) {
            folder = entry.folder;
        }
    }
    QVERIFY(!folder.isEmpty());
    QVERIFY(hasVersionWithClause(folder, QStringLiteral("Clauza veche")));
}

void TstMainWindow::saveRecreatesFileDeletedOutside()
{
#ifdef Q_OS_WIN
    // Windows nu șterge un fișier SQLite deschis, deci aplicația nu poate fi ținută deschisă pe un fișier șters din afară.
    QSKIP("Pe Windows, fișierul deschis de aplicație nu se poate șterge din afara ei.");
#endif
    const QString path = templatePath(QStringLiteral("sters_afara.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QAction *save = find<QAction>(window, "saveAction");
    QVERIFY(library && addButton && save);

    // Utilizatorul șterge fișierul din afara aplicației, iar aplicația rămâne deschisă pe el.
    QVERIFY(QFile::remove(path));

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    // Save trebuie să scrie din nou fișierul, cu ce vede utilizatorul. Nu are voie să scrie
    // într-un fișier șters și să mintă că a reușit. Dacă apare o eroare, o închidem și testul pică.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Ok);
    save->trigger();
    QCOMPARE(dialogsAnswered, 0);

    Template tpl;
    QVERIFY(readTemplateFile(path, &tpl));
    QCOMPARE(tpl.clauses().size(), qsizetype(1));
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - sters_afara"));
}

void TstMainWindow::openingAnotherFileAsksBeforeDiscardingChanges()
{
    const QString first = templatePath(QStringLiteral("primul.db"));
    const QString second = templatePath(QStringLiteral("al_doilea.db"));
    QVERIFY(writeTemplateFile(second, templateWithClauses({QStringLiteral("Unu"), QStringLiteral("Doi")})));

    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(first));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *clauses = find<QListWidget>(window, "clauseList");
    QVERIFY(library && addButton && clauses);

    // Modificare nesalvată în primul șablon.
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    // Anulează: rămânem în primul șablon, cu modificarea lui.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Cancel);
    QVERIFY(!window.openTemplateAt(second));
    QCOMPARE(dialogsAnswered, 1);
    QCOMPARE(clauses->count(), 1);
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - primul *"));

    // Nu salva: modificarea se pierde, iar al doilea șablon se deschide.
    answerMessageBox(QMessageBox::Discard);
    QVERIFY(window.openTemplateAt(second));
    QCOMPARE(dialogsAnswered, 2);
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - al_doilea"));
    QCOMPARE(clauses->count(), 2);
}

void TstMainWindow::recentMenuListsOpenedFilesNewestFirst()
{
    const QString first = templatePath(QStringLiteral("prima.db"));
    const QString second = templatePath(QStringLiteral("a_doua.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(first));
    QVERIFY(window.newTemplateAt(second));

    QMenu *recentMenu = openRecentMenu(window);
    QVERIFY(recentMenu);
    const QList<QAction *> actions = recentMenu->actions();
    QVERIFY(actions.size() >= 2);
    QCOMPARE(actions.at(0)->text(), QDir::toNativeSeparators(second));
    QCOMPARE(actions.at(1)->text(), QDir::toNativeSeparators(first));

    // Clic pe fișierul mai vechi: se deschide în fereastră.
    actions.at(1)->trigger();
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - prima"));
}

void TstMainWindow::backupMenuRestoresDeletedTemplate()
{
    const QString path = templatePath(QStringLiteral("arendare_sters.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && addButton);
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QVERIFY(window.saveTo(path));

    // Cât timp fișierul există, nu apare la restaurare.
    QMenu *recentMenu = openRecentMenu(window);
    QMenu *backupMenu = find<QMenu>(window, "backupMenu");
    QVERIFY(recentMenu && backupMenu);
    QVERIFY(!actionStartingWith(backupMenu, QString::fromUtf8("Restaurează ")));

    // Aplicația trece pe alt șablon, ca să nu țină fișierul deschis. Windows nu șterge un fișier deschis.
    QVERIFY(window.newTemplateAt(templatePath(QStringLiteral("altul.db"))));

    // Utilizatorul șterge fișierul din afara aplicației.
    QVERIFY(QFile::remove(path));
    openRecentMenu(window);
    QAction *restore = actionStartingWith(backupMenu, QString::fromUtf8("Restaurează arendare_sters,"));
    QVERIFY(restore);
    restore->trigger();

    // Fișierul e înapoi, cu conținutul ultimului backup, și e deschis în fereastră.
    QVERIFY(QFileInfo::exists(path));
    QCOMPARE(find<QListWidget>(window, "clauseList")->count(), 1);
    QCOMPARE(window.windowTitle(), QStringLiteral("MagiContract - arendare_sters"));
}

void TstMainWindow::backupMenuDeleteRemovesBackupButKeepsFile()
{
    const QString path = templatePath(QStringLiteral("pastrat.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    openRecentMenu(window);
    QMenu *deleteMenu = find<QMenu>(window, "deleteMenu");
    QVERIFY(deleteMenu);
    QAction *remove = actionStartingWith(deleteMenu, QStringLiteral("pastrat,"));
    QVERIFY(remove);

    // Confirmăm ștergerea definitivă a backup-ului.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Yes);
    remove->trigger();
    QCOMPARE(dialogsAnswered, 1);

    // Fișierul original rămâne, dar backup-ul a dispărut din listă.
    QVERIFY(QFileInfo::exists(path));
    const BackupManager backups(dataPath() + QStringLiteral("/backup"));
    QVERIFY(backups.entries().isEmpty());
    openRecentMenu(window);
    QVERIFY(!actionStartingWith(find<QMenu>(window, "deleteMenu"), QStringLiteral("pastrat,")));
}

void TstMainWindow::backupDeleteCanBeCancelled()
{
    const QString path = templatePath(QStringLiteral("ramane.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    openRecentMenu(window);
    QMenu *deleteMenu = find<QMenu>(window, "deleteMenu");
    QVERIFY(deleteMenu);
    QAction *remove = actionStartingWith(deleteMenu, QStringLiteral("ramane,"));
    QVERIFY(remove);

    // Răspundem „Anulează": nimic nu se șterge.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::No);
    remove->trigger();
    QCOMPARE(dialogsAnswered, 1);

    const BackupManager backups(dataPath() + QStringLiteral("/backup"));
    QCOMPARE(backups.entries().size(), qsizetype(1));
    QVERIFY(QFileInfo::exists(path));
}

void TstMainWindow::closingWithoutChangesDoesNotAsk()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    // Nu apare niciun dialog. Dacă ar apărea, testul s-ar bloca și l-ar opri limita de timp din CTest.
    QVERIFY(window.close());
    QVERIFY(!window.isVisible());
}

void TstMainWindow::closingWithChangesCanBeDiscarded()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    // Adăugarea unei clauze schimbă șablonul.
    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && addButton);
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Discard);
    QVERIFY(window.close());
    QCOMPARE(dialogsAnswered, 1);
    QVERIFY(!window.isVisible());
}

void TstMainWindow::closingWithChangesCanBeCancelled()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && addButton);
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Cancel);
    QVERIFY(!window.close());
    QCOMPARE(dialogsAnswered, 1);
    QVERIFY(window.isVisible());
}

void TstMainWindow::closingSavesChangesWhenAsked()
{
    const QString path = templatePath(QStringLiteral("inchidere.db"));
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.newTemplateAt(path));

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(library && addButton);
    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    // Salvează: modificarea ajunge în fișier, apoi fereastra se închide.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Save);
    QVERIFY(window.close());
    QCOMPARE(dialogsAnswered, 1);

    Template saved;
    QVERIFY(readTemplateFile(path, &saved));
    QCOMPARE(saved.clauses().size(), qsizetype(1));
}

void TstMainWindow::contractFromPartiesFillsFormAndText()
{
    MainWindow window(libraryDir(), dataPath());
    window.show();
    Party arendator(QStringLiteral("Ion Popescu"), PartyKind::Persoana);
    arendator.setValue(QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu"));
    ParcelRow parcel;
    parcel.tarla = QStringLiteral("12");
    parcel.parcela = QStringLiteral("45");
    parcel.suprafata = 2.5;
    parcel.vecinNord = QStringLiteral("drum");
    arendator.setParcels({parcel});
    Party arendas(QStringLiteral("Firma"), PartyKind::Companie);
    arendas.setValue(QStringLiteral("NUME_ASOCIATIE"), QStringLiteral("Firma SRL"));
    const QString arendatorFile = dataPath() + QStringLiteral("/parti/ion.db");
    const QString arendasFile = dataPath() + QStringLiteral("/parti/firma.db");
    QVERIFY(PartyFile::save(arendatorFile, arendator));
    QVERIFY(PartyFile::save(arendasFile, arendas));

    QVERIFY(window.createContractWith(QStringLiteral("Contract A"), arendatorFile, arendasFile));
    auto *editor = find<QPlainTextEdit>(window, "editor");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(editor && form);
    QVERIFY(editor->toPlainText().contains(QStringLiteral("# Terenul în suprafață de 2,50 ha")));
    QCOMPARE(fieldText(form, QStringLiteral("NUME_ARENDATOR")), QStringLiteral("Ion Popescu"));
    QCOMPARE(fieldText(form, QStringLiteral("NUME_ASOCIATIE")), QStringLiteral("Firma SRL"));
    QCOMPARE(fieldText(form, QStringLiteral("SUPRAFATA_TOTALA")), QStringLiteral("2,50"));
}

void TstMainWindow::migrationMovesSavedClientsToPartyFiles()
{
    const QString oldTemplate = templatePath(QStringLiteral("vechi.db"));
    {
        DatabaseManager db;
        QVERIFY(db.open(oldTemplate));
        Template tpl;
        QMap<QString, QString> values{{QStringLiteral("NUME_ARENDATOR"), QStringLiteral("Ion Popescu")},
                                      {QStringLiteral("CNP"), QStringLiteral("1800101000000")}};
        tpl.addClient(SavedClient(QStringLiteral("Ion Popescu"), values));
        QVERIFY(db.saveTemplate(tpl));
        db.close();
    }
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.openTemplateAt(oldTemplate));

    const QList<PartyFile::Info> parties = PartyFile::listFolder(dataPath() + QStringLiteral("/parti"));
    QCOMPARE(parties.size(), 1);
    QCOMPARE(parties.first().name, QStringLiteral("Ion Popescu"));
    Party moved(QString(), PartyKind::Companie);
    QVERIFY(PartyFile::load(parties.first().path, &moved));
    QCOMPARE(moved.value(QStringLiteral("CNP")), QStringLiteral("1800101000000"));

    // Șablonul e salvat fără clienți, deci nu se mută a doua oară.
    DatabaseManager reopened;
    QVERIFY(reopened.open(oldTemplate));
    Template loaded;
    QVERIFY(reopened.loadTemplate(&loaded));
    QVERIFY(loaded.clients().isEmpty());
    QCOMPARE(PartyFile::listFolder(dataPath() + QStringLiteral("/parti")).size(), 1);
}

void TstMainWindow::endDateFollowsFormFields()
{
    // Un șablon cu o clauză care folosește începutul, durata și sfârșitul.
    const QString file = templatePath(QStringLiteral("durata.db"));
    {
        DatabaseManager db;
        QVERIFY(db.open(file));
        Template tpl;
        Clause clause;
        clause.title = QStringLiteral("Durata");
        clause.body = QStringLiteral("De la {{DATA_INCEPUT}} pe {{DURATA}} ani, până la {{DATA_SFARSIT}}.");
        tpl.addClause(clause);
        QVERIFY(db.saveTemplate(tpl));
        db.close();
    }
    MainWindow window(libraryDir(), dataPath());
    window.show();
    QVERIFY(window.openTemplateAt(file));
    QVERIFY(window.createContractWith(QStringLiteral("Contract B"), QString(), QString()));

    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(form);
    QLineEdit *start = form->findChild<QLineEdit *>(QStringLiteral("DATA_INCEPUT"));
    QLineEdit *duration = form->findChild<QLineEdit *>(QStringLiteral("DURATA"));
    QLineEdit *end = form->findChild<QLineEdit *>(QStringLiteral("DATA_SFARSIT"));
    QVERIFY(start && duration && end);
    QVERIFY(end->isReadOnly());
    // Scrierea în câmpuri trece prin formular, ca la utilizator.
    start->setText(QStringLiteral("01.06.2026"));
    duration->setText(QStringLiteral("10"));
    QCOMPARE(end->text(), QStringLiteral("01.06.2036"));
    start->setText(QStringLiteral("15.06.2026"));
    QCOMPARE(end->text(), QStringLiteral("15.06.2036"));
}

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
