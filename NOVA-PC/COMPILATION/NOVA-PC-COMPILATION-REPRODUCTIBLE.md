# MJOS NOVA PC — Compilation reproductible (retrouvée le 11/11/2026)

La sauvegarde `NOVA-SAUVEGARDE-L40.zip` (SHA256 `9dcaa47d1325ad2959fbb30f111731518f214ef80a5bb83682dc98ff0e5c23dc`) ne contenait ni le fichier d'options `OPTIONS-COMPILATION-CLANG.txt` ni les objets BearSSL. Ils ont été reconstitués et **validés par l'empreinte** : l'EFI recompilé est identique à l'octet près à celui de la sauvegarde.

## Preuve
- Variante clé (fiche des composants) : SHA256 `72cb9653b9deca6bfe689994ed7738868ebf441af099f194655014c631d12669` = EFI L40 de la sauvegarde (0 octet de différence).
- Variante normale : SHA256 `f722ea52e3b3c3314c602f19176730bdaf8e262e7f5fece9bf140ed19dc0cfef`.
- Démarrage QEMU 8.2.2 + OVMF (q35) : fiche puis bureau, DHCP obtenu.

## Outils
clang 18.1.3 + lld-link (Ubuntu), QEMU, OVMF, mtools.

## Options du noyau (nova_loader.c, nova_kernel.c, nova_intro_l06.c)
```
-target x86_64-unknown-windows -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fshort-wchar -mno-red-zone -O2 -DNOVA_NATIVE_R7=1 -DNOVA_NATIVE_R8=1 -DNOVA_NATIVE_R81=1 -DNOVA_NATIVE_R82=1 -DNOVA_NATIVE_R83=1 -DNOVA_NATIVE_R84=1 -DNOVA_NATIVE_R85=1 -DNOVA_NATIVE_R86=1 -DNOVA_NATIVE_R87=1 -DNOVA_NATIVE_R89=1 -DNOVA_NATIVE_R810=1 -DNOVA_NATIVE_R811=1 -DNOVA_VIRTUAL_AZERTY_R816=1 -DNOVA_VKEY_ABOUT_RESEARCH=1 -DNOVA_R814_RECHERCHE=1 -DNOVA_R816_RECHERCHE=1 -DNOVA_R818_RECHERCHE=1 -DNOVA_WEB_FAKE_TEST=1 -DNOVA_COM2_TEST=1 -DNOVA_COM2_X86_EXPERIMENTAL=1 -DNOVA_COM2_QEMU_SYNTHETIC=1 -DNOVA_COM2_DIAG_TEST=1 -DNOVA_QEMU_PS2_INPUT_L04=1
```
Ajouter `-I<4-OUTILS-COMPILATION/tls/inc> -I<4-OUTILS-COMPILATION/bearssl/inc>`.
Variante clé : ajouter `-DNOVA_MATERIEL_DIAG_L22=1`.

## BearSSL
Les 294 fichiers de `bearssl/src` compilés avec les options du fichier `4-OUTILS-COMPILATION/tls/FLAGS` (et non `cflags.txt`), **sans** `nova_tls_stubs.c`. Objets nommés `dossier_fichier.obj`, liés par ordre alphabétique.

## Édition de liens
```
lld-link /subsystem:efi_application /entry:efi_main /nodefaultlib /machine:x64 /opt:ref /timestamp:0 /out:BOOTX64.EFI nova_loader.obj nova_kernel.obj nova_intro_l06.obj <objets BearSSL triés>
```

## Image de test QEMU
Image FAT de 64 Mo (`mformat -F`) contenant le dossier `EFI` de `3-CLE-USB-PRETE` ; QEMU : `-machine q35,i8042=on -m 2048 -vga std -device qemu-xhci -device usb-storage` + pflash OVMF_CODE_4M / OVMF_VARS_4M.

## À faire à chaque sauvegarde
Inclure ce fichier d'options et le script de compilation avec des chemins relatifs, pour que la sauvegarde se recompile seule.
