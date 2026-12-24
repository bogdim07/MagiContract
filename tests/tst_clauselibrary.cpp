#include "core/ClauseLibrary.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// Scrie octeți exacți într-un fișier.
static void writeBytes(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write(bytes) == bytes.size());
}

class TstClauseLibrary : public QObject
{
    Q_OBJECT

private slots:
    void parseSplitsTitleAndBody();
    void parseTrimsSpacesAndBlankLines();
    void parseRejectsMissingTitle();
    void loadReadsTxtFilesInNameOrder();
    void loadIgnoresOtherAndBrokenFiles();
    void loadEmptyOrMissingFolderGivesNothing();
    void loadProjectTemplates();
};

void TstClauseLibrary::parseSplitsTitleAndBody()
{
    Clause clause;
    QVERIFY(ClauseLibrary::parse(QStringLiteral("Titlu\nCorp 1\nCorp 2\n"), &clause));
    QCOMPARE(clause.title, QStringLiteral("Titlu"));
    QCOMPARE(clause.body, QStringLiteral("Corp 1\nCorp 2"));
}

void TstClauseLibrary::parseTrimsSpacesAndBlankLines()
{
    Clause clause;
    QVERIFY(ClauseLibrary::parse(QStringLiteral("  Titlu  \n\n  text  \n\n"), &clause));
    QCOMPARE(clause.title, QStringLiteral("Titlu"));
    QCOMPARE(clause.body, QStringLiteral("text"));
}

void TstClauseLibrary::parseRejectsMissingTitle()
{
    Clause clause;
    QVERIFY(!ClauseLibrary::parse(QString(), &clause));
    QVERIFY(!ClauseLibrary::parse(QStringLiteral("   \nText"), &clause));
    QVERIFY(!ClauseLibrary::parse(QStringLiteral("\nText"), &clause));
}

void TstClauseLibrary::loadReadsTxtFilesInNameOrder()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    writeBytes(dir.filePath(QStringLiteral("b.txt")), QByteArrayLiteral("Bravo\nText b"));
    writeBytes(dir.filePath(QStringLiteral("a.txt")), QByteArrayLiteral("Alfa\nText a"));

    const QList<Clause> clauses = ClauseLibrary::load(dir.path());
    QCOMPARE(clauses.size(), qsizetype(2));
    QCOMPARE(clauses.at(0).title, QStringLiteral("Alfa"));
    QCOMPARE(clauses.at(0).sourceFile, QStringLiteral("a.txt"));
    QCOMPARE(clauses.at(1).title, QStringLiteral("Bravo"));
}

void TstClauseLibrary::loadIgnoresOtherAndBrokenFiles()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    writeBytes(dir.filePath(QStringLiteral("ok.txt")), QByteArrayLiteral("Valid\nText"));
    writeBytes(dir.filePath(QStringLiteral("notes.md")), QByteArrayLiteral("Titlu\nText"));
    writeBytes(dir.filePath(QStringLiteral("gol.txt")), QByteArray());
    writeBytes(dir.filePath(QStringLiteral("fara_titlu.txt")), QByteArrayLiteral("\nText"));
    writeBytes(dir.filePath(QStringLiteral("latin.txt")), QByteArray("Titlu \xE3 invalid\n"));

    // Doar ok.txt este o clauză validă.
    const QList<Clause> clauses = ClauseLibrary::load(dir.path());
    QCOMPARE(clauses.size(), qsizetype(1));
    QCOMPARE(clauses.at(0).sourceFile, QStringLiteral("ok.txt"));
}

void TstClauseLibrary::loadEmptyOrMissingFolderGivesNothing()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(ClauseLibrary::load(dir.path()).isEmpty());
    QVERIFY(ClauseLibrary::load(dir.filePath(QStringLiteral("nu_exista"))).isEmpty());
}

void TstClauseLibrary::loadProjectTemplates()
{
    // Folderul templates/ din proiect, cu clauzele de arendare.
    const QList<Clause> clauses = ClauseLibrary::load(QStringLiteral(MAGIC_TEMPLATES_DIR));

    const QStringList expectedTitles{
        QString::fromUtf8("Părțile contractante"),
        QString::fromUtf8("Obiectul arendării"),
        QString::fromUtf8("Durata contractului"),
        QString::fromUtf8("Arenda și plata"),
        QString::fromUtf8("Încetarea contractului")};

    QCOMPARE(clauses.size(), expectedTitles.size());
    for (qsizetype i = 0; i < clauses.size(); ++i) {
        QCOMPARE(clauses.at(i).title, expectedTitles.at(i));
        QVERIFY(!clauses.at(i).body.isEmpty());
    }
}

QTEST_APPLESS_MAIN(TstClauseLibrary)
#include "tst_clauselibrary.moc"
