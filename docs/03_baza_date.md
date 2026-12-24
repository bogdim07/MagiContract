# MagicContract: Schema bazei de date (SQLite)

## 1. Cum sunt împărțite datele

- **Clauzele** sunt fișiere în `templates/`. Ele sunt biblioteca din care se construiesc șabloanele. Baza de date nu le păstrează.
- **Fiecare șablon are propriul fișier `.db`.** Fișierul conține șablonul, toate contractele generate din el, valorile completate în formulare și clienții salvați ai șablonului.

Analogie: `templates/` este un raft cu modele de cerere. Fiecare șablon este un registru separat, în care notezi șablonul, cererile completate după el și fișele clienților pe care îi folosești în acel registru.

Un fișier `.db` nu conține date despre alte șabloane. Dacă ai trei șabloane, ai trei fișiere `.db`.

## 2. Cele șase tabele dintr-un fișier `.db`

### Tabelul `Template`

Un singur rând per fișier. Este fișa șablonului.

| Coloană      | Tip     | Rol                                                |
|--------------|---------|----------------------------------------------------|
| `id`         | INTEGER | Cheie primară (în practică, mereu 1)              |
| `name`       | TEXT    | Numele șablonului, de exemplu „Contract prestări servicii" |
| `created_at` | TEXT    | Data creării, în format `AAAA-LL-ZZ HH:MM:SS`      |
| `updated_at` | TEXT    | Data ultimei modificări a șablonului               |

### Tabelul `TemplateClauses`

Un rând per clauză din șablon. Aici se păstrează ordinea clauzelor și textul lor, astfel cum a fost editat în șablon.

| Coloană       | Tip     | Rol                                                                 |
|---------------|---------|---------------------------------------------------------------------|
| `id`          | INTEGER | Cheie primară                                                       |
| `position`    | INTEGER | Poziția clauzei în șablon: 1, 2, 3...                               |
| `source_file` | TEXT    | Numele fișierului din `templates/` de unde a venit clauza, de exemplu `plata.txt`. Este informativ, nu se folosește la citire |
| `title`       | TEXT    | Titlul clauzei (prima linie din fișier). Se păstrează în bază, fiindcă fișierul din `templates/` poate să nu mai existe |
| `body`        | TEXT    | Textul clauzei în șablon. Poate fi diferit de fișierul original     |

Textul șablonului se obține prin concatenarea `body` din toate rândurile, în ordinea `position`.

### Tabelul `Contracts`

Un rând per contract generat. Conține textul contractului, care se poate edita separat de șablon.

| Coloană      | Tip     | Rol                                                                                        |
|--------------|---------|--------------------------------------------------------------------------------------------|
| `id`         | INTEGER | Cheie primară: numărul unic al contractului                                                |
| `title`      | TEXT    | Titlul contractului, de exemplu „Contract Ion Popescu", ales de utilizator                 |
| `body`       | TEXT    | Textul complet al contractului, cu variabilele încă nerezolvate (`{{NUME_CLIENT}}`). Se copiază din șablon la generare și apoi se editează independent |
| `created_at` | TEXT    | Data generării, în format `AAAA-LL-ZZ HH:MM:SS`                                            |
| `updated_at` | TEXT    | Data ultimei modificări, a textului sau a valorilor din formular                           |

Textul `body` se copiază din șablon o singură dată, la generare. După aceea, cele două texte trăiesc separat: editarea contractului nu schimbă `TemplateClauses`, iar editarea șablonului nu schimbă `Contracts`.

### Tabelul `FormValues`

Un rând per variabilă completată într-un contract.

| Coloană         | Tip     | Rol                                                       |
|-----------------|---------|-----------------------------------------------------------|
| `id`            | INTEGER | Cheie primară                                             |
| `contract_id`   | INTEGER | Cheie străină către `Contracts.id`: contractul căruia îi aparține valoarea |
| `variable_name` | TEXT    | Numele variabilei, fără acolade, de exemplu `NUME_CLIENT` |
| `value`         | TEXT    | Valoarea introdusă în formular, de exemplu `Ion Popescu`  |

### Tabelul `SavedClients`

Un rând per client salvat în șablon. Este fișa clientului, cu numele sub care apare în listă.

| Coloană      | Tip     | Rol                                                          |
|--------------|---------|--------------------------------------------------------------|
| `id`         | INTEGER | Cheie primară                                                |
| `name`       | TEXT    | Numele sub care apare clientul în listă, de exemplu „Ion Popescu SRL" |
| `created_at` | TEXT    | Data salvării, în format `AAAA-LL-ZZ HH:MM:SS`               |

### Tabelul `SavedClientValues`

Un rând per variabilă a unui client salvat. Structura este aceeași cu `FormValues`, dar aparține clientului, nu contractului.

