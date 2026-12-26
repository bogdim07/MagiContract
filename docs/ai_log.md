# Jurnal AI: MagiContract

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
- **Commit / tag:** `f8c9138`, tag `v0.2`, publicate pe GitHub

## Faza 3: modularitate și interfață de tip IDE (`v0.3`)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** biblioteca de clauze din `templates/`, șablonul din clauze, contracte cu text propriu, clienți salvați per șablon și interfața în trei panouri (`QDockWidget`). Am confirmat șapte decizii. Separat, am ales ca Open și Save să rămână: Open adaugă un fișier ca clauză, Save exportă elementul selectat.
- **Ce a generat AI-ul:**
  - Core: `TextFile` (din `Document`), `Clause`, `ClauseLibrary`, `Template`, `Contract`, `SavedClient`.
  - UI: `MainWindow` rescris cu cele trei panouri. `VariablesForm` are acum semnalul `valuesChanged` și funcția `setValues()`.
  - `templates/`: cinci fișiere de arendare, cu variabile. Textele sunt pentru test și nu sunt verificate juridic.
  - Teste: `tst_textfile`, `tst_clauselibrary`, `tst_template` și `tst_contract`, plus extinderi în `tst_variablesform` și `tst_mainwindow`. `Document` și `tst_document` au fost șterse.
- **Ce am verificat:**
  - 71 de funcții de test trec (`ctest`).
  - Build fără avertismente la `-Wall -Wextra -Wpedantic`.
  - Două sabotaje în UI, prinse de testele de interfață: am scos reîmprospătarea formularului din `showSelection()`, apoi am oprit scrierea valorilor formularului în model. Fiecare a picat un test. După fiecare, am restaurat codul.
  - Un sabotaj în Core: am scos verificarea valorii nevide la completarea din client. A căzut testul `applyClientKeepsValueWhenClientFieldIsEmpty`.
- **Ce am modificat eu (decizii):**
  - Open și Save rămân, cu varianta A.
  - Numele clientului salvat ia prima valoare nevidă dintre variabilele care încep cu `NUME_`, nu doar `NUME_CLIENT`. Motivul: șabloanele de arendare nu au `NUME_CLIENT`.
  - Avertizarea la închidere are butoanele „Închide" și „Anulează", fiindcă până în Faza 4 nu există salvare pentru șablon.
  - Titlul clauzei apare în textul contractului. Decizia nu era în lista inițială.
- **Ce nu am înțeles încă (de revizuit):** `QDockWidget` și `QTabWidget`, `QSignalBlocker`, `QSignalSpy`, `enum class` și `switch` pe enum.
- **Commit / tag:** tag `v0.3` pe commit-ul Fazei 3 (hash-ul se vede cu `git log`), publicat pe GitHub

## Faza 4: persistență cu SQLite, recente și backup (`v0.4`)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** `DatabaseManager` (deschidere, salvare și încărcare a fișierului `.db` al șablonului), schema din `docs/03_baza_date.md`, meniul File cu fișierele recente, backup-ul automat cu restaurare și ștergere, și teste automate. Am confirmat schema, cele cinci decizii inițiale și politica de backup. Am cerut în plus o opțiune de ștergere definitivă a backup-ului, în meniul backup.
- **Ce a generat AI-ul:**
  - Core: `DatabaseManager`, `BackupManager`, `RecentFiles` și `Timestamp`. `Template`, `Contract` și `SavedClient` au primit nume, data creării, `addContract()` și `markSaved()`.
  - UI: `MainWindow` rescris. Meniul File are New, Open, Open recent (cu submeniul backup), Save, Save As, Import clause (.txt) și Export selection (.txt). Închiderea cere Salvează, Nu salva sau Anulează. `main.cpp` dă ferestrei folderul de date.
  - Teste: `tst_databasemanager` (10 funcții), `tst_backupmanager` (9), `tst_recentfiles` (4) și `tst_mainwindow` (31, rescris pentru fereastra nouă). Plus extinderi în `tst_template` și `tst_contract`.
