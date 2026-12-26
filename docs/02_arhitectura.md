# MagiContract: Arhitectură

## 1. Cele trei straturi

Aplicația este împărțită în trei straturi. Fiecare strat are o singură responsabilitate, iar dependențele merg într-un singur sens: de sus în jos.

```
+--------------------------------------------------+
|  UI (Qt Widgets)                  src/ui/        |
|  panouri: biblioteca, editor, preview, formular  |
+-------------------------+------------------------+
                          | apeleaza
+-------------------------v------------------------+
|  Core (logica)                    src/core/      |
|  TextFile, ClauseLibrary, TemplateEngine         |
|  Template, Contract, SavedClient                 |
+-------------------------+------------------------+
                          | apeleaza
+-------------------------v------------------------+
|  Storage (SQLite)                 src/core/      |
|  un fisier .db per sablon (din Faza 4)           |
+--------------------------------------------------+
```

### Ce face fiecare strat

- **UI**: afișează lucrurile și preia acțiunile utilizatorului (click, tastare, schimbarea selecției). Nu conține reguli despre contracte. Nu știe cum se parsează o variabilă și nu știe cum arată tabelele din baza de date. Dialogurile de fișiere, mesajele de eroare, panourile și formularul sunt în UI.
- **Core**: conține regulile aplicației. Citește fișierele text (UTF-8), citește biblioteca de clauze, ține șablonul, contractele și clienții, parsează variabilele și înlocuiește valorile. Nu depinde de nicio fereastră (`QWidget`, `QMainWindow`, `QDialog`). Astfel poate fi testat fără să pornească interfața.
- **Storage**: citește și scrie în SQLite, în fișierul `.db` al șablonului deschis. Nu știe ce înseamnă o variabilă. Doar păstrează și returnează date. Din Faza 4 are trei clase: `DatabaseManager` (fișierul `.db`), `BackupManager` (copiile de siguranță) și `RecentFiles` (lista fișierelor recente).

### Reguli de dependență

- UI poate apela Core. Core poate apela Storage.
- Core nu apelează UI.
- Storage nu apelează Core și nu apelează UI.
- Dacă o clasă din Core are nevoie de o informație din UI, informația se transmite ca parametru. Core nu o ia singur din fereastră.

## 2. Termeni și clasele lor

Numele claselor din cod sunt traducerea directă a termenilor din `01_cerinte.md`. Coloana „Faza" arată când apare clasa în cod.

| Termen (documentație) | Clasă (cod)                  | Ce reprezintă                                                                    | Faza     |
|-----------------------|------------------------------|----------------------------------------------------------------------------------|----------|
| Clauză                | `Clause`, `ClauseLibrary`    | Un fișier `.txt` din `templates/`: prima linie este titlul, restul este textul  | 3        |
| Șablon                | `Template`                   | Clauzele în ordine, contractele generate și clienții salvați                     | 3        |
| Contract              | `Contract`                   | Copie a textului șablonului, cu text propriu și valorile din formular            | 3        |
| Client salvat         | `SavedClient`                | Un nume și valorile lui, păstrate în șablon                                      | 3        |
| Variabilă             | (un `QString`)              | Numele dintre acolade, de exemplu `NUME_CLIENT`                                  | 1        |
| Detectarea variabilelor | `TemplateEngine`           | Găsește variabilele `{{...}}` dintr-un text și le înlocuiește cu valori          | 1, 2     |
| Formular              | `VariablesForm`              | Câte un câmp per variabilă; emite `valuesChanged` când utilizatorul scrie        | 2        |
| Fișier text           | `TextFile`                   | Citirea și scrierea fișierelor `.txt`, în UTF-8                                  | 1        |
| Fișier de șablon      | `DatabaseManager`            | Fișierul `.db`: deschidere, salvare și încărcare a șablonului, într-o tranzacție | 4        |
| Backup                | `BackupManager`              | Copiile de siguranță ale fișierelor `.db`: backup, restaurare și ștergere        | 4        |
| Fișiere recente       | `RecentFiles`                | Lista ultimelor cinci fișiere deschise, în setările aplicației                   | 4        |
| Documentul contractului | `ContractHtml`             | HTML-ul contractului pe A4: titlu, clauze ca paragrafe, bloc de semnături        | 5        |
| Export PDF            | `PdfExporter`                | Scrie HTML-ul în PDF, cu `QTextDocument` și `QPrinter`, pe foaie A4              | 5        |
| Evidențierea variabilelor | `VariableHighlighter`    | Colorează `{{NUME}}` în editor. Moștenește `QSyntaxHighlighter`                  | 5        |
| Tip de contract       | `ContractType`               | Model gata făcut din bibliotecă. Intră după MVP, vezi `01_cerinte.md`            | după MVP |

