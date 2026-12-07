/* Hermès OS - multitâche préemptif (tâches noyau, tourniquet, quantum 10 ms) */
#include "hermes.h"

#define MAX_TASKS 32
#define STACK     16384

static struct task tasks[MAX_TASKS];
static int cur = -1;
static int next_id;

static int  enabled(void) { return cur >= 0; }

static void task_trampoline_exit(void) { task_exit(); }

static int alloc_slot(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == T_DEAD && i != cur) {          /* récupère une tâche terminée */
            kfree(tasks[i].stack); tasks[i].stack = NULL; tasks[i].state = T_FREE;
        }
        if (tasks[i].state == T_FREE) return i;
    }
    return -1;
}

int task_create(const char *name, void (*fn)(void *), void *arg) {
    u32 f = irq_save();
    int i = alloc_slot();
    u8 *stack = i >= 0 ? kmalloc(STACK) : NULL;
    if (!stack) { irq_restore(f); return -1; }
    u32 *sp = (u32 *)(stack + STACK);
    *--sp = (u32)arg;                                        /* argument de fn */
    *--sp = (u32)task_trampoline_exit;                       /* adresse de retour de fn */
    sp -= sizeof(struct regs) / 4;
    struct regs *r = (struct regs *)sp;
    memset(r, 0, sizeof *r);
    r->ds = r->es = r->fs = r->gs = 0x10;
    r->cs = 0x08; r->eip = (u32)fn; r->eflags = 0x202;       /* IF=1 */
    struct task *t = &tasks[i];
    memset(t, 0, sizeof *t);
    t->id = next_id++; strncpy(t->name, name, sizeof t->name - 1);
    t->stack = stack; t->esp = (u32)r; t->state = T_READY;
    irq_restore(f);
    return t->id;
}

static void idle(void *a) { (void)a; for (;;) { hlt(); task_yield(); } }

void tasking_init(void) {
    struct task *t = &tasks[0];                              /* le contexte actuel devient « shell » */
    t->id = next_id++; strncpy(t->name, "shell", sizeof t->name - 1); t->state = T_READY;
    cur = 0;
    task_create("repos", idle, NULL);
}

/* Appelée depuis isr_dispatch (interruptions masquées) */
struct regs *schedule(struct regs *r) {
    if (!enabled()) return r;
    tasks[cur].esp = (u32)r;
    int next = -1;
    for (int k = 1; k <= MAX_TASKS; k++) {
        int i = (cur + k) % MAX_TASKS;
        if (tasks[i].state == T_READY && i != 1) { next = i; break; }  /* 1 = repos */
    }
    if (next < 0) next = tasks[cur].state == T_READY && cur != 1 ? cur : 1;
    cur = next;
    return (struct regs *)tasks[cur].esp;
}

void task_tick(void) {
    if (!enabled()) return;
    tasks[cur].cpu_ticks++;
    u32 now = timer_ticks();
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state == T_SLEEP && (i32)(now - tasks[i].wake) >= 0) tasks[i].state = T_READY;
}

void task_yield(void) { if (enabled()) __asm__ volatile("int $0x30"); }

void task_sleep_until(u32 tick) {
    if (!enabled()) { while ((i32)(tick - timer_ticks()) > 0) hlt(); return; }
    u32 f = irq_save();
    tasks[cur].wake = tick; tasks[cur].state = T_SLEEP;
    irq_restore(f);
    task_yield();
}

void task_exit(void) {
    cli();
    tasks[cur].state = T_DEAD;
    sti();
    for (;;) task_yield();
}

int task_kill(int id) {
    if (id <= 1) return -2;                                  /* shell et repos protégés */
    u32 f = irq_save();
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state != T_FREE && tasks[i].state != T_DEAD && tasks[i].id == id) {
            tasks[i].state = T_DEAD; irq_restore(f); return 0;
        }
    irq_restore(f);
    return -1;
}

int task_current_id(void) { return enabled() ? tasks[cur].id : 0; }

int task_list(struct task *out, int max) {
    u32 f = irq_save(); int n = 0;
    for (int i = 0; i < MAX_TASKS && n < max; i++)
        if (tasks[i].state != T_FREE && tasks[i].state != T_DEAD) out[n++] = tasks[i];
    irq_restore(f);
    return n;
}
