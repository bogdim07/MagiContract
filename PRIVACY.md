# Politică de confidențialitate / Privacy Policy — MagiContract

*Ultima actualizare / Last updated: 2026-04*

---

## Română

**MagiContract** este o aplicație desktop offline pentru redactarea, gestionarea și exportul contractelor. Confidențialitatea datelor dumneavoastră este un principiu fundamental al aplicației.

### 1. Date colectate
**MagiContract NU colectează, NU transmite, NU stochează în cloud și NU partajează cu terți date cu caracter personal, telemetrie, statistici de utilizare sau conținutul contractelor dumneavoastră.**

### 2. Stocare locală
Toate datele introduse în aplicație — inclusiv șabloanele `.db`, contractele, părțile (CNP, CUI, adrese, IBAN etc.), vehiculele, setările și copiile de backup — sunt salvate **exclusiv local**, pe dispozitivul dumneavoastră, în folderul de date al utilizatorului (`%APPDATA%\MagiContract` pe Windows, virtualizat în containerul local al aplicației pentru versiunea Microsoft Store, sau `~/.local/share/MagiContract` pe Linux) și în locațiile alese manual de dumneavoastră la salvare/export.

### 3. Conexiune la internet (opțională — Curs oficial BNR)
Aplicația funcționează integral offline. Singura cerere de rețea inițiată vreodată de aplicație este **strict la acțiunea explicită a utilizatorului** (apăsarea butonului „Preia curs BNR” / „Curs BNR”) pentru a descărca fișierul public XML al cursului oficial publicat de Banca Națională a României (`https://curs.bnr.ro/nbrfxrates.xml`):
- cererea este una simplă `GET`, fără cookie-uri, fără identificatori de utilizator și fără date personale;
- răspunsul XML este procesat strict în memorie și nu scrie fișiere temporare pe disc.

### 4. Export și ștergere date
Dumneavoastră aveți control complet asupra tuturor datelor locale. Le puteți exporta oricând prin butonul *Exportă backup...* sau le puteți șterge complet prin dezinstalarea aplicației (sau ștergerea folderului local de date).

### 5. Contact
Pentru întrebări privind confidențialitatea sau suport tehnic:  
**Email:** `bogdan.mialtu@stud.acs.upb.ro`  
**Proiect:** https://github.com/bogdim07/MagiContract

---

## English

**MagiContract** is an offline desktop application for drafting, managing, and exporting contracts. Protecting your privacy is a core design principle of the application.

### 1. Data Collection
**MagiContract does NOT collect, transmit, store in the cloud, or share with third parties any personal data, telemetry, analytics, usage diagnostics, or contract contents.**

### 2. Local Storage
All information entered into the application — including `.db` templates, contracts, party records, vehicle records, settings, and backups — is stored **exclusively locally** on your device, inside the user application data folder (`%APPDATA%\MagiContract` on Windows, isolated within the local package data folder for Microsoft Store installations, or `~/.local/share/MagiContract` on Linux) and in folders you explicitly select for saving or exporting documents.

### 3. Optional Network Access (NBR / BNR Official Exchange Rate)
The application operates fully offline. The only network request the application can ever perform is triggered **strictly by explicit user action** (clicking the "Fetch BNR rate" button) to retrieve the public official exchange rate XML published by the National Bank of Romania (`https://curs.bnr.ro/nbrfxrates.xml`):
- it is a standard read-only `GET` request containing no user identifiers, no cookies, and no personal data;
- the XML response is parsed strictly in memory without creating temporary files on disk.

### 4. Data Export and Deletion
You retain full ownership and control over all local data. You may export your data at any time via *Export backup...* or permanently delete it by uninstalling the application (or removing the local data directory).

### 5. Contact
For privacy questions or support inquiries:  
**Email:** `bogdan.mialtu@stud.acs.upb.ro`  
**Project:** https://github.com/bogdim07/MagiContract