## 3. Structura de foldere

```
Proiect PCLP/
├── docs/                 documentația (cerințe, arhitectură, baza de date, jurnal AI)
├── src/
│   ├── core/             logica aplicației, fără ferestre: TextFile, ClauseLibrary,
│   │                     TemplateEngine, Template, Contract, SavedClient,
│   │                     DatabaseManager, BackupManager, RecentFiles, Timestamp,
│   │                     ContractHtml, PdfExporter
│   ├── ui/               interfața Qt: MainWindow, VariablesForm, VariableHighlighter
│   └── main.cpp          punctul de intrare al aplicației
├── tests/                teste automate (Qt Test), câte un fișier tst_*.cpp per clasă
├── templates/            clauzele: câte un fișier .txt per clauză (prima linie = titlul)
├── CMakeLists.txt        configurarea build-ului și a testelor
├── .gitignore
└── README.md
```

Fișierele de cod din `src/core/` și `src/ui/` sunt perechi `.h` (declarații) și `.cpp` (implementare). Numele fișierului este numele clasei: `Template.h` și `Template.cpp`. Excepție fac `Clause`, care este o structură simplă fără `.cpp`.

Fișierele `.db` ale șabloanelor nu se află în folderul proiectului. Utilizatorul alege locul fiecărui fișier când creează un șablon nou (Faza 4). Git ignoră toate fișierele `.db`.

Aplicația are și un folder de date, separat de fișierele utilizatorului. Pe Linux este `~/.local/share/MagiContract`, iar pe Windows `%APPDATA%\MagiContract`. Conține:

- `settings.ini`: setările aplicației, inclusiv lista fișierelor recente.
- `backup/<cod>/`: câte un folder per fișier de șablon. `<cod>` sunt primele 16 caractere hexazecimale din SHA-256 al căii fișierului. Folderul conține `original.txt`, cu calea originală, și versiunile, numite de exemplu `20261224-153005-123.db` (data, ora și milisecundele).

## 4. Convenția pentru variabile

Variabila este un text scris între acolade duble, astfel:

```
{{NUME_CLIENT}}
{{DATA_INCEPERII}}
{{PRET_LUNAR}}
```

Reguli:
- Numele conține doar litere mari fără diacritice (A-Z), cifre (0-9) și underscore (`_`).
- Numele începe cu o literă.
- Spațiile dintre acolade sunt interzise: `{{ NUME_CLIENT }}` nu este variabilă validă.
- Aceeași variabilă poate apărea de mai multe ori în text. Formularul afișează un singur câmp pentru ea.
- Un text care începe cu `{{` dar nu se închide cu `}}` rămâne text obișnuit. Aplicația nu îl înlocuiește și nu îl tratează ca variabilă.

## 5. Fluxul de date

### 5.1 Fluxul din Faza 3 (în memorie)

Biblioteca și șablonul:

```
templates/*.txt
   |  ClauseLibrary.load(): prima linie = titlu, restul = text (UTF-8, \r\n -> \n)
   v
Biblioteca (UI) --"Adaugă în șablon"--> Template.addClause() (copie)
   |                                    |
   |  Open (.txt)                       v
   +--ClauseLibrary.parse()-------->  Clauzele șablonului (UI)
```

Editorul arată un singur element: clauza din șablon, contractul sau clauza din bibliotecă (doar de citire). Textul scris în editor ajunge imediat în model:

```
Editor (UI) --textChanged--> Template.setClauseBody() sau Template.setContractBody()
```

Contractele:

```
"Contract nou" (UI) --> Template.createContract(): copie a textului șablonului
   |
   v
Formular (UI): câte un câmp per variabila contractului
   |  valuesChanged
   v
Template.setContractValue()  -->  Contract.render()  -->  Preview (UI)
```

Completarea din client:

```
Clienți salvați (UI) --"Completează formularul"--> Template.applyClient()
   |                                                   |
   |                    Contract.fillFrom(): doar câmpurile cu valoare nevidă
   v                                                   v
Formular (UI) se reîncarcă din model; preview-ul se actualizează
```

Save scrie în `.txt` elementul selectat, în același format ca `templates/`. Nu schimbă șablonul.

### 5.2 Fluxul pentru fazele următoare

Generarea și salvarea unui contract, în Faza 4 și după:

