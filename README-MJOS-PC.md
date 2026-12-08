# MJOS PC — base de référence

Cette branche `mjos-pc-l52-reference` contient la **source de vérité unique** de MJOS PC
(l'OS natif x86_64 / UEFI de MJ Technology, anciennement « NOVA PC »).

- Base : **L52** (`NOVA-PC-L52-SOURCES-20261112`), 384 fichiers de code.
- Contenu : noyau + chargeur EFI, pilotes (USB/xHCI, Ethernet, Wi-Fi Intel 7260, stockage, audio),
  navigateur, accessibilité, gestionnaire de périphériques, design orangé validé,
  et le build reproductible complet (OUTILS-COMPILATION, SOURCES, COMPILATION, CLE, TESTS).
- À greffer par-dessus : le bureau orangé (recoloration du 7 déc.) et les 21 lots de pilotes.

Les autres versions éparpillées (zips Drive, sous-séries R8.x, etc.) ne font pas référence :
cette base L52 est la seule à faire foi.
