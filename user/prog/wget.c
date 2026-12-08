/* wget <http://machine[:port]/chemin> [fichier] : télécharge par HTTP (programme isolé)
 * « - » comme fichier : affiche le contenu à l'écran. */
#include "../hermes_u.h"

static char buf[4096];

static int send_all(int s, const char *p, u32 n) {
    while (n) { int r = tcp_send(s, p, n); if (r <= 0) return r ? r : -1; p += r; n -= (u32)r; }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) { printf("usage : wget http://machine[:port]/chemin [fichier | -]\n"); return 2; }
    const char *url = argv[1];
    if (!memcmp(url, "http://", 7)) url += 7;
    else if (!memcmp(url, "https://", 8)) { printf("wget : https n'est pas géré (pas de chiffrement TLS)\n"); return 2; }
    char host[96]; int port = 80; u32 i = 0;
    while (*url && *url != '/' && *url != ':' && i < sizeof host - 1) host[i++] = *url++;
    host[i] = 0;
    if (*url == ':') { url++; port = atoi(url); while (*url >= '0' && *url <= '9') url++; }
    const char *path = *url ? url : "/";
    const char *out = argc > 2 ? argv[2] : NULL;
    if (!out) {                                           /* nom du fichier : fin du chemin */
        const char *b = path; for (const char *p = path; *p; p++) if (*p == '/') b = p + 1;
        out = *b ? b : "index.html";
    }
    char outpath[128];
    if (strcmp(out, "-") && out[0] != '/') snprintf(outpath, sizeof outpath, "/%s", out);
    else snprintf(outpath, sizeof outpath, "%s", out);

    u32 ip;
    int r = resolve(host, &ip);
    if (r) { printf("wget : %s : %s\n", host, net_error(r)); return 1; }
    printf("Connexion à %s (%u.%u.%u.%u) port %d...\n", host, ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, port);
    u32 t0 = uptime_ms();
    int s = tcp_connect(ip, port);
    if (s < 0) { printf("wget : %s\n", net_error(s)); return 1; }
    char req[256];
    snprintf(req, sizeof req, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: Hermes-OS/0.6\r\nConnection: close\r\n\r\n", path, host);
    if ((r = send_all(s, req, strlen(req)))) { printf("wget : envoi : %s\n", net_error(r)); return 1; }

    /* en-têtes : on lit jusqu'à la ligne vide */
    static char head[4096]; u32 hl = 0; int body_off = -1, n = 0;
    while (body_off < 0 && hl < sizeof head - 1) {
        n = tcp_recv(s, head + hl, sizeof head - 1 - hl);
        if (n <= 0) break;
        hl += (u32)n; head[hl] = 0;
        for (u32 k = 3; k < hl; k++) if (head[k - 3] == '\r' && head[k - 2] == '\n' && head[k - 1] == '\r' && head[k] == '\n') { body_off = (int)k + 1; break; }
    }
    if (body_off < 0) { printf("wget : réponse invalide (%s)\n", n < 0 ? net_error(n) : "pas d'en-têtes"); tcp_close(s); return 1; }
    char status[80]; u32 k = 0;
    while (k < sizeof status - 1 && head[k] && head[k] != '\r') { status[k] = head[k]; k++; }
    status[k] = 0;
    printf("Réponse : %s\n", status);
    int code = 0; for (const char *p = status; *p; p++) if (*p == ' ') { code = atoi(p + 1); break; }

    int fd = 1;
    if (strcmp(outpath, "-")) {
        fd = open(outpath, O_WRITE | O_CREATE | O_TRUNC);
        if (fd < 0) { printf("wget : %s : %s\n", outpath, strerror(fd)); tcp_close(s); return 1; }
    }
    u32 total = hl - (u32)body_off;
    if (total) write(fd, head + body_off, total);
    while ((n = tcp_recv(s, buf, sizeof buf)) > 0) {
        if (write(fd, buf, (u32)n) != n) { printf("wget : écriture impossible\n"); break; }
        total += (u32)n;
    }
    if (fd != 1) close(fd);
    tcp_close(s);
    u32 ms = uptime_ms() - t0; if (!ms) ms = 1;
    if (n < 0) printf("wget : réception interrompue : %s\n", net_error(n));
    u32 bps = total >= 4000000 ? total / ms * 1000 : total * 1000 / ms;     /* octets par seconde */
    char speed[24];
    if (bps >= 10240) snprintf(speed, sizeof speed, "%u Kio/s", bps / 1024); else snprintf(speed, sizeof speed, "%u o/s", bps);
    printf("%u octets reçus en %u ms (%s)%s%s\n", total, ms, speed, fd != 1 ? " -> " : "", fd != 1 ? outpath : "");
    return n < 0 ? 1 : code >= 200 && code < 300 ? 0 : 3;
}
