# Jurnal AI: MagicContract

Acest fișier notează, pentru fiecare fază, ce i-am cerut AI-ului, ce a generat, ce am verificat și ce am schimbat eu. Scopul este să știu mereu ce cod sau text nu am scris eu și de ce l-am acceptat.

## Șablon pentru o fază

```
## Faza X: nume fază (versiune)

- **Data:**
- **Ce am cerut AI-ului:** (obiectivul, în 1-2 propoziții)
- **Ce a generat AI-ul:** (fișierele create sau modificate)
- **Ce am verificat:** (compilare, rulare, citire cod, test manual)
- **Ce am modificat eu:** (orice am schimbat, și de ce)
- **Ce nu am înțeles încă:** (concepte de revizuit)
- **Commit / tag:**
```

## Faza 0: fundație, GitHub și specificații (finalizată)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** structura repo-ului, documentația de cerințe, arhitectură și baza de date, `.gitignore`, `README.md`, jurnalul.
- **Ce a generat AI-ul:**
  - `docs/01_cerinte.md`
  - `docs/02_arhitectura.md`
  - `docs/03_baza_date.md`
  - `docs/ai_log.md`
  - `.gitignore`
  - `README.md`
  - Foldere: `src/core/`, `src/ui/`, `templates/`
- **Ce am verificat:**
  - Repo-ul local este legat de `bogdim07/MagicContract` pe GitHub.
  - Qt 6.10.2, SQLite 3.46.1 și driverul SQLite pentru Qt sunt instalate.
- **Ce am modificat eu (decizii):**
  - Numele aplicației: `MagicContract`. Repo-ul a fost redenumit din `Editor_Contracte`.
  - Exportul PDF este obligatoriu în MVP. AI-ul propusese varianta „doar dacă rămâne timp".
  - Fiecare clauză este un fișier separat în `templates/`.
  - Codul este în engleză, documentația în română.
  - Fișierele `faza_*.md` rămân locale și sunt ignorate de Git.
  - Fișierele bazei de date (`*.db` etc.) sunt ignorate de Git.
  - Modelul de date s-a schimbat după clarificare: un șablon are propriul fișier `.db`, iar dintr-un șablon se generează mai multe contracte. Documentele `01`, `02` și `03` au fost rescrise. Tabelul `Clauses` a fost scos, iar `Contracts` a devenit contractul generat.
  - Termenii sunt fixați: „șablon" (`Template`) și „contract" (`Contract`, generat din șablon).
  - Textul contractului se editează separat de șablon. Asta a înlocuit regula inițială, în care contractul se modifica doar prin valorile din formular.
  - Clienții salvați sunt per șablon, în același fișier `.db`.
  - Biblioteca de tipuri de contracte gata făcute intră după MVP, ca fază separată. Primul tip este contractul de arendare, motivul principal al proiectului.
  - Clienții salvați intră în MVP (faza 4 îi lista ca opțional).
- **Ce nu am înțeles încă:** (se completează pe parcurs)
- **Commit / tag:** `5a0cd5b`, pe `origin/main`

## Faza 1: prima fereastră Qt și editorul de bază (`v0.1`)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** fereastra Qt, editorul, Open și Save pentru `.txt`, detectarea variabilelor `{{...}}`, cazurile limită, avertizarea la modificări nesalvate și teste automate. Am cerut ca testele să fie automate, fără testare manuală.
- **Ce a generat AI-ul:**
  - `CMakeLists.txt` și `src/main.cpp`
  - `src/core/TemplateEngine.h/.cpp` și `src/core/Document.h/.cpp`
  - `src/ui/MainWindow.h/.cpp`
  - `tests/tst_templateengine.cpp`, `tests/tst_document.cpp` și `tests/tst_mainwindow.cpp`
  - Issue-urile #1–#5 pe GitHub, create cu `gh` după ce m-am logat.
- **Ce am verificat:**
  - Build cu Qt 6.10.2 și g++ 15.2, fără avertismente la `-Wall -Wextra -Wpedantic`.
  - 23 de teste automate trec (`ctest`).
  - Am stricat intenționat `Document::isModified()` ca să returneze mereu `false`. Au căzut 7 teste. Apoi am restaurat codul, și toate testele au trecut.
- **Ce am modificat eu (decizii):**
  - Logica de fișiere și starea de modificări s-au mutat din interfață în Core (`Document`), ca să poată fi testate.
  - Fișierele trebuie să fie UTF-8. Cele care nu sunt se refuză, ca să nu se piardă diacriticele.
  - Rândurile se normalizează la `\n`, la citire și la salvare.
  - Avertizarea pentru modificări nesalvate apare la deschiderea altui fișier și la închiderea ferestrei.
- **Corecturi:** la prima versiune a citirii, AI-ul a folosit `QStringDecoder::Utf8`. Varianta aceasta nu raportează octeții invalizi. Am trecut la `QStringConverter::Utf8` și am verificat cu test.
- **Ce nu am înțeles încă (de revizuit):** semnale și sloturi, `QFileDialog`, `QMessageBox` cu rulare modală (`exec()`), `QStringDecoder`, și diferența dintre octeți și text.
- **Commit / tag:** `2f62e08`, tag `v0.1`, publicate pe GitHub

## Faza 2: formularul dinamic și motorul de înlocuire (`v0.2`)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** `TemplateEngine::render()`, formularul generat din variabile, butonul „Generează preview" și teste automate. Am confirmat patru decizii: câmpul gol rămâne `{{NUME}}` în preview, formularul înlocuiește lista din Faza 1, „Detectează câmpuri" reconstruiește formularul păstrând valorile, iar preview-ul este sub editor.
- **Ce a generat AI-ul:**
  - `src/core/TemplateEngine.h/.cpp`: funcția `render()`, adăugată lângă `extractVariables()`.
  - `src/ui/VariablesForm.h/.cpp` (nou): formularul cu câte un `QLineEdit` pentru fiecare variabilă.
  - `src/ui/MainWindow.h/.cpp`: formularul, butonul „Generează preview" și panoul de preview.
  - `tests/tst_variablesform.cpp` (nou), plus cazuri noi în `tst_templateengine.cpp` și `tst_mainwindow.cpp`.
- **Ce am verificat:**
  - 38 de funcții de test trec (`ctest`).
  - Am scos golirea formularului din `loadFile()`. A căzut testul `loadFileClearsFormAndPreview`, apoi am restaurat codul.
  - Build fără avertismente la `-Wall -Wextra -Wpedantic`.
  - Am stricat intenționat `render()`, ca să nu mai păstreze `{{NUME}}` pentru câmpurile goale. Au căzut testele `templateengine` și `mainwindow`. Apoi am restaurat codul, și toate testele au trecut.
- **Ce am modificat eu (decizii):**
  - Câmpul gol rămâne `{{NUME}}` în preview, ca să se vadă ce lipsește.
  - Formularul înlocuiește lista de variabile din Faza 1.
  - „Detectează câmpuri" reconstruiește formularul și păstrează valorile deja scrise.
  - Preview-ul este un panou read-only sub editor. Faza 3 îl mută într-un tab.
  - Formularul și preview-ul se golesc la deschiderea unui alt fișier. Deschiderea trece prin `loadFile()`, care întreabă întâi de modificări. Întrebarea apare după ce alegi fișierul, nu înainte, ca să nu se pună de două ori în același flux.
- **Ce nu am înțeles încă (de revizuit):** `QFormLayout`, `QSplitter`, diferența dintre `QMap` și `QHash`, și tipul `qsizetype`.
- **Commit / tag:** (se completează după commit și tag `v0.2`)
