# MagicContract

MagicContract este o aplicație desktop pentru generarea și formatarea contractelor din module de clauze reutilizabile. Construiești un contract din clauze, completezi datele părților într-un formular separat, salvezi contractul local și îl exporți ca PDF.

Proiect de învățare, scris în C++ cu Qt. SQLite pentru stocare vine în fazele următoare.

## Stare

Faza 2 (`v0.2`): formularul se generează din variabilele `{{...}}` din text, iar butonul „Generează preview" arată contractul completat. Faza 1 (`v0.1`) adaugă editorul, Open și Save pentru fișiere `.txt`, detectarea variabilelor și avertizarea la modificări nesalvate.

## Cerințe

- C++17
- Qt 6 (modulele Widgets și Test)
- CMake 3.16 sau mai nou
- SQLite 3 (din Faza 4)

## Structură

```
docs/          cerințe, arhitectură, schema bazei de date, jurnal AI
src/core/      logica aplicației, fără ferestre
src/ui/        interfața Qt: fereastra, formularul
tests/         teste automate
templates/     clauzele contractelor, un fișier per clauză (din Faza 3)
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