```
Șablon (Core)
   |  copiază textul șablonului în Contract (un text propriu)
   v
Contract (Core)        --  extrage lista unică de variabile
   |
   v
Formular (UI)          --  utilizatorul completează valorile
   |  dicționar: NUME_CLIENT -> "Ion Popescu"
   v
TemplateEngine (Core)  --  înlocuiește variabilele în text
   |
   v
Preview (UI)  /  Export PDF (Core)
   |
   v
Storage (.db-ul șablonului): șablonul, contractele, textul lor și valorile
```

## 6. Convenții de cod

- Limba codului (nume de clase, funcții, variabile): **engleză**. Exemplu: `Template`, `extractVariables()`.
- Limba comentariilor și a documentației: **română**.
- Clasele au nume în `PascalCase`. Funcțiile și variabilele au nume în `camelCase`.
- Standardul C++: **C++17**.
- Tipul de text folosit în Core este `QString`. Are suport UTF-8, deci diacriticele din clauze nu se strică. Nu depinde de ferestre.
- Testele folosesc Qt Test. Rulare: `ctest --test-dir build --output-on-failure`. Testele de interfață rulează cu `QT_QPA_PLATFORM=offscreen`, fără fereastră pe ecran.
- Contractele și clienții din șablon se identifică prin index. Listele se pot modifica, deci nu se țin pointeri spre elemente.

## 7. Decizii luate

