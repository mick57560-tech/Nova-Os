#!/usr/bin/env python3
"""Compilation d'Hermès OS sans « make » ni « gcc » : marche sous Windows comme sous Linux.

Outils nécessaires (tous existent pour Windows) :
  - LLVM  : clang, ld.lld, lld-link, llvm-objcopy
  - NASM  : nasm
  - Python 3 (ce script, et tools/hmfs.py)

Utilisation :  python tools/build.py [--sortie build]
Produit :
  build/hermes.img              image BIOS (secteur d'amorçage + noyau)
  build/bin/*                   programmes isolés
  build/esp/EFI/...             partition EFI : BOOTX64.EFI, hermes.efi, kernel.bin, disque.img
"""
import argparse, os, shutil, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import hmfs  # noqa: E402

KERNEL_CFLAGS = ["--target=i686-unknown-none-elf", "-std=gnu11", "-ffreestanding", "-fno-pie", "-fno-pic",
                 "-fno-stack-protector", "-fno-builtin", "-nostdlib", "-mno-sse", "-mno-mmx", "-mno-80387",
                 "-mgeneral-regs-only", "-fno-asynchronous-unwind-tables", "-O2", "-Wall", "-Wextra", "-Werror"]
UEFI_CFLAGS = ["--target=x86_64-unknown-windows", "-ffreestanding", "-fshort-wchar", "-mno-red-zone",
               "-fno-stack-protector", "-fno-builtin", "-mno-stack-arg-probe", "-O2", "-Wall", "-Wextra", "-Werror"]
MAX_KERNEL = 0x70000


def find(tool):
    """Trouve un outil, y compris dans les dossiers d'installation habituels de Windows."""
    exe = tool + (".exe" if os.name == "nt" else "")
    p = shutil.which(tool)
    if p:
        return p
    for d in (r"C:\Program Files\LLVM\bin", r"C:\Program Files\NASM", os.path.expandvars(r"%LOCALAPPDATA%\bin\NASM")):
        if os.path.isfile(os.path.join(d, exe)):
            return os.path.join(d, exe)
    sys.exit(f"ERREUR : outil introuvable : {tool}  (voir compiler-windows.ps1 pour l'installer)")


def run(*args):
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True)
    if r.returncode:
        sys.stdout.write(r.stdout + r.stderr)
        sys.exit(f"ERREUR pendant : {' '.join(map(str, args[:3]))} ...")


def newer(target, *sources):
    if not os.path.exists(target):
        return True
    t = os.path.getmtime(target)
    return any(os.path.getmtime(s) > t for s in sources)


def bin2c(src, dst, name):
    data = open(src, "rb").read()
    with open(dst, "w") as f:
        f.write(f"static const unsigned char {name}[{len(data)}] = {{{','.join(map(str, data))}}};\n")


