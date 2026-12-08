/* Hermès OS - initialisation du noyau */
#include "hermes.h"

static void banner(void) {
    console_set_color(11, 0);
    kprintf("  ╔══════════════════════════════════════════════════════════╗\n");
    kprintf("  ║   H E R M È S   O S                                      ║\n");
    kprintf("  ║   Système d'exploitation écrit de zéro - version %-8s║\n", HERMES_VERSION);
    kprintf("  ╚══════════════════════════════════════════════════════════╝\n");
    console_set_color(7, 0);
}
static void ok(const char *what) {
    kprintf("  [");
    console_set_color(10, 0); kprintf(" OK "); console_set_color(7, 0);
    kprintf("] %s\n", what);
}

void kmain(void) {
    serial_init();
    console_init();
    console_reserve_top(1, 0x70);                         /* barre d'état fixe */
    console_put_at(0, 0, " Hermès OS " HERMES_VERSION " ", 0x70);
    banner();
    ok("console VGA + port série COM1");
    gdt_init();          ok("GDT : segments noyau/utilisateur, TSS");
    idt_init();          ok("table des interruptions (IDT) et PIC 8259");
    mem_init();
    {
        char b[96];
        snprintf(b, sizeof b, "mémoire : %u Mio, %u pages libres", mem_total_kb() / 1024, mem_free_frames());
        ok(b);
    }
    paging_init();       ok("mémoire virtuelle : pagination, page 0 protégée");
    timer_init(100);     ok("minuterie PIT à 100 Hz");
    keyboard_init();     ok("clavier PS/2 (AZERTY) + entrée série");
    ata_init();
    {
        char b[96]; int n = 0; while (blkdev_at(n)) n++;
        snprintf(b, sizeof b, "disques ATA : %d détecté(s)", n); ok(b);
    }
    fs_init();
    {
        struct fs_usage u; fs_usage(&u); char b[96];
        if (u.volatile_) snprintf(b, sizeof b, "fichiers : aucun disque HermèsFS, disque en mémoire (volatil)");
        else snprintf(b, sizeof b, "fichiers : HermèsFS « %s » monté depuis %s", u.label, u.device);
        ok(b);
    }
    tasking_init();      ok("multitâche préemptif (tourniquet, 10 ms)");
    if (gfx_init(1024, 768) == 0) {
        char b[96];
        snprintf(b, sizeof b, "graphisme : 1024x768, 32 bits, mémoire vidéo en %p", (void *)gfx_lfb());
        console_go_graphic();                               /* copie le texte AVANT de changer de mode */
        gfx_start();
        mouse_init();
        wm_init();
        ok(b);
        ok("souris PS/2 et gestionnaire de fenêtres");
    } else kprintf("  [ -- ] graphisme : pas de carte compatible, mode texte\n");
    sti();
    if (net_init() == 0) {
        for (int i = 0; i < 300 && !net.up && !net.dhcp_failed; i++) sleep_ms(10);   /* DHCP : 3 s max */
        char b[96], ip[16];
        snprintf(b, sizeof b, "réseau : carte %s %02x:%02x:%02x:%02x:%02x:%02x", net.driver,
                 net.mac[0], net.mac[1], net.mac[2], net.mac[3], net.mac[4], net.mac[5]);
        ok(b);
        if (net.up) { ip_fmt(net.ip, ip); snprintf(b, sizeof b, "adresse IP %s obtenue par DHCP", ip); ok(b); }
        else kprintf("  [ -- ] pas de réponse DHCP : réseau non configuré\n");
    } else kprintf("  [ -- ] réseau : pas de carte compatible\n");
    kprintf("\nTapez « aide » pour commencer.\n\n");
    shell_run();
}
