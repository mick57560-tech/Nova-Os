/* devine [secret] : jeu « plus ou moins » au clavier */
#include "../hermes_u.h"
int main(int argc, char **argv) {
    int secret = argc > 1 ? atoi(argv[1]) : (int)(time() * 7919u % 100) + 1, essais = 0;
    char line[32];
    printf("J'ai choisi un nombre entre 1 et 100. À toi !\n");
    for (;;) {
        printf("> ");
        if (readline(line, sizeof line) < 0) return 3;
        int n = atoi(line); essais++;
        if (n < secret) printf("C'est plus.\n");
        else if (n > secret) printf("C'est moins.\n");
        else { printf("Bravo, trouvé en %d essai(s) !\n", essais); return 0; }
    }
}