| Coloană         | Tip     | Rol                                                          |
|-----------------|---------|--------------------------------------------------------------|
| `id`            | INTEGER | Cheie primară                                                |
| `client_id`     | INTEGER | Cheie străină către `SavedClients.id`: clientul căruia îi aparține valoarea |
| `variable_name` | TEXT    | Numele variabilei, de exemplu `ADRESA_CLIENT`                |
| `value`         | TEXT    | Valoarea salvată, de exemplu `Str. Florilor 4, București`    |

Când aleg un client într-un contract nou, valorile lui se copiază în `FormValues`. Contractul nu depinde de rândurile din `SavedClientValues` după aceea. Astfel, modificarea unui client salvat nu schimbă contractele deja generate.

## 3. Legăturile dintre tabele

```
Template (1)               un fișier .db are un singur șablon
TemplateClauses (n)        șablonul are mai multe clauze, în ordinea position
Contracts (n)              șablonul are mai multe contracte generate
Contracts (1) ----< FormValues         un contract are mai multe valori de formular
SavedClients (1) ----< SavedClientValues   un client are mai multe valori salvate
```

Simbolul `(1) ----<` înseamnă „unu la mai mulți": un rând din tabelul de sus poate avea mai mulți copii în tabelul de jos. Fiecare copil indică părintele printr-o cheie străină (`contract_id` sau `client_id`).

`TemplateClauses` și `Contracts` nu sunt legate între ele. Contractul conține deja propriul text, deci nu depinde de clauzele șablonului.

## 4. Reguli de integritate

- **O singură valoare per variabilă și contract:** o combinație `(contract_id, variable_name)` apare cel mult o dată în `FormValues`.
- **O singură valoare per variabilă și client:** o combinație `(client_id, variable_name)` apare cel mult o dată în `SavedClientValues`.
- **Nicio poziție dublată:** o valoare `position` apare cel mult o dată în `TemplateClauses`.
- **Ștergere în cascadă:** dacă ștergem un contract, se șterg automat și valorile lui din `FormValues`. Dacă ștergem un client salvat, se șterg valorile lui din `SavedClientValues`. Nu rămân rânduri orfane.
- **Chei străine active:** SQLite nu verifică implicit cheile străine. Trebuie activată explicit, la fiecare conexiune, cu `PRAGMA foreign_keys = ON`. Asta se face în Faza 4.

## 5. Decizii luate

- **Un fișier `.db` per șablon.** Motivul: fiecare șablon se copiază, se arhivează sau se șterge ca un singur fișier. Nu există un fișier comun pe care să se rupă toate șabloanele.
- **Nu există tabel `Clauses` în bază.** Clauzele sunt fișiere în `templates/`. Un tabel separat ar duplica aceleași date și ar lăsa două surse care pot ajunge diferite.
- **Contractul păstrează un `body` complet, nu o listă de clauze.** Motivul: contractul are propriul text, care se poate edita fără să atingă șablonul. Un singur `body` copiat o dată este simplu.
- **Textul din `templates/` se copiază în `TemplateClauses`.** Motivul: modificarea textului într-un șablon nu schimbă fișierul din `templates/`.
- **Clienții salvați sunt în fișierul șablonului.** Motivul: clienții sunt per șablon, conform cerinței. Dacă șablonul se copiază, și clienții lui se copiază odată cu el.
- **Valorile clientului sunt rânduri, nu coloane.** Motivul: fiecare șablon poate avea variabile diferite. Dacă adaug un câmp nou, nu trebuie să modific structura tabelului.
- **Datele sunt text (TEXT) și în format ISO.** Motivul: SQLite nu are un tip de dată strict. Formatul `AAAA-LL-ZZ` se sortează corect ca text.

## 6. Verificare de înțelegere

În 3 propoziții: `Template` ține fișa șablonului, `TemplateClauses` ține clauzele lui în ordine, iar `Contracts` împreună cu `FormValues` țin contractele generate și valorile lor. `SavedClients` și `SavedClientValues` țin clienții salvați ai șablonului. Fiecare fișier `.db` conține un singur șablon.

## 7. Fișierul unei părți (Faza 5)

Fiecare arendator, arendaș sau companie are un fișier `.db` propriu, în folderul `parti/` din folderul de date. Fișierul are patru tabele:

- `Party`: un singur rând (`id = 1`), cu `kind` (`persoana` sau `companie`), `name` (numele din listă) și `created_at`.
- `PartyValues`: câte un rând per variabilă, cu `variable_name` (cheie unică) și `value`. Numele sunt cele din șablon, de exemplu `CNP` sau `NUME_ASOCIATIE`.
- `PartyParcels`: câte un rând per parcelă, cu `position`, `tarla`, `parcela`, `suprafata` (hectare, `REAL`), `vecin_nord`, `vecin_sud`, `vecin_est` și `vecin_vest`.
- `PartyActs`: câte un rând per act, cu `position`, `tip`, `numar` și `data`.

Salvarea înlocuiește tot conținutul într-o tranzacție. Tabelele șablonului (`Template`, `TemplateClauses`, `Contracts`, `FormValues`) nu se schimbă. Clienții din `SavedClients` se mută în fișiere de părți la deschiderea șablonului, iar șablonul se salvează apoi fără ei.
