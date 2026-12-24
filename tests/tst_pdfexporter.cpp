#include "core/Contract.h"
#include "core/ContractHtml.h"
#include "core/PdfExporter.h"

#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// Textul unui PDF, citit cu pdftotext (din poppler). Între pagini, pdftotext pune caracterul \f.
// Dacă programul lipsește, testele care citesc textul se opresc cu QSKIP.
static QString pdfText(const QString &path)
{
    QProcess process;
    process.start(QStringLiteral("pdftotext"),
                  {QStringLiteral("-enc"), QStringLiteral("UTF-8"), path, QStringLiteral("-")});
    process.waitForFinished();
    return QString::fromUtf8(process.readAllStandardOutput());
}

static bool hasPdfText()
{
    return !QStandardPaths::findExecutable(QStringLiteral("pdftotext")).isEmpty();
}

// Cea mai mică distanță față de marginea stângă a unui cuvânt din PDF, în milimetri.
// pdftotext -bbox scrie coordonatele în puncte: 1 punct = 1/72 de inch = 0,3528 mm.
static double leftMarginMm(const QString &path, const QString &bboxPath)
{
    QProcess process;
    process.start(QStringLiteral("pdftotext"), {QStringLiteral("-bbox"), path, bboxPath});
    process.waitForFinished();

    QFile bbox(bboxPath);
    if (!bbox.open(QIODevice::ReadOnly)) {
        return -1;
    }
    const QRegularExpression word(QStringLiteral("<word xMin=\"([0-9.]+)\""));
    double smallest = 1e9;
    QRegularExpressionMatchIterator it = word.globalMatch(QString::fromUtf8(bbox.readAll()));
    while (it.hasNext()) {
        smallest = qMin(smallest, it.next().captured(1).toDouble());
    }
    return smallest * 25.4 / 72.0;
}

// Cuvintele din PDF: poziția pe verticală (yMin) și textul fiecărui cuvânt, în ordinea de citire.
// pdftotext -bbox le scrie într-un fișier HTML, deci le citim cu o expresie regulată.
static QList<QPair<double, QString>> pdfWords(const QString &path, const QString &bboxPath)
{
    QProcess process;
    process.start(QStringLiteral("pdftotext"), {QStringLiteral("-bbox"), path, bboxPath});
    process.waitForFinished();

    QList<QPair<double, QString>> words;
    QFile bbox(bboxPath);
    if (!bbox.open(QIODevice::ReadOnly)) {
        return words;
    }
    const QRegularExpression word(QStringLiteral(
        "<word xMin=\"[0-9.]+\" yMin=\"([0-9.]+)\" xMax=\"[0-9.]+\" yMax=\"[0-9.]+\">([^<]*)</word>"));
    QRegularExpressionMatchIterator it = word.globalMatch(QString::fromUtf8(bbox.readAll()));
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        words.append(qMakePair(match.captured(1).toDouble(), match.captured(2)));
    }
    return words;
}

class TstPdfExporter : public QObject
{
    Q_OBJECT

private slots:
    void writesPdfFile();
    void failsWhenFolderDoesNotExist();
    void pdfContainsValuesAndDiacritics();
    void longContractHasSeveralPages();
    void marginIsTwentyFiveMillimetres();
    void longVariableBreaksAfterUnderscore();
};

void TstPdfExporter::writesPdfFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("contract.pdf"));
    QVERIFY(PdfExporter::write(QStringLiteral("<html><body><p>Test</p></body></html>"), path));

    // Orice fișier PDF începe cu „%PDF-".
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.read(5), QByteArray("%PDF-"));
}

void TstPdfExporter::failsWhenFolderDoesNotExist()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("lipsa/contract.pdf"));
    QVERIFY(!PdfExporter::write(QStringLiteral("<html><body>Test</body></html>"), path));
}

