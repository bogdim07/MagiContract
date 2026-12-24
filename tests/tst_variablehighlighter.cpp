#include "ui/VariableHighlighter.h"

#include <QColor>
#include <QImage>
#include <QPlainTextEdit>
#include <QTest>
#include <QTextDocument>

// Culoarea variabilelor, ca în VariableHighlighter.
static const QColor kVariableColor(QStringLiteral("#0b5394"));

// Câți pixeli din editor au culoarea variabilelor. Editorul se desenează, deci numărăm ce se vede:
// textul variabilelor apare cu albastrul ales, iar restul textului apare negru.
static int variablePixels(QPlainTextEdit &edit)
{
    edit.resize(400, 200);
    const QImage image = edit.grab().toImage();
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (qAbs(pixel.red() - kVariableColor.red()) < 8
                && qAbs(pixel.green() - kVariableColor.green()) < 8
                && qAbs(pixel.blue() - kVariableColor.blue()) < 8) {
                ++count;
            }
        }
    }
    return count;
}

class TstVariableHighlighter : public QObject
{
    Q_OBJECT

private slots:
    void variablesAreDrawnInTheVariableColor();
    void textWithoutVariablesHasNoVariableColor();
    void changingTextUpdatesColors();
    void highlightingDoesNotChangeTextOrMarkItModified();
};

void TstVariableHighlighter::variablesAreDrawnInTheVariableColor()
{
    QPlainTextEdit edit;
    edit.show();
    VariableHighlighter highlighter(edit.document());

    edit.setPlainText(QStringLiteral("Text cu variabila {{NUME_CLIENT}} în mijloc."));
    QVERIFY(variablePixels(edit) > 0);
}

void TstVariableHighlighter::textWithoutVariablesHasNoVariableColor()
{
    QPlainTextEdit edit;
    edit.show();
    VariableHighlighter highlighter(edit.document());

    // {{nu_e_variabila}} are litere mici, deci nu e variabilă și nu se colorează.
    edit.setPlainText(QStringLiteral("Text fără variabile și {{nu_e_variabila}} aici."));
    QCOMPARE(variablePixels(edit), 0);
}

void TstVariableHighlighter::changingTextUpdatesColors()
{
    QPlainTextEdit edit;
    edit.show();
    VariableHighlighter highlighter(edit.document());

    edit.setPlainText(QStringLiteral("Cu variabila {{NUME}}."));
    QVERIFY(variablePixels(edit) > 0);

    // Fără variabile, nu mai rămâne nimic colorat.
    edit.setPlainText(QStringLiteral("Fără variabile."));
    QCOMPARE(variablePixels(edit), 0);
}

void TstVariableHighlighter::highlightingDoesNotChangeTextOrMarkItModified()
{
    QPlainTextEdit edit;
    VariableHighlighter highlighter(edit.document());

    const QString text = QStringLiteral("Arendatorul {{NUME_ARENDATOR}} lasă terenul.");
    edit.setPlainText(text);
    edit.document()->setModified(false);

    // Colorarea schimbă doar aspectul. Textul rămâne același și nu apare ca modificare.
    highlighter.rehighlight();
    QCOMPARE(edit.toPlainText(), text);
    QVERIFY(!edit.document()->isModified());
}

QTEST_MAIN(TstVariableHighlighter)
#include "tst_variablehighlighter.moc"
