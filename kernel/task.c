/* Hermès OS - multitâche préemptif : tâches noyau et processus utilisateur
 *
 * Tourniquet, quantum de 10 ms (minuterie). Un processus utilisateur a son
 * propre espace d'adressage (CR3) et sa pile noyau (TSS.esp0). L'arrêt d'un
 * processus est différé jusqu'à son retour en anneau 3 : il ne meurt jamais
 * au milieu du noyau en tenant un verrou. Ses ressources sont rendues par
 * task_reap() quand il ne tourne plus. */
#include "hermes.h"

#define MAX_TASKS 32
#define STACK     16384

static struct task tasks[MAX_TASKS];
static int cur = -1;
static int next_id;
static u32 cur_cr3;
static volatile int fg_pid = -1;

static int enabled(void) { return cur >= 0; }

static void task_trampoline_exit(void) { task_exit(); }

/* Libère une tâche terminée (jamais la tâche courante) */
static void reap_slot(int i) {
    struct task *t = &tasks[i];
    if (t->dir) vm_destroy(t->dir);
    kfree(t->stack);
    memset(t, 0, sizeof *t);
    t->state = T_FREE;
}

static int alloc_slot(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == T_DEAD && i != cur && !tasks[i].user) reap_slot(i);  /* les processus attendent leur parent */
        if (tasks[i].state == T_FREE) return i;
    }
    return -1;
}

static struct task *new_task(const char *name, int *slot) {
    int i = alloc_slot();
    u8 *stack = i >= 0 ? kmalloc(STACK) : NULL;
    if (!stack) return NULL;
    struct task *t = &tasks[i];
    memset(t, 0, sizeof *t);
    t->id = next_id++; strncpy(t->name, name, sizeof t->name - 1);
    t->stack = stack; t->parent = enabled() ? tasks[cur].id : 0;
    *slot = i;
    return t;
}

/* Cadre de pile noyau : en anneau 0, « iret » ne dépile ni esp ni ss */
#define KFRAME (sizeof(struct regs) - 8)

int task_create(const char *name, void (*fn)(void *), void *arg) {
    u32 f = irq_save(); int slot;
    struct task *t = new_task(name, &slot);
    if (!t) { irq_restore(f); return -1; }
    u32 *sp = (u32 *)(t->stack + STACK);
    *--sp = (u32)arg;                                        /* argument de fn */
    *--sp = (u32)task_trampoline_exit;                       /* adresse de retour de fn */
    sp -= KFRAME / 4;
    struct regs *r = (struct regs *)sp;
    memset(r, 0, KFRAME);
    r->ds = r->es = r->fs = r->gs = 0x10;
    r->cs = 0x08; r->eip = (u32)fn; r->eflags = 0x202;       /* IF=1 */
    t->esp = (u32)r; t->state = T_READY;
    irq_restore(f);
    return t->id;
}

int task_create_user(const char *name, u32 *dir, u32 entry, u32 user_esp, u32 brk) {
    u32 f = irq_save(); int slot;
    struct task *t = new_task(name, &slot);
    if (!t) { irq_restore(f); return -1; }
    struct regs *r = (struct regs *)(t->stack + STACK - sizeof(struct regs));
    memset(r, 0, sizeof *r);
    r->ds = r->es = r->fs = r->gs = 0x23;                    /* segments anneau 3 */
    r->cs = 0x1B; r->ss = 0x23; r->eip = entry; r->useresp = user_esp;
    r->eflags = 0x202;                                       /* IF=1, IOPL=0 : pas d'accès aux ports */
    t->esp = (u32)r; t->user = 1; t->dir = dir; t->brk = t->heap_start = brk;
    t->state = T_READY;
    irq_restore(f);
    return t->id;
}

static void idle(void *a) { (void)a; for (;;) { hlt(); task_yield(); } }

