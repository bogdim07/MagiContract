# MagiContract

MagiContract este o aplicație desktop pentru generarea contractelor din clauze reutilizabile. Construiești un șablon din clauze, generezi din el contracte, completezi datele părților într-un formular și exporți contractul ca PDF.

Proiect de învățare, scris în C++17 cu Qt 6 și SQLite.

## Ce poate face

- **Biblioteca de clauze.** Fiecare clauză este un fișier `.txt` din `templates/`. Prima linie este titlul, restul este textul. Căutarea după titlu găsește clauza dorită, indiferent de majuscule și diacritice.
- **Șablon.** Adaug clauzele în ordinea dorită, le mut, le șterg sau le editez. Șablonul se salvează într-un fișier `.db` (SQLite), ales de utilizator.
- **Contracte generate.** Din șablon generez oricâte contracte. Fiecare are propriul text, care se poate edita, și propriile valori din formular.
- **Variabile.** Un text între acolade duble, de exemplu `{{NUME_ARENDATOR}}`, devine câmp în formular. În editor, variabilele sunt colorate.
- **Clienți salvați.** Valorile unei părți se salvează în șablon și se refolosesc în alte contracte.
- **Export PDF.** Contractul se scrie pe foaie A4: titlu, clauze, bloc de semnături și valorile completate. Dacă au rămas câmpuri goale, aplicația întreabă înainte de export, iar bara de stare arată câte câmpuri lipsesc.
- **Backup.** La fiecare salvare se păstrează ultimele 5 versiuni ale fișierului. Un fișier șters din greșeală se restaurează din meniul File, la Open recent, în submeniul backup.

## Capturi de ecran

Locul pentru capturi: adaugă imaginile în `docs/screenshots/` și leagă-le aici, de exemplu cu `![Fereastra principală](docs/screenshots/fereastra.png)`.

## Arhitectura

Aplicația are trei straturi. Interfața folosește logica, iar logica folosește stocarea. Nu există dependențe în sens invers.

```
+--------------------------------------------------+
|  Interfața (Qt Widgets)              src/ui/     |
|  fereastra, editorul, formularul, export PDF     |
+-------------------------+------------------------+
                          |
+-------------------------v------------------------+
|  Logica (fără ferestre)              src/core/   |
|  clauze, șablon, contracte, HTML, PDF            |
+-------------------------+------------------------+
                          |
+-------------------------v------------------------+
|  Stocare (SQLite)                    src/core/   |
|  fișierul .db, backup-uri, fișiere recente       |
+--------------------------------------------------+
```

Detalii despre clase și decizii: [docs/02_arhitectura.md](docs/02_arhitectura.md).

## Cerințe

- Linux. Build-ul pe Windows se face după versiunea 1.0.
- Compilator C++17 (g++ sau clang++) și CMake 3.16 sau mai nou.
- Qt 6 cu modulele Widgets, Sql, PrintSupport și Test (testat cu Qt 6.10.2).
- Driverul SQLite pentru Qt (`QSQLITE`).
- Pentru testele PDF: `pdftotext`, din pachetul poppler-utils. Fără el, testele care citesc textul din PDF se sar.

## Build pe Linux, pas cu pas

1. Instalează dependențele (Ubuntu sau Debian):

   ```bash
   sudo apt install build-essential cmake qt6-base-dev libqt6sql6-sqlite poppler-utils fonts-liberation fonts-dejavu-core
   ```

2. Descarcă proiectul și compilează-l:

   ```bash
   git clone git@github.com:bogdim07/MagiContract.git
   cd MagiContract
   cmake -S . -B build
   cmake --build build
   ```

3. Pornește aplicația:

   ```bash
   ./build/MagiContract
   ```

Aplicația își păstrează setările, lista fișierelor recente și backup-urile în `~/.local/share/MagiContract`. Fișierele șabloanelor (`.db`) le alegi tu când creezi un șablon.

