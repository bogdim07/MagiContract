# Construiește MagiContract pentru Windows și creează instalatorul MagiContract-<versiune>-win64.exe.
# Cere MSYS2 (UCRT64) cu pachetele din README, secțiunea Build pe Windows.
# Rulare din folderul proiectului:
#   powershell -ExecutionPolicy Bypass -File scripts\creeaza-installer.ps1
param(
    [string]$Msys2 = 'C:\msys64',
    [string]$BuildDir = (Join-Path $env:LOCALAPPDATA 'MagiContract-build')
)

$root = Split-Path -Parent $PSScriptRoot
$ucrt = Join-Path $Msys2 'ucrt64'
if (-not (Test-Path (Join-Path $ucrt 'bin\cmake.exe'))) {
    Write-Error "Nu găsesc cmake în $ucrt. Instalează pachetele MSYS2 din README, secțiunea Build pe Windows."
    exit 1
}

# Uneltele MSYS2 intră în PATH doar pentru acest proces.
$env:PATH = (Join-Path $ucrt 'bin') + ';' + $env:PATH
$qtPrefix = $ucrt -replace '\\', '/'

# Folderul de build stă în afara OneDrive, ca OneDrive să nu sincronizeze fișierele de compilare.
cmake -S $root -B $BuildDir -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qtPrefix"
if ($LASTEXITCODE -ne 0) { Write-Error 'Configurarea a eșuat.'; exit 1 }

cmake --build $BuildDir
if ($LASTEXITCODE -ne 0) { Write-Error 'Construirea a eșuat.'; exit 1 }

ctest --test-dir $BuildDir --output-on-failure
if ($LASTEXITCODE -ne 0) { Write-Error 'Testele au eșuat. Instalatorul nu s-a creat.'; exit 1 }

Push-Location $BuildDir
cpack -G NSIS
$packOk = ($LASTEXITCODE -eq 0)
Pop-Location
if (-not $packOk) { Write-Error 'cpack a eșuat.'; exit 1 }

Get-ChildItem -Path $BuildDir -Filter 'MagiContract-*-win64.exe' | ForEach-Object {
    Write-Output ('Instalatorul: ' + $_.FullName)
}
