#include "Document.h"

#include <QFile>
#include <QStringConverter>
#include <QStringDecoder>
#include <QStringEncoder>

QString Document::text() const
{
    return currentText;
}

void Document::setText(const QString &newText)
{
    currentText = newText;
}

QString Document::path() const
{
    return filePath;
}

bool Document::isModified() const
{
    // Există modificări dacă textul curent diferă de ultimul text încărcat sau salvat.
    return currentText != savedText;
}

FileStatus Document::load(const QString &pathToLoad)
{
    QFile file(pathToLoad);
    if (!file.open(QIODevice::ReadOnly)) {
        return FileStatus::CannotRead;
    }

    // Citim octeții brut și îi decodăm noi, ca să vedem dacă fișierul e UTF-8 valid.
    const QByteArray bytes = file.readAll();
    QStringDecoder decoder(QStringConverter::Utf8);
    QString newText = decoder(bytes);
    if (decoder.hasError()) {
        // Fără această verificare, octeții invalizi s-ar înlocui cu � și s-ar pierde la salvare.
        return FileStatus::NotUtf8;
    }

    // Windows scrie rândurile cu \r\n. Le transformăm în \n, ca textul să arate la fel pe orice sistem.
    newText.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));

    currentText = newText;
    savedText = newText;
    filePath = pathToLoad;
    return FileStatus::Ok;
}

FileStatus Document::save(const QString &pathToSave)
{
    QFile file(pathToSave);
    if (!file.open(QIODevice::WriteOnly)) {
        return FileStatus::CannotWrite;
    }

    QStringEncoder encoder(QStringConverter::Utf8);
    const QByteArray bytes = encoder(currentText);
    if (file.write(bytes) != bytes.size()) {
        return FileStatus::CannotWrite;
    }

    savedText = currentText;
    filePath = pathToSave;
    return FileStatus::Ok;
}
