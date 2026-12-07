# Hermès OS - construction : make / make run / make test
CC      := gcc
CFLAGS  := -m32 -std=gnu11 -ffreestanding -fno-pie -fno-pic -fno-stack-protector \
           -fno-builtin -nostdlib -mno-sse -mno-mmx -mno-80387 -mgeneral-regs-only \
           -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -O2 -Wall -Wextra -Werror
LDFLAGS := -m elf_i386 -T kernel/linker.ld -nostdlib -z noexecstack --no-warn-rwx-segments
B       := build

C_SRC   := $(wildcard kernel/*.c)
OBJS    := $(B)/entry.o $(B)/isr.o $(patsubst kernel/%.c,$(B)/%.o,$(C_SRC))

all: $(B)/hermes.img

$(B):
	mkdir -p $(B)

$(B)/%.o: kernel/%.c kernel/hermes.h | $(B)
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

disque: $(DISQUE)

run: $(B)/hermes.img | $(DISQUE)
	$(QEMU) -serial stdio

run-serial: $(B)/hermes.img | $(DISQUE)
	$(QEMU) -display none -serial stdio

test: $(B)/hermes.img
	python3 tests/run_tests.py $<

clean:
	rm -rf build

.PHONY: all disque run run-serial test clean
