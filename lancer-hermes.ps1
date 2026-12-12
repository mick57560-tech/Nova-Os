# Hermès OS - lancer l'ISO dans QEMU sous Windows (rien à compiler)
#
# Mettre ce fichier dans le même dossier que hermes-os-0.7.0-rufus.iso, puis dans PowerShell :
#     powershell -ExecutionPolicy Bypass -File .\lancer-hermes.ps1
# Installe QEMU la première fois (winget). Hermès s'ouvre dans une fenêtre ; rien n'est
# installé ni modifié sur le disque de Windows.
# Dans la fenêtre QEMU : un clic capture la souris, Ctrl+Alt+G la libère.

param([string]$Iso = "")

$ErrorActionPreference = "Stop"
Set-Location -Path $PSScriptRoot

if (-not $Iso) {
    $trouve = Get-ChildItem -Path . -Filter "hermes-os-*.iso" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if ($trouve) { $Iso = $trouve.FullName }
}
if (-not $Iso -or -not (Test-Path $Iso)) {
    Write-Host "ISO d'Hermès introuvable : mettez lancer-hermes.ps1 dans le même dossier que hermes-os-0.7.0-rufus.iso." -ForegroundColor Red
    exit 1
}

function Trouver-Qemu {
    $env:Path = [Environment]::GetEnvironmentVariable("Path", "Machine") + ";" +
                [Environment]::GetEnvironmentVariable("Path", "User") + ";$env:ProgramFiles\qemu"
    return Get-Command qemu-system-x86_64 -ErrorAction SilentlyContinue
}

$qemu = Trouver-Qemu
if (-not $qemu) {
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        Write-Host "winget est absent : installez « App Installer » depuis le Microsoft Store, puis relancez." -ForegroundColor Red
        exit 1
    }
    Write-Host "Installation de QEMU (une seule fois)..." -ForegroundColor Cyan
    winget install --id SoftwareFreedomConservancy.QEMU -e --accept-package-agreements --accept-source-agreements
    $qemu = Trouver-Qemu
    if (-not $qemu) {
        Write-Host "QEMU installé mais introuvable : fermez PowerShell, rouvrez-le et relancez le script." -ForegroundColor Red
        exit 1
    }
}

# micrologiciel UEFI fourni avec QEMU
$fw = Join-Path (Split-Path $qemu.Source) "share\edk2-x86_64-code.fd"
if (-not (Test-Path $fw)) {
    Write-Host "Micrologiciel UEFI introuvable dans QEMU : $fw" -ForegroundColor Red
    exit 1
}

Write-Host "Démarrage d'Hermès OS ($([IO.Path]::GetFileName($Iso)))... fermer la fenêtre pour l'arrêter." -ForegroundColor Green
& $qemu.Source -m 512 -name "Hermes OS" `
    -drive "if=pflash,format=raw,readonly=on,file=$fw" `
    -cdrom "$Iso" `
    -nic "user,model=e1000"
