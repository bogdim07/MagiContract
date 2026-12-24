#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/Document.h"

#include <QMainWindow>

class QCloseEvent;
class QPlainTextEdit;
class QPushButton;
class VariablesForm;

// Fereastra principală: editorul, preview-ul, formularul cu variabilele și meniul File.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Deschide fișierul dat. Întreabă întâi dacă se pot pierde modificările nesalvate.
    // La succes golește formularul și preview-ul, fiindcă aparțin fișierului anterior.
    // Întoarce true dacă fișierul a fost deschis.
    bool loadFile(const QString &path);

protected:
    // Qt apelează funcția asta când utilizatorul încearcă să închidă fereastra.
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openFile();
    void detectVariables();
    void generatePreview();
    void onEditorTextChanged();

private:
    void createMenus();
    bool saveFile();               // true dacă fișierul a fost salvat
    bool confirmDiscardChanges();  // true dacă textul curent poate fi părăsit
    void showFileError(FileStatus status, const QString &path);

    Document document;            // conținutul și fișierul, fără interfață
    QPlainTextEdit *editor;       // editorul de text, sus în stânga
    QPlainTextEdit *preview;      // contractul completat, jos în stânga
    QPushButton *detectButton;    // „Detectează câmpuri"
    QPushButton *generateButton;  // „Generează preview"
    VariablesForm *form;          // câmpurile pentru variabile, în dreapta
};

#endif // MAINWINDOW_H
