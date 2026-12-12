/* plante : différentes façons de planter ; seul ce processus doit s'arrêter.
 * Chaque mode est une fonction séparée : sinon le compilateur réserverait la
 * pile géante du mode « pile » dès l'entrée de main(), pour tous les modes. */
#include "../hermes_u.h"
#define NI __attribute__((noinline))

static NI int nul(void)       { volatile int *p = 0; return *p; }
static NI int noyau(void)     { *(volatile u32 *)0x10000 = 0xDEADBEEF; return 1; }   /* code du noyau */
static NI int ecran(void)     { *(volatile u32 *)0xB8000 = 0x4F214F21; return 1; }  /* mémoire vidéo */
static NI int code(void)      { *(volatile u8 *)(void *)nul = 0xC3; return 1; }      /* son propre code */
static NI int privilege(void) { __asm__ volatile("cli"); return 1; }
static NI int port(void)      { __asm__ volatile("outb %%al, $0x64" :: "a"(0xFE)); return 1; }  /* reset ! */
static NI int divz(void)      { __asm__ volatile("xor %%ecx,%%ecx; div %%ecx" ::: "eax", "ecx", "edx"); return 1; }
static NI int pile(void) {                                  /* dépasse la pile de 64 Kio */
    volatile int i = 0;                     /* indice imprévisible : le compilateur doit garder 1 Mio */
    volatile char big[1 << 20]; big[i] = 1; return big[i];
}

static const struct { const char *name; int (*fn)(void); } modes[] = {
    { "nul", nul }, { "noyau", noyau }, { "ecran", ecran }, { "code", code },
    { "privilege", privilege }, { "port", port }, { "div", divz }, { "pile", pile },
};

int main(int argc, char **argv) {
    const char *m = argc > 1 ? argv[1] : "";
    for (unsigned i = 0; i < sizeof modes / sizeof modes[0]; i++)
        if (!strcmp(m, modes[i].name)) { printf("plante : mode « %s »\n", m); return modes[i].fn(); }
    printf("modes : nul noyau ecran code privilege port div pile\n");
    return 2;
}
