#include "ui/MainWindow.h"

#include <QApplication>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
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

class TstMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void detectButtonListsVariables();
    void closingWithoutChangesDoesNotAsk();
    void closingWithChangesCanBeDiscarded();
    void closingWithChangesCanBeCancelled();
};

void TstMainWindow::detectButtonListsVariables()
{
    MainWindow window;
    window.show();

    auto *editor = window.findChild<QPlainTextEdit *>("editor");
    auto *detectButton = window.findChild<QPushButton *>("detectButton");
    auto *variablesList = window.findChild<QListWidget *>("variablesList");
    QVERIFY(editor && detectButton && variablesList);

    editor->setPlainText(QStringLiteral("Contract {{NUME_CLIENT}} si {{NUME_CLIENT}}, {{DATA}}."));
    QTest::mouseClick(detectButton, Qt::LeftButton);

    QCOMPARE(variablesList->count(), 2);
    QCOMPARE(variablesList->item(0)->text(), QStringLiteral("NUME_CLIENT"));
    QCOMPARE(variablesList->item(1)->text(), QStringLiteral("DATA"));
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
