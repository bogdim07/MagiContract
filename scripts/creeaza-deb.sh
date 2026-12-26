#!/usr/bin/env bash
# Construiește pachetul .deb pentru Ubuntu și Debian. Rulare din folderul proiectului:
#   scripts/creeaza-deb.sh
# Rezultatul este build/deb/magicontract_<versiune>_<arhitectura>.deb. Instalare:
#   sudo apt install ./build/deb/magicontract_*.deb
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build/deb"

# 1. Dependențele pentru construire. Pachetul .deb se face cu cpack, iar dependențele de biblioteci
#    cu dpkg-shlibdeps (din dpkg-dev). Testele au nevoie de poppler-utils și de fonturi.
needed=()
command -v cmake >/dev/null 2>&1 || needed+=(cmake)
command -v g++ >/dev/null 2>&1 || needed+=(g++)
command -v dpkg-shlibdeps >/dev/null 2>&1 || needed+=(dpkg-dev)
command -v file >/dev/null 2>&1 || needed+=(file)
dpkg -s qt6-base-dev >/dev/null 2>&1 || needed+=(qt6-base-dev)
dpkg -s libqt6sql6-sqlite >/dev/null 2>&1 || needed+=(libqt6sql6-sqlite)
dpkg -s poppler-utils >/dev/null 2>&1 || needed+=(poppler-utils)
dpkg -s fonts-liberation >/dev/null 2>&1 || needed+=(fonts-liberation)
if [ "${#needed[@]}" -gt 0 ]; then
    echo "Instalez pachetele lipsă: ${needed[*]}"
    sudo apt-get update
    sudo apt-get install -y "${needed[@]}"
fi

# 2. Construirea și testele. Dacă un test pică, nu se creează pachetul.
echo "Construiesc în $BUILD"
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD" -j"$(nproc)"
(cd "$BUILD" && ctest --output-on-failure)

# 3. Pachetul. Instalat cu prefixul /usr, pachetul pune executabilul în /usr/bin, lansatorul în meniu,
#    pictograma și clauzele în /usr/share/MagiContract/templates.
(cd "$BUILD" && cpack -G DEB)

echo
echo "Pachetul este în:"
ls -1 "$BUILD"/*.deb
