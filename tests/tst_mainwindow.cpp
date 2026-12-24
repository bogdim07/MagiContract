#include "ui/MainWindow.h"
#include "ui/VariablesForm.h"

#include <QApplication>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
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

// Scrie un contract cu variabila NUME, construiește formularul, completează NUME
// și generează preview-ul. Lasă fereastra într-o stare „cu formular completat".
static void fillContractWithName(MainWindow &window, const QString &value)
{
    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *detectButton = window.findChild<QPushButton *>("detectButton");
    auto *generateButton = window.findChild<QPushButton *>("generateButton");
    auto *form = window.findChild<VariablesForm *>("form");
    QVERIFY(editor && detectButton && generateButton && form);

    editor->setPlainText(QStringLiteral("Contract cu {{NUME}}"));
    QTest::mouseClick(detectButton, Qt::LeftButton);
    form->findChild<QLineEdit *>(QStringLiteral("NUME"))->setText(value);
    QTest::mouseClick(generateButton, Qt::LeftButton);
}

class TstMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void detectButtonBuildsFormFields();
    void generatePreviewFillsValues();
    void loadFileClearsFormAndPreview();
    void loadFileKeepsStateWhenDiscardIsCancelled();
    void loadFileWithoutChangesDoesNotAsk();
    void loadingMissingFileKeepsStateAndShowsError();
    void closingWithoutChangesDoesNotAsk();
    void closingWithChangesCanBeDiscarded();
    void closingWithChangesCanBeCancelled();
};

void TstMainWindow::detectButtonBuildsFormFields()
{
    MainWindow window;
    window.show();

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *detectButton = window.findChild<QPushButton *>("detectButton");
    auto *form = window.findChild<VariablesForm *>("form");
    QVERIFY(editor && detectButton && form);

    editor->setPlainText(QStringLiteral("Contract {{NUME_CLIENT}} si {{NUME_CLIENT}}, {{DATA}}."));
    QTest::mouseClick(detectButton, Qt::LeftButton);

    // Un câmp pentru fiecare variabilă, fără duplicate.
    QCOMPARE(form->findChildren<QLineEdit *>().size(), qsizetype(2));
    QVERIFY(form->findChild<QLineEdit *>(QStringLiteral("NUME_CLIENT")));
    QVERIFY(form->findChild<QLineEdit *>(QStringLiteral("DATA")));
}

void TstMainWindow::generatePreviewFillsValues()
{
    MainWindow window;
    window.show();

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *preview = window.findChild<QPlainTextEdit *>("preview");
    auto *detectButton = window.findChild<QPushButton *>("detectButton");
    auto *generateButton = window.findChild<QPushButton *>("generateButton");
    auto *form = window.findChild<VariablesForm *>("form");
    QVERIFY(editor && preview && detectButton && generateButton && form);

    editor->setPlainText(QStringLiteral("Contract cu {{NUME_CLIENT}}, suma {{SUMA}}."));
    QTest::mouseClick(detectButton, Qt::LeftButton);

    // Completăm doar numele. SUMA rămâne goală, deci în preview trebuie să rămână {{SUMA}}.
    form->findChild<QLineEdit *>(QStringLiteral("NUME_CLIENT"))->setText(QStringLiteral("Ion Popescu"));
    QTest::mouseClick(generateButton, Qt::LeftButton);

    QCOMPARE(preview->toPlainText(), QStringLiteral("Contract cu Ion Popescu, suma {{SUMA}}."));

    // Preview-ul nu schimbă textul din editor.
    QCOMPARE(editor->toPlainText(), QStringLiteral("Contract cu {{NUME_CLIENT}}, suma {{SUMA}}."));
}

void TstMainWindow::loadFileClearsFormAndPreview()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString other = dir.filePath(QStringLiteral("altul.txt"));
    writeTextFile(other, QStringLiteral("Alt text"));

    MainWindow window;
    window.show();
    fillContractWithName(window, QStringLiteral("Ion"));

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *preview = window.findChild<QPlainTextEdit *>("preview");
    auto *form = window.findChild<VariablesForm *>("form");
    QCOMPARE(preview->toPlainText(), QStringLiteral("Contract cu Ion"));

    // Contractul are modificări nesalvate, deci apare întrebarea. Răspundem „Nu salva".
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Discard);
    QVERIFY(window.loadFile(other));
    QCOMPARE(dialogsAnswered, 1);

    // Fișierul nou e în editor, iar formularul și preview-ul sunt goale.
    QCOMPARE(editor->toPlainText(), QStringLiteral("Alt text"));
    QCOMPARE(form->findChildren<QLineEdit *>().size(), qsizetype(0));
    QVERIFY(preview->toPlainText().isEmpty());
}

