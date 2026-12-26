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

## Instalare

Pentru folosire nu e nevoie de compilare. Pachetele se află la secțiunea Releases de pe GitHub.

- **Windows 11:** rulează `MagiContract-<versiune>-win64.exe`. Instalatorul pune aplicația în `C:\Program Files\MagiContract`, adaugă scurtături în meniul Start și se poate dezinstala din Setări. Instalarea cere drepturi de administrator.
- **Ubuntu sau Debian:** instalează pachetul cu `sudo apt install ./magicontract_<versiune>_amd64.deb`. Apt aduce bibliotecile Qt necesare. Pachetul pune lansatorul în meniu și pictograma.

Aplicația își păstrează setările, lista fișierelor recente și backup-urile în:

- Ubuntu și Debian: `~/.local/share/MagiContract`
- Windows: `%APPDATA%\MagiContract`

Fișierele șabloanelor (`.db`) le alegi tu când creezi un șablon. Dezinstalarea nu șterge aceste foldere.

## Build pe Linux (Ubuntu și Debian)

Cerințe: g++ sau clang++, CMake 3.22 sau mai nou (comanda `ctest --test-dir` cere 3.20), Qt 6 cu modulele Widgets, Sql, PrintSupport și Test (testat cu Qt 6.10.2), driverul SQLite pentru Qt și `pdftotext` din poppler-utils, pentru testele PDF.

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

Testat pe Ubuntu 26.04, cu Qt 6.10.2. Ubuntu 24.04 are Qt 6.4, iar configurarea eșuează cu el. Pachetul `.deb` cere Qt 6.10.2 sau mai nou.

Pentru pachetul `.deb`, rulează `scripts/creeaza-deb.sh`. Pachetul ajunge în `build/deb/`. Pentru instalare în `~/.local`, fără pachet, rulează `scripts/instaleaza.sh`.

## Build pe Windows 11

Compilarea pe Windows folosește MSYS2 (UCRT64), cu compilatorul GCC, Qt 6, CMake, Ninja și Poppler. Visual Studio nu e necesar.

1. Instalează MSYS2 de pe [msys2.org](https://www.msys2.org), în folderul implicit `C:\msys64`.
2. Deschide „MSYS2 UCRT64” din meniul Start și rulează:

   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-tools mingw-w64-ucrt-x86_64-poppler mingw-w64-ucrt-x86_64-nsis
   ```

   Dacă `pacman -Syu` cere să închizi terminalul, deschide-l din nou și rulează a doua comandă încă o dată.

3. Din PowerShell, în folderul proiectului, rulează:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\creeaza-installer.ps1
   ```

   Scriptul construiește aplicația, rulează testele și creează `MagiContract-<versiune>-win64.exe` în `%LOCALAPPDATA%\MagiContract-build`. Folderul de build stă în afara OneDrive, ca OneDrive să nu sincronizeze fișierele de compilare.

Testele rulează din PowerShell cu `& "C:\msys64\ucrt64\bin\ctest.exe" --test-dir "$env:LOCALAPPDATA\MagiContract-build" --output-on-failure`. CMake adaugă singur în PATH folderul Qt din MSYS2, deci nu trebuie să deschizi terminalul MSYS2 pentru teste.

## Teste

```bash
ctest --test-dir build --output-on-failure
```

Sunt 16 suite de test C++, cu 180 de funcții de test, plus un test care verifică instalarea (17 teste în CTest). Testele de interfață rulează fără ecran (`QT_QPA_PLATFORM=offscreen`) și își folosesc fișiere temporare, deci nu ating datele reale. Testele care citesc textul din PDF folosesc `pdftotext` și se sar dacă nu e instalat. Pe Windows, testul care șterge un fișier deschis de aplicație se sare, fiindcă Windows nu șterge un fișier SQLite deschis.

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

## Părți, clauze instalate și pictogramă

Fiecare arendator, arendaș sau companie are propriul fișier `.db`, în folderul de date al aplicației (`~/.local/share/MagiContract/parti` pe Linux, `%APPDATA%\MagiContract\parti` pe Windows). Acolo sunt datele părții, parcelele și actele. Un contract nou ia părțile alese și copiază datele lor în contract.

Clauzele instalate stau în `share/MagiContract/templates`, față de executabil. La pachetul `.deb` este `/usr/share/MagiContract/templates`, după `scripts/instaleaza.sh` este `~/.local/share/MagiContract/templates`, iar pe Windows este în folderul de instalare. Când rulezi din folderul de build, aplicația citește `templates/` din proiect.

Pictograma aplicației pe Linux este `resources/icons/magicontract.png` (PNG, de cel puțin 256 × 256 px). Pe Windows, executabilul și instalatorul folosesc `resources/icons/magicontract.ico`, cu cadre de 16, 32, 48 și 256 px, făcut din același PNG. Dacă adaugi PNG-ul după configurare, rulează din nou `cmake -S . -B build`.

## Limbă

Interfața este în română. Meniul File are încă etichete în engleză (New, Open, Save As, Import clause, Export selection). Limba interfeței se revede la final.

## Structură

```
docs/          cerințe, arhitectură, schema bazei de date, jurnal AI
packaging/     lansatorul pentru Linux (magicontract.desktop)
resources/     pictograma: PNG pentru fereastră, ICO și fișierul .rc pentru executabilul Windows
scripts/       instalare și pachete: instaleaza.sh, creeaza-deb.sh, creeaza-installer.ps1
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

- **v1.1**: aplicația rulează pe Windows 11, cu instalator `.exe`. Pe Ubuntu și Debian există pachet `.deb`. Clauzele se instalează împreună cu aplicația. Numele de parte rezervate de Windows (de exemplu „Nul”) primesc prefixul `parte_`.
- **v1.0**: modelul contractului de arendare, arendatori și arendași salvați cu datele lor, parcele și acte pe arendator, PDF pe A4 cu margini de 20 mm, marcaje în clauze, data de sfârșit calculată, executabil instalabil cu `scripts/instaleaza.sh`.
- **v0.4**: șabloane în fișiere SQLite, Open recent, backup automat cu restaurare și ștergere, închidere cu confirmare.
- **v0.3**: biblioteca de clauze, contracte cu text propriu, clienți salvați, interfață în trei panouri.
- **v0.2**: formularul generat din variabile și preview-ul contractului.
- **v0.1**: editor, Open și Save pentru fișiere `.txt`, detectarea variabilelor.

## Licență

Nedefinită încă.