- **Ce am verificat:**
  - 10 suite de test trec, cu 110 funcții de test (`ctest`). Build fără avertismente la `-Wall -Wextra -Wpedantic`.
  - Sabotaje, fiecare prinsă de teste, apoi codul restaurat: rollback-ul la eroare și cheile străine (baza de date), salvarea fără backup, lipsa backup-ului înainte de suprascriere, confirmarea la închidere sărită (patru teste au picat), ștergerea backup-ului care șterge și fișierul original, și revenirea la defectul de la Save după ștergere.
  - Testele de interfață folosesc un folder temporar propriu pentru fiecare test. Datele reale ale aplicației nu se ating.
- **Corecturi:**
  - Schema aprobată nu avea coloana `title` în `TemplateClauses`. Fără ea, titlul clauzei s-ar pierde când fișierul din `templates/` nu mai există. Am adăugat coloana în cod și în `docs/03_baza_date.md`.
  - Un `QString` nesetat ajungea în bază ca `NULL`, iar coloanele sunt `NOT NULL`. Acum șirurile nule se scriu ca șiruri goale.
  - La deschiderea unui fișier care nu e bază de date, conexiunea era scoasă cât handle-ul încă exista. Acum handle-ul se eliberează înainte.
  - Testele de interfață: un test care eșua devreme lăsa un răspuns automat pentru un dialog. Răspunsul apăsa apoi un buton lipsă din dialogul testului următor, iar programul de test se oprea cu o eroare de memorie. Acum răspunsurile sunt legate de testul care le-a pornit, iar un buton lipsă nu se mai apasă. Defectul era în teste, nu în aplicație.
  - Testele creau fișiere de șablon fără nume. Aplicația dă fiecărui fișier numele lui, deci testele fac la fel.
  - Save după ce fișierul fusese șters din afara aplicației scria într-un fișier fără nume și afișa o eroare de backup. Datele se pierdeau fără să fie salvate. Acum Save creează fișierul din nou. Testul `saveRecreatesFileDeletedOutside` a căzut înainte de corectură și trece după.
- **Ce am modificat eu (decizii):**
  - Politica de backup, confirmată de tine: un backup la fiecare salvare reușită, 5 versiuni per fișier, în folderul de date al aplicației. Restaurarea merge în locul inițial dacă e liber, altfel cere alt nume. Submeniul backup din recente arată ultimele 5 fișiere șterse care au backup.
  - Opțiunea „Șterge backup", cerută de tine, am implementat-o astfel: șterge toate versiunile unui fișier, după confirmare cu Da sau Nu. Lista arată toate fișierele cu backup, marcate „există" sau „șters". Fișierul original nu se atinge. Aceste detalii sunt alegerile mele și încă nu le-ai confirmat.
  - Salvarea peste un fișier existent face întâi backup și se oprește dacă backup-ul eșuează. „Șablon nou" refuză un nume existent.
  - Salvarea rescrie tot șablonul într-o tranzacție, nu incremental. Motivul: e mai simplu, iar volumul este mic.
  - Am respins `QInputDialog` pentru ștergere (am ales submeniu și confirmare) și suprascrierea la restaurare (am ales refuzul).
- **Ce nu am înțeles încă (de revizuit):** `QSqlQuery`, `bindValue`, tranzacțiile și `ON DELETE CASCADE`, `QUuid` pentru conexiuni cu nume unic.
- **Commit / tag:** `78926547` pe `feature/sqlite`, merge în `main` prin PR, tag `v0.4` pe commit-ul de merge

## Faza 5: formatare, export PDF și finisaje (`v1.0`)

- **Data:** 2026-12-24
- **Ce am cerut AI-ului:** HTML-ul contractului pe A4, export PDF cu `QPrinter`, butonul „Exportă PDF" cu întrebare la câmpuri goale, numărul de câmpuri necompletate în bara de stare, colorarea variabilelor în editor cu `QSyntaxHighlighter`, căutarea în biblioteca de clauze, documentația finală și versiunea 1.0.0. Planul l-am confirmat cu valorile implicite: `QPrinter`, căutarea filtrează biblioteca, avertismentul apare în bara de stare și ca întrebare, etichetele noi sunt în română, ramură `feature/v1.0` cu un commit per pas, Windows după `v1.0`.
- **Ce a generat AI-ul:**
  - Core: `ContractHtml` (HTML-ul contractului), `PdfExporter` (scriere PDF cu `QTextDocument` și `QPrinter`), `Contract::missingVariables()`, și `TemplateEngine::variablePattern()`, ca motorul și editorul să folosească aceeași regulă pentru variabile.
  - UI: `VariableHighlighter` (moștenește `QSyntaxHighlighter`), butonul „Exportă PDF", eticheta din bara de stare, căutarea în biblioteca de clauze.
  - Teste: `tst_contracthtml`, `tst_pdfexporter`, `tst_variablehighlighter`, plus cazuri noi în `tst_contract` și `tst_mainwindow`.
  - Documentație: README rescris, `docs/02_arhitectura.md` cu clasele noi, versiunea 1.0.0 în CMake.
