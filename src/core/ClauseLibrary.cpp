#include "ClauseLibrary.h"

#include "TextFile.h"

#include <QDir>
#include <QStringList>

QList<Clause> ClauseLibrary::load(const QString &folderPath)
{
    QList<Clause> clauses;
    const QDir folder(folderPath);

    // Numele în ordine alfabetică, deci 01_..., 02_... și așa mai departe.
    const QStringList names = folder.entryList(QStringList{QStringLiteral("*.txt")},
                                               QDir::Files, QDir::Name);
    for (const QString &name : names) {
        QString text;
        if (TextFile::read(folder.filePath(name), &text) != FileStatus::Ok) {
            continue; // fișierul nu poate fi citit sau nu e UTF-8
        }

        Clause clause;
        if (!parse(text, &clause)) {
            continue; // fișierul nu are titlu
        }

        clause.sourceFile = name;
        clauses.append(clause);
    }
    return clauses;
}

bool ClauseLibrary::parse(const QString &text, Clause *clause)
{
    // Prima linie, până la primul rând nou, este titlul.
    const qsizetype lineEnd = text.indexOf(QLatin1Char('\n'));
    const QString title = (lineEnd < 0 ? text : text.left(lineEnd)).trimmed();
    if (title.isEmpty()) {
        return false;
    }

    clause->title = title;
    clause->body = (lineEnd < 0 ? QString() : text.mid(lineEnd + 1)).trimmed();
    return true;
}
