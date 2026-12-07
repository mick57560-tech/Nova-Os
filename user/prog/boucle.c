/* boucle : calcule sans jamais rendre la main (la préemption doit le partager) */
#include "../hermes_u.h"
int main(void) { volatile u32 n = 0; for (;;) n++; }