void TstMainWindow::loadFileKeepsStateWhenDiscardIsCancelled()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString other = dir.filePath(QStringLiteral("altul.txt"));
    writeTextFile(other, QStringLiteral("Alt text"));

    MainWindow window;
    window.show();
    fillContractWithName(window, QStringLiteral("Ion"));

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *preview = window.findChild<QPlainTextEdit *>("preview");
    auto *form = window.findChild<VariablesForm *>("form");

    // Anulăm: nu se deschide nimic, iar starea rămâne exact cum era.
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Cancel);
    QVERIFY(!window.loadFile(other));
    QCOMPARE(dialogsAnswered, 1);

    QCOMPARE(editor->toPlainText(), QStringLiteral("Contract cu {{NUME}}"));
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME"))->text(), QStringLiteral("Ion"));
    QCOMPARE(preview->toPlainText(), QStringLiteral("Contract cu Ion"));
}

void TstMainWindow::loadFileWithoutChangesDoesNotAsk()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("fara_modificari.txt"));
    writeTextFile(path, QStringLiteral("Text fara modificari"));

    MainWindow window;
    window.show();

    // Fereastra e nouă și nu are modificări. Nu trebuie să apară nicio întrebare:
    // dacă ar apărea, testul s-ar bloca și l-ar opri limita de timp din CTest.
    QVERIFY(window.loadFile(path));

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    QCOMPARE(editor->toPlainText(), QStringLiteral("Text fara modificari"));
}

void TstMainWindow::loadingMissingFileKeepsStateAndShowsError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString first = dir.filePath(QStringLiteral("contract.txt"));
    writeTextFile(first, QStringLiteral("Contract cu {{NUME}}"));

    MainWindow window;
    window.show();

    // Deschidem un fișier, ca fereastra să nu aibă modificări nesalvate.
    QVERIFY(window.loadFile(first));
    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *preview = window.findChild<QPlainTextEdit *>("preview");
    auto *form = window.findChild<VariablesForm *>("form");
    auto *detectButton = window.findChild<QPushButton *>("detectButton");
    auto *generateButton = window.findChild<QPushButton *>("generateButton");
    QTest::mouseClick(detectButton, Qt::LeftButton);
    form->findChild<QLineEdit *>(QStringLiteral("NUME"))->setText(QStringLiteral("Ion"));
    QTest::mouseClick(generateButton, Qt::LeftButton);

    // Fișierul nu există. Apare mesajul de eroare, pe care îl închidem cu „Ok".
    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Ok);
    QVERIFY(!window.loadFile(dir.filePath(QStringLiteral("nu_exista.txt"))));
    QCOMPARE(dialogsAnswered, 1);

    // Nimic nu s-a schimbat.
    QCOMPARE(editor->toPlainText(), QStringLiteral("Contract cu {{NUME}}"));
    QCOMPARE(form->findChild<QLineEdit *>(QStringLiteral("NUME"))->text(), QStringLiteral("Ion"));
    QCOMPARE(preview->toPlainText(), QStringLiteral("Contract cu Ion"));
}

void TstMainWindow::closingWithoutChangesDoesNotAsk()
{
    MainWindow window;
    window.show();

    // Nu apare niciun dialog. Dacă ar apărea, testul s-ar bloca și l-ar opri limita de timp din CTest.
    QVERIFY(window.close());
    QVERIFY(!window.isVisible());
}

void TstMainWindow::closingWithChangesCanBeDiscarded()
{
    MainWindow window;
    window.show();

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    QVERIFY(editor);
    editor->setPlainText(QStringLiteral("Text nesalvat"));

    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Discard);
    QVERIFY(window.close());
    QCOMPARE(dialogsAnswered, 1);
    QVERIFY(!window.isVisible());
}

void TstMainWindow::closingWithChangesCanBeCancelled()
{
    MainWindow window;
    window.show();

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    QVERIFY(editor);
    editor->setPlainText(QStringLiteral("Text nesalvat"));

    dialogsAnswered = 0;
    answerMessageBox(QMessageBox::Cancel);
    QVERIFY(!window.close());
    QCOMPARE(dialogsAnswered, 1);
    QVERIFY(window.isVisible());
}

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
