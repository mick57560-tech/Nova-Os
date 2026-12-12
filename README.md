# Hermès OS

Un système d'exploitation **écrit de zéro** pour PC x86 : chargeur d'amorçage,
noyau, pilotes, système de fichiers, shell, programmes isolés, bureau graphique et réseau. **Aucun** Linux, Android,
Google OS, GRUB ni libc : chaque octet de l'image vient de ce dépôt.

![Bureau](docs/bureau.png)

## Ce qui fonctionne (v0.6.0)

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
| Protection | `kernel/gdt.c`, `kernel/vm.c` | Anneaux 0/3, TSS, un espace d'adressage par programme |
| Programmes | `kernel/process.c` | Chargeur ELF, 12 appels système vérifiés, fautes isolées |
| Graphisme | `kernel/gfx.c`, `kernel/pci.c` | 1024×768 32 bits (contrôleur VBE Bochs/QEMU trouvé par le bus PCI), repli en mode texte |
| Souris | `kernel/mouse.c` | PS/2, paquets de 3 octets, resynchronisation |
| Bureau | `kernel/wm.c`, `kernel/apps.c` | Fenêtres (premier plan, glisser, fermer), barre du haut, terminal graphique, horloge, moniteur |
| Réseau | `kernel/e1000.c`, `kernel/net.c`, `kernel/tcp.c` | Carte Intel e1000, Ethernet, ARP, IPv4, ICMP, UDP, DHCP, DNS, TCP |
| Shell | `kernel/shell.c` | 35 commandes en français, lance les programmes de `/bin` (`&` = arrière-plan), Ctrl+C |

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

## Bureau graphique

Au démarrage, si la carte graphique est compatible (QEMU, Bochs, VirtualBox),
Hermès passe en 1024×768 et affiche un bureau :

- **barre du haut** : boutons Terminal, Horloge, Moniteur, Dessin, Fractale, et l'heure ;
- **fenêtres** : un clic les met au premier plan, on les déplace par leur titre,
  le bouton ✕ les ferme ;
- **le shell** tourne dans la fenêtre « Terminal » ;
- **les programmes isolés** peuvent ouvrir leurs propres fenêtres (3 appels
  système : créer, envoyer une image, lire les événements souris/clavier). Un
  programme ne peut pas dessiner dans la fenêtre d'un autre ;
- seules les zones modifiées sont redessinées.

Sinon, Hermès reste en mode texte comme avant.

## Réseau

Pilote de carte Intel e1000 (celle de QEMU, de VirtualBox et de nombreux PC)
et pile réseau écrite de zéro : Ethernet, ARP, IPv4, ICMP, UDP, **DHCP**
(adresse automatique au démarrage), **DNS** et **TCP**.

```
hermès:/> ip                          # configuration obtenue par DHCP
hermès:/> ping 10.0.2.2               # la passerelle
hermès:/> dns exemple.fr              # nom -> adresse
hermès:/> wget http://10.0.2.2:8000/fichier.zip
```

`wget` est un programme isolé : il passe par 5 appels système (résoudre un
nom, ouvrir / envoyer / recevoir / fermer une connexion TCP). Le HTTPS
(chiffrement TLS) n'est pas géré.

![Réseau et éditeur](docs/reseau.png)

## Programmes isolés

Les programmes sont de vrais exécutables (ELF 32 bits) compilés à part
(`user/`), rangés dans `/bin` sur le disque et chargés par le noyau.

- ils tournent en **anneau 3** : pas d'accès au matériel, ni aux ports, ni à la
  mémoire du noyau ou de l'écran ;
- chacun a **son propre espace mémoire** (0x40000000-0x80000000) : deux
  programmes à la même adresse ne se voient pas ;
- leur code est en **lecture seule** ; la pile est limitée à 64 Kio ;
- ils ne parlent au noyau que par **`int 0x80`** (`write`, `read`, `open`,
  `close`, `sleep`, `sbrk`, `mkdir`, `unlink`...) et **chaque pointeur est vérifié** ;
- s'il plante, **seul le programme est arrêté** ; toute sa mémoire est rendue.

