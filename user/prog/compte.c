/* compte [n] : compte jusqu'à n, un nombre toutes les 200 ms */
#include "../hermes_u.h"
int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 10;
    for (int i = 1; i <= n; i++) { printf("%d ", i); sleep(200); }
    printf("\nfini\n");
    return 0;
}
