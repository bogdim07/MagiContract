#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>

class Template;

// Fișierul .db al unui șablon: deschidere, salvare și încărcare într-o bază SQLite.
// Valorile se trimit prin parametri legați (bindValue), nu sunt lipite în textul SQL.
class DatabaseManager
{
public:
    DatabaseManager() = default;
    ~DatabaseManager();

    // Nu se copiază: fiecare conexiune are un singur proprietar. Se poate muta.
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;
    DatabaseManager(DatabaseManager &&other) noexcept;
    DatabaseManager &operator=(DatabaseManager &&other) noexcept;

    // Deschide fișierul (îl creează dacă nu există) și creează tabelele care lipsesc.
    bool open(const QString &path);
    void close();
    bool isOpen() const;

    // Calea fișierului deschis. Goală dacă nu e deschis nimic.
    QString path() const;

    // Salvează întregul șablon într-o singură tranzacție. La eroare, fișierul rămâne cum era.
    bool saveTemplate(const Template &tpl);

    // Încarcă șablonul din fișierul deschis. Șablonul încărcat nu are modificări.
    bool loadTemplate(Template *tpl);

    // Ultima eroare, pentru mesajul către utilizator.
    QString lastError() const;

private:
    QString connectionName;  // numele conexiunii Qt, unic pentru fiecare deschidere
    QString errorText;
};

#endif // DATABASEMANAGER_H
