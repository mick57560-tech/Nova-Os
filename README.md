# Hermès OS

Un système d'exploitation **écrit de zéro** pour PC x86 : chargeur d'amorçage,
noyau, pilotes et shell. **Aucun** Linux, Android, Google OS, GRUB ni libc :
chaque octet de l'image vient de ce dépôt.

![Démarrage](docs/demarrage.png)

## Ce qui fonctionne (v0.2.0)

| Composant | Fichier | Détail |
|---|---|---|
| Chargeur d'amorçage | `boot/boot.asm` | MBR de 512 octets : lecture LBA du noyau, carte mémoire E820, A20, passage en mode protégé 32 bits |
| Console | `kernel/console.c` | VGA texte 80×25 couleurs + miroir sur port série, UTF-8 → page de codes 437 (accents français) |
| Interruptions | `kernel/idt.c`, `kernel/isr.asm` | IDT 48 vecteurs, PIC 8259 remappé, rapport détaillé des exceptions |
| Temps | `kernel/timer.c` | PIT à 100 Hz, `sleep_ms`, horloge temps réel CMOS |
| Clavier | `kernel/keyboard.c` | PS/2, AZERTY (avec AltGr) et QWERTY, flèches, Ctrl |
| Mémoire | `kernel/memory.c` | Allocateur de pages physiques (bitmap), tas `kmalloc`/`kfree` avec fusion |
| Fichiers | `kernel/ramfs.c` | Système de fichiers en mémoire |
| Mémoire virtuelle | `kernel/paging.c` | Pagination x86 (pages de 4 Kio et 4 Mio), page 0 protégée : un pointeur NULL est intercepté |
| Multitâche | `kernel/task.c` | Préemptif, tourniquet à 10 ms, sommeil, arrêt de tâche, mesure du temps CPU |
| Shell | `kernel/shell.c` | 24 commandes en français, historique, édition de ligne, barre d'état |

## Construire et lancer

Prérequis : `gcc` (avec `-m32`), `nasm`, `binutils`, `make`, `qemu-system-i386`.

```bash
make            # produit build/hermes.img (~28 Ko)
make run        # lance dans QEMU (fenêtre VGA + série dans le terminal)
make test       # tests de bout en bout automatisés
```

Sur une vraie machine (BIOS / mode Legacy) : `dd if=build/hermes.img of=/dev/sdX`
sur une clé USB (⚠ efface la clé).

## Commandes du shell

`aide`, `info`, `mem`, `temps`, `heure`, `efface`, `echo`, `couleur`, `clavier fr|us`,
`ls`, `cat`, `ecrire`, `ajouter`, `rm`, `calc`, `attendre`, `test`, `panique`,
`ps`, `lancer <programme>`, `tuer <pid>`, `nul`, `redemarrer`, `eteindre`.

Programmes de démonstration pour `lancer` : `horloge`, `compteur`, `premiers`.

![Multitâche](docs/multitache.png)

![Shell](docs/capture.png)

## Carte mémoire

| Adresse | Contenu |
|---|---|
| `0x7C00` | secteur d'amorçage |
| `0x8000` | carte mémoire E820 laissée par le chargeur |
| `0x10000` | noyau (binaire plat, pile de 32 Kio dans la `.bss`) |
| `0x100000` | bitmap des pages physiques, puis tas noyau de 4 Mio |