def main():
    ap = argparse.ArgumentParser(description="Compile Hermès OS")
    ap.add_argument("--sortie", default=os.path.join(ROOT, "build"))
    out = os.path.abspath(ap.parse_args().sortie)
    clang, nasm, lld, lldlink, objcopy = (find(t) for t in ("clang", "nasm", "ld.lld", "lld-link", "llvm-objcopy"))
    J = os.path.join
    K, U = J(ROOT, "kernel"), J(ROOT, "user")
    for d in ("", "obj", "u", "bin", "uefi"):
        os.makedirs(J(out, d), exist_ok=True)
    headers = [J(K, "hermes.h"), J(K, "cp437.h")]

    # ---------- noyau ----------
    print("[1/5] noyau")
    objs = []
    for asm in ("entry.asm", "isr.asm"):
        o = J(out, "obj", asm.replace(".asm", ".o"))
        if newer(o, J(K, asm)):
            run(nasm, "-f", "elf32", J(K, asm), "-o", o)
        objs.append(o)
    for c in sorted(f for f in os.listdir(K) if f.endswith(".c")):
        o = J(out, "obj", c[:-2] + ".o")
        if newer(o, J(K, c), *headers):
            run(clang, *KERNEL_CFLAGS, "-c", J(K, c), "-o", o)
        objs.append(o)
    elf, kbin = J(out, "kernel.elf"), J(out, "kernel.bin")
    run(lld, "-m", "elf_i386", "-T", J(K, "linker.ld"), "-nostdlib", "-z", "noexecstack", *objs, "-o", elf)
    run(objcopy, "-O", "binary", elf, kbin)
    ksize = os.path.getsize(kbin)
    if ksize > MAX_KERNEL:
        sys.exit(f"ERREUR : noyau trop gros ({ksize} > {MAX_KERNEL})")

    # ---------- image BIOS ----------
    print("[2/5] image BIOS")
    boot = J(out, "boot.bin")
    run(nasm, "-f", "bin", f"-DKERNEL_SECTORS={(ksize + 511) // 512}", J(ROOT, "boot", "boot.asm"), "-o", boot)
    img = open(boot, "rb").read() + open(kbin, "rb").read()
    img += bytes(-len(img) % 512)
    open(J(out, "hermes.img"), "wb").write(img)

    # ---------- programmes ----------
    print("[3/5] programmes")
    uflags = KERNEL_CFLAGS + ["-DUSERLAND"]
    ulib = [J(out, "u", "crt0.o"), J(out, "u", "ulib.o"), J(out, "u", "lib.o")]
    run(nasm, "-f", "elf32", J(U, "crt0.asm"), "-o", ulib[0])
    run(clang, *uflags, "-c", J(U, "ulib.c"), "-o", ulib[1])
    run(clang, *uflags, "-c", J(K, "lib.c"), "-o", ulib[2])
    progs = []
    for c in sorted(f for f in os.listdir(J(U, "prog")) if f.endswith(".c")):
        name = c[:-2]
        o, exe = J(out, "u", name + ".o"), J(out, "bin", name)
        run(clang, *uflags, "-c", J(U, "prog", c), "-o", o)
        run(lld, "-m", "elf_i386", "-T", J(U, "user.ld"), "-nostdlib", "-s", "-z", "noexecstack", *ulib, o, "-o", exe)
        progs.append(exe)
    print("      " + " ".join(os.path.basename(p) for p in progs))

    # ---------- chargeur UEFI ----------
    print("[4/5] chargeur UEFI")
    tb, th = J(out, "uefi", "trampoline.bin"), J(out, "uefi", "trampoline.h")
    run(nasm, "-f", "bin", J(ROOT, "boot", "uefi", "trampoline.asm"), "-o", tb)
    bin2c(tb, th, "trampoline_bin")
    lo, efi = J(out, "uefi", "loader.o"), J(out, "uefi", "BOOTX64.EFI")
    run(clang, *UEFI_CFLAGS, "-I", J(out, "uefi"), "-c", J(ROOT, "boot", "uefi", "loader.c"), "-o", lo)
    run(lldlink, "-subsystem:efi_application", "-entry:efi_main", "-nodefaultlib", f"-out:{efi}", lo)

    # ---------- partition EFI + disque des programmes ----------
    print("[5/5] partition EFI")
    disk = J(out, "uefi", "disque.img")
    fs = hmfs.format_image(disk, 16, "hermes")
    fs.create("/bin", hmfs.FS_DIR)
    for p in progs:
        ino = fs.create("/bin/" + os.path.basename(p), hmfs.FS_FILE)
        fs.write_data(ino, open(p, "rb").read())
    fs.create("/documents", hmfs.FS_DIR)
    ino = fs.create("/documents/README.md", hmfs.FS_FILE)
    fs.write_data(ino, open(J(ROOT, "README.md"), "rb").read())
    fs.write_super()
    fs.f.close()
    esp = J(out, "esp")
    os.makedirs(J(esp, "EFI", "BOOT"), exist_ok=True)
    os.makedirs(J(esp, "EFI", "hermes"), exist_ok=True)
    shutil.copy(efi, J(esp, "EFI", "BOOT", "BOOTX64.EFI"))
    shutil.copy(efi, J(esp, "EFI", "hermes", "hermes.efi"))
    shutil.copy(kbin, J(esp, "EFI", "hermes", "kernel.bin"))
    shutil.copy(disk, J(esp, "EFI", "hermes", "disque.img"))
    print(f"\nTerminé. Noyau : {ksize} octets, {len(progs)} programmes.")
    print(f"  Image BIOS      : {J(out, 'hermes.img')}")
    print(f"  Partition EFI   : {esp}")


if __name__ == "__main__":
    main()
