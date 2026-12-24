# MagicContract

MagicContract este o aplicație desktop pentru generarea și formatarea contractelor din module de clauze reutilizabile. Construiești un contract din clauze, completezi datele părților într-un formular separat, salvezi contractul local și îl exporți ca PDF.

Proiect de învățare, scris în C++ cu Qt, cu SQLite pentru stocare.

## Stare

Faza 0 (fundație, documentație, structură). Codul aplicației începe în Faza 1.

## Cerințe

- C++17
- Qt 6 (Qt Widgets)
- SQLite 3
- CMake 3.16 sau mai nou

## Structură

```
docs/          cerințe, arhitectură, schema bazei de date, jurnal AI
src/core/      logica aplicației și accesul la SQLite (fără ferestre)
src/ui/        fereastra Qt și widget-urile
templates/     clauzele contractelor, un fișier per clauză
```

Documentația detaliată este în folderul `docs/`:
- [Cerințe și MVP](docs/01_cerinte.md)
- [Arhitectură](docs/02_arhitectura.md)
- [Baza de date](docs/03_baza_date.md)
- [Jurnalul AI](docs/ai_log.md)

## Build

Instrucțiunile de compilare se adaugă după Faza 1, când există `CMakeLists.txt`.

## Licență

Nedefinită încă.
