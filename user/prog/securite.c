/* securite : essaie de tromper le noyau par les appels système ; tout doit être refusé */
#include "../hermes_u.h"
static int ok, total;
static void check(const char *what, int refused) {
    total++; if (refused) ok++;
    printf("  [%s] %s\n", refused ? "REFUSÉ" : "ACCEPTÉ !", what);
}
int main(void) {
    char buf[16];
    printf("securite : tentatives d'accès interdits par les appels système\n");
    check("écrire à l'écran depuis la mémoire du noyau", write(1, (void *)0x10000, 16) < 0);
    check("lire le clavier vers la mémoire du noyau", read(0, (void *)0x100000, 16) < 0);
    check("ouvrir un fichier dont le nom est dans le noyau", open((const char *)0x10000, O_READ) < 0);
    check("pointeur qui déborde au-delà de 4 Gio", write(1, (void *)0x7FFFFFF0, 0x90000000u) < 0);
    int fd = open("/bin/bonjour", O_READ);
    check("lire un fichier vers son propre code (lecture seule)", fd >= 0 && read(fd, (void *)main, 8) < 0);
    close(fd);
    check("écrire avec un descripteur jamais ouvert", write(7, "x", 1) < 0);
    check("écrire dans un fichier ouvert en lecture seule", (fd = open("/bin/bonjour", O_READ)) >= 0 && write(fd, "x", 1) < 0);
    close(fd);
    check("agrandir le tas jusque dans la pile", (int)sbrk(0x30000000) < 0);
    check("appel système inexistant", syscall3(999, 0, 0, 0) < 0);
    u32 px[4] = { 0 }; struct canvas c = { px, 2, 2 };
    check("dessiner dans la fenêtre d'un autre (le terminal)", win_blit(1, &c, 0, 0, 2, 2) < 0);
    check("écrire sur la connexion réseau d'un autre programme", tcp_send(0, "x", 1) < 0 && tcp_send(3, "x", 1) < 0);
    check("résoudre un nom rangé dans la mémoire du noyau", resolve((const char *)0x10000, (u32 *)buf) < 0);
    (void)buf;
    printf("securite : %d/%d tentatives refusées\n", ok, total);
    return ok == total ? 0 : 1;
}
