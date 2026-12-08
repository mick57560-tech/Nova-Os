#!/bin/bash
# q.sh <dossier_build> <nom> "<options qemu>" <arguments type.py...>   (WAIT=secondes avant les touches, defaut 20)
W=/home/claude/nova/w; D=$(realpath $1); N=$2; X=$3; shift 3
cd $D; cp $W/${IMG:-t.img} t-$N.img; mcopy -o -i t-$N.img${OFF:-} BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI; cp /usr/share/OVMF/OVMF_VARS_4M.fd v-$N.fd; rm -f mon-$N.sock serie-$N.txt
setsid timeout ${TMO:-170} qemu-system-x86_64 -machine q35,i8042=on $X -m 2048 -vga std -display none -device qemu-xhci -drive if=none,id=b,format=raw,file=t-$N.img,snapshot=${SNAP:-on} -device usb-storage,drive=b,bootindex=0 -device usb-kbd -device usb-mouse -netdev user,id=n -device e1000,netdev=n -serial file:serie-$N.txt -monitor unix:$D/mon-$N.sock,server,nowait -no-reboot -drive if=pflash,unit=0,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive if=pflash,unit=1,format=raw,file=v-$N.fd >/dev/null 2>&1 </dev/null &
sleep ${WAIT:-20}; python3 $W/type.py $D/mon-$N.sock "$@" Q:; sleep 1
tr -d '\033' < serie-$N.txt | grep -a "NOVA7|" | grep -av "ETHERNET\|DHCP_STATE\|DHCP_AUTO" | tail -${LINES_MAX:-25}
for f in $D/*.ppm; do [ -f "$f" ] && python3 -c "from PIL import Image;Image.open('$f').save('${f%.ppm}.png')" && rm -f "$f"; done
