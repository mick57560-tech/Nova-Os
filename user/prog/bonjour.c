/* bonjour : premier programme Hermès, exécuté en mode utilisateur */
#include "../hermes_u.h"
int main(int argc, char **argv) {
    printf("Bonjour depuis l'espace utilisateur ! (processus %d)\n", getpid());
    printf("%d argument(s) :", argc);
    for (int i = 0; i < argc; i++) printf(" [%s]", argv[i]);
    printf("\nmain() est à l'adresse %p, ma pile vers %p\n", (void *)main, (void *)&argc);
    return 0;
}
