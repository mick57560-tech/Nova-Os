/* fichiers : écrit, complète, relit et supprime un fichier ; utilise le tas */
#include "../hermes_u.h"
int main(void) {
    const char *path = "/journal.txt";
    int fd = open(path, O_WRITE | O_CREATE | O_TRUNC);
    if (fd < 0) { printf("open : %s\n", strerror(fd)); return 1; }
    char line[64];
    for (int i = 1; i <= 3; i++) { snprintf(line, sizeof line, "ligne %d écrite par le processus %d\n", i, getpid()); write(fd, line, strlen(line)); }
    close(fd);
    fd = open(path, O_WRITE | O_APPEND);
    const char *fin = "ajoutée à la fin\n";
    write(fd, fin, strlen(fin));
    close(fd);
    char *buf = malloc(4096);                     /* le tas grandit via sbrk */
    fd = open(path, O_READ);
    int n = read(fd, buf, 4095);
    close(fd);
    if (n < 0) { printf("read : %s\n", strerror(n)); return 1; }
    buf[n] = 0;
    printf("--- %s (%d octets) ---\n%s", path, n, buf);
    char *big = malloc(1 << 20);                  /* 1 Mio */
    for (int i = 0; i < (1 << 20); i += 4096) big[i] = (char)i;
    int good = 1; for (int i = 0; i < (1 << 20); i += 4096) good &= big[i] == (char)i;
    printf("tas : 1 Mio alloué et vérifié : %s\n", good ? "OK" : "ÉCHEC");
    return good ? 0 : 1;
}
