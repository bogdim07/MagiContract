#include "core/Document.h"

#include <QFile>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

// Scrie octeți exacți într-un fișier. Așa putem crea și fișiere care nu sunt UTF-8.
static void writeBytes(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write(bytes) == bytes.size());
}

class TstDocument : public QObject
{
    Q_OBJECT

private slots:
    void newDocumentIsEmptyAndNotModified();
    void editingMarksDocumentAsModified();
    void returningToSavedTextIsNotModified();
    void loadsUtf8WithDiacritics();
    void loadsEmptyFile();
    void loadConvertsWindowsLineEndings();
    void loadRejectsNonUtf8AndKeepsPreviousState();
    void loadMissingFileReportsCannotRead();
    void saveWritesUtf8AndClearsModifiedFlag();
    void saveToMissingFolderReportsCannotWrite();
};

void TstDocument::newDocumentIsEmptyAndNotModified()
{
    Document doc;
    QVERIFY(doc.text().isEmpty());
    QVERIFY(doc.path().isEmpty());
    QVERIFY(!doc.isModified());
}

void TstDocument::editingMarksDocumentAsModified()
{
    Document doc;
    doc.setText(QStringLiteral("Un text"));
    QVERIFY(doc.isModified());
}

void TstDocument::returningToSavedTextIsNotModified()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("contract.txt"));
    writeBytes(path, QByteArrayLiteral("A"));

    Document doc;
    QCOMPARE(doc.load(path), FileStatus::Ok);

    doc.setText(QStringLiteral("B"));
    QVERIFY(doc.isModified());

    // Revenim la textul salvat: nu mai sunt modificări.
    doc.setText(QStringLiteral("A"));
    QVERIFY(!doc.isModified());
}

void TstDocument::loadsUtf8WithDiacritics()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("contract.txt"));
    const QString content = QString::fromUtf8("Ăâîșț: {{NUME_CLIENT}}\n");
    writeBytes(path, content.toUtf8());

    Document doc;
    QCOMPARE(doc.load(path), FileStatus::Ok);
    QCOMPARE(doc.text(), content);
    QCOMPARE(doc.path(), path);
    QVERIFY(!doc.isModified());
}

void TstDocument::loadsEmptyFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("gol.txt"));
    writeBytes(path, QByteArray());

    Document doc;
    QCOMPARE(doc.load(path), FileStatus::Ok);
    QVERIFY(doc.text().isEmpty());
    QVERIFY(!doc.isModified());
}

void TstDocument::loadConvertsWindowsLineEndings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("windows.txt"));
    writeBytes(path, QByteArrayLiteral("linia1\r\nlinia2\r\n"));

    Document doc;
    QCOMPARE(doc.load(path), FileStatus::Ok);
    QCOMPARE(doc.text(), QStringLiteral("linia1\nlinia2\n"));
}

void TstDocument::loadRejectsNonUtf8AndKeepsPreviousState()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("latin.txt"));
    // Octetul 0xE3 singur nu este UTF-8 valid (în Latin-2 înseamnă „ă").
    writeBytes(path, QByteArray("Text cu \xE3 invalid\n"));

    Document doc;
    doc.setText(QStringLiteral("text vechi"));
    QCOMPARE(doc.load(path), FileStatus::NotUtf8);

    // Documentul rămâne neschimbat: același text, fără fișier asociat, cu modificări.
    QCOMPARE(doc.text(), QStringLiteral("text vechi"));
    QVERIFY(doc.path().isEmpty());
    QVERIFY(doc.isModified());
}

void TstDocument::loadMissingFileReportsCannotRead()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    Document doc;
    QCOMPARE(doc.load(dir.filePath(QStringLiteral("nu_exista.txt"))), FileStatus::CannotRead);
}

void TstDocument::saveWritesUtf8AndClearsModifiedFlag()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("contract.txt"));
    const QString content = QString::fromUtf8("Ăâîșț {{NUME_CLIENT}}\n");

    Document doc;
    doc.setText(content);
    QVERIFY(doc.isModified());

    QCOMPARE(doc.save(path), FileStatus::Ok);
    QCOMPARE(doc.path(), path);
    QVERIFY(!doc.isModified());

    // Verificăm octeții de pe disc, nu doar starea din memorie.
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), content.toUtf8());
    file.close();

    // O modificare după salvare redevine modificare nesalvată.
    doc.setText(content + QStringLiteral("x"));
    QVERIFY(doc.isModified());
}

void TstDocument::saveToMissingFolderReportsCannotWrite()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    Document doc;
    doc.setText(QStringLiteral("ceva"));
    QCOMPARE(doc.save(dir.filePath(QStringLiteral("folder_inexistent/contract.txt"))),
             FileStatus::CannotWrite);

    // Nimic nu s-a salvat, deci documentul rămâne nesalvat și fără fișier.
    QVERIFY(doc.isModified());
    QVERIFY(doc.path().isEmpty());
}

QTEST_APPLESS_MAIN(TstDocument)
#include "tst_document.moc"
