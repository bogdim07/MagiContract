#include "TextFile.h"

#include <QFile>
#include <QStringConverter>
#include <QStringDecoder>
#include <QStringEncoder>

FileStatus TextFile::read(const QString &path, QString *text)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return FileStatus::CannotRead;
    }

    // Citim octeții brut și îi decodăm noi, ca să vedem dacă fișierul e UTF-8 valid.
    const QByteArray bytes = file.readAll();
    QStringDecoder decoder(QStringConverter::Utf8);
    QString content = decoder(bytes);
    if (decoder.hasError()) {
        // Fără această verificare, octeții invalizi s-ar înlocui cu � și s-ar pierde la salvare.
        return FileStatus::NotUtf8;
    }

    // Windows scrie rândurile cu \r\n. Le transformăm în \n, ca textul să arate la fel pe orice sistem.
    content.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));

    *text = content;
    return FileStatus::Ok;
}

FileStatus TextFile::write(const QString &path, const QString &text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return FileStatus::CannotWrite;
    }

    QStringEncoder encoder(QStringConverter::Utf8);
    const QByteArray bytes = encoder(text);
    if (file.write(bytes) != bytes.size()) {
        return FileStatus::CannotWrite;
    }
    return FileStatus::Ok;
}
