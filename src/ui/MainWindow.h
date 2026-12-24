#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/BackupManager.h"
#include "core/Clause.h"
#include "core/DatabaseManager.h"
#include "core/RecentFiles.h"
#include "core/Template.h"
#include "core/TextFile.h"

#include <QList>
#include <QMainWindow>
#include <QSettings>
#include <QString>

class QAction;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class PartyPanel;
class VariablesForm;

// Fereastra principală: meniul File (șabloane .db, recente, backup), biblioteca de clauze (stânga),
// editorul și preview-ul (centru), formularul și clienții salvați (dreapta).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // libraryPath: folderul cu clauzele. dataPath: folderul de date al aplicației
    // (setările, recentele și backup-urile).
    MainWindow(const QString &libraryPath, const QString &dataPath, QWidget *parent = nullptr);

    // Operațiile pe fișiere, fără dialoguri. Meniurile le apelează după ce utilizatorul alege fișierul.
    bool newTemplateAt(const QString &path);
    bool openTemplateAt(const QString &path);
    bool saveTo(const QString &path);

    // Clauze și text (.txt), ca în Faza 3.
    bool addClauseFromFile(const QString &path);
    bool saveSelectedTo(const QString &path);
    // Contract nou din părțile alese. Calea goală înseamnă că partea lipsește din contract.
    bool createContractWith(const QString &title, const QString &arendatorPath, const QString &arendasPath);

protected:
    // Qt apelează funcția asta când utilizatorul încearcă să închidă fereastra.
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    void saveFile();
    void saveFileAs();
    void importClause();
    void exportSelection();
    void exportPdf();
    void refreshRecentMenu();
    void addLibraryClause();
    void removeTemplateClause();
    void moveTemplateClauseUp();
    void moveTemplateClauseDown();
    void newContract();
    void onLibraryRowChanged(int row);
    void onClauseRowChanged(int row);
    void onContractRowChanged(int row);
    void onEditorTextChanged();
    void onFormValuesChanged();
    void filterLibrary(const QString &text);

private:
    // Ce este selectat în liste. Editorul, formularul și preview-ul arată acest element.
    enum class Selection { None, LibraryClause, TemplateClause, Contract };

    void createMenus();
    void refreshBackupMenu();
    void restoreBackup(const BackupEntry &entry);
    bool restoreBackupTo(const BackupEntry &entry, const QString &target);
    void deleteBackup(const BackupEntry &entry);
    bool openTemplateNow(const QString &path);
    void refreshAfterTemplateChange();
    void selectElement(Selection kind, int index);  // schimbă selecția, fără să refacă listele
    void rebuildLists();                            // după o schimbare în șablon
    void syncListSelection();                       // pune linia activă în lista potrivită
    void showSelection();                           // editor, formular, preview, butoane
    void refreshForm();
    void refreshPreview();
    void refreshMissingLabel();
    void migrateLegacyClients();  // clienții salvați din șablonul vechi devin fișiere de părți
    void refreshButtons();
    void moveSelectedClause(int step);
    bool selectedElement(QString *title, QString *body) const;
    bool confirmDiscardChanges();
    bool saveCurrent();   // salvează în fișierul curent; fără fișier, întreabă unde
    bool chooseAndSave(); // dialogul „Salvează ca"
    void makeBackup(const QString &path);
    void updateTitle();
    void showError(const QString &message);
    void showFileError(FileStatus status, const QString &path);
    QString describe(const BackupEntry &entry) const;

    Template tpl;                  // șablonul curent, în memorie
    QList<Clause> library;         // clauzele din templates/
    Selection selection = Selection::None;
    int selectedIndex = -1;
    bool updatingEditor = false;   // true când schimbăm noi textul din editor

    QSettings settings;            // setările aplicației (în folderul de date)
    RecentFiles recent;            // fișierele deschise recent
    BackupManager backups;         // backup-urile automate
    DatabaseManager db;            // fișierul .db deschis
    QString currentPath;           // fișierul șablonului; gol dacă nu există încă
    QString partiesPath;           // folderul fișierelor părților, în folderul de date
    PartyPanel *partyPanel = nullptr;  // lista și editorul părților

    QListWidget *libraryList = nullptr;
    QListWidget *clauseList = nullptr;
    QListWidget *contractList = nullptr;
    QPlainTextEdit *editor = nullptr;
    QPlainTextEdit *preview = nullptr;
    QTabWidget *tabs = nullptr;
    VariablesForm *form = nullptr;
    QPushButton *addClauseButton = nullptr;
    QPushButton *removeClauseButton = nullptr;
    QPushButton *moveUpButton = nullptr;
    QPushButton *moveDownButton = nullptr;
    QPushButton *newContractButton = nullptr;
    QPushButton *exportPdfButton = nullptr;
    QLineEdit *librarySearch = nullptr;  // căutarea după titlu în biblioteca de clauze
    QLabel *missingLabel = nullptr;   // în bara de stare: câmpurile necompletate ale contractului
    QMenu *recentMenu = nullptr;   // Open recent
    QMenu *backupMenu = nullptr;   // backup: fișierele șterse, restaurare, ștergere
    QMenu *deleteMenu = nullptr;   // Șterge backup
    QAction *exportAction = nullptr;
};

#endif // MAINWINDOW_H
