#!/bin/bash
# usage: build.sh <srcdir> <outdir> [flags supplementaires]
set -e
W=/home/claude/nova/w; T=/home/claude/nova/l40/NOVA-SAUVEGARDE-L40/4-OUTILS-COMPILATION
SRC=$(realpath $1); OUT=$2; shift 2
F=$(cat $W/OPTIONS-COMPILATION-CLANG.txt)
if [ "$NOPS2" = 1 ]; then F=$(echo "$F" | sed 's/ -DNOVA_QEMU_PS2_INPUT_L04=1//'); fi
mkdir -p $OUT; cd $OUT
for u in nova_loader nova_kernel nova_intro_l06; do clang $F -I$T/tls/inc -I$T/bearssl/inc "$@" -c $SRC/$u.c -o $u.obj; done
lld-link /subsystem:efi_application /entry:efi_main /nodefaultlib /machine:x64 /opt:ref /timestamp:0 /out:BOOTX64.EFI nova_loader.obj nova_kernel.obj nova_intro_l06.obj $(ls $W/tlsobj/*.obj | sort) 2>&1 | head -5
sha256sum BOOTX64.EFI | cut -c1-16; ls -l BOOTX64.EFI | awk '{print $5}'
