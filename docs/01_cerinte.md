# MagicContract: Cerințe și definirea MVP-ului

## 1. Scopul aplicației

MagicContract creează contracte din clauze reutilizabile. Construiești un **șablon** din clauze. Din același șablon poți genera mai multe **contracte**, fiecare completat cu alte date (client, preț, dată etc.).

Aplicația este un proiect de învățare. Studentul este arhitectul și reviewer-ul proiectului, iar codul este scris și verificat pas cu pas.

## 2. Termeni

Acești termeni se folosesc cu același sens în tot proiectul, în documentație și în cod.

- **Clauză**: un text reutilizabil. Fiecare clauză este un fișier separat în `templates/`. Toate clauzele din `templates/` formează biblioteca de clauze.
- **Șablon**: un contract de bază, construit din clauze, în ordinea aleasă. Fiecare șablon are propriul fișier de bază de date (`.db`). Textul clauzelor din șablon este o copie. Modificarea lui nu schimbă fișierele din `templates/`.
- **Variabilă**: un loc gol în text, scris ca `{{NUME_VARIABILA}}`, de exemplu `{{NUME_CLIENT}}`.
- **Contract**: un document generat dintr-un șablon. Are propriul text, copiat din șablon la generare, și valorile completate pentru variabile. Textul contractului se editează separat: modificarea lui nu schimbă șablonul, iar modificarea șablonului nu schimbă contractul.
- **Formular**: câmpurile în care completezi valorile variabilelor pentru un contract.
- **Client salvat**: un set de valori (nume, adresă, CUI etc.) salvat într-un șablon, ca să nu le scrii de fiecare dată. Lista de clienți salvați este proprie fiecărui șablon.
- **Tip de contract**: un model gata făcut din bibliotecă, construit din clauze. Intră în aplicație după MVP (vezi secțiunea 6).

Analogie: șablonul este modelul de cerere tipărit. Contractul este cererea completată pentru o persoană anume. Clientul salvat este fișa unei persoane, pe care o copiezi în cerere.

## 3. Utilizatorul țintă

Un utilizator care redactează contracte tip (de exemplu, de prestări servicii). Vrea să refolosească clauzele și șabloanele de la un contract la altul și să genereze mai multe contracte din același model.

## 4. MVP (Minimum Viable Product)

MVP-ul este versiunea minimă care funcționează cap-coadă. Dacă una dintre funcțiile de mai jos lipsește, aplicația nu este considerată gata.

### 4.1. Biblioteca de clauze
- Clauzele sunt fișiere `.txt` în `templates/`, câte un fișier per clauză. Prima linie este titlul clauzei, restul este textul ei.
- Aplicația afișează lista clauzelor disponibile.

### 4.2. Șabloane
- Creez un șablon nou din una sau mai multe clauze din bibliotecă.
- Pot adăuga, șterge, muta sus sau muta jos clauzele din șablon.
- Pot edita textul clauzelor din șablon. Modificarea nu schimbă fișierele din `templates/`.
- Pot deschide un fișier `.txt`, care devine o clauză nouă în șablon. Pot salva clauza sau contractul selectat într-un fișier `.txt`.
- La crearea unui șablon nou, aleg locul fișierului `.db`. Fiecare șablon are propriul fișier.
- Aplicația ține o listă cu ultimele cinci șabloane deschise, ca să le pot redeschide din meniul File.

### 4.3. Variabile și formular
- Aplicația detectează automat variabilele din șablon.
- Fiecare variabilă apare o singură dată în formular, chiar dacă apare de mai multe ori în text.

### 4.4. Contracte generate
- Din șablon generez un contract nou. Textul șablonului se copiază în contract, iar formularul se completează cu valorile mele.
- Dintr-un șablon pot genera oricâte contracte.
- Pot edita textul unui contract generat. Modificarea nu schimbă șablonul și nu schimbă celelalte contracte.
- Modificarea șablonului după generare nu schimbă contractele deja generate.
- Pot deschide un contract generat oricând și pot completa sau modifica valorile din formular.

### 4.5. Clienți salvați (per șablon)
- Pot salva un client cu valorile lui, de exemplu `NUME_CLIENT`, `ADRESA_CLIENT`, `CUI_CLIENT`.
- Clienții salvați sunt proprii fiecărui șablon. Clienții unui șablon nu apar în alt șablon.
- Într-un contract nou aleg un client salvat, iar câmpurile formularului se completează automat. Pot modifica valorile după aceea.
- Modificarea unui client salvat nu schimbă contractele deja generate.

