# Hermès OS - construction : make / make run / make test
CC      := gcc
CFLAGS  := -m32 -std=gnu11 -ffreestanding -fno-pie -fno-pic -fno-stack-protector \
           -fno-builtin -nostdlib -mno-sse -mno-mmx -mno-80387 -mgeneral-regs-only \
           -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -O2 -Wall -Wextra -Werror
LDFLAGS := -m elf_i386 -T kernel/linker.ld -nostdlib -z noexecstack --no-warn-rwx-segments
B       := build

C_SRC   := $(wildcard kernel/*.c)
OBJS    := $(B)/entry.o $(B)/isr.o $(patsubst kernel/%.c,$(B)/%.o,$(C_SRC))

# Programmes utilisateur (anneau 3), installés dans /bin du disque
UCFLAGS := $(CFLAGS) -DUSERLAND
PROGS   := $(patsubst user/prog/%.c,$(B)/bin/%,$(wildcard user/prog/*.c))
ULIB    := $(B)/u/crt0.o $(B)/u/ulib.o $(B)/u/lib.o

all: $(B)/hermes.img $(PROGS)

$(B)/u $(B)/bin:
	mkdir -p $@

$(B)/u/crt0.o: user/crt0.asm | $(B)/u
	nasm -f elf32 $< -o $@
$(B)/u/ulib.o: user/ulib.c user/hermes_u.h kernel/cp437.h | $(B)/u
	$(CC) $(UCFLAGS) -c $< -o $@
$(B)/u/lib.o: kernel/lib.c kernel/hermes.h | $(B)/u
	$(CC) $(UCFLAGS) -c $< -o $@
$(B)/u/%.o: user/prog/%.c user/hermes_u.h | $(B)/u
	$(CC) $(UCFLAGS) -c $< -o $@
$(B)/bin/%: $(B)/u/%.o $(ULIB) user/user.ld | $(B)/bin
	ld -m elf_i386 -T user/user.ld -nostdlib -s -z noexecstack --no-warn-rwx-segments $(ULIB) $< -o $@

$(B):
	mkdir -p $(B)

$(B)/%.o: kernel/%.c kernel/hermes.h kernel/cp437.h | $(B)
	$(CC) $(CFLAGS) -c $< -o $@

$(B)/%.o: kernel/%.asm | $(B)
	nasm -f elf32 $< -o $@

$(B)/kernel.elf: $(OBJS) kernel/linker.ld
	ld $(LDFLAGS) $(OBJS) -o $@

$(B)/kernel.bin: $(B)/kernel.elf
	objcopy -O binary $< $@
	@size=$$(stat -c %s $@); max=$$((0x70000)); \
	 if [ $$size -gt $$max ]; then echo "noyau trop gros ($$size > $$max)"; exit 1; fi

$(B)/boot.bin: boot/boot.asm $(B)/kernel.bin
	nasm -f bin -DKERNEL_SECTORS=$$(( ($$(stat -c %s $(B)/kernel.bin) + 511) / 512 )) $< -o $@

$(B)/hermes.img: $(B)/boot.bin $(B)/kernel.bin
	cat $^ > $@
	truncate -s %512 $@
	@echo "Image prête : $@ ($$(stat -c %s $@) octets)"

# Disque de données HermèsFS (32 Mio), conservé entre les compilations
DISQUE  := disque.img
QEMU    := qemu-system-i386 -drive format=raw,file=$(B)/hermes.img \
           -drive format=raw,file=$(DISQUE),index=1

$(DISQUE):
	python3 tools/hmfs.py formater $@ 32 hermes
	python3 tools/hmfs.py mkdir $@ /documents
	python3 tools/hmfs.py mettre $@ README.md /documents/README.md
	printf 'Bienvenue sur le disque persistant de Herm\303\250s OS !\nCe fichier a \303\251t\303\251 d\303\251pos\303\251 depuis le PC par tools/hmfs.py.\n' > $(B)/bienvenue.txt
	python3 tools/hmfs.py mettre $@ $(B)/bienvenue.txt /bienvenue.txt

# (ré)installe les programmes dans /bin du disque de données
installer: $(PROGS) | $(DISQUE)
	-@python3 tools/hmfs.py mkdir $(DISQUE) /bin 2>/dev/null
	@for p in $(PROGS); do python3 tools/hmfs.py mettre $(DISQUE) $$p /bin/$$(basename $$p) || exit 1; done
	@echo "Programmes installés dans /bin : $(notdir $(PROGS))"

disque: $(DISQUE)

run: $(B)/hermes.img installer
	$(QEMU) -serial stdio

run-serial: $(B)/hermes.img installer
	$(QEMU) -display none -serial stdio

test: $(B)/hermes.img $(PROGS) esp
	python3 tests/run_tests.py $<

clean:
	rm -rf build

.SECONDARY:
.PHONY: all disque installer run run-serial test clean

# ---------------------------------------------------------------------------
# Démarrage UEFI : chargeur BOOTX64.EFI + partition EFI prête à copier
# ---------------------------------------------------------------------------
UEFI_CFLAGS := -target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone \
               -fno-stack-protector -fno-builtin -mno-stack-arg-probe -O2 -Wall -Wextra -Werror
ESP  := $(B)/esp
OVMF := /usr/share/ovmf/OVMF.fd

$(B)/uefi:
	mkdir -p $@
$(B)/uefi/trampoline.bin: boot/uefi/trampoline.asm | $(B)/uefi
	nasm -f bin $< -o $@
$(B)/uefi/trampoline.h: $(B)/uefi/trampoline.bin
	python3 tools/bin2c.py $< $@ trampoline_bin
$(B)/uefi/loader.o: boot/uefi/loader.c boot/uefi/efi.h $(B)/uefi/trampoline.h
	clang $(UEFI_CFLAGS) -I$(B)/uefi -c $< -o $@
$(B)/uefi/BOOTX64.EFI: $(B)/uefi/loader.o
	lld-link -subsystem:efi_application -entry:efi_main -nodefaultlib -out:$@ $<

# disque des programmes (16 Mio) lu en mémoire par le chargeur
$(B)/uefi/disque.img: $(PROGS) README.md tools/hmfs.py | $(B)/uefi
	python3 tools/hmfs.py formater $@ 16 hermes
	python3 tools/hmfs.py mkdir $@ /bin
	@for p in $(PROGS); do python3 tools/hmfs.py mettre $@ $$p /bin/$$(basename $$p) || exit 1; done
	python3 tools/hmfs.py mkdir $@ /documents
	python3 tools/hmfs.py mettre $@ README.md /documents/README.md

# Arborescence de la partition EFI :
#   EFI/BOOT/BOOTX64.EFI             (démarrage par défaut, pour QEMU / clé)
#   EFI/hermes/hermes.efi            (à déclarer dans le micrologiciel du PC)
#   EFI/hermes/kernel.bin, disque.img
esp: $(B)/uefi/BOOTX64.EFI $(B)/kernel.bin $(B)/uefi/disque.img
	mkdir -p $(ESP)/EFI/BOOT $(ESP)/EFI/hermes
	cp $(B)/uefi/BOOTX64.EFI $(ESP)/EFI/BOOT/BOOTX64.EFI
	cp $(B)/uefi/BOOTX64.EFI $(ESP)/EFI/hermes/hermes.efi
	cp $(B)/kernel.bin $(B)/uefi/disque.img $(ESP)/EFI/hermes/
	@echo "Partition EFI prête : $(ESP)"

run-uefi: esp
	qemu-system-x86_64 -bios $(OVMF) -m 512 -drive format=raw,file=fat:rw:$(ESP) -serial stdio

.PHONY: esp run-uefi
