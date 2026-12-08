#!/bin/bash
# p07test.sh <srcdir> <prefix> : panne simulee N=3..8, en parallele
cd /home/claude/nova/w
for N in 3 4 5 6 7 8; do ./build.sh $1 $2$N -DNOVA_MATERIEL_DIAG_L22=1 -DNOVA_TEST_DROP_DOORBELL=$N 2>&1 | grep -A4 "error:" | head -8; done
for N in 3 4 5 6 7 8; do (IMG=tkit.img OFF=@@1048576 SNAP=off WAIT=45 TMO=80 ./qmu.sh $2$N t "" K:spc S:6 >/dev/null 2>&1) & done; wait
for N in 3 4 5 6 7 8; do echo "=== N=$N"; tr -d '\033' < $2$N/serie-t.txt | grep -a "XHCI_\|USB_\|TEST_\|RAPPORT" | grep -av "XHCI_PCI\|XHCI_RUN" | tr '\n' ' '; echo; done