| Programme | Rôle |
|---|---|
| `bonjour` | affiche ses arguments et ses adresses |
| `devine` | jeu « plus ou moins » au clavier |
| `compte [n]` | compte lentement (essayez Ctrl+C) |
| `fichiers` | écrit/relit un fichier et utilise le tas |
| `isole` | prouve que deux programmes ne partagent pas leur mémoire |
| `boucle` | calcule à l'infini (essayez `boucle &`, `ps`, `tuer`) |
| `securite` | tente 12 abus d'appels système : tous doivent être refusés |
| `plante <mode>` | 8 façons de planter (`nul`, `noyau`, `code`, `port`...) |
| `dessin` | dessin à la souris : palette, gomme, « e » pour effacer (graphique) |
| `fractale` | ensemble de Mandelbrot en virgule fixe, clic = zoom (graphique) |
| `editeur [fichier]` | éditeur de texte : flèches, clic, Ctrl+S enregistrer, Ctrl+Q quitter (graphique) |
| `wget <url> [fichier\|-]` | téléchargement HTTP vers le disque ou l'écran |

![Programmes](docs/programmes.png)

Écrire son programme : un fichier dans `user/prog/`, `#include "../hermes_u.h"`,
une fonction `main`, puis `make installer` le copie dans `/bin`.

## Lancer l'ISO sous Windows (sans compiler)

Mettre `lancer-hermes.ps1` dans le même dossier que l'ISO, puis dans PowerShell :

```powershell
powershell -ExecutionPolicy Bypass -File .\lancer-hermes.ps1
```

Le script installe QEMU au besoin (winget) et démarre l'ISO en UEFI dans une fenêtre.

## Compiler sous Windows

Un seul script, `compiler-windows.ps1`, à la racine du projet. Il installe au
besoin les outils avec `winget` (LLVM, NASM, Python, QEMU), compile tout avec
`tools/build.py` (sans `make` ni `gcc`), puis peut lancer Hermès dans QEMU :

```powershell
powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1            # compiler
powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1 -Lancer    # compiler et lancer (UEFI)
powershell -ExecutionPolicy Bypass -File .\compiler-windows.ps1 -Lancer -Bios
```

Résultat : `build\hermes.img` (BIOS) et `build\esp\` (partition EFI : copier le
dossier `EFI` sur une clé USB formatée en FAT32 pour démarrer un vrai PC en UEFI,
Secure Boot désactivé).

## Construire et lancer (Linux)

Prérequis : `gcc` (avec `-m32`), `nasm`, `binutils`, `make`, `python3`, `qemu-system-i386`.
Sans `make` ni `gcc`, `python3 tools/build.py` fait la même chose avec LLVM (clang).

```bash
make            # produit build/hermes.img (~50 Ko)
make run        # installe les programmes et lance QEMU avec le disque disque.img
make test       # 108 tests de bout en bout automatisés
```

Sur une vraie machine (BIOS / mode Legacy) : `dd if=build/hermes.img of=/dev/sdX`
sur une clé USB (⚠ efface la clé). Le disque de données doit être un disque IDE/ATA
(ou SATA en mode « IDE/compatible » dans le BIOS).

## Commandes du shell

- **Système** : `aide`, `info`, `mem`, `temps`, `heure`, `efface`, `couleur`, `clavier fr|us`, `test`, `redemarrer`, `eteindre`
- **Fichiers** : `ls`, `cat`, `ecrire`, `ajouter`, `rm`, `mkdir`, `cd`, `pwd`, `mv`, `cp`, `arbre`
- **Disques** : `disques`, `df`, `formater <disque> [nom]`, `monter <disque>`
- **Processus** : `ps`, `tuer <pid>`, `lancer horloge|compteur|premiers` (tâches noyau), tout programme de `/bin` (avec `&` en arrière-plan)
- **Réseau** : `ip`, `ping <machine>`, `dns <nom>`
- **Graphisme** : `ouvrir horloge|moniteur`, `fenetres`, `souris`, `pci`
- **Divers** : `echo`, `calc`, `attendre`, `panique`, `nul`

![Multitâche](docs/multitache.png)

## Tests

`make test` démarre Hermès dans QEMU et le pilote par le port série :
noyau, shell, processus, exceptions, le disque, puis le bureau avec la vraie souris
et le vrai clavier (glisser une fenêtre, dessiner un trait et vérifier ses pixels à l'écran...),
l'éditeur, et enfin le réseau contre un serveur web et un faux serveur DNS lancés sur le PC
(`tests/net_servers.py`) : le fichier téléchargé est relu par le PC octet par octet. Il prépare un disque depuis le PC,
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
| `0x40000000` | programme utilisateur (privé à chaque processus) |
| `0xFD000000` | mémoire vidéo linéaire (selon la carte PCI) |
| `0x7FFF0000` | pile du programme (64 Kio) |