void tasking_init(void) {
    struct task *t = &tasks[0];                              /* le contexte actuel devient « shell » */
    t->id = next_id++; strncpy(t->name, "shell", sizeof t->name - 1); t->state = T_READY;
    cur = 0;
    cur_cr3 = (u32)paging_kernel_dir();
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
    struct task *t = &tasks[cur];
    u32 cr3 = t->dir ? (u32)t->dir : (u32)paging_kernel_dir();
    if (cr3 != cur_cr3) { __asm__ volatile("mov %0, %%cr3" :: "r"(cr3) : "memory"); cur_cr3 = cr3; }
    if (t->user) tss_set_kernel_stack((u32)t->stack + STACK);
    return (struct regs *)t->esp;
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
    if (!tasks[cur].kill_pending) { tasks[cur].wake = tick; tasks[cur].state = T_SLEEP; }
    irq_restore(f);
    task_yield();
}

void task_exit(void) {
    cli();
    tasks[cur].state = T_DEAD;
    sti();
    for (;;) task_yield();
}

/* Fin du processus courant depuis une interruption (exit, faute, arrêt demandé) */
struct regs *task_exit_current(struct regs *r, int code) {
    if (tasks[cur].user) { wm_destroy_owned(tasks[cur].id); tcp_abort_owned(tasks[cur].id); }
    tasks[cur].exit_code = code;
    tasks[cur].state = T_DEAD;
    if (tasks[cur].id == fg_pid) fg_pid = -1;
    return schedule(r);
}

int task_kill(int id) {
    if (id <= 1) return -2;                                  /* shell et repos protégés */
    u32 f = irq_save();
    for (int i = 0; i < MAX_TASKS; i++) {
        struct task *t = &tasks[i];
        if (t->state == T_FREE || t->state == T_DEAD || t->id != id) continue;
        if (t->user) {                                       /* arrêt différé au retour en anneau 3 */
            t->kill_pending = 1; t->exit_code = -2;
            if (t->state == T_SLEEP) t->state = T_READY;
        } else t->state = T_DEAD;
        t->waiting_input = 0;
        irq_restore(f); return 0;
    }
    irq_restore(f);
    return -1;
}

/* Attente du clavier : à appeler interruptions masquées, après avoir vu la file vide */
void task_block_input(void) {
    if (!enabled() || tasks[cur].kill_pending) return;
    tasks[cur].waiting_input = 1;
    tasks[cur].wake = timer_ticks() + 50;                    /* filet de sécurité : 500 ms */
    tasks[cur].state = T_SLEEP;
}
void task_wake_input(void) {
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].waiting_input) { tasks[i].waiting_input = 0; if (tasks[i].state == T_SLEEP) tasks[i].state = T_READY; }
}

int task_should_die(void) { return enabled() && tasks[cur].kill_pending; }
struct task *task_current(void) { return enabled() ? &tasks[cur] : NULL; }
int task_current_id(void) { return enabled() ? tasks[cur].id : 0; }

/* Attend la fin du processus pid ; renvoie 0 et son code, -1 s'il n'existe pas */
int task_wait(int pid, int *code) {
    for (;;) {
        u32 f = irq_save(); int found = 0;
        for (int i = 0; i < MAX_TASKS; i++) {
            if (tasks[i].state == T_FREE || tasks[i].id != pid) continue;
            found = 1;
            if (tasks[i].state == T_DEAD) {
                if (code) *code = tasks[i].exit_code;
                reap_slot(i); irq_restore(f); return 0;
            }
        }
        irq_restore(f);
        if (!found) return -1;
        sleep_ms(10);
    }
}

/* Récupère un processus d'arrière-plan terminé ; 1 si trouvé */
int task_collect(int *pid, char name[16], int *code) {
    u32 f = irq_save();
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state == T_DEAD && i != cur && tasks[i].id != fg_pid) {
            *pid = tasks[i].id; memcpy(name, tasks[i].name, 16); *code = tasks[i].exit_code;
            int user = tasks[i].user;
            reap_slot(i); irq_restore(f);
            if (user) return 1;
            f = irq_save();
        }
    irq_restore(f);
    return 0;
}

void task_set_foreground(int pid) { fg_pid = pid; }
int  task_foreground(void) { return fg_pid; }

int task_list(struct task *out, int max) {
    u32 f = irq_save(); int n = 0;
    for (int i = 0; i < MAX_TASKS && n < max; i++)
        if (tasks[i].state != T_FREE && tasks[i].state != T_DEAD) out[n++] = tasks[i];
    irq_restore(f);
    return n;
}
