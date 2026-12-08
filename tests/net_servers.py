"""Serveurs de test côté PC pour le réseau d'Hermès (vus depuis QEMU à l'adresse 10.0.2.2).

- serveur web HTTP (dossier donné), en tâche de fond ;
- faux serveur DNS (UDP) qui répond à des noms choisis.
"""
import http.server, os, socket, socketserver, struct, threading


def start_http(directory):
    handler = lambda *a, **k: http.server.SimpleHTTPRequestHandler(*a, directory=directory, **k)
    http.server.SimpleHTTPRequestHandler.log_message = lambda *a: None
    srv = socketserver.ThreadingTCPServer(("127.0.0.1", 0), handler)
    srv.daemon_threads = True
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv, srv.server_address[1]


def start_dns(names):
    """names : {"nom.test": "a.b.c.d"} ; les autres noms reçoivent « nom inconnu »."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("127.0.0.1", 0))
    queries = []

    def serve():
        while True:
            try:
                q, addr = sock.recvfrom(512)
            except OSError:
                return
            qid, i, labels = q[:2], 12, []
            while q[i]:
                labels.append(q[i + 1:i + 1 + q[i]].decode()); i += q[i] + 1
            name = ".".join(labels); question = q[12:i + 5]
            queries.append(name)
            ip = names.get(name)
            if ip:
                ans = b"\xc0\x0c" + struct.pack(">HHIH", 1, 1, 60, 4) + socket.inet_aton(ip)
                sock.sendto(qid + b"\x81\x80" + struct.pack(">HHHH", 1, 1, 0, 0) + question + ans, addr)
            else:
                sock.sendto(qid + b"\x81\x83" + struct.pack(">HHHH", 1, 0, 0, 0) + question, addr)

    threading.Thread(target=serve, daemon=True).start()
    return sock, sock.getsockname()[1], queries
