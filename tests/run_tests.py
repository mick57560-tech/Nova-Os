#!/usr/bin/env python3
"""Hermès OS - tests de bout en bout dans QEMU.

Démarre l'image, pilote le shell via le port série, vérifie les réponses,
redémarre sur le même disque pour vérifier la persistance, puis fait
contrôler le disque par l'implémentation indépendante tools/hmfs.py.
Option : --capture dossier/  (captures de l'écran VGA réel).
Code de sortie 0 si tout passe.
"""
import os, re, select, shutil, socket, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
import hmfs  # noqa: E402

ANSI = re.compile(rb"\x1b\[[0-9;]*[A-Za-z]")
PROMPT = re.compile(r"hermès:[^\n]*?> ".encode())


class VM:
    def __init__(self, image, disk=None):
        self.tmp = tempfile.mkdtemp(prefix="hermes-")
        self.mon_path = os.path.join(self.tmp, "mon.sock")
        drives = ["-drive", f"format=raw,file={image}"]
        if disk:
            drives += ["-drive", f"format=raw,file={disk},index=1"]
        self.p = subprocess.Popen(
            ["qemu-system-i386", *drives, "-display", "none", "-serial", "stdio",
             "-monitor", f"unix:{self.mon_path},server,nowait", "-no-reboot"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.buf = b""

    def _clean(self, b):
        return ANSI.sub(b"", b).decode("utf-8", "replace").replace("\r", "")

    def read_until(self, pattern, timeout=10.0):
        """pattern : texte ou expression régulière (octets) ; renvoie le texte lu jusque-là inclus."""
        rx = pattern if isinstance(pattern, re.Pattern) else re.compile(re.escape(pattern.encode()))
        end = time.time() + timeout
        while time.time() < end:
            m = rx.search(self.buf)
            if m:
                out, self.buf = self.buf[:m.end()], self.buf[m.end():]
                return self._clean(out)
            r, _, _ = select.select([self.p.stdout], [], [], 0.1)
            if r:
                chunk = os.read(self.p.stdout.fileno(), 4096)
                if not chunk:
                    break
                self.buf += chunk
        raise TimeoutError(f"attendu {rx.pattern!r}, reçu : {self._clean(self.buf)[-600:]!r}")

    def boot(self):
        return self.read_until(PROMPT, 20)

    def cmd(self, line, timeout=10.0):
        self.send(line)
        out = self.read_until(PROMPT, timeout)
        out = out[out.index("\n") + 1:] if "\n" in out else ""   # retire l'écho de la commande
        return PROMPT.sub(b"", out.encode()).decode()            # et l'invite finale

    def send(self, line):
        self.p.stdin.write(line.encode() + b"\r")
        self.p.stdin.flush()

    def monitor(self, command):
        s = socket.socket(socket.AF_UNIX)
        s.connect(self.mon_path)
        s.recv(4096)
        s.sendall(command.encode() + b"\n")
        time.sleep(0.5)
        s.close()

    def screenshot(self, png):
        ppm = os.path.join(self.tmp, "screen.ppm")
        self.monitor(f"screendump {ppm}")
        from PIL import Image
        img = Image.open(ppm)
        img.resize((img.width * 2, img.height * 2), Image.NEAREST).save(png)

    def shutdown(self, timeout=10):
        self.send("eteindre")
        return self.p.wait(timeout=timeout)

    def close(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait()
        shutil.rmtree(self.tmp, ignore_errors=True)


results = []


def check(name, cond, detail=""):
    results.append(bool(cond))
    print(f"  [{'OK' if cond else 'ECHEC'}] {name}" + ("" if cond else f"\n        -> {detail!r}"))


def section(title):
    print(f"\n== {title} ==")


def run(fn, *args):
    """Exécute un groupe de tests ; une erreur inattendue compte comme un échec."""
    try:
        fn(*args)
    except Exception as e:  # noqa: BLE001
        check(f"{fn.__name__} : exception", False, f"{type(e).__name__}: {e}")


# ---------------------------------------------------------------------------
def t_base(image, capture):
    section("Noyau, shell, processus (sans disque de données)")
    vm = VM(image)
    try:
        boot = vm.boot()
        check("démarrage jusqu'au shell", "Tapez « aide »" in boot, boot)
        check("9 sous-systèmes initialisés", boot.count("[ OK ]") == 9, boot)
        check("sans disque : repli sur un disque en mémoire", "disque en mémoire (volatil)" in boot, boot)

        out = vm.cmd("test", 20)
        check("autotests du noyau", "tous les tests sont passés" in out, out)
        out = vm.cmd("aide")
        check("aide liste les commandes", all(c in out for c in ("info", "mkdir", "formater", "eteindre")), out)
        check("calc 6 * 7 = 42", vm.cmd("calc 6 * 7").strip() == "42")
        check("calc gère la division par zéro", "division par zéro" in vm.cmd("calc 1 / 0"))
        out = vm.cmd('echo "un  deux" trois')
        check("echo avec guillemets", out.strip() == "un  deux trois", out)
        out = vm.cmd("heure")
        check("horloge CMOS lisible", re.search(r"\d{4}, \d\d:\d\d:\d\d", out), out)
        out = vm.cmd("mem")
        check("carte mémoire E820", "utilisable" in out and "Pages physiques" in out, out)
        check("commande inconnue signalée", "commande inconnue" in vm.cmd("inconnue"))
        out = vm.cmd("echo xé\x7fok")
        check("effacement arrière UTF-8", out.endswith("xok\n"), out)

        out = vm.cmd("ps")
        check("ps : shell + repos", "shell" in out and "repos" in out and "2 tâche(s)" in out, out)
        out = vm.cmd("lancer premiers") + vm.cmd("lancer compteur") + vm.cmd("lancer horloge")
        check("lancer 3 programmes", out.count("lancé") == 3, out)
        vm.cmd("attendre 1500")
        out = vm.cmd("ps")
        m = re.search(r"(\d+)  premiers\s+prête\s+(\d+)%", out)
        check("ps : 5 tâches, « premiers » consomme le CPU", "5 tâche(s)" in out and m and int(m.group(2)) > 10, out)
        check("le shell reste réactif pendant le calcul", vm.cmd("calc 2 + 2").strip() == "4")
        if capture:
            vm.cmd("aide")
            vm.cmd("ps")
            vm.cmd("attendre 300")
            vm.screenshot(os.path.join(capture, "multitache.png"))
        out = vm.cmd(f"tuer {m.group(1) if m else 99}") + vm.cmd("tuer 0")
        check("tuer une tâche / shell protégé", "arrêtée" in out and "protégée" in out, out)
        out = vm.cmd("ps")
        check("ps : 4 tâches après tuer", "4 tâche(s)" in out and "premiers" not in out, out)
    finally:
        vm.close()

    for cmd, expect, name in [
        ("nul", ["Défaut de page", "page absente", "CR2=0x00000000"], "pointeur NULL -> défaut de page"),
        ("panique", ["EXCEPTION 0 : Division par zéro"], "exception processeur interceptée"),
    ]:
        vm = VM(image)
        try:
            vm.boot()
            vm.send(cmd)
            out = vm.read_until("Système arrêté.", 10)
            check(name, all(e in out for e in expect), out)
        finally:
            vm.close()


def t_disk(image, tmpdir, capture):
    section("Disque persistant HermèsFS")
    disk = os.path.join(tmpdir, "disque.img")

    # 1. disque préparé depuis le PC, lu par Hermès
    fs = hmfs.format_image(disk, 16, "essai")
    fs.create("/depuis-pc", hmfs.FS_DIR)
    ino = fs.create("/depuis-pc/accents.txt", hmfs.FS_FILE)
    fs.write_data(ino, "Préparé sur le PC : àéèçù\n".encode())
    big = bytes((i * 7) % 251 for i in range(300_000))           # > 12 blocs : utilise le bloc indirect
    ino = fs.create("/depuis-pc/gros.bin", hmfs.FS_FILE)
    fs.write_data(ino, big)
    fs.write_super()
    fs.f.close()

    vm = VM(image, disk)
    try:
        boot = vm.boot()
        check("montage automatique au démarrage", "HermèsFS « essai » monté depuis hd1" in boot, boot)
        out = vm.cmd("cat /depuis-pc/accents.txt")
        check("lecture d'un fichier écrit par le PC (UTF-8)", out == "Préparé sur le PC : àéèçù\n", out)
        out = vm.cmd("ls /depuis-pc")
        check("ls : taille d'un fichier de 300 Ko (bloc indirect)", "292 Kio" in out and "2 fichier(s)" in out, out)
        out = vm.cmd("formater hd0")
        check("formater refuse le disque système", "refusé" in out, out)

        # 2. session de travail
        for c in ["mkdir projets", "mkdir projets/hermes", "cd projets/hermes",
                  "ecrire notes.txt première ligne", "ajouter notes.txt deuxième ligne",
                  "cp notes.txt copie.txt", "mkdir /archives", "mv /projets/hermes /archives",
                  "cd /", "cp /depuis-pc/gros.bin /archives/gros-copie.bin",
                  "ecrire /temp.txt à effacer", "rm /temp.txt"]:
            out = vm.cmd(c, 20)
            check(f"« {c} » sans erreur", out.strip() == "", out)
        out = vm.cmd("pwd")
        check("pwd", out.strip() == "/", out)
        out = vm.cmd("cd /archives/hermes")
        out = vm.cmd("pwd")
        check("cd + pwd dans un dossier déplacé", out.strip() == "/archives/hermes", out)
        out = vm.cmd("cat copie.txt")
        check("cp : contenu identique", out == "première ligne\ndeuxième ligne\n", out)
        out = vm.cmd("rm /archives")
        check("rm refuse un dossier non vide", "dossier non vide" in out, out)
        out = vm.cmd("mv /archives /archives/hermes")
        check("mv refuse de mettre un dossier dans lui-même", "impossible" in out, out)
        out = vm.cmd("cat /nexiste/pas")
        check("erreur claire sur chemin absent", "introuvable" in out, out)
        out = vm.cmd("cd /")
        if capture:
            vm.cmd("efface")
            vm.cmd("arbre /")
            vm.cmd("ls /archives/hermes")
            vm.cmd("df")
            vm.screenshot(os.path.join(capture, "disque.png"))
        check("extinction propre", vm.shutdown() == 0)
    finally:
        vm.close()

    # 3. redémarrage complet sur le même disque
    vm = VM(image, disk)
    try:
        vm.boot()
        out = vm.cmd("cat /archives/hermes/notes.txt")
        check("APRÈS REDÉMARRAGE : fichier toujours là", out == "première ligne\ndeuxième ligne\n", out)
        out = vm.cmd("arbre /")
        check("APRÈS REDÉMARRAGE : arborescence intacte",
              all(x in out for x in ("archives/", "hermes/", "notes.txt", "copie.txt", "gros-copie.bin"))
              and "projets/" in out and "temp.txt" not in out, out)
        out = vm.cmd("test", 30)
        check("autotests sur le disque réel", "tous les tests sont passés" in out, out)
        vm.shutdown()
    finally:
        vm.close()

    # 4. le PC relit et contrôle le disque écrit par Hermès
    fs = hmfs.HMFS(disk)
    errors, ninodes, nblocks = fs.verify()
    check(f"contrôle de cohérence indépendant ({ninodes} inœuds, {nblocks} blocs)", not errors, errors)
    data = fs.read(fs.inode(fs.lookup("/archives/gros-copie.bin")))
    check("copie de 300 Ko identique octet pour octet (lue par le PC)", data == big, len(data))
    data = fs.read(fs.inode(fs.lookup("/archives/hermes/notes.txt")))
    check("fichier écrit par Hermès lu par le PC", data == "première ligne\ndeuxième ligne\n".encode(), data)
    fs.f.close()

    # 5. disque vierge : formatage depuis Hermès
    blank = os.path.join(tmpdir, "vierge.img")
    with open(blank, "wb") as f:
        f.truncate(8 << 20)
    vm = VM(image, blank)
    try:
        boot = vm.boot()
        check("disque vierge : non monté, repli en mémoire", "disque en mémoire" in boot, boot)
        out = vm.cmd("formater hd1 neuf", 30)
        check("formater hd1 depuis Hermès", "est monté" in out, out)
        vm.cmd("ecrire /ok.txt formaté par Hermès")
        vm.shutdown()
    finally:
        vm.close()
    fs = hmfs.HMFS(blank)
    errors, _, _ = fs.verify()
    check("disque formaté par Hermès : cohérent et lisible par le PC",
          not errors and fs.label == "neuf"
          and fs.read(fs.inode(fs.lookup("/ok.txt"))) == "formaté par Hermès\n".encode(), errors)
    fs.f.close()


def main():
    image = sys.argv[1] if len(sys.argv) > 1 else "build/hermes.img"
    capture = sys.argv[sys.argv.index("--capture") + 1] if "--capture" in sys.argv else None
    tmpdir = tempfile.mkdtemp(prefix="hermes-disques-")
    try:
        run(t_base, image, capture)
        run(t_disk, image, tmpdir, capture)
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)
    ok = sum(results)
    print(f"\n{ok}/{len(results)} tests réussis")
    sys.exit(0 if ok == len(results) else 1)


if __name__ == "__main__":
    main()
