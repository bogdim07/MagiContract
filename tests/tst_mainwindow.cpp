#include "ui/MainWindow.h"
#include "ui/VariablesForm.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

// Câte dialoguri QMessageBox au primit un răspuns automat. Testele verifică numărul,
// ca să fie sigure că dialogul chiar a apărut.
static int dialogsAnswered = 0;

// Când apare un QMessageBox, apasă butonul cerut. Dialogul rulează o buclă de evenimente
// proprie, iar timerul ajunge să ruleze în ea, deci nu blochează testul.
static void answerMessageBox(QMessageBox::StandardButton button)
{
    QTimer::singleShot(0, [button]() {
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            auto *box = qobject_cast<QMessageBox *>(widget);
            if (box && box->isVisible()) {
                ++dialogsAnswered;
                box->button(button)->click();
                return;
            }
        }
    });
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

// Completează un câmp din formular, ca și cum l-ar scrie utilizatorul.
static void typeInField(MainWindow &window, const char *name, const QString &value)
{
    auto *field = window.findChild<QLineEdit *>(QString::fromLatin1(name));
    QVERIFY(field);
    field->setText(value);
}

class TstMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void layoutHasThreePanels();
    void libraryShowsClausesFromFolder();
    void addLibraryClauseCopiesIt();
    void moveAndRemoveTemplateClauses();
    void newContractShowsFormAndPreview();
    void editingContractLeavesTemplateAlone();
    void formChangesUpdatePreviewAutomatically();
    void switchingSelectionKeepsEdits();
    void contractsKeepTheirOwnValues();
    void saveClientAndFillFormFromIt();
    void addClauseFromFileAddsTitledClause();
    void openingFileWithoutTitleShowsErrorAndChangesNothing();
    void saveSelectionWritesTitleAndBody();
    void saveActionFollowsSelection();
    void closingWithoutChangesDoesNotAsk();
    void closingWithChangesCanBeDiscarded();
    void closingWithChangesCanBeCancelled();
};

void TstMainWindow::layoutHasThreePanels()
{
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    QVERIFY(library);
    QCOMPARE(library->count(), 5);
    QCOMPARE(library->item(0)->text(), QString::fromUtf8("Părțile contractante"));
}

void TstMainWindow::addLibraryClauseCopiesIt()
{
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *preview = find<QPlainTextEdit>(window, "preview");
    QVERIFY(library && addButton && newContractButton && preview);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QTest::mouseClick(newContractButton, Qt::LeftButton);

    // Nu apăsăm niciun buton: preview-ul trebuie să se actualizeze singur.
    typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion Popescu"));
    QVERIFY(preview->toPlainText().contains(QString::fromUtf8("Arendatorul: Ion Popescu,")));
}

void TstMainWindow::switchingSelectionKeepsEdits()
{
    MainWindow window(libraryDir());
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

    // Creăm un contract: copia lui are textul clauzei, cu titlul ei.
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(editor->toPlainText(), QString::fromUtf8("Părțile contractante\nText editat"));

    // Înapoi la clauză: textul editat e încă acolo.
    clauses->setCurrentRow(0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text editat"));

    // Și înapoi la contract: textul lui este cel copiat, cu titlul clauzei.
    contracts->setCurrentRow(0);
    QCOMPARE(editor->toPlainText(), QString::fromUtf8("Părțile contractante\nText editat"));
}

void TstMainWindow::contractsKeepTheirOwnValues()
{
    MainWindow window(libraryDir());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *contracts = find<QListWidget>(window, "contractList");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(library && addButton && newContractButton && contracts && form);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion"));

    // Contractul 2 are același formular, dar fără valorile contractului 1.
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME_ARENDATOR"))->text(), QString());

    // Revenim la contractul 1: valoarea „Ion" trebuie să fie din nou acolo.
    contracts->setCurrentRow(0);
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME_ARENDATOR"))->text(),
             QStringLiteral("Ion"));
}

void TstMainWindow::saveClientAndFillFormFromIt()
{
    MainWindow window(libraryDir());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *newContractButton = find<QPushButton>(window, "newContractButton");
    auto *saveClientButton = find<QPushButton>(window, "saveClientButton");
    auto *fillButton = find<QPushButton>(window, "fillFormButton");
    auto *clients = find<QListWidget>(window, "clientList");
    auto *form = find<VariablesForm>(window, "form");
    QVERIFY(library && addButton && newContractButton && saveClientButton && fillButton && clients && form);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    typeInField(window, "NUME_ARENDATOR", QStringLiteral("Ion Popescu"));
    typeInField(window, "CUI_ARENDATOR", QStringLiteral("123"));

    // Clientul ia numele din prima variabilă NUME_ care are valoare.
    QTest::mouseClick(saveClientButton, Qt::LeftButton);
    QCOMPARE(clients->count(), 1);
    QCOMPARE(clients->item(0)->text(), QStringLiteral("Ion Popescu"));

    // Contract nou, formular gol. Alegem clientul și completăm formularul.
    QTest::mouseClick(newContractButton, Qt::LeftButton);
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME_ARENDATOR"))->text(), QString());

    clients->setCurrentRow(0);
    QTest::mouseClick(fillButton, Qt::LeftButton);
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME_ARENDATOR"))->text(),
             QStringLiteral("Ion Popescu"));
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("CUI_ARENDATOR"))->text(),
             QStringLiteral("123"));
}

void TstMainWindow::addClauseFromFileAddsTitledClause()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("clauza.txt"));
    writeTextFile(path, QStringLiteral("Clauza nouă\nText nou"));

    MainWindow window(libraryDir());
    window.show();

    QVERIFY(window.addClauseFromFile(path));

    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QCOMPARE(clauses->count(), 1);
    QCOMPARE(clauses->item(0)->text(), QStringLiteral("Clauza nouă"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text nou"));
}

void TstMainWindow::openingFileWithoutTitleShowsErrorAndChangesNothing()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("fara_titlu.txt"));
    writeTextFile(path, QStringLiteral("\nText fără titlu"));

    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
    window.show();

    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    auto *clauses = find<QListWidget>(window, "clauseList");
    auto *editor = find<QPlainTextEdit>(window, "editor");
    QVERIFY(library && addButton && clauses && editor);

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString out = dir.filePath(QStringLiteral("iesire.txt"));
    QVERIFY(window.saveSelectedTo(out));

    // Fișierul conține titlul, pe prima linie, apoi textul clauzei.
    QFile file(out);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(file.readAll()), clauses->item(0)->text() + QStringLiteral("\n") + editor->toPlainText());
}

void TstMainWindow::saveActionFollowsSelection()
{
    MainWindow window(libraryDir());
    window.show();

    auto *action = find<QAction>(window, "saveAction");
    auto *library = find<QListWidget>(window, "libraryList");
    auto *addButton = find<QPushButton>(window, "addClauseButton");
    QVERIFY(action && library && addButton);

    // Fără nimic selectat, Save nu are ce salva.
    QVERIFY(!action->isEnabled());

    library->setCurrentRow(0);
    QTest::mouseClick(addButton, Qt::LeftButton);
    QVERIFY(action->isEnabled());
}

void TstMainWindow::closingWithoutChangesDoesNotAsk()
{
    MainWindow window(libraryDir());
    window.show();

    // Nu apare niciun dialog. Dacă ar apărea, testul s-ar bloca și l-ar opri limita de timp din CTest.
    QVERIFY(window.close());
    QVERIFY(!window.isVisible());
}

void TstMainWindow::closingWithChangesCanBeDiscarded()
{
    MainWindow window(libraryDir());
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
    MainWindow window(libraryDir());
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

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
