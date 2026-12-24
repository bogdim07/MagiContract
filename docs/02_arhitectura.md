# MagicContract: Arhitectură

## 1. Cele trei straturi

Aplicația este împărțită în trei straturi. Fiecare strat are o singură responsabilitate, iar dependențele merg într-un singur sens: de sus în jos.

```
+--------------------------------------------------+
|  UI (Qt Widgets)                  src/ui/        |
|  fereastra, editor, preview, formular            |
+-------------------------+------------------------+
                          | apeleaza
+-------------------------v------------------------+
|  Core (logica)                    src/core/      |
|  TemplateEngine: variabile, inlocuire            |
|  Document: text, fisier, modificari nesalvate    |
+-------------------------+------------------------+
                          | apeleaza
+-------------------------v------------------------+
|  Storage (SQLite)                 src/core/      |
|  un fisier .db per sablon (din Faza 4)           |
+--------------------------------------------------+
```

### Ce face fiecare strat

- **UI**: afișează lucrurile și preia acțiunile utilizatorului (click, tastare). Nu conține reguli despre contracte. Nu știe cum se parsează o variabilă și nu știe cum arată tabelele din baza de date. Dialogurile de fișiere, mesajele de eroare și formularul cu câmpuri sunt în UI.
- **Core**: conține regulile aplicației. Parsează variabilele, înlocuiește valorile, citește și salvează documentele text (UTF-8), ține evidența modificărilor nesalvate. Din fazele următoare gestionează șabloanele, contractele și exportul PDF. Nu depinde de nicio fereastră (`QWidget`, `QMainWindow`, `QDialog`). Astfel poate fi testat fără să pornească interfața.
- **Storage**: citește și scrie în SQLite, în fișierul `.db` al șablonului deschis. Nu știe ce înseamnă o variabilă. Doar păstrează și returnează date. Stratul apare din Faza 4.

### Reguli de dependență

- UI poate apela Core. Core poate apela Storage.
- Core nu apelează UI.
- Storage nu apelează Core și nu apelează UI.
- Dacă o clasă din Core are nevoie de o informație din UI, informația se transmite ca parametru. Core nu o ia singur din fereastră.

## 2. Termeni și clasele lor

Numele claselor din cod sunt traducerea directă a termenilor din `01_cerinte.md`. Coloana „Faza" arată când apare clasa în cod.

| Termen (documentație) | Clasă (cod)     | Ce reprezintă                                                              | Faza |
|-----------------------|-----------------|----------------------------------------------------------------------------|------|
| Variabilă             | (un `QString`)  | Numele dintre acolade, de exemplu `NUME_CLIENT`                            | 1    |
| Detectarea variabilelor | `TemplateEngine` | Găsește variabilele `{{...}}` dintr-un text, fără duplicate, și le înlocuiește cu valori | 1, 2 |
| Document              | `Document`      | Textul din editor, fișierul asociat și dacă are modificări nesalvate       | 1    |
| Formular              | `VariablesForm` | Câte un câmp pentru fiecare variabilă; dă înapoi valorile ca dicționar     | 2    |
| Clauză                | `Clause`        | Un text reutilizabil, citit dintr-un fișier din `templates/`               | 3    |
| Șablon                | `Template`      | Lista ordonată de clauze, cu fișierul `.db` propriu                        | 3    |
| Contract              | `Contract`      | Un document generat dintr-un șablon, cu textul și valorile lui            | 3    |
| Client salvat         | `SavedClient`   | Un set de valori reutilizabil, păstrat în fișierul `.db` al șablonului     | 3    |
| Tip de contract       | `ContractType`  | Model gata făcut din bibliotecă. Intră după MVP, vezi `01_cerinte.md`      | după MVP |

## 3. Structura de foldere

```
Proiect PCLP/
├── docs/                 documentația (cerințe, arhitectură, baza de date, jurnal AI)
├── src/
│   ├── core/             logica aplicației, fără ferestre: TemplateEngine, Document
│   ├── ui/               interfața Qt: MainWindow, VariablesForm
│   └── main.cpp          punctul de intrare al aplicației
├── tests/                teste automate (Qt Test), câte un fișier tst_*.cpp per clasă
├── templates/            clauzele, un fișier per clauză (din Faza 3)
├── CMakeLists.txt        configurarea build-ului și a testelor
├── .gitignore
└── README.md
```