- **Trei straturi strict separate**, nu o singură fereastră cu toată logica. Motivul: Core se poate testa fără interfață, iar schimbarea unei părți nu strică celelalte.
- **Fișierele text se citesc și se scriu prin `TextFile`.** Motivul: regulile de codificare sunt în același loc, iar biblioteca de clauze și salvarea le folosesc pe aceleași.
- **Fișierele text trebuie să fie UTF-8.** Un fișier care nu este UTF-8 nu se deschide. Motivul: altfel octeții invalizi s-ar înlocui cu `�` la citire și diacriticele s-ar pierde la salvare.
- **Rândurile se normalizează la `\n`.** La citire, `\r\n` devine `\n`. La salvare se scrie `\n` pe toate sistemele. Motivul: textul din editor arată la fel indiferent de sistemul din care vine fișierul.
- **Titlul clauzei este prima linie a fișierului.** Titlul apare și în textul șablonului și al contractului, ca rând de titlu deasupra corpului clauzei.
- **Open adaugă, Save exportă.** Open citește un `.txt` și îl adaugă ca clauză nouă în șablon. Save scrie în `.txt` elementul selectat: clauza, clauza din bibliotecă sau contractul. Motivul: un singur format de fișier, cel din `templates/`.
- **Editorul arată un singur element și scrie imediat în model.** Motivul: nu există pas de „salvare" între editor și model, deci schimbarea selecției nu pierde nimic.
- **Formularul și preview-ul se actualizează singuri.** Nu există butoane „Detectează câmpuri" sau „Generează preview". Preview-ul arată doar contractul selectat.
- **Câmp gol rămâne ca etichetă în preview.** Dacă o variabilă nu are valoare, `{{NUME_CLIENT}}` rămâne în text. Motivul: se vede imediat ce lipsește. Faza 5 adaugă avertismentul pentru câmpurile necompletate.
- **Înlocuirea se face într-o singură trecere.** Motivul: o valoare care conține `{{DATA}}` nu se înlocuiește a doua oară.
- **Contractul are text propriu**, copiat din șablon la creare. Modificările ulterioare ale șablonului nu-l ating, iar editarea contractului nu schimbă șablonul.
- **Clientul completează doar câmpurile cu valoare nevidă.** Motivul: un câmp gol în client nu șterge ce a scris deja utilizatorul.
- **Numele clientului salvat** este prima valoare nevidă dintre variabilele care încep cu `NUME_`, în ordinea din contract. Motivul: șabloanele de arendare folosesc `NUME_ARENDATOR`, nu `NUME_CLIENT`.
- **Șablonul ține minte dacă s-a schimbat ceva** (`isModified()`). Închiderea ferestrei și deschiderea altui șablon cer confirmare dacă există modificări nesalvate: „Salvează", „Nu salva" sau „Anulează". Motivul: nu pierzi nimic din greșeală.
- **Biblioteca se citește din `share/MagiContract/templates`**, față de executabil, adică din pachetul instalat. Rulată din folderul de build, aplicația citește `templates/` din proiect, iar calea vine de la CMake. Motivul: un pachet instalat nu are folderul proiectului.
- **Un fișier `.db` per șablon** (Faza 4). Motivul: fiecare șablon și contractele lui formează un pachet independent. Ștergerea sau copierea unui șablon înseamnă operația pe un singur fișier.
- **Salvarea rescrie tot șablonul, într-o singură tranzacție** (Faza 4). Motivul: varianta simplă și sigură. Dacă o scriere eșuează, tranzacția se anulează și fișierul rămâne cum era.
- **Valorile merg în SQL prin parametri legați** (`bindValue`), nu sunt lipite în text. Motivul: ghilimelele din text, de exemplu apostroful din „domnul", nu strică interogarea, iar injecția SQL nu este posibilă.
- **Backup automat la fiecare salvare reușită**, cu cinci versiuni per fișier (Faza 4). Motivul: plasa de siguranță pentru greșeli, de exemplu ștergerea unui fișier.
- **Backup-urile stau în folderul de date**, nu lângă fișierele utilizatorului. Motivul: folderul de lucru rămâne curat, iar backup-urile nu depind de el.
- **Restaurarea nu suprascrie niciun fișier.** Dacă locul inițial e ocupat, aplicația cere alt nume. Motivul: o restaurare nu poate șterge un fișier existent.
- **Salvarea peste un fișier existent face întâi backup.** Dacă backup-ul eșuează, salvarea se oprește. „Șablon nou" refuză un nume de fișier care există deja.
- **Save după ce fișierul a fost șters din afara aplicației îl creează din nou.** Motivul: Save nu scrie într-un fișier care nu mai există și nu raportează un succes care nu s-a întâmplat.
- **Ștergerea backup-ului este definitivă.** Cere confirmare, șterge toate versiunile fișierului și nu atinge fișierul original. Opțiunea a fost cerută explicit, dar fișierul de lucru nu se șterge niciodată din meniul de backup.
- **Storage în `src/core/`**, nu într-un folder separat. Motivul: structura de foldere din Faza 0 are doar `core` și `ui`. Dacă stratul Storage crește mult, îl mutăm ulterior.
- **Contractul se transformă întâi în HTML, apoi în PDF** (Faza 5). Motivul: HTML-ul se poate testa fără să scrii PDF, iar scrierea în PDF stă într-un singur loc, `PdfExporter`.
- **Justificarea paragrafelor se face cu atributul `align="justify"`**, nu cu CSS. Motivul: Qt nu aplică `text-align: justify` din CSS. Marginea de 25 mm se obține cu 5 mm în `QPrinter`, pentru că `QTextDocument::print()` adaugă singur aproximativ 20 mm.
- **Colorarea variabilelor nu marchează șablonul ca modificat** (Faza 5). Motivul: colorarea e aspect, nu conținut.
- **Numele lungi de variabile se pot rupe după „_" în PDF** (Faza 5). Motivul: între cuvintele numelui, partea de sus umple spațiul gol de pe rândul de sus, în loc să rămână gol. Se face cu un caracter de lățime zero (U+200B), care nu se vede și nu schimbă textul din editor sau din preview.
- **Avertismentul pentru câmpurile goale apare în două locuri** (Faza 5): permanent în bara de stare și ca întrebare înainte de export. Motivul: în PDF, variabilele goale rămân ca `{{NUME}}`, iar utilizatorul trebuie să știe asta.
- **Cod în engleză, documentație în română.** Motivul: numele de clase și funcții din Qt și din documentația C++ sunt în engleză, deci codul rămâne consecvent cu ele.

### 7.1 Decizii din Faza 5

- Fiecare parte (arendator, arendaș, companie) are propriul fișier `.db`. Parcelele și actele aparțin arendatorului, iar datele părții intră în același fișier.
- Parcelele se scriu în contract la generare, din blocul `{{#PARCELE}}`. Contractul rămâne o copie, ca la clienții salvați: modificarea arendatorului după aceea nu schimbă contractele generate.
- `TABEL_PARCELE` nu este variabilă, fiindcă blocul o înlocuiește. `LISTA_ACTE` și `SUPRAFATA_TOTALA` vin din datele arendatorului. `DATA_SFARSIT` este începutul plus durata, în ani, și este doar pentru citire.
- Textul contractului nu conține titlurile clauzelor. Titlurile de capitol se scriu cu marcajul `## `.
- Câmpurile goale apar ca puncte în PDF. În editor și în previzualizare rămân `{{NUME}}`.
- PDF: pagina A4 are 20 mm de margine pe toate părțile. Paginarea e explicită, iar un titlu de capitol nu rămâne singur la baza paginii.
- Pictograma este opțională. Dacă fișierul lipsește, aplicația se construiește fără ea.
