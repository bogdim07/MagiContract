# MagiContract

[![Snap Store](https://img.shields.io/badge/Ubuntu%20App%20Center%20%2F%20Snap%20Store-Disponibil%20(v2.0.1)-E95420?logo=ubuntu&logoColor=white)](https://snapcraft.io/magicontract)
[![Microsoft Store](https://img.shields.io/badge/Microsoft%20Store%20(Windows%2011)-Disponibil%20(v2.0.1)-0078D4?logo=windows&logoColor=white)](https://apps.microsoft.com/detail/9nxhm5t0f4q2)
[![GitHub Release](https://img.shields.io/badge/GitHub%20Releases-v2.0.1%20(.exe%20%2B%20.deb)-2EA44F?logo=github&logoColor=white)](https://github.com/bogdim07/MagiContract/releases/tag/v2.0.1)
[![License](https://img.shields.io/badge/Licen%C8%9B%C4%83-Proprietary%20(EULA)-555555)](LICENSE)

**MagiContract** este o aplicație desktop offline (**Ubuntu & Windows 11**) pentru redactarea, gestionarea și exportul contractelor în format **PDF A4**, **Word (`.docx`)**, **CSV (Excel)** și **Tipărire directă** — cu 7 tipuri complete și independente de contracte.

> Acest repository public găzduiește prezentarea oficială, [Politica de confidențialitate](PRIVACY.md), licențele ([EULA](LICENSE) & [LGPLv3](THIRD_PARTY_LICENSES.txt)), secțiunea de [Issues / Feedback](https://github.com/bogdim07/MagiContract/issues) și [pachetele oficiale precompilate (Releases)](https://github.com/bogdim07/MagiContract/releases/latest).

<p>
  <a href="https://snapcraft.io/magicontract"><img src="https://snapcraft.io/en/dark/install.svg" height="48" alt="Descarcă din Snap Store" /></a>
  &nbsp;
  <a href="https://apps.microsoft.com/detail/9nxhm5t0f4q2"><img src="https://get.microsoft.com/images/en-us%20dark.svg" height="48" alt="Descarcă din Microsoft Store" /></a>
</p>

---

## Ce poate face

- **7 tipuri complete și independente de contracte** (fiecare cu bază SQLite locală, taburi dedicate și previzualizare live A4):
  1. **Contract de arendare** (art. 1836–1850 Cod civil): bibliotecă de clauze reutilizabile (10 standard + 6 opționale, inclusiv **Taxare inversă** art. 331 CF), șabloane modulare `.db`, **Modul Maraton** (arendaș fixat sus, auto-rând parcele/acte, mod fizic cu spații punctate), **Mod simplificat**, generator **Act adițional**, arendatori/arendași salvați și avertizare expirare ≤12 luni.
  2. **Contract de vânzare-cumpărare auto (Model 2026 ITL 054)**: formular fiscal pe 1 pagină A4, set complet **5 exemplare** (1 Original + 4 Copii) în PDF/DOCX/Tipărire, preț automat în litere, **Proces-verbal de predare-primire auto**, catalog **4. Vehicule** și export în lot.
  3. **Contract de închiriere (locațiune — art. 1777–1835 Cod civil)** + **Anexa nr. 1** (PV predare-primire, contoare și inventar).
  4. **Contract de vânzare-cumpărare imobiliar & Antecontract** (art. 1650–1762 Cod civil, inclusiv TVA cu **taxare inversă B2B** art. 331 alin. (2) lit. g) CF) + **Anexa nr. 1**.
  5. **Contract de colaborare** (Cod civil — art. 1166, 1851 ș.u., opțiuni TVA și **taxare inversă internă / UE**) + **Anexa nr. 1** (PV livrabile).
  6. **Contract de prestări servicii** (art. 1851–1873 Cod civil, calcul automat TVA `21% / 11% / 19% / 9% / 0%` și **Taxare inversă** art. 331 CF / art. 278(2) UE) + **Anexa nr. 1** (Deviz & PV recepție).
  7. **Contract individual de muncă — CIM** (Ordinul MMSS nr. 2171/2022 + Codul muncii, secțiunile A–P, REVISAL, COR) + **Anexa nr. 1 (Fișa postului)**.
- **Constructor modular de clauze**: în Închiriere, Imobiliar, Colaborare, Prestări servicii și CIM poți bifa/debifa articolele standard, reordona (`↑ Sus` / `↓ Jos`), insera clauze opționale, adăuga clauze proprii sau importa `.txt` (UTF-8).
- **Bară de statistici live**: sinteză globală pe *Tipuri contracte* și bară dedicată în fiecare listă de contracte (total, valori cumulate, expirări).
- **Curs oficial BNR (opțional)**: preluat dintr-un click strict în memorie (fără fișiere temporare) sau introdus manual, complet offline.
- **Validare discretă & protecție date**: verificare non-blocantă pentru CNP, CUI, VIN, nr. înmatriculare și date; protecție modificări nesalvate (`dirty state`).
- **Export complet**: **PDF** A4 (text negru forțat pe foaie albă și în Dark Mode), **Word (`.docx`)**, **Tipărire directă** (cu Duplex), **CSV** compatibil Excel (UTF-8 cu BOM) și **Export / Tipărire în lot**.
- **Backup automat și backup manual complet**: ultimele 5 versiuni per șablon `.db`, plus *Exportă backup...* / *Importă backup...* pentru migrarea tuturor celor 7 baze de date, părților și șabloanelor.
- **Interfață modernă**: Dark Mode nativ Qt 6 (interfață și pagină separat), bilingv **Română / English**, tutorial interactiv pas cu pas (12 pași), **Ghid complet** și **Despre și contact** cu vizualizator EULA / LGPLv3.

---

## Capturi de ecran

![Tipuri de contracte și statistici live](docs/screenshots/01-tipuri-contracte.png)

| Contract de arendare (Modul Maraton) | Contract auto (Model 2026 ITL 054 — 5 ex.) |
| :---: | :---: |
| ![Contract de arendare — Modul Maraton](docs/screenshots/02-arendare-maraton.png) | ![Contract auto ITL 054](docs/screenshots/03-auto-itl054.png) |

| Contract de închiriere + Anexa 1 | Contract imobiliar & Antecontract + Anexa 1 |
| :---: | :---: |
| ![Contract de închiriere](docs/screenshots/04-inchiriere.png) | ![Contract imobiliar și Antecontract](docs/screenshots/05-imobiliar.png) |

| Contract de colaborare + Anexa 1 | Contract de prestări servicii + Anexa 1 |
| :---: | :---: |
| ![Contract de colaborare](docs/screenshots/06-colaborare.png) | ![Contract de prestări servicii](docs/screenshots/07-prestari-servicii.png) |

| Contract individual de muncă (CIM) + Fișa postului |
| :---: |
| ![Contract individual de muncă CIM](docs/screenshots/08-cim-munca.png) |

---

## Instalare

### Ubuntu și alte distribuții Linux (recomandat — disponibil acum)

- **Ubuntu App Center / Snap Store:** caută **`MagiContract`** direct în **Ubuntu App Center**, deschide [pagina oficială Snap Store](https://snapcraft.io/magicontract) sau rulează în terminal:
  ```bash
  sudo snap install magicontract
  ```
  Funcționează pe **Ubuntu 22.04, 24.04, 26.04** și orice distribuție Linux cu `snapd`, cu actualizări automate incluse.
- **Alternativă manuală (`.deb` pentru Ubuntu 26.04+):** descarcă `magicontract_<versiune>_amd64.deb` din [GitHub Releases](https://github.com/bogdim07/MagiContract/releases/latest) și instalează cu `sudo apt install ./magicontract_<versiune>_amd64.deb`.

### Windows 11 (disponibil acum)

- **Microsoft Store (recomandat — disponibil acum):** caută **`MagiContract`** direct în **Microsoft Store**, deschide [pagina oficială Microsoft Store](https://apps.microsoft.com/detail/9nxhm5t0f4q2) sau rulează în terminal:
  ```powershell
  winget install 9NXHM5T0F4Q2
  ```
  Pachet certificat și semnat oficial de Microsoft Store (fără avertisment SmartScreen), cu actualizări automate incluse.
- **Alternativă manuală (instalator `.exe`):** descarcă `MagiContract-2.0.1-win64-setup.exe` din [GitHub Releases](https://github.com/bogdim07/MagiContract/releases/latest) și rulează-l.
  - Instalează per-user în `%LOCALAPPDATA%\Programs\MagiContract` (fără drepturi de administrator), adaugă scurtături pe Desktop și în meniul Start și detectează automat actualizările păstrând toate datele.
  - **Notă Windows SmartScreen (doar pentru `.exe`-ul din GitHub Releases):** deoarece instalatorul `.exe` standalone nu este semnat cu certificat EV separat, Windows poate afișa la prima rulare fereastra *„Windows a protejat PC-ul”* (*Windows protected your PC*). Apasă **Mai multe informații** (*More info*) → **Rulați oricum** (*Run anyway*), sau instalează versiunea semnată oficial din [Microsoft Store](https://apps.microsoft.com/detail/9nxhm5t0f4q2).

### Unde stau datele tale (100% locale)

- Ubuntu App Center (Snap): `~/snap/magicontract/current/.local/share/MagiContract`
- Ubuntu / Debian (`.deb`): `~/.local/share/MagiContract`
- Windows 11: `%APPDATA%\MagiContract`

---

## Confidențialitate, suport și contact

- **Politică de confidențialitate:** [PRIVACY.md](PRIVACY.md) — funcționare 100% offline, fără conturi, fără telemetrie și fără stocare în cloud.
- **Raportare bug-uri / sugestii:** [GitHub Issues](https://github.com/bogdim07/MagiContract/issues)
- **Contact direct:** `bogdan.mialtu@stud.acs.upb.ro`

---

## Versiuni

- **v2.0.1 (Windows 11 — Microsoft Store & `.exe` + Ubuntu)**: actualizează sursa oficială a cursului valutar BNR la noul subdomeniu dedicat (`https://curs.bnr.ro/nbrfxrates.xml`), rezolvând eroarea de interpretare XML de la preluarea automată a cursului BNR, adaugă pagina oficială **Microsoft Store** ([`9NXHM5T0F4Q2`](https://apps.microsoft.com/detail/9nxhm5t0f4q2)) și pachetul actualizat `MagiContract-2.0.1-win64-setup.exe`.
- **v2.0.0 (Release oficial — Ubuntu App Center + Windows 11 & Ubuntu `.deb`)**: toate cele 7 tipuri complete și independente de contracte, constructor modular de clauze, bară live de statistici, backup automat și manual complet, **TVA actualizat (21% / 11%) și Taxare inversă (art. 331 CF & art. 278(2) UE)**, **Dark Mode nativ Qt 6**, **Tutorial interactiv (12 pași RO/EN)**, dialog **Despre și contact** cu vizualizator EULA/LGPLv3 și pachete oficiale pentru Ubuntu App Center (`magicontract`), Ubuntu `.deb` și Windows 11 `.exe`.

---

## Licență

Copyright © 2026 MagiContract (`bogdim07`). **Toate drepturile rezervate (All Rights Reserved)** — vezi acordul EULA complet din [LICENSE](LICENSE).

Aplicația MagiContract este software proprietar (licențiat, nu vândut). Bibliotecile terțe utilizate — inclusiv **Qt 6** (`Qt Core`, `Qt Gui`, `Qt Widgets`, `Qt Sql`, `Qt PrintSupport`, `Qt Network`) linkat dinamic sub **GNU LGPLv3**, SQLite în domeniul public și runtime-ul MinGW-w64 — sunt documentate în [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt), împreună cu textele integrale din [licenses/LGPL-3.0.txt](licenses/LGPL-3.0.txt) și [licenses/GPL-3.0.txt](licenses/GPL-3.0.txt).