Fișierele de cod din `src/core/` și `src/ui/` sunt perechi `.h` (declarații) și `.cpp` (implementare). Numele fișierului este numele clasei: `Document.h` și `Document.cpp`.

Fișierele `.db` ale șabloanelor nu se află în folderul proiectului. Utilizatorul alege locul fiecărui fișier când creează un șablon nou. Git ignoră toate fișierele `.db`.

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

Fluxul din Faza 1 (deschidere, editare, detectare):

```
Fișier .txt (disc)
   |  Document.load(): citește, verifică UTF-8, normalizează rândurile
   v
Editor (UI) --textChanged--> Document.setText()   (ține minte modificările)
   |
   |  clic pe „Detectează câmpuri"
   v
TemplateEngine.extractVariables() (Core)
   |
   v
Formular (UI): un câmp per variabilă
```

Fluxul din Faza 2 (completare și preview):

```
Formular (UI): utilizatorul scrie valorile
   |
   |  clic pe „Generează preview"
   v
VariablesForm.values()  --  dicționar: NUME_CLIENT -> "Ion Popescu"
   |
   v
TemplateEngine.render(textul din editor, valorile) (Core)
   |
   v
Preview (UI): textul completat. Textul din editor rămâne neschimbat.
```

Fluxul pentru fazele următoare, la generarea și completarea unui contract:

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
Storage (.db-ul șablonului): contractul, textul lui și valorile
```

Editarea textului unui contract trece același drum: UI → `Contract` (Core) → Storage. Nu atinge `Template`.

Clienții salvați:

```
Formular (UI): alegi un client salvat
   |
   v
SavedClient (Core)     --  copiază valorile clientului în formular
   |
   v
Storage (.db-ul șablonului)
```

## 6. Convenții de cod

- Limba codului (nume de clase, funcții, variabile): **engleză**. Exemplu: `Template`, `extractVariables()`.
- Limba comentariilor și a documentației: **română**.
- Clasele au nume în `PascalCase`. Funcțiile și variabilele au nume în `camelCase`.
- Standardul C++: **C++17**.
- Tipul de text folosit în Core este `QString`. Are suport UTF-8, deci diacriticele din clauze nu se strică. Nu depinde de ferestre.
- Testele folosesc Qt Test. Rulare: `ctest --test-dir build --output-on-failure`. Testele de interfață rulează cu `QT_QPA_PLATFORM=offscreen`, fără fereastră pe ecran.

## 7. Decizii luate

- **Trei straturi strict separate**, nu o singură fereastră cu toată logica. Motivul: Core se poate testa fără interfață, iar schimbarea unei părți nu strică celelalte.
- **Fișierele text se citesc și se scriu în Core** (`Document`), nu în interfață. Motivul: logica de fișier și de modificări nesalvate trebuie testată automat.
- **Fișierele text trebuie să fie UTF-8.** Un fișier care nu este UTF-8 nu se deschide. Motivul: altfel octeții invalizi s-ar înlocui cu `�` la citire și diacriticele s-ar pierde la salvare.
- **Rândurile se normalizează la `\n`.** La citire, `\r\n` devine `\n`. La salvare se scrie `\n` pe toate sistemele. Motivul: textul din editor arată la fel indiferent de sistemul din care vine fișierul.
- **Câmp gol rămâne ca etichetă în preview.** Dacă o variabilă nu are valoare, `{{NUME_CLIENT}}` rămâne în text. Motivul: se vede imediat ce lipsește. Faza 5 adaugă avertismentul pentru câmpurile necompletate.
- **Înlocuirea se face într-o singură trecere.** Motivul: o valoare care conține `{{DATA}}` nu se înlocuiește a doua oară.
- **Deschiderea unui fișier trece prin `loadFile()`.** Funcția întreabă întâi de modificările nesalvate, apoi încarcă fișierul și golește formularul și preview-ul. Motivul: se poate testa fără dialogul de fișiere, iar întrebarea nu poate fi ocolită.
- **Un fișier `.db` per șablon.** Motivul: fiecare șablon și contractele lui formează un pachet independent. Ștergerea sau copierea unui șablon înseamnă operația pe un singur fișier.
- **Storage în `src/core/`**, nu într-un folder separat. Motivul: structura de foldere din Faza 0 are doar `core` și `ui`. Dacă stratul Storage crește mult, îl mutăm ulterior.
- **Cod în engleză, documentație în română.** Motivul: numele de clase și funcții din Qt și din documentația C++ sunt în engleză, deci codul rămâne consecvent cu ele.
