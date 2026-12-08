#!/bin/bash
# MJOS NOVA PC - construction de la cle L48, AUTONOME (chemins relatifs).
# Usage : bash COMPILATION/construire.sh   (depuis le dossier NOVA-PC-L48-SOURCES-...)
# Outils : clang 18.1.3 + lld-link (Ubuntu 24.04). Resultat : CONSTRUCTION/BOOTX64.EFI
# Options d'essai facultatives en argument, ex. -DNOVA_TEST_SANS_CONTOURNEMENT_L45=1
# (sans argument = EFI de la cle livree, empreinte attendue dans LISEZ-MOI.txt).
set -e
export LC_ALL=C                       # ordre de tri des objets BearSSL = ordre de liaison
R=$(cd "$(dirname "$0")/.." && pwd)
T=$R/OUTILS-COMPILATION
O=$R/CONSTRUCTION
mkdir -p "$O/tls"
# 1. BearSSL : 294 fichiers, options de tls/FLAGS (chemins remplaces), objets dossier_fichier.obj
F=$(sed "s|-I[^ ]*/tls/inc|-I$T/tls/inc|; s|-I[^ ]*/ext/bearssl/inc|-I$T/bearssl/inc|; s|-I[^ ]*/ext/bearssl/src|-I$T/bearssl/src|" "$T/tls/FLAGS")
cd "$T/bearssl/src"
for f in */*.c *.c; do
    d=$(dirname "$f"); b=$(basename "$f" .c)
    if [ "$d" = . ]; then n=src_$b; else n=${d}_$b; fi
    [ -f "$O/tls/$n.obj" ] || clang $F -c "$f" -o "$O/tls/$n.obj"
done
# 2. Noyau NOVA (variante cle : fiche des composants)
K=$(cat "$R/COMPILATION/OPTIONS-COMPILATION-CLANG.txt")
cd "$O"
for u in nova_loader nova_kernel nova_intro_l06; do
    clang $K -DNOVA_MATERIEL_DIAG_L22=1 -I"$T/tls/inc" -I"$T/bearssl/inc" "$@" -c "$R/SOURCES/$u.c" -o $u.obj
done
# 3. Edition de liens
lld-link /subsystem:efi_application /entry:efi_main /nodefaultlib /machine:x64 /opt:ref /timestamp:0 \
    /out:BOOTX64.EFI nova_loader.obj nova_kernel.obj nova_intro_l06.obj $(ls tls/*.obj | sort)
sha256sum BOOTX64.EFI
