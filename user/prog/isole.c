/* isole : deux exemplaires utilisent la même adresse mémoire sans se gêner */
#include "../hermes_u.h"
static volatile int secret;
int main(void) {
    int me = getpid();
    secret = me * 1000;
    for (int i = 0; i < 20; i++) {
        sleep(30);
        if (secret != me * 1000 + i) { printf("isole %d : ÉCHEC, valeur %d modifiée par un autre !\n", me, secret); return 1; }
        secret++;
    }
    printf("isole %d : OK, ma variable à %p n'a été touchée par personne\n", me, (void *)&secret);
    return 0;
}