- **Ce am verificat:**
  - 13 suite de test trec (`ctest`), cu 137 de funcții de test. Build fără avertismente, și cu `-Wall -Wextra -Wpedantic`.
  - PDF-ul: pagină A4 (595 × 842 pt), margini de 24,8 mm măsurate din coordonatele textului (`pdftotext -bbox`), diacritice extrase corect, mai multe pagini pentru un contract lung.
  - Aspectul paginii l-am verificat eu, randând PDF-ul în PNG cu `pdftoppm`. Nu am cerut testare manuală.
  - Sabotaje, fiecare prinsă de teste: escaparea `&` din HTML (3 teste pică), marginea înapoi la 20 mm (testul de margine pică), evidențierea scoasă din editor (testul de colorare pică), întrebarea pentru câmpuri goale scoasă (testul se blochează la dialogul de fișier și pică la limita de timp).
- **Corecturi (ce nu mergea la prima încercare):**
  - Qt adaugă singur o margine internă de aproximativ 20 mm la `QTextDocument::print()`. Cu 20 mm în `QPrinter`, textul ajungea la 40 mm pe fiecare parte. Am pus 5 mm în `QPrinter`, deci 25 mm în total, și am adăugat un test care măsoară marginea.
  - Qt nu aplică `text-align: justify` din CSS. Paragrafele sunt justificate cu atributul `align="justify"`.
  - Qt nu aplică marginea de sus pe tabelul cu semnături. Spațiul se face cu două rânduri goale.
  - Testele cu dialog de fișiere: după ce se schimbă folderul, `QFileDialog` își resetează numele fișierului. Acum ajutorul de test scrie calea completă în câmpul de nume și apasă Accept într-un singur pas.
  - Testele de colorare citeau formatele paragrafului, dar acestea nu apar pentru un editor neafișat. Testele numără acum pixelii desenați în culoarea variabilelor, deci verifică ce se vede.
  - Două `#include` lipsă (`QStatusBar`, `QLineEdit`) au oprit compilarea.
- **Ce am modificat eu (decizii):**
  - Valorile implicite: `QPrinter` pentru PDF, căutarea filtrează biblioteca și nu clauzele șablonului, avertismentul în bara de stare și ca întrebare, etichete noi în română, Windows după `v1.0`.
  - Titlul din PDF este titlul contractului, „Contract 1" dacă nu e redenumit. Confirmat: rămâne așa.
  - Justificarea lasă spații mari în rândurile cu cuvinte lungi, cum e `{{ADRESA_ARENDAS}}`. Confirmat: păstrăm justificarea. Golul rămas se reduce acolo unde numele variabilei are „_": partea de sus a numelui urcă pe rândul de sus, iar restul coboară. Între cuvintele unui nume lung fără „_" sau spațiu, golul poate rămâne. În PDF apare după fiecare „_" un caracter de lățime zero, care nu se vede.
- **Ce nu am înțeles încă (de revizuit):** `QTextDocument` și `QPrinter` (marginile și paginile), `QSyntaxHighlighter` (cum se moștenește și ce face `highlightBlock`), `QFileDialog` (de ce își reseteaza numele), `QMetaObject::invokeMethod`.
- **Commit / tag:** tag `v1.0` pe commit-ul de merge în `main`, publicat ca release pe GitHub

## Faza 6: Windows 11, instalator `.exe` și pachet `.deb` (`v1.1`)