void TstPdfExporter::pdfContainsValuesAndDiacritics()
{
    if (!hasPdfText()) {
        QSKIP("pdftotext nu este instalat, deci nu pot citi textul din PDF.");
    }

    Contract contract(QStringLiteral("Contract test"),
                      QString::fromUtf8("Arendatorul {{NUME_ARENDATOR}} lasă terenul.\n\n"
                                        "Părțile: ARENDAȘUL și ȚARA, ăîâ."));
    contract.setValue(QStringLiteral("NUME_ARENDATOR"), QString::fromUtf8("Ion Popescu"));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("contract.pdf"));
    QVERIFY(PdfExporter::write(ContractHtml::build(contract), path));

    const QString text = pdfText(path);
    // Valoarea apare în locul variabilei, iar diacriticele sunt păstrate.
    QVERIFY(text.contains(QStringLiteral("Ion Popescu")));
    QVERIFY(!text.contains(QStringLiteral("{{NUME_ARENDATOR}}")));
    QVERIFY(text.contains(QString::fromUtf8("ARENDAȘUL")));
    QVERIFY(text.contains(QString::fromUtf8("ȚARA")));
    QVERIFY(text.contains(QString::fromUtf8("ăîâ")));
}

void TstPdfExporter::longContractHasSeveralPages()
{
    if (!hasPdfText()) {
        QSKIP("pdftotext nu este instalat, deci nu pot număra paginile.");
    }

    QString body;
    for (int i = 1; i <= 150; ++i) {
        body += QStringLiteral("Paragraful %1 are un text suficient de lung ca să umple rândul.\n").arg(i);
    }
    const Contract contract(QStringLiteral("Contract lung"), body);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("lung.pdf"));
    QVERIFY(PdfExporter::write(ContractHtml::build(contract), path));

    // Cu 150 de paragrafe, documentul trebuie să aibă cel puțin trei pagini.
    QVERIFY(pdfText(path).count(QLatin1Char('\f')) >= 2);
}

void TstPdfExporter::marginIsTwentyFiveMillimetres()
{
    if (!hasPdfText()) {
        QSKIP("pdftotext nu este instalat, deci nu pot măsura marginea.");
    }

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("margine.pdf"));
    QVERIFY(PdfExporter::write(QStringLiteral("<html><body><p>Text de măsurat.</p></body></html>"), path));

    // Textul trebuie să înceapă la 25 mm de marginea stângă, cu o toleranță de un milimetru.
    const double margin = leftMarginMm(path, dir.filePath(QStringLiteral("bbox.html")));
    QVERIFY(qAbs(margin - 25.0) < 1.0);
}

void TstPdfExporter::longVariableBreaksAfterUnderscore()
{
    if (!hasPdfText()) {
        QSKIP("pdftotext nu este instalat, deci nu pot citi rândurile din PDF.");
    }

    // Un nume de variabilă mai lung decât un rând, cu „_" între cuvinte.
    QString name;
    for (int i = 0; i < 30; ++i) {
        name += QStringLiteral("CAMP_LUNG_");
    }
    name.chop(1);
    const Contract contract(QStringLiteral("Lung"), QStringLiteral("Clauza\nText: {{%1}}.").arg(name));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("variabila.pdf"));
    QVERIFY(PdfExporter::write(ContractHtml::build(contract), path));

    // Ultimul cuvânt din fiecare rând. Dacă un rând se termină cu „_", rândul s-a rupt după un „_".
    QMap<double, QString> lastWordOfLine;
    for (const QPair<double, QString> &word : pdfWords(path, dir.filePath(QStringLiteral("bbox.html")))) {
        lastWordOfLine.insert(word.first, word.second);
    }
    int breaks = 0;
    for (auto it = lastWordOfLine.cbegin(); it != lastWordOfLine.cend(); ++it) {
        if (it.value().endsWith(QLatin1Char('_'))) {
            ++breaks;
        }
    }
    // Numele are aproximativ 300 de caractere, deci ocupă cel puțin trei rânduri și are cel puțin două rupturi.
    QVERIFY(breaks >= 2);
}

int main(int argc, char *argv[])
{
    // Desenarea textului are nevoie de fonturi, deci testul pornește o aplicație Qt cu interfață grafică.
    QGuiApplication app(argc, argv);
    TstPdfExporter test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_pdfexporter.moc"
