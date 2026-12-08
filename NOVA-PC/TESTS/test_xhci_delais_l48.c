/* L48 : banc des delais xHCI (horloge simulee, aucun materiel).
 * Compile contre nova_xhci.h de L47 (attendu : echecs « tardif ») puis de L48. */
#include <stdio.h>
#include <string.h>
#include "nova_xhci.h"

static uint64_t fake_now;
static uint64_t clock_now(void *c) { (void)c; return fake_now; }
static int fails, passes;
#define CHECK(cond, name) do { if (cond) { passes++; printf("PASS %s\n", name); } \
                               else { fails++; printf("FAIL %s\n", name); } } while (0)

static void setup(NOVA_XHCI *x, uint64_t start, int init) {
    memset(x, 0, sizeof(*x));
    x->io.now_ms = clock_now;
    x->started = x->last_time = start;
    fake_now = start;
#ifdef L48
    x->initializing = (uint8_t)init;
#else
    (void)init;
#endif
}

int main(void) {
    NOVA_XHCI x;
    uint64_t begin;

    /* 1. Mise en route : 30 s globales inchangees. */
    setup(&x, 1000, 1);
    fake_now = 1000 + 29999;
    CHECK(nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 1) == 0, "init: operation a 29,999 s acceptee");
    setup(&x, 1000, 1);
    fake_now = 1000 + 30000;
    CHECK(nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 1) == NOVA_XHCI_TRANSFER, "init: operation a 30 s refusee (inchange)");
    setup(&x, 1000, 1);
    fake_now = 1000 + 30000;
    CHECK(nova_xhci_time(&x, x.started, NOVA_XHCI_INIT_MS) == NOVA_XHCI_LIMIT, "init: controle de boucle start a 30 s = LIMIT (inchange)");

    /* 2. Regime normal : operation tardive (rapport a 137 s, extinction a 526 s). */
    uint64_t lates[2] = {137000, 526000};
    for (int k = 0; k < 2; k++) {
        setup(&x, 1000, 0);
        fake_now = 1000 + lates[k];
        int s = nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 0x90000002u);
        CHECK(s == 0, k ? "regime: transfert a 526 s accepte" : "regime: transfert a 137 s accepte");
        CHECK(s == 0 && begin == fake_now, "regime: fenetre ouverte au depart de l'operation");
        fake_now += 2999;
        CHECK(s == 0 && nova_xhci_time(&x, begin, NOVA_XHCI_WAIT_MS * 3u) == 0, "regime: bulk encore valide a 2,999 s");
        fake_now += 1;
        CHECK(s == 0 && nova_xhci_time(&x, begin, NOVA_XHCI_WAIT_MS * 3u) == NOVA_XHCI_LIMIT, "regime: bulk expire a 3 s");
    }

    /* 3. Regime normal : commande 5 s, controle 1 s. */
    setup(&x, 1000, 0);
    fake_now = 1000 + 200000;
    CHECK(nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_COMMAND, 4) == 0, "regime: commande tardive acceptee");
    fake_now = begin + 4999;
    CHECK(nova_xhci_time(&x, begin, NOVA_XHCI_CMD_MS) == 0, "regime: commande valide a 4,999 s");
    fake_now = begin + 5000;
    CHECK(nova_xhci_time(&x, begin, NOVA_XHCI_CMD_MS) == NOVA_XHCI_LIMIT, "regime: commande expire a 5 s");
    setup(&x, 1000, 0);
    fake_now = 1000 + 200000;
    CHECK(nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 8) == 0, "regime: controle tardif accepte");
    fake_now = begin + 1000;
    CHECK(nova_xhci_time(&x, begin, NOVA_XHCI_WAIT_MS) == NOVA_XHCI_LIMIT, "regime: controle expire a 1 s");

    /* 4. Horloge qui recule : toujours une erreur CLOCK, en init comme en regime. */
    for (int init = 0; init < 2; init++) {
        setup(&x, 50000, init);
        x.last_time = 60000;
        fake_now = 55000;
        CHECK(nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 1) == NOVA_XHCI_CLOCK,
              init ? "init: horloge qui recule = CLOCK" : "regime: horloge qui recule = CLOCK");
    }

    /* 5. Horloge figee : erreur CLOCK apres le nombre de lectures prevu. */
    setup(&x, 1000, 0);
    fake_now = 5000;
    nova_xhci_wait_begin(&x, &begin, NOVA_XHCI_TRANSFER, 1);
    int s = 0;
    for (unsigned i = 0; i < NOVA_XHCI_STAGNANT_READS + 1u && !s; i++)
        s = nova_xhci_time(&x, begin, NOVA_XHCI_WAIT_MS);
    CHECK(s == NOVA_XHCI_CLOCK, "regime: horloge figee = CLOCK");

    printf("RESULTAT %d PASS / %d FAIL\n", passes, fails);
    return fails ? 1 : 0;
}
