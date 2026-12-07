#!/usr/bin/env python3
"""HermèsFS côté PC : créer, lire, remplir et vérifier un disque Hermès OS.

    hmfs.py formater  disque.img [taille_Mio] [nom]
    hmfs.py ls        disque.img [chemin]
    hmfs.py arbre     disque.img
    hmfs.py cat       disque.img /chemin
    hmfs.py mettre    disque.img fichier_local /chemin   (copie vers le disque)
    hmfs.py mkdir     disque.img /chemin
    hmfs.py verifier  disque.img                          (contrôle de cohérence)

Implémentation indépendante du noyau (kernel/hmfs.c) : sert aussi d'arbitre
dans les tests pour vérifier ce que le système a réellement écrit.
"""
import os, struct, sys, time

BS = 4096
MAGIC = 0x53464D48
VERSION = 1
NDIRECT = 12
NINDIRECT = BS // 4
IPB = BS // 64
DIRENT = 32
ROOT = 1
FS_FILE, FS_DIR = 1, 2
SUPER_FMT = "<12I32s"
INODE_FMT = "<HHII12II"


class FSError(Exception):
    pass


class HMFS:
    def __init__(self, path):
        self.f = open(path, "r+b")
        raw = self.block(0)
        v = struct.unpack_from(SUPER_FMT, raw)
        (self.magic, self.version, self.block_count, self.inode_count, self.bmap_start, self.bmap_blocks,
         self.itable_start, self.itable_blocks, self.data_start, self.root_ino, self.free_blocks,
         self.free_inodes) = v[:12]
        self.label = v[12].split(b"\0")[0].decode("utf-8", "replace")
        if self.magic != MAGIC or self.version != VERSION:
            raise FSError("pas un disque HermèsFS")

    # ---- E/S ----
    def block(self, n):
        self.f.seek(n * BS)
        return bytearray(self.f.read(BS).ljust(BS, b"\0"))

    def put_block(self, n, data):
        assert len(data) == BS
        self.f.seek(n * BS)
        self.f.write(data)

    def write_super(self):
        b = bytearray(BS)
        struct.pack_into(SUPER_FMT, b, 0, MAGIC, VERSION, self.block_count, self.inode_count, self.bmap_start,
                         self.bmap_blocks, self.itable_start, self.itable_blocks, self.data_start, self.root_ino,
                         self.free_blocks, self.free_inodes, self.label.encode()[:31])
        self.put_block(0, b)

    # ---- inœuds ----
    def inode(self, ino):
        b = self.block(self.itable_start + ino // IPB)
        t, links, size, mtime, *rest = struct.unpack_from(INODE_FMT, b, (ino % IPB) * 64)
        return {"type": t, "links": links, "size": size, "mtime": mtime, "direct": list(rest[:12]), "indirect": rest[12]}

    def put_inode(self, ino, i):
        n = self.itable_start + ino // IPB
        b = self.block(n)
        struct.pack_into(INODE_FMT, b, (ino % IPB) * 64, i["type"], i["links"], i["size"], i["mtime"],
                         *i["direct"], i["indirect"])
        self.put_block(n, b)

    def file_blocks(self, i):
        """Liste des blocs de données (0 = trou), puis le bloc indirect éventuel."""
        blocks = list(i["direct"])
        if i["indirect"]:
            blocks += list(struct.unpack("<%dI" % NINDIRECT, self.block(i["indirect"])))
        return blocks

    def read(self, i):
        out = bytearray()
        for b in self.file_blocks(i)[: (i["size"] + BS - 1) // BS]:
            out += self.block(b) if b else bytes(BS)
        return bytes(out[: i["size"]])

    def entries(self, i):
        data = self.read(i)
        for o in range(0, len(data), DIRENT):
            ino, name = struct.unpack_from("<I28s", data, o)
            if ino:
                yield name.split(b"\0")[0].decode("utf-8", "replace"), ino

    def lookup(self, path):
        ino = ROOT
        for comp in [c for c in path.split("/") if c]:
            i = self.inode(ino)
            if i["type"] != FS_DIR:
                raise FSError(f"{comp} : n'est pas un dossier")
            d = dict(self.entries(i))
            if comp not in d:
                raise FSError(f"{path} : introuvable")
            ino = d[comp]
        return ino

    # ---- allocation (pour « mettre » et « mkdir ») ----
    def balloc(self):
        for bb in range(self.bmap_blocks):
            bm = self.block(self.bmap_start + bb)
            for k in range(BS * 8):
                blk = bb * BS * 8 + k
                if blk >= self.block_count:
                    break
                if not bm[k // 8] & (1 << (k % 8)):
                    bm[k // 8] |= 1 << (k % 8)
                    self.put_block(self.bmap_start + bb, bm)
                    self.put_block(blk, bytearray(BS))
                    self.free_blocks -= 1
                    return blk
        raise FSError("disque plein")

    def ialloc(self, t):
        for ino in range(1, self.inode_count):
            if self.inode(ino)["type"] == 0:
                self.free_inodes -= 1
                i = {"type": t, "links": 2 if t == FS_DIR else 1, "size": 0, "mtime": int(time.time()),
                     "direct": [0] * 12, "indirect": 0}
                self.put_inode(ino, i)
                return ino
        raise FSError("plus d'inœud libre")

    def write_data(self, ino, data):
        i = self.inode(ino)
        nblocks = (len(data) + BS - 1) // BS
        if nblocks > NDIRECT + NINDIRECT:
            raise FSError("fichier trop gros")
        ind = []
        for n in range(nblocks):
            b = self.balloc()
            chunk = bytearray(data[n * BS:(n + 1) * BS]).ljust(BS, b"\0")
            self.put_block(b, chunk)
            if n < NDIRECT:
                i["direct"][n] = b
            else:
                ind.append(b)
        if ind:
            i["indirect"] = self.balloc()
            self.put_block(i["indirect"], bytearray(struct.pack("<%dI" % len(ind), *ind)).ljust(BS, b"\0"))
        i["size"] = len(data)
        i["mtime"] = int(time.time())
        self.put_inode(ino, i)

    def dir_add(self, dino, name, ino):
        d = self.inode(dino)
        data = bytearray(self.read(d))
        entry = struct.pack("<I28s", ino, name.encode()[:27])
        for o in range(0, len(data), DIRENT):
            if struct.unpack_from("<I", data, o)[0] == 0:
                data[o:o + DIRENT] = entry
                break
        else:
            data += entry
        # réécrit le dossier (libère d'abord ses anciens blocs)
        self.free_file(d)
        self.put_inode(dino, d)
        self.write_data(dino, bytes(data))

    def free_file(self, i):
        blocks = [b for b in i["direct"] if b]
        if i["indirect"]:
            blocks += [b for b in struct.unpack("<%dI" % NINDIRECT, self.block(i["indirect"])) if b]
            blocks.append(i["indirect"])
        for b in blocks:
            bb, k = divmod(b, BS * 8)
            bm = self.block(self.bmap_start + bb)
            bm[k // 8] &= ~(1 << (k % 8)) & 0xFF
            self.put_block(self.bmap_start + bb, bm)
            self.free_blocks += 1
        i["direct"], i["indirect"], i["size"] = [0] * 12, 0, 0

    def create(self, path, t):
        parent, _, name = path.rstrip("/").rpartition("/")
        pino = self.lookup(parent or "/")
        if name in dict(self.entries(self.inode(pino))):
            raise FSError(f"{path} : existe déjà")
        if not name or len(name.encode()) > 27:
            raise FSError(f"{path} : nom invalide")
        ino = self.ialloc(t)
        if t == FS_DIR:
            self.write_data(ino, struct.pack("<I28s", ino, b".") + struct.pack("<I28s", pino, b".."))
            p = self.inode(pino)
            p["links"] += 1
            self.put_inode(pino, p)
        self.dir_add(pino, name, ino)
        self.write_super()
        return ino

    # ---- contrôle de cohérence ----
    def verify(self):
        errors = []
        used = set(range(self.data_start))
        links = {}
        seen_inodes = set()

        def walk(ino, parent, path, depth=0):
            if ino in seen_inodes:
                errors.append(f"{path} : inœud {ino} atteint deux fois (cycle ?)")
                return
            seen_inodes.add(ino)
            i = self.inode(ino)
            if i["type"] not in (FS_FILE, FS_DIR):
                errors.append(f"{path} : inœud {ino} de type invalide {i['type']}")
                return
            nb = (i["size"] + BS - 1) // BS
            fb = self.file_blocks(i)
            for idx, b in enumerate(fb[:NDIRECT + NINDIRECT]):
                if not b:
                    continue
                if idx >= nb:
                    errors.append(f"{path} : bloc {b} au-delà de la taille")
                if b < self.data_start or b >= self.block_count:
                    errors.append(f"{path} : bloc {b} hors zone de données")
                elif b in used:
                    errors.append(f"{path} : bloc {b} utilisé deux fois")
                used.add(b)
            if i["indirect"]:
                if i["indirect"] in used:
                    errors.append(f"{path} : bloc indirect {i['indirect']} utilisé deux fois")
                used.add(i["indirect"])
            if i["type"] == FS_DIR:
                ents = list(self.entries(i))
                if ents[:2] != [(".", ino), ("..", parent)]:
                    errors.append(f"{path} : « . » / « .. » incorrects : {ents[:2]}")
                subdirs = 0
                for name, child in ents[2:]:
                    links[child] = links.get(child, 0) + 1
                    ci = self.inode(child)
                    if ci["type"] == FS_DIR:
                        subdirs += 1
                    walk(child, ino, path.rstrip("/") + "/" + name, depth + 1)
                if i["links"] != 2 + subdirs:
                    errors.append(f"{path} : {i['links']} liens au lieu de {2 + subdirs}")

        walk(ROOT, ROOT, "/")
        for ino, n in links.items():
            i = self.inode(ino)
            if i["type"] == FS_FILE and i["links"] != n:
                errors.append(f"inœud {ino} : {i['links']} liens au lieu de {n}")
        # bitmap = ensemble exact des blocs utilisés
        marked = set()
        for bb in range(self.bmap_blocks):
            bm = self.block(self.bmap_start + bb)
            for k in range(BS * 8):
                blk = bb * BS * 8 + k
                if blk < self.block_count and bm[k // 8] & (1 << (k % 8)):
                    marked.add(blk)
        if marked - used:
            errors.append(f"{len(marked - used)} bloc(s) marqué(s) occupé(s) mais orphelin(s) : {sorted(marked - used)[:8]}")
        if used - marked:
            errors.append(f"{len(used - marked)} bloc(s) utilisé(s) mais marqué(s) libre(s) : {sorted(used - marked)[:8]}")
        if self.free_blocks != self.block_count - len(marked):
            errors.append(f"super-bloc : {self.free_blocks} blocs libres annoncés, {self.block_count - len(marked)} réels")
        allocated = {ino for ino in range(1, self.inode_count) if self.inode(ino)["type"]}
        if allocated - seen_inodes:
            errors.append(f"inœud(s) alloué(s) mais inaccessible(s) : {sorted(allocated - seen_inodes)[:8]}")
        if self.free_inodes != self.inode_count - 1 - len(allocated):
            errors.append(f"super-bloc : {self.free_inodes} inœuds libres annoncés, {self.inode_count - 1 - len(allocated)} réels")
        return errors, len(seen_inodes), len(used)


def format_image(path, size_mib=32, label="hermes"):
    blocks = size_mib * 1024 * 1024 // BS
    inode_count = max(IPB, (blocks // 4 + IPB - 1) // IPB * IPB)
    bmap_blocks = (blocks + BS * 8 - 1) // (BS * 8)
    itable_start = 1 + bmap_blocks
    data_start = itable_start + inode_count // IPB
    with open(path, "wb") as f:
        f.truncate(blocks * BS)
    sb = bytearray(BS)
    struct.pack_into(SUPER_FMT, sb, 0, MAGIC, VERSION, blocks, inode_count, 1, bmap_blocks, itable_start,
                     inode_count // IPB, data_start, ROOT, blocks - data_start, inode_count - 2, label.encode()[:31])
    with open(path, "r+b") as f:
        f.write(sb)
        for bb in range(bmap_blocks):
            bm = bytearray(BS)
            for k in range(BS * 8):
                blk = bb * BS * 8 + k
                if blk < data_start or blk >= blocks:
                    bm[k // 8] |= 1 << (k % 8)
            f.seek((1 + bb) * BS)
            f.write(bm)
    fs = HMFS(path)
    fs.put_inode(ROOT, {"type": FS_DIR, "links": 2, "size": 0, "mtime": int(time.time()), "direct": [0] * 12, "indirect": 0})
    fs.write_data(ROOT, struct.pack("<I28s", ROOT, b".") + struct.pack("<I28s", ROOT, b".."))
    fs.write_super()
    return fs


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    cmd, img, args = argv[1], argv[2], argv[3:]
    try:
        if cmd == "formater":
            fs = format_image(img, int(args[0]) if args else 32, args[1] if len(args) > 1 else "hermes")
            print(f"{img} : HermèsFS « {fs.label} », {fs.block_count} blocs, {fs.inode_count - 1} inœuds")
            return 0
        fs = HMFS(img)
        if cmd == "ls":
            ino = fs.lookup(args[0] if args else "/")
            for name, child in fs.entries(fs.inode(ino)):
                if name in (".", ".."):
                    continue
                i = fs.inode(child)
                kind = "d" if i["type"] == FS_DIR else "-"
                print(f"{kind} {i['size']:>9}  {time.strftime('%d/%m/%Y %H:%M', time.gmtime(i['mtime']))}  {name}")
        elif cmd == "arbre":
            def rec(ino, prefix):
                ents = [e for e in fs.entries(fs.inode(ino)) if e[0] not in (".", "..")]
                for k, (name, child) in enumerate(ents):
                    last = k == len(ents) - 1
                    d = fs.inode(child)["type"] == FS_DIR
                    print(prefix + ("└── " if last else "├── ") + name + ("/" if d else ""))
                    if d:
                        rec(child, prefix + ("    " if last else "│   "))
            print(f"/ ({fs.label})")
            rec(ROOT, "")
        elif cmd == "cat":
            i = fs.inode(fs.lookup(args[0]))
            if i["type"] != FS_FILE:
                raise FSError(f"{args[0]} : n'est pas un fichier")
            sys.stdout.buffer.write(fs.read(i))
        elif cmd == "mettre":
            data = open(args[0], "rb").read()
            try:
                ino = fs.lookup(args[1])
                i = fs.inode(ino)
                if i["type"] != FS_FILE:
                    raise FSError(f"{args[1]} : est un dossier")
                fs.free_file(i)
                fs.put_inode(ino, i)
            except FSError as e:
                if "introuvable" not in str(e):
                    raise
                ino = fs.create(args[1], FS_FILE)
            fs.write_data(ino, data)
            fs.write_super()
        elif cmd == "mkdir":
            fs.create(args[0], FS_DIR)
        elif cmd == "verifier":
            errors, ninodes, nblocks = fs.verify()
            for e in errors:
                print("ERREUR :", e)
            print(f"{img} : {ninodes} inœud(s), {nblocks} bloc(s) utilisés, "
                  + ("cohérent" if not errors else f"{len(errors)} erreur(s)"))
            return 1 if errors else 0
        else:
            print(__doc__)
            return 2
    except FSError as e:
        print("hmfs :", e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
