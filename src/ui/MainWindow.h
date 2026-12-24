#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/Clause.h"
#include "core/Template.h"
#include "core/TextFile.h"

#include <QList>
#include <QMainWindow>
#include <QString>

class QAction;
class QCloseEvent;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class VariablesForm;

// Fereastra principală, în trei panouri:
// stânga: biblioteca de clauze, clauzele șablonului și contractele;
// centru: editorul (textul elementului selectat) și preview-ul (contractul completat);
// dreapta: formularul contractului și clienții salvați.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const QString &libraryPath, QWidget *parent = nullptr);

    // Deschide un fișier .txt ca o clauză nouă în șablon. Întoarce true dacă a reușit.
    bool addClauseFromFile(const QString &path);

    // Salvează elementul selectat într-un fișier .txt: titlul pe prima linie, apoi textul.
    // Întoarce true dacă a reușit.
    bool saveSelectedTo(const QString &path);

protected:
    // Qt apelează funcția asta când utilizatorul încearcă să închidă fereastra.
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openFile();
    void saveFileAs();
    void addLibraryClause();
    void removeTemplateClause();
    void moveTemplateClauseUp();
    void moveTemplateClauseDown();
    void newContract();
    void saveClient();
    void fillFormFromClient();
    void onLibraryRowChanged(int row);
    void onClauseRowChanged(int row);
    void onContractRowChanged(int row);
    void onClientRowChanged(int row);
    void onEditorTextChanged();
    void onFormValuesChanged();

private:
    // Ce este selectat în liste. Editorul, formularul și preview-ul arată acest element.
    enum class Selection { None, LibraryClause, TemplateClause, Contract };

    void createMenus();
    void selectElement(Selection kind, int index);  // schimbă selecția, fără să refacă listele
    void rebuildLists();                            // după o schimbare în șablon
    void syncListSelection();                       // pune linia activă în lista potrivită
    void showSelection();                           // editor, formular, preview, butoane
    void refreshForm();
    void refreshPreview();
    void refreshClients();
    void refreshButtons();
    void moveSelectedClause(int step);
    bool selectedElement(QString *title, QString *body) const;
    bool confirmDiscardChanges();
    void showFileError(FileStatus status, const QString &path);

    Template tpl;                  // șablonul curent, în memorie
    QList<Clause> library;         // clauzele din templates/
    Selection selection = Selection::None;
    int selectedIndex = -1;
    bool updatingEditor = false;   // true când schimbăm noi textul din editor

    QListWidget *libraryList = nullptr;
    QListWidget *clauseList = nullptr;
    QListWidget *contractList = nullptr;
    QListWidget *clientList = nullptr;
    QPlainTextEdit *editor = nullptr;
    QPlainTextEdit *preview = nullptr;
    QTabWidget *tabs = nullptr;
    VariablesForm *form = nullptr;
    QPushButton *addClauseButton = nullptr;
    QPushButton *removeClauseButton = nullptr;
    QPushButton *moveUpButton = nullptr;
    QPushButton *moveDownButton = nullptr;
    QPushButton *newContractButton = nullptr;
    QPushButton *saveClientButton = nullptr;
    QPushButton *fillFormButton = nullptr;
    QAction *saveAction = nullptr;
};

#endif // MAINWINDOW_H
