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
                [Environment]::GetEnvironmentVariable("Path", "User")
    $cmd = Get-Command qemu-system-x86_64 -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    # emplacements habituels, même si QEMU n'est pas dans le PATH
    foreach ($d in @("$env:ProgramFiles\qemu", "${env:ProgramFiles(x86)}\qemu", "$env:LOCALAPPDATA\Programs\qemu",
                     "$env:USERPROFILE\scoop\apps\qemu\current", "C:\ProgramData\chocolatey\lib\qemu\tools\qemu")) {
        $exe = Join-Path $d "qemu-system-x86_64.exe"
        if (Test-Path $exe) { return $exe }
    }
    return $null
}

function Installer-Qemu {
    # 1. winget (outil d'installation de Windows)
    if (Get-Command winget -ErrorAction SilentlyContinue) {
        Write-Host "Installation de QEMU avec winget..." -ForegroundColor Cyan
        winget install --id SoftwareFreedomConservancy.QEMU -e --accept-package-agreements --accept-source-agreements
        if (Trouver-Qemu) { return }
        Write-Host "winget n'a pas installé QEMU, autre méthode..." -ForegroundColor Yellow
    }
    # 2. installateur officiel pour Windows (lien donné par qemu.org)
    try {
        Write-Host "Téléchargement de l'installateur officiel de QEMU (qemu.weilnetz.de)..." -ForegroundColor Cyan
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $page = Invoke-WebRequest -Uri "https://qemu.weilnetz.de/w64/" -UseBasicParsing
        $noms = [regex]::Matches($page.Content, 'qemu-w64-setup-(\d{8})\.exe') | ForEach-Object { $_.Value } | Sort-Object -Unique
        if (-not $noms) { throw "aucun installateur trouvé sur la page" }
        $nom = ($noms | Sort-Object)[-1]                       # le plus récent (date dans le nom)
        $dest = Join-Path $env:TEMP $nom
        Invoke-WebRequest -Uri "https://qemu.weilnetz.de/w64/$nom" -OutFile $dest -UseBasicParsing
        Write-Host "Installation de $nom (Windows peut demander votre accord)..." -ForegroundColor Cyan
        Start-Process -FilePath $dest -ArgumentList "/S" -Verb RunAs -Wait
    } catch {
        Write-Host "Échec du téléchargement : $($_.Exception.Message)" -ForegroundColor Red
    }
}

$qemuExe = Trouver-Qemu
if (-not $qemuExe) {
    Installer-Qemu
    $qemuExe = Trouver-Qemu
}
if (-not $qemuExe) {
    Write-Host ""
    Write-Host "QEMU n'a pas pu être installé automatiquement." -ForegroundColor Red
    Write-Host "Installez-le à la main : https://qemu.weilnetz.de/w64/  (fichier qemu-w64-setup-....exe)," -ForegroundColor Red
    Write-Host "puis relancez ce script." -ForegroundColor Red
    exit 1
}

# micrologiciel UEFI fourni avec QEMU
$fw = Join-Path (Split-Path $qemuExe) "share\edk2-x86_64-code.fd"
if (-not (Test-Path $fw)) {
    Write-Host "Micrologiciel UEFI introuvable dans QEMU : $fw" -ForegroundColor Red
    exit 1
}

Write-Host "Démarrage d'Hermès OS ($([IO.Path]::GetFileName($Iso)))... fermer la fenêtre pour l'arrêter." -ForegroundColor Green
& $qemuExe -m 512 -name "Hermes OS" `
    -drive "if=pflash,format=raw,readonly=on,file=$fw" `
    -cdrom "$Iso" `
    -nic "user,model=e1000"
