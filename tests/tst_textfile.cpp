#include "core/TextFile.h"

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

class TstTextFile : public QObject
{
    Q_OBJECT

private slots:
    void readsUtf8WithDiacritics();
    void readNormalizesWindowsLineEndings();
    void readRejectsNonUtf8();
    void readMissingFileIsCannotRead();
    void writeStoresUtf8Bytes();
    void writeToMissingFolderIsCannotWrite();
};

void TstTextFile::readsUtf8WithDiacritics()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("a.txt"));
    const QString content = QString::fromUtf8("Ăâîșț\n");
    writeBytes(path, content.toUtf8());

    QString text;
    QCOMPARE(TextFile::read(path, &text), FileStatus::Ok);
    QCOMPARE(text, content);
}

void TstTextFile::readNormalizesWindowsLineEndings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("windows.txt"));
    writeBytes(path, QByteArrayLiteral("linia1\r\nlinia2\r\n"));

    QString text;
    QCOMPARE(TextFile::read(path, &text), FileStatus::Ok);
    QCOMPARE(text, QStringLiteral("linia1\nlinia2\n"));
}

void TstTextFile::readRejectsNonUtf8()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("latin.txt"));
    writeBytes(path, QByteArray("Text cu \xE3 invalid\n"));

    QString text = QStringLiteral("neschimbat");
    QCOMPARE(TextFile::read(path, &text), FileStatus::NotUtf8);
    QCOMPARE(text, QStringLiteral("neschimbat"));
}

void TstTextFile::readMissingFileIsCannotRead()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QString text;
    QCOMPARE(TextFile::read(dir.filePath(QStringLiteral("nu_exista.txt")), &text),
             FileStatus::CannotRead);
}

void TstTextFile::writeStoresUtf8Bytes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("b.txt"));
    const QString content = QString::fromUtf8("Șț {{NUME}}\n");
    QCOMPARE(TextFile::write(path, content), FileStatus::Ok);

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), content.toUtf8());
}

void TstTextFile::writeToMissingFolderIsCannotWrite()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QCOMPARE(TextFile::write(dir.filePath(QStringLiteral("lipseste/b.txt")), QStringLiteral("x")),
             FileStatus::CannotWrite);
}

QTEST_APPLESS_MAIN(TstTextFile)
#include "tst_textfile.moc"
