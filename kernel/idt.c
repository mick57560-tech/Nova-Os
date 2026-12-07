/* Hermès OS - IDT, PIC 8259 et gestion des exceptions */
#include "hermes.h"

struct idt_entry { u16 off_lo, sel; u8 zero, flags; u16 off_hi; } __attribute__((packed));
struct idt_ptr   { u16 limit; u32 base; } __attribute__((packed));

static struct idt_entry idt[256];
static irq_handler_t handlers[16];
extern u32 isr_table[49];
extern void isr128(void);

static const char *exc_names[32] = {
    "Division par zéro", "Débogage", "NMI", "Point d'arrêt", "Débordement",
    "Hors limites", "Instruction invalide", "Coprocesseur absent", "Double faute",
    "Segment coprocesseur", "TSS invalide", "Segment absent", "Faute de pile",
    "Protection générale", "Défaut de page", "Réservée", "Erreur FPU x87",
    "Alignement", "Machine check", "Erreur SIMD", "Virtualisation", "Protection de contrôle",
    "Réservée", "Réservée", "Réservée", "Réservée", "Réservée", "Réservée",
    "Injection hyperviseur", "Communication VMM", "Sécurité", "Réservée",
};

static void set_gate(int n, u32 h) {
    idt[n].off_lo = h & 0xFFFF; idt[n].off_hi = h >> 16;
    idt[n].sel = 0x08; idt[n].zero = 0; idt[n].flags = 0x8E;
}

static void pic_remap(void) {
    u8 m1 = inb(0x21), m2 = inb(0xA1);
    outb(0x20, 0x11); io_wait(); outb(0xA0, 0x11); io_wait();
    outb(0x21, 0x20); io_wait(); outb(0xA1, 0x28); io_wait();   /* IRQ0-15 -> 32-47 */
    outb(0x21, 0x04); io_wait(); outb(0xA1, 0x02); io_wait();
    outb(0x21, 0x01); io_wait(); outb(0xA1, 0x01); io_wait();
    (void)m1; (void)m2;
    outb(0x21, 0xFF); outb(0xA1, 0xFF);                          /* tout masqué */
}

static void irq_unmask(int irq) {
    u16 port = irq < 8 ? 0x21 : 0xA1;
    outb(port, inb(port) & ~(1 << (irq & 7)));
    if (irq >= 8) outb(0x21, inb(0x21) & ~(1 << 2));             /* cascade */
}

void irq_install(int irq, irq_handler_t h) { handlers[irq] = h; irq_unmask(irq); }

void idt_init(void) {
    pic_remap();
    for (int i = 0; i < 49; i++) set_gate(i, isr_table[i]);
    set_gate(128, (u32)isr128);
    idt[128].flags = 0xEF;                     /* porte de piège, appelable depuis l'anneau 3 */
    struct idt_ptr p = { sizeof idt - 1, (u32)idt };
    __asm__ volatile("lidt %0" :: "m"(p));
}

void panic(const char *msg) {
    cli();
    console_set_color(15, 4);
    kprintf("\n*** PANIQUE NOYAU : %s ***\nSystème arrêté.\n", msg);
    wm_emergency();
    for (;;) hlt();
}

struct regs *isr_dispatch(struct regs *r) {
    if (r->int_no < 32) {
        u32 cr2; __asm__ volatile("mov %%cr2,%0" : "=r"(cr2));
        if (r->cs & 3) return user_fault(r, exc_names[r->int_no], cr2);   /* un programme, pas le noyau */
        cli();
        console_set_color(15, 4);
        kprintf("\n*** EXCEPTION %u : %s ***\n", r->int_no, exc_names[r->int_no]);
        kprintf("EIP=%p  CS=%x  EFLAGS=%x  ERR=%x  CR2=%p\n", (void *)r->eip, r->cs, r->eflags, r->err_code, (void *)cr2);
        kprintf("EAX=%p EBX=%p ECX=%p EDX=%p\n", (void *)r->eax, (void *)r->ebx, (void *)r->ecx, (void *)r->edx);
        kprintf("ESI=%p EDI=%p EBP=%p  tâche n°%d\n", (void *)r->esi, (void *)r->edi, (void *)r->ebp, task_current_id());
        if (r->int_no == 14)
            kprintf("Accès %s en %s à l'adresse %p (%s)\n", r->err_code & 2 ? "écriture" : "lecture",
                    r->err_code & 4 ? "mode utilisateur" : "mode noyau", (void *)cr2,
                    r->err_code & 1 ? "violation de protection" : "page absente");
        panic("exception processeur non gérée");
    }
    if (r->int_no == 128) {
        r = syscall_dispatch(r);
        if ((r->cs & 3) && task_should_die()) return task_exit_current(r, -2);
        return r;
    }
    if (r->int_no == 48) return schedule(r);                 /* task_yield() */
    int irq = (int)r->int_no - 32;
    if (handlers[irq]) handlers[irq](r);
    if (irq >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
    if ((r->cs & 3) && task_should_die()) return task_exit_current(r, -2);  /* arrêt différé */
    if (irq == 0) return schedule(r);                        /* préemption à chaque tic */
    return r;
}
