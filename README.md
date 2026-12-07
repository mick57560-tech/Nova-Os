# Hermès OS

Un système d'exploitation **écrit de zéro** pour PC x86 : chargeur d'amorçage,
noyau, pilotes, système de fichiers et shell. **Aucun** Linux, Android,
Google OS, GRUB ni libc : chaque octet de l'image vient de ce dépôt.

![Démarrage](docs/demarrage.png)

## Ce qui fonctionne (v0.3.0)

| Composant | Fichier | Détail |
|---|---|---|
| Chargeur d'amorçage | `boot/boot.asm` | MBR de 512 octets : lecture LBA du noyau, carte mémoire E820, A20, passage en mode protégé 32 bits |
| Console | `kernel/console.c` | VGA texte 80×25 + miroir série, UTF-8 → page de codes 437, police reprogrammée (ajout de « È » et « œ »), barre d'état fixe |
| Interruptions | `kernel/idt.c`, `kernel/isr.asm` | IDT, PIC 8259 remappé, rapport détaillé des exceptions et défauts de page |
| Temps | `kernel/timer.c` | PIT à 100 Hz, horloge CMOS, heure Unix (dates des fichiers) |
| Clavier | `kernel/keyboard.c` | PS/2, AZERTY (avec AltGr) et QWERTY, flèches, Ctrl |
| Mémoire | `kernel/memory.c` | Pages physiques (bitmap), tas `kmalloc`/`kfree` avec fusion |
| Mémoire virtuelle | `kernel/paging.c` | Pagination x86, page 0 protégée : un pointeur NULL est intercepté |
| Multitâche | `kernel/task.c` | Préemptif, tourniquet à 10 ms, sommeil, arrêt de tâche, temps CPU |
| Disques | `kernel/ata.c`, `kernel/blockdev.c` | Pilote ATA/IDE PIO (4 positions), disque en mémoire de secours |
| Fichiers | `kernel/hmfs.c` | **HermèsFS** : système de fichiers persistant maison (voir ci-dessous) |
| Shell | `kernel/shell.c` | 35 commandes en français, historique, dossier courant dans l'invite |

## HermèsFS, le système de fichiers

Conçu pour Hermès, documenté en tête de `kernel/hmfs.c` :

- blocs de 4 Kio, super-bloc, bitmap des blocs, table d'inœuds de 64 octets ;
- vrais dossiers imbriqués (`.` et `..`), noms UTF-8 jusqu'à 27 octets ;
- fichiers jusqu'à 4,2 Mio (12 blocs directs + 1 bloc indirect) ;
- dates de modification, cache de 64 blocs en écriture immédiate (rien n'est
  perdu si on coupe le courant entre deux commandes) ;
- au démarrage, le premier disque HermèsFS est monté automatiquement ; sans
  disque, Hermès travaille sur un disque en mémoire (et le signale).

`tools/hmfs.py` est une **seconde implémentation indépendante**, côté PC :
elle prépare un disque, y dépose des fichiers, les relit, et **vérifie la
cohérence** (bitmap, compteurs, liens, `.`/`..`) d'un disque écrit par Hermès.

```bash
python3 tools/hmfs.py formater disque.img 32 mon-disque
python3 tools/hmfs.py mettre   disque.img photo.txt /photo.txt
python3 tools/hmfs.py arbre    disque.img
python3 tools/hmfs.py verifier disque.img
```

![Disque](docs/disque.png)

## Construire et lancer

Prérequis : `gcc` (avec `-m32`), `nasm`, `binutils`, `make`, `python3`, `qemu-system-i386`.

```bash
make            # produit build/hermes.img (~50 Ko)
make run        # lance dans QEMU avec le disque de données disque.img (créé au besoin)
make test       # 52 tests de bout en bout automatisés
```

Sur une vraie machine (BIOS / mode Legacy) : `dd if=build/hermes.img of=/dev/sdX`
sur une clé USB (⚠ efface la clé). Le disque de données doit être un disque IDE/ATA
(ou SATA en mode « IDE/compatible » dans le BIOS).

## Commandes du shell

- **Système** : `aide`, `info`, `mem`, `temps`, `heure`, `efface`, `couleur`, `clavier fr|us`, `test`, `redemarrer`, `eteindre`
- **Fichiers** : `ls`, `cat`, `ecrire`, `ajouter`, `rm`, `mkdir`, `cd`, `pwd`, `mv`, `cp`, `arbre`
- **Disques** : `disques`, `df`, `formater <disque> [nom]`, `monter <disque>`
- **Processus** : `ps`, `lancer horloge|compteur|premiers`, `tuer <pid>`
- **Divers** : `echo`, `calc`, `attendre`, `panique`, `nul`

![Multitâche](docs/multitache.png)

## Tests

`make test` démarre Hermès dans QEMU et le pilote par le port série :
noyau, shell, processus, exceptions, puis le disque. Il prépare un disque depuis le PC,
fait travailler Hermès dessus, **l'éteint, le redémarre**, vérifie que tout est
toujours là, et fait enfin contrôler le disque par `tools/hmfs.py`.

## Carte mémoire

| Adresse | Contenu |
|---|---|
| `0x7C00` | secteur d'amorçage |
| `0x8000` | carte mémoire E820 laissée par le chargeur |
| `0x10000` | noyau (binaire plat, pile de 32 Kio dans la `.bss`) |
| `0xA0000` | police VGA (plan 2), le temps de la reprogrammer |
| `0x100000` | bitmap des pages physiques, puis tas noyau de 4 Mio |