- **Data:** 2026-12-26
- **Ce am cerut AI-ului:** versiunea pentru Windows 11, un instalator `.exe` pentru GitHub și un pachet `.deb` pentru Ubuntu, cu lansator, pictogramă și clauzele instalate împreună cu aplicația. Toolchain-ul este MSYS2 UCRT64, instalat pe mașina de Windows: GCC, Qt 6, CMake, Ninja, Poppler (pentru `pdftotext`) și NSIS.
- **Ce a generat AI-ul:**
  - `CMakeLists.txt`: executabilul fără consolă pe Windows (`WIN32`), pictograma din `resources/magicontract.rc`, instalarea clauzelor în `share/MagiContract/templates`, deploy-ul Qt pe Windows, configurația CPack (NSIS pe Windows, DEB pe Linux) și versiunea 1.1.0. Toate testele rulează cu `QT_QPA_PLATFORM=offscreen`. Pe Windows, CMake pune și folderul Qt în PATH.
  - `src/main.cpp`: biblioteca de clauze se ia din `share/MagiContract/templates`, față de executabil. Din folderul de build rămâne `templates/` din proiect.
  - `src/core/PartyFile.cpp`: numele rezervate Windows (`CON`, `NUL`, `COM1` etc.) primesc prefixul `parte_`, pe orice sistem. Teste noi în `tests/tst_party.cpp`.
  - `tests/tst_mainwindow.cpp`: testul care șterge un `.db` deschis se sare pe Windows. Testul de restaurare din meniu trece întâi pe alt șablon, ca fișierul să nu fie deschis.
  - `tests/check_install.cmake`: pe Windows verifică `.exe`, `bin/qt.conf`, pluginul Qt și clauzele. Pe Linux verifică fișierul `.desktop` și pictograma.
  - `resources/magicontract.rc` și `resources/icons/magicontract.ico`: pictograma executabilului, cu cadre de 16, 32, 48 și 256 px, făcute din PNG-ul existent.
  - `.gitattributes`, `scripts/creeaza-installer.ps1`, `scripts/creeaza-deb.sh`, README-ul și această intrare.
- **Ce am verificat:**
  - Windows 11, MSYS2 UCRT64 (GCC 16.2.0, Qt 6.12.1): build curat și 17 din 17 teste CTest, rulate fără MSYS2 în PATH. Scriptul `creeaza-installer.ps1` rulează de la cap la coadă.
  - Aplicația instalată pornește fără DLL-uri în PATH, răspunde și se închide cu codul 0. Captura de ecran arată biblioteca de clauze încărcată. Pictograma din `.exe` este logo-ul proiectului.
  - Instalatorul `MagiContract-1.1.0-win64.exe` (aprox. 26 MB) cere drepturi de administrator, ca orice instalator din Program Files. Nu l-am rulat prin UAC, fiindcă sesiunea nu are drepturi de administrator. Am testat o variantă cu nivel `user`: instalare silențioasă, scurtături în meniul Start, pornire, dezinstalare silențioasă, folder și registru curățate.
  - Ubuntu 26.04 (container Docker, GCC 15.2, Qt 6.10.2 din apt): build și 17 din 17 teste, fără ecran. Pachetul `magicontract_1.1.0_amd64.deb` s-a instalat cu `apt`, care a adus dependențele Qt. Aplicația citește clauzele din `/usr/share/MagiContract/templates` (verificat cu `strace`), pornește și rulează 6 secunde. `desktop-file-validate` trece.
  - Ubuntu 24.04 nu configurează proiectul: are Qt 6.4, iar `qt_add_resources` în forma folosită eșuează.
- **Ce am modificat eu (decizii):**
  - MSYS2 UCRT64, nu Visual Studio. Motivul: GCC era deja instalat, iar compilatorul e din aceeași familie ca g++ de pe Ubuntu.
  - Versiunea 1.1.0 este o presupunere, de confirmat la publicare.
  - Instalatorul merge în `Program Files` și cere administrator.
  - Testul care șterge un fișier deschis nu are sens pe Windows, fiindcă SQLite ține fișierul deschis. Pe Windows se sare.
  - Fișierele `.desktop` și `.sh` au LF în checkout, prin `.gitattributes`. Un `.desktop` cu CRLF nu trece `desktop-file-validate`.
