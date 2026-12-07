#!/usr/bin/env python3
"""Hermès OS - tests de bout en bout dans QEMU.

Démarre l'image, pilote le shell via le port série, vérifie les réponses,
et peut capturer l'écran VGA réel (--capture fichier.png).
Code de sortie 0 si tout passe.
"""
import os, re, select, socket, subprocess, sys, tempfile, time

ANSI = re.compile(rb"\x1b\[[0-9;]*[A-Za-z]")
PROMPT = "hermès> "


class VM:
    def __init__(self, image, extra=()):
        self.tmp = tempfile.mkdtemp(prefix="hermes-")
        self.mon_path = os.path.join(self.tmp, "mon.sock")
        self.p = subprocess.Popen(
            ["qemu-system-i386", "-drive", f"format=raw,file={image}", "-display", "none",
             "-serial", "stdio", "-monitor", f"unix:{self.mon_path},server,nowait", "-no-reboot", *extra],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.buf = b""

    def read_until(self, text, timeout=10.0):
        end = time.time() + timeout
        target = text.encode()
        while time.time() < end:
            if target in self.buf:
                i = self.buf.index(target) + len(target)
                out, self.buf = self.buf[:i], self.buf[i:]
                return ANSI.sub(b"", out).decode("utf-8", "replace").replace("\r", "")
            r, _, _ = select.select([self.p.stdout], [], [], 0.1)
            if r:
                chunk = os.read(self.p.stdout.fileno(), 4096)
                if not chunk:
                    break
                self.buf += chunk
        raise TimeoutError(f"attendu {text!r}, reçu : {ANSI.sub(b'', self.buf).decode('utf-8', 'replace')!r}")

    def cmd(self, line, timeout=10.0):
        self.p.stdin.write(line.encode() + b"\r")
        self.p.stdin.flush()
        out = self.read_until(PROMPT, timeout)
        return out[len(line) + 1:-len(PROMPT)]  # retire l'écho et l'invite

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
        img = img.resize((img.width * 2, img.height * 2), Image.NEAREST)
        img.save(png)

    def close(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait()


def main():
    image = sys.argv[1] if len(sys.argv) > 1 else "build/hermes.img"
    capture = sys.argv[sys.argv.index("--capture") + 1] if "--capture" in sys.argv else None
    results = []

    def check(name, cond, detail=""):
        results.append(cond)
        print(f"  [{'OK' if cond else 'ECHEC'}] {name}" + ("" if cond else f"\n        -> {detail!r}"))

    vm = VM(image)
    try:
        boot = vm.read_until(PROMPT, 15)
        check("démarrage jusqu'au shell", "Tapez « aide »" in boot, boot)
        check("8 sous-systèmes initialisés", boot.count("[ OK ]") == 8, boot)

        out = vm.cmd("test", 15)
        check("autotests du noyau", "tous les tests sont passés" in out, out)

        out = vm.cmd("aide")
        check("aide liste les commandes", all(c in out for c in ("info", "ls", "eteindre")), out)

        out = vm.cmd("calc 6 * 7")
        check("calc 6 * 7 = 42", out.strip() == "42", out)
        out = vm.cmd("calc 1 / 0")
        check("calc gère la division par zéro", "division par zéro" in out, out)

        vm.cmd("ecrire note.txt Bonjour depuis Hermès")
        vm.cmd("ajouter note.txt deuxième ligne")
        out = vm.cmd("cat note.txt")
        check("fichiers : écrire/ajouter/cat", out == "Bonjour depuis Hermès\ndeuxième ligne\n", out)
        out = vm.cmd("ls")
        check("ls voit 3 fichiers", "3 fichier(s)" in out, out)
        vm.cmd("rm note.txt")
        out = vm.cmd("cat note.txt")
        check("rm supprime le fichier", "introuvable" in out, out)

        out = vm.cmd("echo \"un  deux\" trois")
        check("echo avec guillemets", out.strip() == "un  deux trois", out)

        out = vm.cmd("heure")
        check("horloge CMOS lisible", re.search(r"\d{4}, \d\d:\d\d:\d\d", out) is not None, out)

        out = vm.cmd("mem")
        check("carte mémoire E820", "utilisable" in out and "Pages physiques" in out, out)

        out = vm.cmd("inconnue")
        check("commande inconnue signalée", "commande inconnue" in out, out)

        # effacement arrière (\b) sur un caractère multi-octets UTF-8
        out = vm.cmd("echo xé\x7fok")   # é = 2 octets, effacé d'un seul coup
        check("effacement arrière UTF-8", out.endswith("xok\n"), out)

        out = vm.cmd("ps")
        check("ps : shell + repos", "shell" in out and "repos" in out and "2 tâche(s)" in out, out)
        out = vm.cmd("lancer premiers") + vm.cmd("lancer compteur") + vm.cmd("lancer horloge")
        check("lancer 3 programmes", out.count("lancé") == 3, out)
        vm.cmd("attendre 1500")
        out = vm.cmd("ps")
        m = re.search(r"(\d+)  premiers\s+prête\s+(\d+)%", out)
        check("ps : 5 tâches, « premiers » consomme le CPU", "5 tâche(s)" in out and m and int(m.group(2)) > 10, out)
        out = vm.cmd("calc 2 + 2")
        check("le shell reste réactif pendant le calcul", out.strip() == "4", out)

        if capture:
            vm.cmd("info")
            vm.screenshot(capture)
            print(f"  capture d'écran VGA : {capture}")

        pid = m.group(1) if m else "99"
        out = vm.cmd(f"tuer {pid}") + vm.cmd("tuer 0")
        check("tuer une tâche / shell protégé", "arrêtée" in out and "protégée" in out, out)
        out = vm.cmd("ps")
        check("ps : 4 tâches après tuer", "4 tâche(s)" in out and "premiers" not in out, out)
        vm.close()

        vm = VM(image)
        vm.read_until(PROMPT, 15)
        vm.send("nul")
        out = vm.read_until("Système arrêté.", 10)
        check("pointeur NULL -> défaut de page", "Défaut de page" in out and "page absente" in out and "CR2=0x00000000" in out, out)
        vm.close()

        vm = VM(image)
        vm.read_until(PROMPT, 15)
        vm.send("panique")
        out = vm.read_until("Système arrêté.", 10)
        check("exception processeur interceptée", "EXCEPTION 0 : Division par zéro" in out, out)
    except TimeoutError as e:
        check("délai dépassé", False, str(e))
    finally:
        vm.close()

    vm = VM(image)
    try:
        vm.read_until(PROMPT, 15)
        vm.send("eteindre")
        vm.p.wait(timeout=10)
        check("extinction ACPI", True)
    except Exception as e:
        check("extinction ACPI", False, str(e))
    finally:
        vm.close()

    ok = sum(results)
    print(f"\n{ok}/{len(results)} tests réussis")
    sys.exit(0 if ok == len(results) else 1)


if __name__ == "__main__":
    main()
