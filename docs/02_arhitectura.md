# MagicContract: Arhitectură

## 1. Cele trei straturi

Aplicația este împărțită în trei straturi. Fiecare strat are o singură responsabilitate, iar dependențele merg într-un singur sens: de sus în jos.

```
+-----------------------------------------------+
|  UI (Qt Widgets)            folder: src/ui/   |
|  Fereastra, lista de clauze, editorul,        |
|  formularul, butoanele                        |
+-----------------------+-----------------------+
                        | apeleaza
+-----------------------v-----------------------+
|  Core (logica)              folder: src/core/ |
|  Clauze, Sablon, Contract, parsare variabile, |
|  inlocuire, export PDF                        |
+-----------------------+-----------------------+
                        | apeleaza
+-----------------------v-----------------------+
|  Storage (SQLite)           folder: src/core/ |
|  Un fisier .db per sablon                     |
+-----------------------------------------------+
```

### Ce face fiecare strat

- **UI**: afișează lucrurile și preia acțiunile utilizatorului (click, tastare). Nu conține reguli despre contracte. Nu știe cum se parsează o variabilă și nu știe cum arată tabelele din baza de date.
- **Core**: conține regulile aplicației. Citește clauzele din `templates/`, construiește șabloanele și contractele, parsează variabilele, înlocuiește valorile și exportă PDF. Nu depinde de nicio fereastră (`QWidget`, `QMainWindow`, `QDialog`). Astfel poate fi testat fără să pornească interfața.
- **Storage**: citește și scrie în SQLite, în fișierul `.db` al șablonului deschis. Nu știe ce înseamnă o variabilă. Doar păstrează și returnează date.

### Reguli de dependență

- UI poate apela Core. Core poate apela Storage.
- Core nu apelează UI.
- Storage nu apelează Core și nu apelează UI.
- Dacă o clasă din Core are nevoie de o informație din UI, informația se transmite ca parametru. Core nu o ia singur din fereastră.

## 2. Termeni și clasele lor

Numele claselor din cod sunt traducerea directă a termenilor din `01_cerinte.md`:

| Termen (documentație) | Clasă (cod)        | Ce reprezintă                                                           |
|-----------------------|--------------------|-------------------------------------------------------------------------|
| Clauză                | `Clause`           | Un text reutilizabil, citit dintr-un fișier din `templates/`             |
| Șablon                | `Template`         | Lista ordonată de clauze, cu fișierul `.db` propriu                     |
| Contract              | `Contract`         | Un document generat dintr-un șablon, cu textul și valorile lui          |
| Client salvat         | `SavedClient`      | Un set de valori reutilizabil, păstrat în fișierul `.db` al șablonului  |
| Variabilă             | (un `QString`)     | Numele dintre acolade, de exemplu `NUME_CLIENT`                         |
| Tip de contract       | `ContractType`     | Model gata făcut din bibliotecă. Intră după MVP, vezi `01_cerinte.md`   |

## 3. Structura de foldere

```
Proiect PCLP/
├── docs/                 documentația (cerințe, arhitectură, baza de date, jurnal AI)
├── src/
│   ├── core/             logica aplicației și accesul la SQLite (fără ferestre)
│   └── ui/               fereastra Qt și widget-urile
├── templates/            clauzele, un fișier per clauză
├── CMakeLists.txt        configurarea build-ului
├── .gitignore
└── README.md
```

Fișierele de cod din `src/core/` și `src/ui/` sunt perechi `.h` (declarații) și `.cpp` (implementare). Numele fișierului este numele clasei: `Template.h` și `Template.cpp`.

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

Crearea șablonului:

```
templates/ (clauze)
   |  citește textul clauzei
   v
Template (Core)        --  ordinea clauzelor, editarea textului
   |  salvează șablonul
   v
Storage (.db-ul șablonului)
```

Generarea și completarea unui contract:

```
Template (Core)
   |  copiază textul șablonului în Contract (snapshot)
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

## 7. Decizii luate

- **Trei straturi strict separate**, nu o singură fereastră cu toată logica. Motivul: Core se poate testa fără interfață, iar schimbarea unei părți nu strică celelalte.
- **Un fișier `.db` per șablon.** Motivul: fiecare șablon și contractele lui formează un pachet independent. Ștergerea sau copierea unui șablon înseamnă operația pe un singur fișier.
- **Storage în `src/core/`**, nu într-un folder separat. Motivul: structura de foldere din Faza 0 are doar `core` și `ui`. Dacă stratul Storage crește mult, îl mutăm ulterior.
- **Cod în engleză, documentație în română.** Motivul: numele de clase și funcții din Qt și din documentația C++ sunt în engleză, deci codul rămâne consecvent cu ele.