### 4.6. Salvare
- Șablonul, textul contractelor generate, valorile din formulare și clienții salvați se salvează în fișierul `.db` al șablonului.
- Când redeschid șablonul, văd toate contractele generate din el, cu textul și valorile lor, și clienții salvați.
- Pot salva șablonul într-un alt fișier („Salvează ca").
- Când salvez, aplicația face automat un backup al fișierului. Păstrează ultimele 5 versiuni ale fiecărui fișier, în folderul de date al aplicației, nu lângă fișierele mele.
- Dacă salvez peste un fișier care există deja, conținutul lui vechi se pune întâi în backup. Dacă backup-ul nu reușește, salvarea se oprește.
- Dacă șterg din greșeală un fișier de șablon, îl pot restaura din meniul File, la „Open recent", în submeniul „backup". Acolo apar ultimele 5 fișiere șterse care au backup. Restaurarea nu suprascrie niciun fișier: dacă locul inițial e ocupat, aplicația cere alt nume.
- În același submeniu „backup", la „Șterge backup", pot șterge definitiv toate versiunile unui fișier, după confirmare. Fișierul original nu se atinge.
- La închiderea ferestrei sau la deschiderea altui șablon, cu modificări nesalvate, aplicația întreabă: „Salvează", „Nu salva" sau „Anulează".

### 4.7. Export PDF
- Fiecare contract generat se exportă ca PDF. În PDF, variabilele sunt înlocuite cu valorile din formular.
- Exportul HTML nu face parte din MVP.

## 5. Ce nu face MVP-ul (idei pentru după MVP)

- Biblioteca de tipuri de contracte gata făcute (secțiunea 6).
- Versionarea șabloanelor și a contractelor (istoric de modificări).
- Mai multe limbi și formate de dată sau monedă localizate.
- Semnătură electronică.
- Editor WYSIWYG complet (text cu formatare vizuală, de tip Word).
- Mai mulți utilizatori și sincronizare între calculatoare.
- Import de contracte existente din Word sau PDF.
- Teme vizuale personalizabile pentru export.

## 6. Biblioteca de tipuri de contracte (după MVP)

Biblioteca conține tipuri de contracte gata făcute, de exemplu „Prestări servicii" sau „Închiriere spațiu". Fiecare tip este construit din module, adică din clauze, și are variabile deja puse.

Reguli propuse:
- **Tipurile din bibliotecă sunt doar de citire.** Nu se modifică direct.
- **Folosirea unui tip înseamnă o copie.** Copia devine șablonul meu, cu propriul fișier `.db`.
- **Modulele se pot adăuga și scoate în copie.** Pot pune în șablon o clauză din bibliotecă sau pot scoate o clauză care nu îmi trebuie. Tipul original rămâne neschimbat.
- **Textele sunt un punct de plecare, nu consultanță juridică.** Textele se scriu pe baza legislației române, dar înainte de utilizarea reală trebuie verificate de un jurist sau de un avocat.

Primul tip din bibliotecă este **contractul de arendare**. Acesta este motivul principal pentru care se construiește aplicația. Arendarea are reguli în Codul civil și, pentru terenuri agricole, în Legea 16/1994. Textul trebuie verificat de un jurist înainte de folosire.

Lista de tipuri pentru început:
- Arendare (contract de arendare)
- Prestări servicii
- Prestări servicii IT și dezvoltare software
- Vânzare-cumpărare bunuri mobile
- Închiriere spațiu (locațiune)
- Comodat
- Colaborare sau parteneriat
- Confidențialitate (NDA)
- Mandat
- Sponsorizare
- Antrepriză (lucrări)

Contractul individual de muncă are reguli speciale în Codul muncii. Nu îl includ în primul val fără o verificare separată.

Propun ca biblioteca să fie o fază nouă, după `v1.0`, ca `v1.0` să rămână un MVP funcțional.

## 7. Cerințe nefuncționale

- Aplicația rulează pe Linux (sistemul de dezvoltare) și pe Windows, dacă se face build-ul.
- Datele rămân locale. Aplicația nu trimite nimic pe internet.
- Fișierele `.db` nu intră în Git. Codul sursă și documentația intră.

## 8. Criterii de acceptare pentru MVP

MVP-ul este gata când se poate face cap-coadă următorul scenariu:

1. Pornesc aplicația și văd biblioteca de clauze din `templates/`.
2. Creez un șablon din cel puțin 3 clauze, care conține variabila `{{NUME_CLIENT}}`. Aleg locul fișierului `.db`.
3. Salvez clientul „Ion Popescu" în șablon.
4. Generez un contract din șablon, aleg clientul salvat și salvez. Câmpul `NUME_CLIENT` apare completat.
5. Generez un al doilea contract din același șablon, cu alte valori.
6. Modific textul celui de-al doilea contract. Șablonul și primul contract rămân neschimbate.
7. Închid aplicația, redeschid șablonul din lista recentă și văd ambele contracte, cu textul și valorile lor, plus clientul salvat.
8. Modific un text din șablon. Cele două contracte generate rămân neschimbate.
9. Exportez un contract ca PDF. În fișier, valorile apar în locul variabilelor, iar textul editat apare așa cum l-am lăsat.

## 9. Decizii luate

- Clauzele sunt câte un fișier per clauză, în `templates/`.
- Fiecare șablon are propriul fișier `.db`, ales de utilizator.
- Un contract generat are propriul text, copiat din șablon la generare. Textul se poate edita separat de șablon.
- Formularul unui contract se poate completa și modifica oricând.
- Clienții salvați sunt per șablon.
- Exportul final este PDF, obligatoriu în MVP.
- Biblioteca de tipuri de contracte intră după MVP, ca fază separată.
- Clienții salvați intră în MVP.
- Primul tip din bibliotecă este contractul de arendare.

## 10. Întrebări deschise

Nu sunt întrebări deschise în acest moment.
