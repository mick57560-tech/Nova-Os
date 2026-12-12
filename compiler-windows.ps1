# Hermès OS - compilation et lancement sous Windows
#
# À placer à la racine du projet (à côté du dossier « kernel »), puis dans PowerShell :
#     powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1            (compile)
#     powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1 -Lancer    (compile puis lance)
#     ... -Lancer -Bios      : lance en mode BIOS au lieu d'UEFI
#     ... -Lancer -NouveauDisque : efface vos fichiers et repart des programmes fraîchement compilés
#
# Outils utilisés (installés automatiquement par winget s'ils manquent) :
#   LLVM (clang, ld.lld, lld-link, llvm-objcopy), NASM, Python 3, QEMU.
# Rien n'est installé sur le disque en dehors de ces outils : Hermès tourne dans une fenêtre QEMU.

param(
    [switch]$Lancer,      # lancer Hermès dans QEMU après la compilation
    [switch]$Bios,        # démarrage BIOS (par défaut : UEFI, comme un PC moderne)
    [switch]$SansInstall, # ne rien installer, seulement vérifier
    [switch]$NouveauDisque # repartir d'un disque de travail neuf
)

$ErrorActionPreference = "Stop"
Set-Location -Path $PSScriptRoot
if (-not (Test-Path ".\kernel\kmain.c")) {
    Write-Host "Ce script doit être à la racine du projet Hermès (à côté du dossier kernel)." -ForegroundColor Red
    exit 1
}

function Ajouter-Chemins {
    # winget ne met pas à jour le PATH de la fenêtre déjà ouverte : on le recharge
    $env:Path = [Environment]::GetEnvironmentVariable("Path", "Machine") + ";" +
                [Environment]::GetEnvironmentVariable("Path", "User")
    foreach ($d in @("$env:ProgramFiles\LLVM\bin", "$env:ProgramFiles\NASM", "$env:LOCALAPPDATA\bin\NASM",
                     "$env:ProgramFiles\qemu")) {
        if ((Test-Path $d) -and ($env:Path -notlike "*$d*")) { $env:Path += ";$d" }
    }
}

function Trouver-Python {
    foreach ($cand in @("py", "python3", "python")) {
        $cmd = Get-Command $cand -ErrorAction SilentlyContinue
        if (-not $cmd) { continue }
        if ($cmd.Source -like "*WindowsApps*") { continue }   # raccourci vers le Microsoft Store
        try {
            $args3 = @(); if ($cand -eq "py") { $args3 = @("-3") }
            $v = & $cand @args3 --version 2>&1
            # la virgule empêche PowerShell de transformer une liste d'un seul élément en simple texte
            if ("$v" -match "Python 3") { return ,(@($cand) + $args3) }
        } catch { }
    }
    return $null
}

function Installer($id, $nom) {
    if ($SansInstall) { Write-Host "  manquant : $nom" -ForegroundColor Yellow; return }
    Write-Host "  installation de $nom (winget $id)..." -ForegroundColor Cyan
    winget install --id $id -e --accept-package-agreements --accept-source-agreements
    Ajouter-Chemins
}

Write-Host "Hermès OS - vérification des outils" -ForegroundColor Green
Ajouter-Chemins
if (-not (Get-Command winget -ErrorAction SilentlyContinue) -and -not $SansInstall) {
    Write-Host "winget est absent : installez « App Installer » depuis le Microsoft Store, puis relancez." -ForegroundColor Red
    exit 1
}
if (-not (Get-Command clang -ErrorAction SilentlyContinue))  { Installer "LLVM.LLVM" "LLVM (clang)" }
if (-not (Get-Command nasm -ErrorAction SilentlyContinue))   { Installer "NASM.NASM" "NASM" }
$py = Trouver-Python
if (-not $py) { Installer "Python.Python.3.12" "Python 3"; $py = Trouver-Python }
if ($Lancer -and -not (Get-Command qemu-system-x86_64 -ErrorAction SilentlyContinue)) {
    Installer "SoftwareFreedomConservancy.QEMU" "QEMU"
}

$manque = @()
foreach ($t in @("clang", "ld.lld", "lld-link", "llvm-objcopy", "nasm")) {
    if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { $manque += $t }
}
if (-not $py) { $manque += "python" }
if ($manque.Count -gt 0) {
    Write-Host "Outils introuvables : $($manque -join ', ')" -ForegroundColor Red
    Write-Host "Fermez cette fenêtre, ouvrez-en une nouvelle et relancez le script." -ForegroundColor Red
    exit 1
}

Write-Host "Compilation..." -ForegroundColor Green
$pyExe = $py[0]; $pyArgs = @(); if ($py.Count -gt 1) { $pyArgs = $py[1..($py.Count - 1)] }
& $pyExe @pyArgs "tools/build.py" --sortie "build"
if ($LASTEXITCODE -ne 0) { Write-Host "La compilation a échoué (message ci-dessus)." -ForegroundColor Red; exit 1 }

if (-not $Lancer) {
    Write-Host ""
    Write-Host "Pour lancer Hermès :  powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1 -Lancer" -ForegroundColor Green
    exit 0
}

$qemu = Get-Command qemu-system-x86_64 -ErrorAction SilentlyContinue
if (-not $qemu) { Write-Host "QEMU introuvable : fermez cette fenêtre, rouvrez-en une et relancez." -ForegroundColor Red; exit 1 }

# disque de travail : copié la première fois seulement, pour garder vos fichiers d'une fois sur l'autre
# (-NouveauDisque : repartir d'un disque neuf, avec les derniers programmes compilés)
if ($NouveauDisque -or -not (Test-Path "build\disque-travail.img")) {
    Copy-Item "build\uefi\disque.img" "build\disque-travail.img" -Force
}

$communs = @("-m", "512", "-nic", "user,model=e1000", "-name", "Hermes OS",
             "-drive", "format=raw,file=build\disque-travail.img,index=1")
if ($Bios) {
    Write-Host "Démarrage d'Hermès (mode BIOS)..." -ForegroundColor Green
    & $qemu.Source -drive "format=raw,file=build\hermes.img,index=0" @communs
} else {
    $fw = Join-Path (Split-Path $qemu.Source) "share\edk2-x86_64-code.fd"
    if (-not (Test-Path $fw)) {
        Write-Host "Micrologiciel UEFI de QEMU introuvable ($fw) : essayez avec -Bios." -ForegroundColor Red
        exit 1
    }
    Write-Host "Démarrage d'Hermès (mode UEFI)..." -ForegroundColor Green
    & $qemu.Source -drive "if=pflash,format=raw,readonly=on,file=$fw" `
                   -drive "format=raw,file=fat:rw:build\esp,index=0" @communs
}