## Teste

```bash
ctest --test-dir build --output-on-failure
```

Sunt 16 suite de test C++, cu 180 de funcții de test, plus un test care verifică instalarea (17 teste în CTest). Testele de interfață rulează fără ecran (`QT_QPA_PLATFORM=offscreen`) și își folosesc fișiere temporare, deci nu ating datele reale.

## Scrierea clauzelor

Fiecare fișier `.txt` din `templates/` este o clauză. Prima linie este titlul din bibliotecă, iar restul este textul. Textul poate folosi:

- `{{NUME}}`: o variabilă. Dacă nu are valoare, în PDF apare ca linie de puncte, ca să fie scrisă de mână.
- `## Titlu`: titlu de capitol, îngroșat, aliniat la stânga.
- `- text`: element cu literă, a), b), c). Literele pornesc de la a) după orice alt rând.
- `# text`: element numerotat, 1., 2., 3. Numerele pornesc de la 1 după orice alt rând.
- `| A | B |`: rând de tabel, de exemplu pentru semnături.
- `**text**`: text îngroșat.
- `{{#PARCELE}}` și `{{/PARCELE}}`: blocul dintre ele se repetă pentru fiecare parcelă a arendatorului. Cele două marcaje stau pe rânduri separate.
- Un rând gol face spațiu.

## Părți, instalare și pictogramă

Fiecare arendator, arendaș sau companie are propriul fișier `.db`, în folderul de date al aplicației (`~/.local/share/MagiContract/parti`). Acolo sunt datele părții, parcelele și actele. Un contract nou ia părțile alese și copiază datele lor în contract.

Instalare completă: `scripts/instaleaza.sh`. Scriptul verifică dependențele (le instalează cu sudo dacă lipsesc), construiește aplicația, rulează testele și instalează în `~/.local`. Cu `--prefix DIR` alegi alt folder. La prima instalare sub noul nume, datele din `~/.local/share/MagicContract` se copiază în `~/.local/share/MagiContract`, iar folderul vechi rămâne neatins. Instalare manuală: `cmake --install build --prefix ~/.local`. Instalarea pune executabilul, lansatorul din meniu și pictograma. Pictograma este fișierul `resources/icons/magicontract.png` (PNG, de cel puțin 256 × 256 px). Dacă îl adaugi după configurare, rulează din nou `cmake -S . -B build`.

## Limbă

Interfața este în română. Meniul File are încă etichete în engleză (New, Open, Save As, Import clause, Export selection). Limba interfeței se revede la final.

## Build pe Windows

Urmează după versiunea 1.0.

## Structură

```
docs/          cerințe, arhitectură, schema bazei de date, jurnal AI
src/core/      logica aplicației, fără ferestre
src/ui/        interfața Qt: fereastra, editorul, formularul
tests/         teste automate (Qt Test)
templates/     clauzele: câte un fișier .txt per clauză
```

## Documentație

- [Cerințe și MVP](docs/01_cerinte.md)
- [Arhitectură](docs/02_arhitectura.md)
- [Baza de date](docs/03_baza_date.md)
- [Jurnalul AI](docs/ai_log.md)

## Versiuni

- **v1.0**: modelul contractului de arendare, arendatori și arendași salvați cu datele lor, parcele și acte pe arendator, PDF pe A4 cu margini de 20 mm, marcaje în clauze, data de sfârșit calculată, executabil instalabil cu `scripts/instaleaza.sh`.
- **v0.4**: șabloane în fișiere SQLite, Open recent, backup automat cu restaurare și ștergere, închidere cu confirmare.
- **v0.3**: biblioteca de clauze, contracte cu text propriu, clienți salvați, interfață în trei panouri.
- **v0.2**: formularul generat din variabile și preview-ul contractului.
- **v0.1**: editor, Open și Save pentru fișiere `.txt`, detectarea variabilelor.

## Licență

Nedefinită încă.