- **Ce nu s-a verificat:** instalatorul real, cu UAC, prin dublu clic; Debian și alte versiuni de Ubuntu; semnarea digitală (fără ea, Windows afișează avertismentul SmartScreen); biblioteca de clauze vizual pe Linux.
- **Ce nu am înțeles încă (de revizuit):** `qt_generate_deploy_app_script` și `ENVIRONMENT_MODIFICATION` din CMake, formatul `.ico` cu cadre PNG, NSIS și CPack, `.gitattributes` cu `text=auto`.
- **Commit / tag:** branch-ul `feature/windows`, cu commit-urile Fazei 6 (hash-urile se văd cu `git log`). Tag-ul `v1.1` se pune la publicare.

## Rezumat: cum a fost făcută aplicația cu AI

- **Ce a făcut AI-ul:** a scris codul, testele și documentația fiecărei faze, a rulat build-ul și testele, și a propus variante cu avantaje și dezavantaje. A greșit uneori: a folosit `QStringDecoder` unde trebuia `QStringConverter` (Faza 1), a lăsat coloana `title` afară din schema bazei (Faza 4), a lăsat timere de test care apăsau dialogurile altor teste (Faza 4), și a pus în cod margini de 20 mm, dar PDF-ul a ieșit cu 40 mm (Faza 5). Fiecare caz a fost prins de un test, de o măsurătoare sau de o privire la pagina randată.
- **Ce am decis eu:** scopul fiecărei faze, structura datelor (un fișier `.db` per șablon), politica de backup (cinci versiuni, în folderul de date, restaurarea nu suprascrie), ordinea fazelor, valorile implicite, și faptul că verificarea se face doar cu teste automate. Am confirmat fiecare plan înainte de cod.
- **Cum am verificat:** teste automate la fiecare pas, build fără avertismente, sabotaje (cerute de proces) pentru comportamentele importante, și măsurători ale rezultatului: marginile PDF-ului, diacriticele, numărul de pagini. Aspectul l-am văzut randând PDF-ul ca imagine.
- **Ce nu s-a verificat:** build-ul pe Windows, tipărirea la o imprimantă reală, aspectul în alte programe de citit PDF, și conținutul juridic al clauzelor din `templates/`. Textele din `templates/` sunt pentru test. Înainte de folosire trebuie verificate de un jurist, cum scrie în `docs/01_cerinte.md`.

### Faza 5, a doua parte: părți, model și executabil

Decizii cu utilizatorul: PDF-ul are titlul din model, fără titlu separat. Parcelele și actele stau într-un fișier `.db` pentru fiecare arendator. Datele arendatorului, arendașului și companiilor se salvează cu ele. Durata este variabilă. Totalul suprafețelor se calculează. Executabilul are lansator și pictogramă, iar pictograma o face utilizatorul.

Ce s-a făcut, pe commit-uri: fișierul părții (`Party`, `PartyFile`); blocul parcelelor și datele derivate; HTML cu marcaje și PDF cu paginare explicită; modelul din `templates/` (10 clauze), cu clauzele de test în `tests/fixtures/clauses`; panoul Părți și contractul nou din părți; migrarea clienților salvați; executabil instalabil; data de sfârșit doar pentru citire.

Verificări: 16 suite C++ cu 180 de funcții de test, plus testul de instalare (17 în CTest). Build strict cu `-Wall -Wextra -Wpedantic`, fără avertismente. Marginile PDF, măsurate pe imaginea paginii: 20 mm pe toate părțile, cu o abatere de cel mult 0,6 mm. Un contract de probă din model, de două pagini, a fost verificat vizual.

Probleme cunoscute: primul rând al paginii următoare rămâne în stratul de text al PDF-ului, tăiat din vedere, deci copierea textului poate duplica un rând. Panoul Părți nu are încă ștergere de parte. Previzualizarea arată marcajele (`#`, `-`, `##`) ca text. Build pe Windows: nu e verificat, se face după 1.0.0.

Pictograma este logo-ul utilizatorului, convertit din `Tumbnail.jpeg` într-un PNG de 256 × 256 px, în `resources/icons/magicontract.png`. Repo-ul de pe GitHub s-a redenumit în `MagiContract`, iar URL-ul de clonare din README s-a actualizat. Numele aplicației este `MagiContract` peste tot: în cod, în executabil, în titlul ferestrei și în folderul de date. Folderul de date vechi se copiază automat la instalare.
