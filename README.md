# MagicContract

MagicContract este o aplicație desktop pentru generarea și formatarea contractelor din module de clauze reutilizabile. Construiești un șablon din clauze, generezi din el contracte și completezi datele părților într-un formular separat.

Proiect de învățare, scris în C++ cu Qt. Șabloanele se salvează în SQLite.

## Stare
- **Faza 4 (`v0.4`, în lucru):** șabloanele se salvează în fișiere `.db` (SQLite), meniul File cu Open recent, backup automat cu restaurare și ștergere, și închiderea cu confirmare.

- **Faza 3 (`v0.3`):** biblioteca de clauze din `templates/`, șablon din clauze, contracte cu text propriu, clienți salvați în șablon și interfață în trei panouri.
- **Faza 2 (`v0.2`):** formularul generat din variabilele `{{...}}` și preview-ul contractului completat.
- **Faza 1 (`v0.1`):** editor, Open și Save pentru fișiere `.txt`, detectarea variabilelor, avertizare la modificări nesalvate.

## Cerințe

- C++17
- Qt 6 (modulele Widgets, Sql și Test)
- CMake 3.16 sau mai nou
- SQLite 3, prin driverul SQLite din Qt

## Structură

```
docs/          cerințe, arhitectură, schema bazei de date, jurnal AI
src/core/      logica aplicației, fără ferestre
src/ui/        interfața Qt: fereastra și formularul
tests/         teste automate
templates/     clauzele: câte un fișier .txt per clauză, prima linie = titlul
```

Documentația detaliată este în folderul `docs/`:
- [Cerințe și MVP](docs/01_cerinte.md)
- [Arhitectură](docs/02_arhitectura.md)
- [Baza de date](docs/03_baza_date.md)
- [Jurnalul AI](docs/ai_log.md)

## Build pe Linux

```bash
cmake -S . -B build
cmake --build build
./build/MagicContract
```

## Teste

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

Testele de interfață rulează fără fereastră pe ecran.

## Build pe Windows

Se adaugă la finalul proiectului.

## Licență

Nedefinită încă.
