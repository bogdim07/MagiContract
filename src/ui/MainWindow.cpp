#include "MainWindow.h"

#include "core/TemplateEngine.h"
#include "ui/VariablesForm.h"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QStringList>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , editor(new QPlainTextEdit)
    , preview(new QPlainTextEdit)
    , detectButton(new QPushButton("Detectează câmpuri"))
    , generateButton(new QPushButton("Generează preview"))
    , form(new VariablesForm)
{
    setWindowTitle("MagicContract");
    resize(1000, 650);

    // Numele ajută testele să găsească widgeturile.
    editor->setObjectName("editor");
    preview->setObjectName("preview");
    preview->setReadOnly(true); // preview-ul se citește, nu se editează
    detectButton->setObjectName("detectButton");
    generateButton->setObjectName("generateButton");
    form->setObjectName("form");

    // Sus: editorul. Jos: preview-ul. Linia dintre ele se poate trage cu mouse-ul.
    QSplitter *leftSide = new QSplitter(Qt::Vertical);
    leftSide->addWidget(editor);
    leftSide->addWidget(preview);

    // Dreapta: butonul de detectare, formularul și butonul de preview.
    QVBoxLayout *sidePanel = new QVBoxLayout;
    sidePanel->addWidget(detectButton);
    sidePanel->addWidget(form);
    sidePanel->addWidget(generateButton);
    sidePanel->addStretch();

    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->addWidget(leftSide, 3);
    mainLayout->addLayout(sidePanel, 1);
    setCentralWidget(central);

    // Semnal -> slot: fiecare schimbare de text și fiecare clic pe buton apelează o funcție.
    connect(editor, &QPlainTextEdit::textChanged, this, &MainWindow::onEditorTextChanged);
    connect(detectButton, &QPushButton::clicked, this, &MainWindow::detectVariables);
    connect(generateButton, &QPushButton::clicked, this, &MainWindow::generatePreview);

    createMenus();
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu("&File");

    QAction *openAction = fileMenu->addAction("&Open...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    QAction *saveAction = fileMenu->addAction("&Save");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);
}

void MainWindow::openFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Deschide fișier text", QString(),
                                                      "Fișiere text (*.txt)");
    if (path.isEmpty()) {
        return; // utilizatorul a apăsat Cancel
    }
    loadFile(path);
}

bool MainWindow::loadFile(const QString &path)
{
    // Nu pierdem modificările fără să întrebăm.
    if (!confirmDiscardChanges()) {
        return false;
    }

    const FileStatus status = document.load(path);
    if (status != FileStatus::Ok) {
        showFileError(status, path);
        return false;
    }

    editor->setPlainText(document.text());

    // Formularul și preview-ul aparțin fișierului anterior, deci se golesc.
    form->setVariables(QStringList());
    preview->clear();
    return true;
}

bool MainWindow::saveFile()
{
    QString path = document.path();

    // Fișier nou: întrebăm utilizatorul unde să-l salveze.
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, "Salvează fișier text", QString(),
                                            "Fișiere text (*.txt)");
        if (path.isEmpty()) {
            return false; // utilizatorul a apăsat Cancel
        }
    }

    const FileStatus status = document.save(path);
    if (status != FileStatus::Ok) {
        showFileError(status, path);
        return false;
    }
    return true;
}

bool MainWindow::confirmDiscardChanges()
{
    if (!document.isModified()) {
        return true; // nu avem ce pierde
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle("Modificări nesalvate");
    box.setText("Ai modificări nesalvate. Vrei să le salvezi?");
    box.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Save);
    box.button(QMessageBox::Save)->setText("Salvează");
    box.button(QMessageBox::Discard)->setText("Nu salva");
    box.button(QMessageBox::Cancel)->setText("Anulează");

    switch (box.exec()) {
    case QMessageBox::Save:
        return saveFile(); // continuăm doar dacă salvarea a reușit
    case QMessageBox::Discard:
        return true;       // renunțăm la modificări
    default:
        return false;      // Anulează: rămânem în documentul curent
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscardChanges()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::onEditorTextChanged()
{
    // Documentul ține minte ce scrie utilizatorul, ca să știe dacă are modificări nesalvate.
    document.setText(editor->toPlainText());
}

void MainWindow::detectVariables()
{
    // Logica stă în Core. Formularul primește lista și își reconstruiește câmpurile.
    form->setVariables(TemplateEngine::extractVariables(editor->toPlainText()));
}

void MainWindow::generatePreview()
{
    // Înlocuim variabilele cu valorile din formular. Textul din editor rămâne neschimbat.
    preview->setPlainText(TemplateEngine::render(editor->toPlainText(), form->values()));
}

void MainWindow::showFileError(FileStatus status, const QString &path)
{
    QString message;
    switch (status) {
    case FileStatus::CannotRead:
        message = QString("Nu am putut citi fișierul:\n%1").arg(path);
        break;
    case FileStatus::CannotWrite:
        message = QString("Nu am putut salva fișierul:\n%1").arg(path);
        break;
    case FileStatus::NotUtf8:
        message = QString("Fișierul nu este în UTF-8, deci nu îl deschid:\n%1").arg(path);
        break;
    case FileStatus::Ok:
        return;
    }
    QMessageBox::warning(this, "Eroare", message);
}
