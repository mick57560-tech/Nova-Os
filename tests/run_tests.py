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
    def __init__(self, image, disk=None, extra=()):
        self.tmp = tempfile.mkdtemp(prefix="hermes-")
        self.mon_path = os.path.join(self.tmp, "mon.sock")
        drives = ["-drive", f"format=raw,file={image}"]
        if disk:
            drives += ["-drive", f"format=raw,file={disk},index=1"]
        self.p = subprocess.Popen(
            ["qemu-system-i386", *drives, "-display", "none", "-serial", "stdio",
             "-monitor", f"unix:{self.mon_path},server,nowait", "-no-reboot", *extra],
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
        time.sleep(0.5 if command.startswith("screendump") else 0.08)
        s.close()

    def screenshot(self, png):
        ppm = os.path.join(self.tmp, "screen.ppm")
        self.monitor(f"screendump {ppm}")
        from PIL import Image
        img = Image.open(ppm)
        img.resize((img.width * 2, img.height * 2), Image.NEAREST).save(png)

    # ---- écran et souris réels (via le moniteur QEMU) ----
    def pixel_grab(self):
        ppm = os.path.join(self.tmp, "raw.ppm")
        self.monitor(f"screendump {ppm}")
        from PIL import Image
        return Image.open(ppm).convert("RGB")

    # QEMU garde le reste d'un grand déplacement jusqu'à l'événement suivant :
    # on avance donc par pas d'au plus 250 (un paquet PS/2)
    def _move(self, dx, dy):
        while dx or dy:
            sx = max(-250, min(250, dx)); sy = max(-250, min(250, dy))
            self.monitor(f"mouse_move {sx} {sy}")
            dx -= sx; dy -= sy

    def mouse_home(self):
        self._move(-1100, -800)
        self.mx = self.my = 0

    def mouse_to(self, x, y):
        self._move(x - self.mx, y - self.my)
        self.mx, self.my = x, y

    def click(self, x, y):
        self.mouse_to(x, y)
        self.monitor("mouse_button 1")
        self.monitor("mouse_button 0")

    def windows(self):
        """{titre: (id, x, y, l, h, type)} d'après la commande « fenetres »"""
        res = {}
        for line in self.cmd("fenetres").splitlines():
            m = re.match(r"\s+(\d+)\s+(.+?)\s+(-?\d+)\s+(-?\d+)\s+(\d+)\s+(\d+)\s+(noyau|programme)", line)
            if m:
                res[m.group(2).strip()] = (int(m.group(1)), int(m.group(3)), int(m.group(4)), int(m.group(5)), int(m.group(6)), m.group(7))
        return res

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
        check("14 sous-systèmes initialisés (dont réseau)", boot.count("[ OK ]") == 14, boot)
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
        check("ps : shell, repos, bureau, réseau", "shell" in out and "repos" in out and "4 tâche(s)" in out, out)
        out = vm.cmd("lancer premiers") + vm.cmd("lancer compteur") + vm.cmd("lancer horloge")
        check("lancer 3 programmes", out.count("lancé") == 3, out)
        vm.cmd("attendre 1500")
        out = vm.cmd("ps")
        m = re.search(r"(\d+)  premiers\s+noyau\s+prête\s+(\d+)%", out)
        check("ps : 7 tâches, « premiers » consomme le CPU", "7 tâche(s)" in out and m and int(m.group(2)) > 10, out)
        check("le shell reste réactif pendant le calcul", vm.cmd("calc 2 + 2").strip() == "4")
        if capture:
            vm.cmd("aide")
            vm.cmd("ps")
            vm.cmd("attendre 300")
            vm.screenshot(os.path.join(capture, "multitache.png"))
        out = vm.cmd(f"tuer {m.group(1) if m else 99}") + vm.cmd("tuer 0")
        check("tuer une tâche / shell protégé", "arrêtée" in out and "protégée" in out, out)
        out = vm.cmd("ps")
        check("ps : 6 tâches après tuer", "6 tâche(s)" in out and "premiers" not in out, out)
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


BIN = os.path.join(HERE, "..", "build", "bin")


def make_disk(path, label="programmes"):
    fs = hmfs.format_image(path, 16, label)
    fs.create("/bin", hmfs.FS_DIR)
    for name in sorted(os.listdir(BIN)):
        ino = fs.create("/bin/" + name, hmfs.FS_FILE)
        fs.write_data(ino, open(os.path.join(BIN, name), "rb").read())
    fs.write_super()
    fs.f.close()


def free_pages(vm):
    m = re.search(r"Pages physiques : (\d+) libres", vm.cmd("mem"))
    return int(m.group(1)) if m else -1


def t_programs(image, tmpdir, capture):
    section("Programmes utilisateur isolés (anneau 3)")
    disk = os.path.join(tmpdir, "programmes.img")
    make_disk(disk)
    vm = VM(image, disk)
    try:
        vm.boot()
        pages0 = free_pages(vm)
        out = vm.cmd("bonjour un deux")
        check("bonjour : programme chargé depuis /bin, arguments reçus",
              "espace utilisateur" in out and "[bonjour] [un] [deux]" in out and "0x4000" in out, out)
        out = vm.cmd("securite", 15)
        check("securite : 12/12 abus d'appels système refusés", "12/12 tentatives refusées" in out and "ACCEPTÉ" not in out, out)

        crashes = [("nul", "Défaut de page", "pointeur NULL"), ("noyau", "Défaut de page", "écriture à 0x00010000 (mémoire du noyau"),
                   ("ecran", "Défaut de page", "mémoire du noyau"), ("code", "Défaut de page", "accès interdit"),
                   ("privilege", "Protection générale", ""), ("port", "Protection générale", ""),
                   ("div", "Division par zéro", ""), ("pile", "Défaut de page", "page absente")]
        for mode, exc, detail in crashes:
            out = vm.cmd(f"plante {mode}", 15)
            alive = vm.cmd("calc 1 + 1").strip() == "2"
            check(f"plante {mode} : {exc.lower()}, seul le programme s'arrête",
                  f"mode « {mode} »" in out and exc in out and detail in out and "Hermès continue" in out and alive, out)

        vm.cmd("isole &")
        vm.cmd("isole &")
        out = vm.cmd("attendre 1500")
        addrs = re.findall(r": OK, ma variable à (0x[0-9a-f]+)", out)
        check("isole x2 : même adresse, mémoires séparées", len(addrs) == 2 and addrs[0] == addrs[1] and "ÉCHEC" not in out, out)

        out = vm.cmd("fichiers", 15)
        check("fichiers : écriture, ajout, relecture par appels système",
              out.count("écrite par le processus") == 3 and "ajoutée à la fin\ntas : 1 Mio alloué et vérifié : OK" in out, out)
        check("le fichier créé par le programme est visible du shell", "ajoutée à la fin" in vm.cmd("cat /journal.txt"))

        vm.send("devine 42")
        vm.read_until("À toi !")
        vm.send("50")
        out = vm.read_until("> ")
        vm.send("42")
        out += vm.read_until(PROMPT)
        check("devine : jeu interactif au clavier", "C'est moins." in out and "trouvé en 2 essai(s)" in out, out)

        vm.send("compte 50")
        vm.read_until("3 ")
        vm.p.stdin.write(b"\x03"); vm.p.stdin.flush()
        out = vm.read_until(PROMPT)
        check("Ctrl+C interrompt un programme qui dort", "interrompu" in out and "fini" not in out, out)
        vm.send("devine")
        vm.read_until("À toi !")
        vm.p.stdin.write(b"\x03"); vm.p.stdin.flush()
        out = vm.read_until(PROMPT)
        check("Ctrl+C interrompt un programme qui attend le clavier", "interrompu" in out, out)

        out = vm.cmd("boucle &")
        pid = re.search(r"\[(\d+)\] boucle", out)
        vm.cmd("attendre 500")
        out = vm.cmd("ps")
        m = re.search(r"boucle\s+programme\s+prête\s+(\d+)%", out)
        check("boucle : calcul infini préempté, visible dans ps", m is not None, out)
        if capture:
            vm.cmd("efface")
            vm.cmd("bonjour")
            vm.cmd("plante noyau")
            vm.cmd("plante privilege")
            vm.cmd("ps")
            vm.screenshot(os.path.join(capture, "programmes.png"))
        vm.cmd(f"tuer {pid.group(1) if pid else 99}")
        out = vm.cmd("ps")
        check("tuer arrête un programme (absent de ps, fin signalée)",
              "boucle" not in out.split("tâche(s)")[0] and "boucle terminé (arrêté)" in out, out)

        vm.cmd("ecrire /faux texte")
        out = vm.cmd("/faux")
        check("un fichier texte n'est pas exécuté", "n'est pas un programme Hermès" in out, out)
        out = vm.cmd("nexistepas")
        check("programme absent : commande inconnue", "commande inconnue" in out, out)

        pages1 = free_pages(vm)
        check(f"aucune fuite mémoire après ~20 programmes ({pages0} -> {pages1} pages libres)", pages0 == pages1 > 0, (pages0, pages1))
    finally:
        vm.close()


def near(c, ref, tol=40):
    return all(abs(a - b) <= tol for a, b in zip(c, ((ref >> 16) & 255, (ref >> 8) & 255, ref & 255)))


def t_graphics(image, tmpdir, capture):
    section("Mode graphique, souris, fenêtres")
    disk = os.path.join(tmpdir, "gui.img")
    make_disk(disk, "gui")
    vm = VM(image, disk)
    frac_out = ""
    try:
        boot = vm.boot()
        check("graphisme 1024x768 et souris initialisés", "graphisme : 1024x768" in boot and "souris PS/2" in boot, boot)
        out = vm.cmd("pci")
        check("pci : carte graphique et contrôleur IDE trouvés", "carte graphique" in out and "contrôleur IDE" in out, out)
        time.sleep(0.5)
        pages0 = free_pages(vm)

        vm.mouse_home(); time.sleep(0.3)
        out = vm.cmd("fenetres")
        vm.mouse_to(300, 200); time.sleep(0.3)
        out2 = vm.cmd("fenetres")
        check("souris PS/2 : position exacte (0,0 puis 300,200)", "souris en 0,0" in out and "souris en 300,200" in out2, (out, out2))

        img = vm.pixel_grab()
        check("bureau : barre du haut et fond dessinés",
              near(img.getpixel((600, 10)), 0x161A22, 8) and near(img.getpixel((1000, 700)), 0x2C5364, 30), (img.getpixel((600, 10)), img.getpixel((1000, 700))))

        w = vm.windows()["Terminal - shell Hermès"]
        vm.mouse_to(w[1] + 200, w[2] + 10)
        vm.monitor("mouse_button 1"); vm.mouse_to(w[1] + 500, w[2] + 110); vm.monitor("mouse_button 0")
        time.sleep(0.3)
        w2 = vm.windows()["Terminal - shell Hermès"]
        check("glisser-déposer : le terminal suit la souris (+300, +100)", (w2[1], w2[2]) == (w[1] + 300, w[2] + 100), (w, w2))
        vm.mouse_to(w2[1] + 200, w2[2] + 10)
        vm.monitor("mouse_button 1"); vm.mouse_to(w[1] + 200, w[2] + 10); vm.monitor("mouse_button 0")

        out = vm.cmd("ouvrir horloge") + vm.cmd("ouvrir moniteur")
        time.sleep(1.5)
        ws = vm.windows()
        check("horloge et moniteur ouverts (applications noyau)", "Horloge" in ws and "Moniteur système" in ws, out)

        vm.click(400, 14)                                 # bouton « Dessin » de la barre
        time.sleep(1.5)
        ws = vm.windows()
        check("clic sur « Dessin » : programme isolé lancé dans sa fenêtre", ws.get("Dessin", (0,) * 6)[5] == "programme", ws)
        d = ws.get("Dessin")
        if d:
            ox, oy = d[1] + 1, d[2] + 24                  # coin du contenu
            vm.click(ox + 50, oy + 14)                    # couleur rouge
            time.sleep(0.3)
            vm.mouse_to(ox + 100, oy + 150); vm.monitor("mouse_button 1")
            for x in range(140, 341, 40):
                vm.mouse_to(ox + x, oy + 150)
            vm.monitor("mouse_button 0")
            time.sleep(0.8)
            img = vm.pixel_grab()
            red = [img.getpixel((ox + x, oy + 150)) for x in (120, 200, 300)]
            check("dessin : trait rouge tracé à la souris (pixels lus à l'écran)", all(near(c, 0xE5484D) for c in red), red)
            if capture:
                vm.send("fractale &")
                frac_out = vm.read_until("image calculée", 30)
                vm.cmd("")
                vm.screenshot(os.path.join(capture, "bureau.png"))
            vm.click(d[1] + 60, d[2] + 12)                # redonne le premier plan à Dessin
            time.sleep(0.3)
            vm.monitor("sendkey e")                       # touche « e » : effacer (clavier -> fenêtre active)
            time.sleep(0.8)
            img = vm.pixel_grab()
            c = img.getpixel((ox + 200, oy + 150))
            check("clavier vers la fenêtre active : « e » efface le dessin", near(c, 0xFFFFFF, 10), c)
            vm.click(d[1] + d[3] + 2 - 14, d[2] + 12)     # bouton de fermeture
            time.sleep(0.8)
            out = vm.cmd("ps")
            check("bouton ✕ : fenêtre fermée et programme arrêté", "dessin" not in out.split("tâche(s)")[0] and "Dessin" not in vm.windows(), out)

        if not frac_out:
            vm.send("fractale &")
            frac_out = vm.read_until("image calculée", 30)
            vm.cmd("")
        out = frac_out
        f = vm.windows().get("Fractale de Mandelbrot")
        check("fractale : programme graphique en virgule fixe", f is not None and "image calculée" in out, out)
        if f:
            fx, fy = f[1] + 1, f[2] + 24
            before = vm.pixel_grab().crop((fx, fy, fx + 400, fy + 300)).tobytes()
            vm.click(fx + 150, fy + 150)
            time.sleep(6)
            after = vm.pixel_grab().crop((fx, fy, fx + 400, fy + 300)).tobytes()
            check("fractale : un clic zoome (l'image change)", before != after and len(set(after[::997])) > 5)
            vm.click(f[1] + f[3] + 2 - 14, f[2] + 12)
            time.sleep(0.5)

        # ---- éditeur de texte (clavier réel, disposition us pour sendkey) ----
        vm.cmd("clavier us")
        vm.cmd("ecrire /essai.txt Première ligne : é è à ç œ")
        vm.cmd("ajouter /essai.txt ligne deux")
        vm.cmd("editeur /essai.txt &"); time.sleep(1.5)
        check("éditeur : fenêtre ouverte par le programme", "Éditeur - /essai.txt" in vm.windows())
        def keys(*ks):
            for k in ks: vm.monitor(f"sendkey {k}")
        keys("down", *["right"] * 5, "shift-x", "shift-y", "up", "left", "z", "end" if False else "ret")
        keys("ctrl-s"); time.sleep(0.6)
        out = vm.cmd("cat /essai.txt")
        expected = "Premièz\nre ligne : é è à ç œ\nligneXY deux\n"   # « è » compte pour UN caractère
        check("éditeur : flèches (UTF-8), saisie, Entrée, Ctrl+S", out == expected, out)
        keys("backspace", "ctrl-q"); time.sleep(0.4)
        check("éditeur : Ctrl+Q refuse de quitter sans enregistrer", "Éditeur - /essai.txt" in vm.windows())
        keys("ctrl-q"); time.sleep(0.6)
        out = vm.cmd("cat /essai.txt")
        check("éditeur : second Ctrl+Q quitte, fichier inchangé", "Éditeur - /essai.txt" not in vm.windows()
              and out.startswith(expected), out)
        vm.cmd("clavier fr")

        out = vm.cmd("securite", 15)
        check("securite (mode graphique) : 12/12, dont dessiner chez un autre", "12/12" in out, out)
        for t in ("Horloge", "Moniteur système"):
            ws = vm.windows()
            if t in ws:
                vm.click(ws[t][1] + ws[t][3] + 2 - 14, ws[t][2] + 12)
                time.sleep(1.5)
        ws = vm.windows()
        check("toutes les fenêtres d'applications fermées", list(ws) == ["Terminal - shell Hermès"], ws)
        time.sleep(0.5)
        pages1 = free_pages(vm)
        check(f"aucune fuite mémoire après les fenêtres ({pages0} -> {pages1} pages)", pages0 == pages1, (pages0, pages1))
    finally:
        vm.close()

    vm = VM(image, disk, ("-vga", "cirrus"))
    try:
        boot = vm.boot()
        check("carte non compatible : repli en mode texte", "pas de carte compatible, mode texte" in boot and vm.cmd("calc 2 * 21").strip() == "42", boot[-300:])
        out = vm.cmd("dessin")
        check("mode texte : un programme graphique le signale proprement", "pas d'écran graphique" in out, out)
    finally:
        vm.close()


def heap_used(vm):
    m = re.search(r"Tas noyau\s+: (\d+) o utilisés", vm.cmd("mem"))
    return int(m.group(1)) if m else -1


def t_network(image, tmpdir, capture):
    section("Réseau : e1000, DHCP, ARP, ping, DNS, TCP, wget")
    from net_servers import start_http, start_dns
    www = os.path.join(tmpdir, "www"); os.makedirs(www, exist_ok=True)
    data = bytes((i * 31 + 7) % 256 for i in range(300_000))
    open(os.path.join(www, "gros.bin"), "wb").write(data)
    open(os.path.join(www, "index.html"), "w").write("<h1>Bonjour Hermès !</h1>\n")
    srv, hport = start_http(www)
    dsock, dport, queries = start_dns({"serveur.test": "10.0.2.2"})
    closed = socket.socket(); closed.bind(("127.0.0.1", 0)); cport = closed.getsockname()[1]; closed.close()
    disk = os.path.join(tmpdir, "reseau.img")
    make_disk(disk, "reseau")
    vm = VM(image, disk)
    try:
        boot = vm.boot()
        check("carte e1000 détectée sur le bus PCI", "réseau : carte e1000 52:54:00:12:34:56" in boot, boot[-400:])
        check("DHCP : adresse 10.0.2.15 obtenue automatiquement", "adresse IP 10.0.2.15 obtenue par DHCP" in boot, boot[-400:])
        out = vm.cmd("ip")
        check("ip : passerelle et DNS reçus par DHCP", "Passerelle : 10.0.2.2" in out and "DNS        : 10.0.2.3" in out and "lien actif" in out, out)
        out = vm.cmd("ping 10.0.2.2 3", 20)
        check("ping : 3 réponses de la passerelle (ARP + ICMP)", "3 envoyé(s), 3 reçu(s), 0% perdus" in out, out)
        out = vm.cmd("ping 10.0.2.99 1", 20)
        check("ping : machine absente signalée (pas de réponse ARP)", "injoignable" in out, out)
        vm.cmd(f"ip dns 10.0.2.2:{dport}")
        out = vm.cmd("dns serveur.test", 10) + vm.cmd("dns absent.test", 10)
        check("DNS : nom résolu par le client DNS d'Hermès", "serveur.test -> 10.0.2.2" in out and "absent.test : nom inconnu" in out
              and "serveur.test" in queries, out)
        out = vm.cmd(f"wget http://serveur.test:{hport}/index.html -", 30)
        check("wget (programme isolé) : page web lue via DNS + TCP + HTTP", "HTTP/1.0 200 OK" in out and "<h1>Bonjour Hermès !</h1>" in out, out)
        out = vm.cmd(f"wget http://10.0.2.2:{hport}/gros.bin /gros.bin", 90)
        check("wget : fichier de 300 Ko reçu et écrit sur le disque", "300000 octets reçus" in out, out)
        out = vm.cmd(f"wget http://10.0.2.2:{cport}/", 30)
        check("TCP : port fermé -> « connexion refusée »", "connexion refusée" in out, out)
        out = vm.cmd("wget https://10.0.2.2/", 10)
        check("wget : https refusé proprement (pas de TLS)", "https n'est pas géré" in out, out)
        # fuite ? le cache disque grandit au premier passage : on compare deux passages identiques
        series = [f"wget http://10.0.2.2:{hport}/gros.bin /gros2.bin", f"wget http://10.0.2.2:{cport}/", "rm /gros2.bin"]
        for c in series: vm.cmd(c, 90)
        heap0 = heap_used(vm)
        for c in series: vm.cmd(c, 90)
        time.sleep(0.3)
        heap1 = heap_used(vm)
        check(f"aucune fuite : tas noyau stable sur 2 séries de connexions ({heap0} -> {heap1} octets)", heap0 == heap1 > 0, (heap0, heap1))
        out = vm.cmd("securite", 20)
        check("securite : abus des appels réseau refusés (12/12)", "12/12" in out, out)
        out = vm.cmd("ip")
        check("compteurs de paquets cohérents", re.search(r"(\d+) reçus .* (\d+) envoyés", out) is not None, out)
        if capture:
            vm.cmd(f"wget http://10.0.2.2:{hport}/index.html /page.html", 30)
            vm.cmd("editeur /page.html &"); time.sleep(1.5)
            vm.screenshot(os.path.join(capture, "reseau.png"))
        vm.shutdown()
    finally:
        vm.close()
        srv.shutdown(); dsock.close()
    fs = hmfs.HMFS(disk)
    got = fs.read(fs.inode(fs.lookup("/gros.bin")))
    errors, _, _ = fs.verify()
    check("fichier téléchargé identique octet pour octet (relu par le PC), disque cohérent", got == data and not errors, (len(got), errors))
    fs.f.close()


class UefiVM(VM):
    """Hermès démarré par un vrai micrologiciel UEFI (OVMF), depuis une partition EFI."""
    def __init__(self, esp, disk=None, extra=()):
        self.tmp = tempfile.mkdtemp(prefix="hermes-")
        self.mon_path = os.path.join(self.tmp, "mon.sock")
        drives = ["-drive", f"format=raw,file=fat:rw:{esp}"]
        if disk:
            drives += ["-drive", f"format=raw,file={disk}"]
        self.p = subprocess.Popen(
            ["qemu-system-x86_64", "-bios", "/usr/share/ovmf/OVMF.fd", "-m", "512", *drives, "-display", "none",
             "-serial", "stdio", "-monitor", f"unix:{self.mon_path},server,nowait", "-no-reboot", *extra],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.buf = b""

    def boot(self):
        return self.read_until(PROMPT, 90)


def t_uefi(image, tmpdir, capture):
    section("Démarrage UEFI (micrologiciel OVMF, comme un PC moderne)")
    esp = os.path.join(HERE, "..", "build", "esp")
    if not os.path.exists(os.path.join(esp, "EFI", "BOOT", "BOOTX64.EFI")):
        check("partition EFI construite (make esp)", False, esp); return
    vm = UefiVM(esp)
    try:
        early = vm.read_until("multitâche", 90)
        vm.monitor("stop")
        img = vm.pixel_grab()
        vm.monitor("cont")
        check("chargeur UEFI : noyau lancé en mode protégé 32 bits", "démarré par UEFI" in early, early[-500:])
        lit = sum(1 for y in range(160, 500, 4) for x in range(20, 700, 4) if img.getpixel((x, y)) != (0, 0, 0))
        check("console précoce dessinée dans l'écran UEFI (avant le bureau)", lit > 200 and near(img.getpixel((300, 6)), 0xAAAAAA, 10), lit)
        boot = early + vm.boot()
        check("écran fourni par UEFI (GOP) en 1024x768", "graphisme : 1024x768" in boot and "écran UEFI GOP" in boot, boot[-600:])
        check("programmes lus sur la partition EFI", "lu sur la partition EFI" in boot, boot[-600:])
        check("réseau et DHCP aussi en UEFI", "adresse IP 10.0.2.15 obtenue par DHCP" in boot, boot[-400:])
        out = vm.cmd("info")
        check("info : mode de démarrage UEFI affiché", "Démarrage  : UEFI" in out and "1024x768" in out, out)
        out = vm.cmd("bonjour uefi")
        check("programme isolé (anneau 3) lancé en UEFI", "[bonjour] [uefi]" in out, out)
        out = vm.cmd("securite", 20)
        check("securite en UEFI : 12/12", "12/12" in out, out)
        out = vm.cmd("test", 30)
        check("autotests du noyau en UEFI", "tous les tests sont passés" in out, out)
        vm.cmd("fractale &"); vm.read_until("image calculée", 30); vm.cmd("")
        f = vm.windows().get("Fractale de Mandelbrot")
        img = vm.pixel_grab()
        ok = f is not None and len({img.getpixel((f[1] + 1 + x, f[2] + 24 + 150)) for x in range(0, 400, 10)}) > 5
        check("fenêtre graphique d'un programme visible à l'écran UEFI", ok, f)
        if capture:
            vm.cmd("ouvrir horloge"); time.sleep(1.5)
            vm.screenshot(os.path.join(capture, "uefi.png"))
        check("extinction ACPI en UEFI", vm.shutdown() == 0)
    finally:
        vm.close()
    disk = os.path.join(tmpdir, "uefi-persistant.img")
    make_disk(disk, "persistant")
    vm = UefiVM(esp, disk)
    try:
        boot = vm.boot()
        check("UEFI + disque HermèsFS : le disque persistant est préféré", "« persistant » monté depuis hd1" in boot, boot[-500:])
        vm.cmd("ecrire /uefi.txt écrit après un démarrage UEFI")
        vm.shutdown()
    finally:
        vm.close()
    fs = hmfs.HMFS(disk)
    data = fs.read(fs.inode(fs.lookup("/uefi.txt")))
    check("fichier écrit en UEFI relu par le PC", data == "écrit après un démarrage UEFI\n".encode(), data)
    fs.f.close()


def main():
    image = sys.argv[1] if len(sys.argv) > 1 else "build/hermes.img"
    capture = sys.argv[sys.argv.index("--capture") + 1] if "--capture" in sys.argv else None
    tmpdir = tempfile.mkdtemp(prefix="hermes-disques-")
    try:
        run(t_base, image, capture)
        run(t_disk, image, tmpdir, capture)
        run(t_programs, image, tmpdir, capture)
        run(t_graphics, image, tmpdir, capture)
        run(t_network, image, tmpdir, capture)
        run(t_uefi, image, tmpdir, capture)
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)
    ok = sum(results)
    print(f"\n{ok}/{len(results)} tests réussis")
    sys.exit(0 if ok == len(results) else 1)


if __name__ == "__main__":
    main()
