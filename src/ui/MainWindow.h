#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/Document.h"

#include <QMainWindow>

class QCloseEvent;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

// Fereastra principală: editorul de text, butonul și lista de variabile, meniul File.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    // Qt apelează funcția asta când utilizatorul încearcă să închidă fereastra.
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openFile();
    void detectVariables();
    void onEditorTextChanged();

private:
    void createMenus();
    bool saveFile();               // true dacă fișierul a fost salvat
    bool confirmDiscardChanges();  // true dacă textul curent poate fi părăsit
    void showFileError(FileStatus status, const QString &path);

    Document document;           // conținutul și fișierul, fără interfață
    QPlainTextEdit *editor;      // editorul de text din stânga
    QPushButton *detectButton;   // butonul „Detectează câmpuri"
    QListWidget *variablesList;  // lista variabilelor găsite
};

#endif // MAINWINDOW_H
