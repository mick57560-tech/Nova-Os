#ifndef NOVA_XHCI_H
#define NOVA_XHCI_H
/* Original freestanding polling implementation from xHCI 1.2b sections 4-7.
 * Target: QEMU PCI 1b36:000d, direct USB2 HID Boot keyboard/mouse only.
 * Intel: https://cdrdv2-public.intel.com/625472/625472_xHCI_Rev1_2b.pdf
 * Register/TRB behavior cross-checked against official QEMU hw/usb/hcd-xhci.c;
 * no QEMU or other GPL driver implementation is incorporated here.
 * Identity-mapped coherent x86 DMA. No Boot Services, IRQs or general allocator.
 * DMA memory remains live for the controller lifetime, including failures.
 * One synchronous owner; callbacks must not recursively call start/poll.
 */
#include "nova_boot.h"
#include "nova_hid.h"
#include "nova_usb_descriptors.h"
#define NOVA_XHCI_MAX_SLOTS 8u
#define NOVA_XHCI_RING_TRBS 64u
#define NOVA_XHCI_EVENT_TRBS 256u
#define NOVA_XHCI_INIT_MS UINT64_C(30000) /* L39 : 21 ports sur la tour + attentes de 5 s */
#define NOVA_XHCI_WAIT_MS UINT64_C(1000)
#define NOVA_XHCI_STAGNANT_READS 1000000u
typedef enum {
    NOVA_XHCI_OK = 0,
    NOVA_XHCI_ARGUMENT = 1,
    NOVA_XHCI_CLOCK = 2,
    NOVA_XHCI_NO_CONTROLLER = 3,
    NOVA_XHCI_UNSUPPORTED = 4,
    NOVA_XHCI_BAR = 5,
    NOVA_XHCI_CAPS = 6,
    NOVA_XHCI_OWNERSHIP = 7,
    NOVA_XHCI_RESET = 8,
    NOVA_XHCI_DMA = 9,
    NOVA_XHCI_COMMAND = 10,
    NOVA_XHCI_TRANSFER = 11,
    NOVA_XHCI_DESCRIPTOR = 12,
    NOVA_XHCI_CORRELATION = 13,
    NOVA_XHCI_LIMIT = 14,
    NOVA_XHCI_DISCONNECTED = 15
} NOVA_XHCI_STATUS;
typedef struct {
    void *context;
    uint32_t (*pci_read32)(void *, uint8_t, uint8_t, uint8_t, uint16_t);
    void (*pci_write32)(void *, uint8_t, uint8_t, uint8_t, uint16_t, uint32_t);
    uint32_t (*mmio_read32)(void *, uint64_t);
    void (*mmio_write32)(void *, uint64_t, uint32_t);
    uint64_t (*now_ms)(void *);
    void (*trace)(void *, const char *, uint32_t, uint32_t, uint32_t);
} NOVA_XHCI_PLATFORM;
typedef struct {
    uint64_t parameter;
    uint32_t status, control;
} NOVA_XHCI_TRB;
_Static_assert(sizeof(NOVA_XHCI_TRB) == 16, "xHCI TRB ABI");
typedef struct {
    NOVA_XHCI_TRB *trbs;
    uint16_t next;
    uint8_t cycle, reserved;
} NOVA_XHCI_RING;
/* L24 : une fonction HID d'amorcage (clavier ou souris) d'un appareil.
 * Un appareil composite (recepteur sans fil) peut en avoir deux. */
typedef struct {
    uint8_t endpoint, protocol, active, armed;
    uint16_t report_length, reserved;
    uint8_t *report;
    NOVA_XHCI_RING interrupt;
    uint64_t pending;
    NOVA_HID_KEYBOARD keyboard;
    NOVA_HID_MOUSE mouse;
} NOVA_XHCI_FUNCTION;
typedef struct {
    uint8_t slot, port, speed, active, functions, reserved;
    uint16_t packet;
    uint16_t vendor_id, product_id;
    uint8_t identity_valid;
    uint8_t *input, *output, *buffer;
    NOVA_XHCI_RING control;
    NOVA_XHCI_FUNCTION f[2];
    /* L25 : cle USB (stockage de masse), lecture seule. */
    NOVA_XHCI_RING bulk_in, bulk_out;
    uint8_t *sector;
    uint8_t msc, msc_in, msc_out, msc_lun;
    uint32_t msc_tag;
} NOVA_XHCI_DEVICE;
#define NOVA_XHCI_DEFERRED 48u
typedef struct {
    int status;
    uint32_t keyboard_count, mouse_count, report_count, errors;
    NOVA_XHCI_PLATFORM io;
    NOVA_ARENA *arena;
    uint64_t base, bar_bytes, op, runtime, doorbell, started, last_time;
    uint64_t *dcbaa;
    NOVA_XHCI_TRB *events;
    uint64_t *erst;
    NOVA_XHCI_RING commands;
    NOVA_XHCI_DEVICE devices[NOVA_XHCI_MAX_SLOTS];
    uint32_t pci_command, stagnant_reads;
    uint16_t event_next;
    uint8_t event_cycle, ports, slots, context_bytes, bus, dev, fn, running, busy, ac64;
    /* L23 : controleur reel (non QEMU) et routage des ports Intel. */
    uint8_t generic, routed;
    uint32_t pci_id, route_usb2, route_usb3;
    /* L24 : evenements arrives pendant une commande ou un transfert de controle,
     * traites ensuite par nova_xhci_poll ; branchements a chaud en attente. */
    NOVA_XHCI_TRB deferred[NOVA_XHCI_DEFERRED];
    /* L48 : initializing = 1 seulement pendant nova_xhci_start (budget global 30 s). */
    uint8_t deferred_head, deferred_count, in_maintenance, initializing;
    uint32_t connect_pending, port_failed, disable_pending, hotplug_count, deferred_lost;
    /* L25 : derniere cle USB lue (resume pour l'ecran de diagnostic). */
    uint32_t disk_count, disk_blocks, disk_block_bytes, disk_status;
    uint16_t disk_signature;
    uint8_t disk_port, disk_speed;
    char disk_name[25];
} NOVA_XHCI;
/* L23 : attente bornee sans registre (stabilisation materielle). */
static inline void nova_xhci_settle(NOVA_XHCI *x, uint32_t ms) {
    uint64_t s = x->io.now_ms(x->io.context);
    for (uint32_t k = 0; k < 400000000u; k++) {
        uint64_t n = x->io.now_ms(x->io.context);
        if (n < s || n - s >= ms)
            return;
    }
}
/* L23 : puces Intel dont les ports USB 2 sont confies par defaut au controleur
 * EHCI ; le systeme doit les basculer vers xHCI (XUSB2PR 0xD0, USB3_PSSEN 0xD8),
 * comme le fait Linux. 8 series/C220, 9 series, C610 (tour), Haswell-ULT (portable). */
static inline int nova_xhci_intel_switchable(uint32_t id) {
    if ((id & 65535u) != 0x8086u)
        return 0;
    switch (id >> 16) {
    case 0x1e31u: case 0x8c31u: case 0x9c31u: case 0x8cb1u: case 0x9cb1u: case 0x8d31u:
        return 1;
    default:
        return 0;
    }
}
static inline void nova_xhci_zero(void *p, size_t n) {
    uint8_t *b = p;
    for (size_t i = 0; i < n; i++)
        b[i] = 0;
}
static inline void nova_xhci_fence(void) { __asm__ __volatile__("mfence" ::: "memory"); }
static inline uint64_t nova_xhci_address(const void *p) { return (uint64_t)(uintptr_t)p; }
static inline void nova_xhci_trace(NOVA_XHCI *x, const char *tag, uint32_t a, uint32_t b,
                                   uint32_t c) {
    if (x->io.trace)
        x->io.trace(x->io.context, tag, a, b, c);
}
static inline int nova_xhci_error(NOVA_XHCI *x, int status, uint32_t a, uint32_t b) {
    x->errors++;
    nova_xhci_trace(x, "NOVA6_XHCI_ERROR", (uint32_t)status, a, b);
    return status;
}
static inline uint32_t nova_xhci_read(NOVA_XHCI *x, uint64_t a) {
    return x->io.mmio_read32(x->io.context, a);
}
static inline void nova_xhci_write(NOVA_XHCI *x, uint64_t a, uint32_t v) {
    x->io.mmio_write32(x->io.context, a, v);
}
static inline void nova_xhci_write64(NOVA_XHCI *x, uint64_t a, uint64_t v) {
    nova_xhci_write(x, a, (uint32_t)v);
    nova_xhci_write(x, a + 4, (uint32_t)(v >> 32));
}
static inline uint32_t nova_xhci_pci(NOVA_XHCI *x, uint16_t r) {
    return x->io.pci_read32(x->io.context, x->bus, x->dev, x->fn, r);
}
static inline void nova_xhci_pci_write(NOVA_XHCI *x, uint16_t r, uint32_t v) {
    x->io.pci_write32(x->io.context, x->bus, x->dev, x->fn, r, v);
}
/* Deadlines are measured by the platform clock. The independent read guard
 * detects a clock which stops advancing: every observed tick rearms it.
 * Clock diagnostics use existing ERROR tags: 0xf0000001=backward,
 * 0xf0000002=stagnant. A second ERROR identifies the waiting stage/elapsed ms.
 * Stage families: 1=MMIO wait(clear), 2=MMIO wait(set), 4=command, 8=control.
 * MMIO stages encode mask[11:0] in bits27:16 and BAR offset in bits15:0.
 * Command stages encode TRB type; control stages encode slot/type/request.
 */
static inline uint32_t nova_xhci_elapsed(NOVA_XHCI *x, uint64_t begin) {
    uint64_t elapsed = x->last_time >= begin ? x->last_time - begin : 0;
    return elapsed > UINT32_MAX ? UINT32_MAX : (uint32_t)elapsed;
}
static inline int nova_xhci_time(NOVA_XHCI *x, uint64_t begin, uint64_t budget) {
    uint64_t n = x->io.now_ms(x->io.context);
    /* begin may be a newer sample than last_time. Check it before unsigned
     * subtraction so a reversal between begin and first poll stays CLOCK. */
    if (n < x->last_time || n < begin || n < x->started)
        return nova_xhci_error(x, NOVA_XHCI_CLOCK, UINT32_C(0xf0000001),
                               nova_xhci_elapsed(x, begin));
    if (n == x->last_time) {
        if (++x->stagnant_reads >= NOVA_XHCI_STAGNANT_READS)
            return nova_xhci_error(x, NOVA_XHCI_CLOCK, UINT32_C(0xf0000002),
                                   nova_xhci_elapsed(x, begin));
    } else {
        x->stagnant_reads = 0;
    }
    x->last_time = n;
    /* L48 (correctif P10/P14 COCO) : le budget global de 30 s compte depuis le
     * demarrage du controleur et ne vaut que pendant la mise en route. Apres,
     * seule la fenetre propre a l'operation (begin, budget) s'applique. */
    if ((x->initializing && n - x->started >= NOVA_XHCI_INIT_MS) || n - begin >= budget)
        return NOVA_XHCI_LIMIT;
    return 0;
}
static inline int nova_xhci_wait_failure(NOVA_XHCI *x, int time_status, int failure, uint32_t stage,
                                         uint64_t begin) {
    int status = time_status == NOVA_XHCI_CLOCK ? NOVA_XHCI_CLOCK : failure;
    return nova_xhci_error(x, status, stage, nova_xhci_elapsed(x, begin));
}
/* L48 : pendant la mise en route, refuse toute operation au-dela des 30 s
 * (inchange). En regime normal, ouvre simplement la fenetre de l'operation
 * a son depart : commande 5 s, controle 1 s, bulk 3 s, attente registre 1 s.
 * Avant L48, tout transfert lance plus de 30 s apres le demarrage echouait
 * (essai portable L44 : rapport a 137 s, XHCI_ERROR|11|0x90000002). */
static inline int nova_xhci_wait_begin(NOVA_XHCI *x, uint64_t *begin, int failure, uint32_t stage) {
    uint64_t from = x->initializing ? x->started : x->last_time;
    uint64_t budget = x->initializing ? NOVA_XHCI_INIT_MS : UINT64_MAX;
    int status = nova_xhci_time(x, from, budget);
    if (status)
        return nova_xhci_wait_failure(x, status, failure, stage, from);
    *begin = x->last_time;
    return 0;
}
static inline int nova_xhci_wait(NOVA_XHCI *x, uint64_t a, uint32_t mask, uint32_t want,
                                 int failure) {
    uint32_t stage = (want ? UINT32_C(0x20000000) : UINT32_C(0x10000000)) | ((mask & 4095u) << 16) |
                     ((uint32_t)(a - x->base) & 65535u);
    uint64_t begin = 0;
    int initial = nova_xhci_wait_begin(x, &begin, failure, stage);
    if (initial)
        return initial;
    for (;;) {
        if ((nova_xhci_read(x, a) & mask) == want)
            return 0;
        int s = nova_xhci_time(x, begin, NOVA_XHCI_WAIT_MS);
        if (s)
            return nova_xhci_wait_failure(x, s, failure,
                                          (want ? UINT32_C(0x20000000) : UINT32_C(0x10000000)) |
                                              ((mask & 4095u) << 16) |
                                              ((uint32_t)(a - x->base) & 65535u),
                                          begin);
    }
}
static inline int nova_xhci_overlap(uint64_t a, uint64_t n, uint64_t b, uint64_t m) {
    return n && m && a < b + m && b < a + n;
}
static inline int nova_xhci_bar_safe(const NOVA_BOOT_INFO *b, uint64_t a, uint64_t n) {
    if (!a || !n || a > UINT64_MAX - n ||
        nova_xhci_overlap(a, n, nova_xhci_address(b->arena_base), b->arena_bytes) ||
        nova_xhci_overlap(a, n, b->framebuffer.address, b->framebuffer.size))
        return 0;
    if (b->memory_map_bytes) {
        if (!nova_memory_map_valid(b->memory_map, b->memory_map_bytes, b->descriptor_size,
                                   b->descriptor_version))
            return 0;
        const uint8_t *p = b->memory_map;
        for (uint64_t i = 0; i < b->memory_map_bytes; i += b->descriptor_size) {
            uint32_t t = (uint32_t)p[i] | ((uint32_t)p[i + 1] << 8) | ((uint32_t)p[i + 2] << 16) |
                         ((uint32_t)p[i + 3] << 24);
            uint64_t m = nova_boot_u64(p + i + 8), z = nova_boot_u64(p + i + 24) * 4096u;
            if (((t >= 1u && t <= 10u) || t == 14u) && nova_xhci_overlap(a, n, m, z))
                return 0;
        }
    }
    return 1;
}
static inline void *nova_xhci_alloc(NOVA_XHCI *x, uint64_t n, uint64_t alignment) {
    void *p = nova_arena_alloc(x->arena, n, alignment);
    if (!p)
        return 0;
    uint64_t a = nova_xhci_address(p);
    if (!x->ac64 && (a > UINT32_MAX || n - 1u > UINT32_MAX - a))
        return 0;
    nova_xhci_zero(p, (size_t)n);
    return p;
}
static inline int nova_xhci_ring_init(NOVA_XHCI *x, NOVA_XHCI_RING *r) {
    r->trbs = nova_xhci_alloc(x, NOVA_XHCI_RING_TRBS * 16u, 1024);
    r->next = 0;
    r->cycle = 1;
    return r->trbs != 0;
}
/* Publish control last; each ring has one Link TRB with Toggle Cycle. At most
 * one TD is outstanding per endpoint, so producer cannot overrun consumer. */
static inline uint64_t nova_xhci_put(NOVA_XHCI_RING *r, uint64_t p, uint32_t s, uint32_t ctl) {
    if (r->next == NOVA_XHCI_RING_TRBS - 1u) {
        NOVA_XHCI_TRB *l = r->trbs + r->next;
        l->parameter = nova_xhci_address(r->trbs);
        l->status = 0;
        nova_xhci_fence();
        ((volatile NOVA_XHCI_TRB *)l)->control = (6u << 10) | 2u | r->cycle;
        r->next = 0;
        r->cycle ^= 1;
    }
    NOVA_XHCI_TRB *t = r->trbs + r->next++;
    t->parameter = p;
    t->status = s;
    nova_xhci_fence();
    ((volatile NOVA_XHCI_TRB *)t)->control = ctl | r->cycle;
    return nova_xhci_address(t);
}
static inline int nova_xhci_event(NOVA_XHCI *x, NOVA_XHCI_TRB *out) {
    volatile NOVA_XHCI_TRB *t = x->events + x->event_next;
    uint32_t c = t->control;
    if ((c & 1u) != x->event_cycle)
        return 0;
    nova_xhci_fence();
    out->parameter = t->parameter;
    out->status = t->status;
    out->control = c;
    if (++x->event_next == NOVA_XHCI_EVENT_TRBS) {
        x->event_next = 0;
        x->event_cycle ^= 1;
    }
    nova_xhci_write64(x, x->runtime + 0x38, nova_xhci_address(x->events + x->event_next) | 8u);
    return 1;
}
static inline void nova_xhci_defer(NOVA_XHCI *x, const NOVA_XHCI_TRB *e) {
    if (x->deferred_count >= NOVA_XHCI_DEFERRED) {
        x->deferred_lost++;
        return;
    }
    x->deferred[(x->deferred_head + x->deferred_count) % NOVA_XHCI_DEFERRED] = *e;
    x->deferred_count++;
}
/* L39 : sur la tour, l'adressage du 2e recepteur sans fil (port 6) n'a pas
 * repondu en 1 s ; NOVA abandonnait alors TOUT l'USB, y compris le clavier
 * deja reconnu sur le port 5. Desormais : attente de 5 s (comme Linux), puis
 * abandon propre de la commande (bit CA du registre CRCR) et seul ce port est
 * ignore. Un code d'echec du controleur ne concerne aussi que l'appareil. */
#define NOVA_XHCI_CMD_MS UINT64_C(5000)
/* P05 prototype on a L40 COPY, pending QEMU/hardware validation.
 * If the ring WAS running, CC24 confirms that its abort is complete.
 * If CRR was already zero, no CC24 is guaranteed: drain queued events
 * and reset/rearm the stopped ring to remove never-executed TRBs.
 * Never modify the command ring while CRR=1; preserve other HID rings.
 * (Correctif COCO/PILOTES P05+P06+P07, integre par Construction en L43.)
 */
static inline int nova_xhci_abort_command(NOVA_XHCI *x) {
    if (!x || !x->commands.trbs || !x->events)
        return 0;
    uint64_t base = nova_xhci_address(x->commands.trbs);
    if ((base & 63u) != 0u)
        return 0;
    uint32_t crcr = nova_xhci_read(x, x->op + 0x18);
    /* If CRR=0 the controller is already stopped: a command that was
     * queued but whose doorbell was lost may never generate CC24. xHCI
     * allows a CRCR dequeue-pointer update only with CRR=0. We must still
     * drain command completions before resetting/rearming the ring. */
    int idle_before_abort = !(crcr & 8u);
    if (!idle_before_abort) {
        /* Use a valid 64-bit ring pointer even if CRR races to zero before
         * the CA write. Some Intel controllers require both dwords. */
        nova_xhci_write64(x, x->op + 0x18, base | 4u);
    }
    uint64_t begin = x->io.now_ms(x->io.context);
    uint64_t last = begin;
    uint32_t stagnant = 0;
    int stopped_event = idle_before_abort;
    for (;;) {
        NOVA_XHCI_TRB e;
        int event_seen = nova_xhci_event(x, &e);
        if (event_seen) {
            uint32_t et = (e.control >> 10) & 63u;
            if (et == 33u) {
                uint32_t code = e.status >> 24;
                if (code == 24u) {
                    uint64_t p = e.parameter;
                    if (p < base || p >= base + NOVA_XHCI_RING_TRBS * 16u || ((p - base) & 15u)) {
                        nova_xhci_trace(x, "NOVA6_XHCI_RING_BADPTR", (uint32_t)p, (uint32_t)(p >> 32), code);
                        return 0;
                    }
                    stopped_event = 1;
                    nova_xhci_trace(x, "NOVA6_XHCI_RING_STOPPED", (uint32_t)(p - base), code, 0);
                } else {
                    /* Late command success/abort events are NOT completions
                     * of the next command. Drain them before ring reset. */
                    nova_xhci_trace(x, "NOVA6_XHCI_RING_DRAIN", code, (uint32_t)e.parameter, 0);
                }
            } else {
                nova_xhci_defer(x, &e);
            }
        }
        if (!event_seen && stopped_event && !(nova_xhci_read(x, x->op + 0x18) & 8u)) {
            /* No queued event remains and CRR=0. Re-arm at the
             * aligned base; producer and consumer cycles are both one. */
            nova_xhci_zero(x->commands.trbs, NOVA_XHCI_RING_TRBS * sizeof(NOVA_XHCI_TRB));
            x->commands.next = 0;
            x->commands.cycle = 1;
            nova_xhci_fence();
            nova_xhci_write64(x, x->op + 0x18, base | 1u);
            if (idle_before_abort)
                nova_xhci_trace(x, "NOVA6_XHCI_RING_IDLE", (uint32_t)base, 0, 0);
            nova_xhci_trace(x, "NOVA6_XHCI_RING_REARM", (uint32_t)base, (uint32_t)(base >> 32), 1);
            return 1;
        }
        /* Command Abort has its own deadline independent of the initial
         * enumeration budget, which might already be exhausted. */
        uint64_t n = x->io.now_ms(x->io.context);
        if (n < last || n < begin || n - begin >= NOVA_XHCI_CMD_MS)
            return 0;
        if (n == last) {
            if (++stagnant >= NOVA_XHCI_STAGNANT_READS)
                return 0;
        } else {
            stagnant = 0;
        }
        last = n;
    }
}
static inline int nova_xhci_command(NOVA_XHCI *x, uint32_t type, uint8_t slot, uint64_t parameter,
                                    uint8_t *result) {
    uint64_t ptr = nova_xhci_put(&x->commands, parameter, 0, (type << 10) | ((uint32_t)slot << 24));
    nova_xhci_fence();
    nova_xhci_write(x, x->doorbell, 0);
    uint32_t stage = UINT32_C(0x40000000) | type;
    uint64_t begin = 0;
    int initial = nova_xhci_wait_begin(x, &begin, NOVA_XHCI_COMMAND, stage);
    if (initial)
        return initial;
    for (;;) {
        NOVA_XHCI_TRB e;
        if (nova_xhci_event(x, &e)) {
            uint32_t et = (e.control >> 10) & 63u;
            if (et == 33u) {
                /* A delayed Command Ring Stopped (CC24) / Command Aborted
                 * (CC25) is NOT a completion of this newly queued TRB.
                 * Consume it and keep waiting for the exact command pointer.
                 * All other pointer/slot mismatches still fail closed. */
                uint32_t completion = e.status >> 24;
                if (completion == 24u || completion == 25u) {
                    nova_xhci_trace(x, "NOVA6_XHCI_CMD_LATE", completion,
                                    (uint32_t)e.parameter, (uint32_t)(e.parameter >> 32));
                    continue;
                }
                if (e.parameter != ptr || (slot && (e.control >> 24) != slot))
                    return nova_xhci_error(x, NOVA_XHCI_CORRELATION, type, slot);
                if ((e.status >> 24) != 1u)
                    return nova_xhci_error(x, NOVA_XHCI_TRANSFER, UINT32_C(0x40000000) | type, e.status >> 24);
                if (result)
                    *result = (uint8_t)(e.control >> 24);
                return 0;
            }
            /* L24 : rapports HID et changements de port gardes pour plus tard. */
            nova_xhci_defer(x, &e);
        }
        int s = nova_xhci_time(x, begin, NOVA_XHCI_CMD_MS);
        if (s) {
            if (s == NOVA_XHCI_CLOCK)
                return nova_xhci_wait_failure(x, s, NOVA_XHCI_COMMAND, UINT32_C(0x40000000) | type, begin);
            nova_xhci_trace(x, "NOVA6_XHCI_CMD_ABORT", type, slot, nova_xhci_elapsed(x, begin));
            if (!nova_xhci_abort_command(x))
                return nova_xhci_wait_failure(x, s, NOVA_XHCI_COMMAND, UINT32_C(0x40000000) | type, begin);
            return nova_xhci_error(x, NOVA_XHCI_TRANSFER, UINT32_C(0x41000000) | type, slot);
        }
    }
}
/* USB control TD: immediate SETUP, optional IN data, opposite status direction.
 * IOC only on status. ISP on IN data preserves short-packet actual length.
 * A short Data event never completes the request before the Status event. */
static inline int nova_xhci_control(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, uint8_t request_type,
                                    uint8_t request, uint16_t value, uint16_t index,
                                    uint16_t length, uint16_t *actual) {
    if (length > 512u || (length && !(request_type & 128u)))
        return NOVA_XHCI_ARGUMENT;
    uint64_t setup = (uint64_t)request_type | ((uint64_t)request << 8) | ((uint64_t)value << 16) |
                     ((uint64_t)index << 32) | ((uint64_t)length << 48);
    uint32_t direction = (request_type & 128u) ? 1u : 0u;
    nova_xhci_zero(d->buffer, 512);
    uint64_t setup_ptr =
        nova_xhci_put(&d->control, setup, 8, (2u << 10) | 64u | (length ? 3u << 16 : 0));
    uint64_t data_ptr = 0;
    if (length)
        data_ptr = nova_xhci_put(&d->control, nova_xhci_address(d->buffer), length,
                                 (3u << 10) | (direction << 16) | 4u);
    uint64_t status_ptr =
        nova_xhci_put(&d->control, 0, 0, (4u << 10) | 32u | ((length ? direction ^ 1u : 1u) << 16));
    nova_xhci_fence();
    nova_xhci_write(x, x->doorbell + 4u * d->slot, 1);
    uint16_t got = length;
    int short_seen = 0;
    uint32_t stage =
        UINT32_C(0x80000000) | ((uint32_t)d->slot << 16) | ((uint32_t)request_type << 8) | request;
    uint64_t begin = 0;
    int initial = nova_xhci_wait_begin(x, &begin, NOVA_XHCI_TRANSFER, stage);
    if (initial)
        return initial;
    for (;;) {
        NOVA_XHCI_TRB e;
        if (nova_xhci_event(x, &e)) {
            uint32_t et = (e.control >> 10) & 63u;
            if (et == 32u) {
                uint32_t code = e.status >> 24, residual = e.status & 0xffffffu;
                if ((e.control >> 24) != d->slot || ((e.control >> 16) & 31u) != 1u) {
                    nova_xhci_defer(x, &e); /* L24 : autre appareil ou autre point d'acces */
                    continue;
                }
                if (e.control & 4u)
                    return NOVA_XHCI_CORRELATION;
                if (e.parameter == data_ptr && data_ptr && code == 13u && !short_seen &&
                    residual <= length) {
                    got = (uint16_t)(length - residual);
                    short_seen = 1;
                } else if (e.parameter == status_ptr) {
                    if (code != 1u || residual)
                        return NOVA_XHCI_TRANSFER;
                    if (actual)
                        *actual = got;
                    return 0;
                } else if (e.parameter == setup_ptr || e.parameter == data_ptr)
                    return code == 1u ? NOVA_XHCI_CORRELATION : NOVA_XHCI_TRANSFER;
                else
                    return NOVA_XHCI_CORRELATION;
            } else if (et == 33u)
                return NOVA_XHCI_CORRELATION;
            else
                nova_xhci_defer(x, &e);
        }
        int s = nova_xhci_time(x, begin, NOVA_XHCI_WAIT_MS);
        if (s)
            return nova_xhci_wait_failure(x, s, NOVA_XHCI_TRANSFER,
                                          UINT32_C(0x80000000) | ((uint32_t)d->slot << 16) |
                                              ((uint32_t)request_type << 8) | request,
                                          begin);
    }
}
static inline uint32_t *nova_xhci_context(NOVA_XHCI *x, uint8_t *p, unsigned index) {
    return (uint32_t *)(void *)(p + (uint64_t)x->context_bytes * index);
}
static inline void nova_xhci_copy_context(NOVA_XHCI *x, uint8_t *to, unsigned ti,
                                          const uint8_t *from, unsigned fi) {
    for (unsigned j = 0; j < x->context_bytes; j++)
        to[(uint64_t)x->context_bytes * ti + j] = from[(uint64_t)x->context_bytes * fi + j];
}
static inline int nova_xhci_arm_function(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, NOVA_XHCI_FUNCTION *fn) {
    if (!d->active || !fn->active || fn->armed)
        return 0;
    nova_xhci_zero(fn->report, fn->report_length);
    fn->pending = nova_xhci_put(&fn->interrupt, nova_xhci_address(fn->report), fn->report_length,
                                (1u << 10) | 32u | 4u);
    fn->armed = 1;
    nova_xhci_fence();
    nova_xhci_write(x, x->doorbell + 4u * d->slot, fn->endpoint);
    return 1;
}
static inline int nova_xhci_arm(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d) {
    int n = 0;
    for (unsigned i = 0; i < d->functions && i < 2u; i++)
        n += nova_xhci_arm_function(x, d, d->f + i);
    return n;
}
/* L24 : reutilise la memoire DMA d'un emplacement deja servi (rebranchement). */
static inline void *nova_xhci_reuse(NOVA_XHCI *x, void *old, uint64_t n, uint64_t alignment) {
    if (old) {
        nova_xhci_zero(old, (size_t)n);
        return old;
    }
    return nova_xhci_alloc(x, n, alignment);
}
static inline int nova_xhci_ring_reuse(NOVA_XHCI *x, NOVA_XHCI_RING *r) {
    if (r->trbs) {
        nova_xhci_zero(r->trbs, NOVA_XHCI_RING_TRBS * 16u);
        r->next = 0;
        r->cycle = 1;
        return 1;
    }
    return nova_xhci_ring_init(x, r);
}
/* Remise a zero d'un emplacement en gardant ses tampons DMA. */
static inline void nova_xhci_device_clear(NOVA_XHCI_DEVICE *d) {
    uint8_t *in = d->input, *out = d->output, *buf = d->buffer;
    NOVA_XHCI_TRB *ctl = d->control.trbs;
    uint8_t *rep[2] = {d->f[0].report, d->f[1].report};
    NOVA_XHCI_TRB *irq[2] = {d->f[0].interrupt.trbs, d->f[1].interrupt.trbs};
    NOVA_XHCI_TRB *bin = d->bulk_in.trbs, *bout = d->bulk_out.trbs;
    uint8_t *sector = d->sector;
    nova_xhci_zero(d, sizeof(*d));
    d->bulk_in.trbs = bin;
    d->bulk_out.trbs = bout;
    d->sector = sector;
    d->input = in;
    d->output = out;
    d->buffer = buf;
    d->control.trbs = ctl;
    for (unsigned i = 0; i < 2u; i++) {
        d->f[i].report = rep[i];
        d->f[i].interrupt.trbs = irq[i];
    }
}
/* ---- L25 : transfert bulk synchrone et protocole Bulk-Only (lecture seule) ---- */
static inline int nova_xhci_bulk(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, NOVA_XHCI_RING *r, uint8_t dci,
                                 void *buf, uint32_t length, uint32_t *actual) {
    if (!length || length > 4096u)
        return NOVA_XHCI_ARGUMENT;
    uint64_t ptr = nova_xhci_put(r, nova_xhci_address(buf), length, (1u << 10) | 32u | 4u);
    nova_xhci_fence();
    nova_xhci_write(x, x->doorbell + 4u * d->slot, dci);
    uint64_t begin = 0;
    int initial = nova_xhci_wait_begin(x, &begin, NOVA_XHCI_TRANSFER, UINT32_C(0x90000000) | dci);
    if (initial)
        return initial;
    for (;;) {
        NOVA_XHCI_TRB e;
        if (nova_xhci_event(x, &e)) {
            uint32_t et = (e.control >> 10) & 63u;
            if (et == 32u && (e.control >> 24) == d->slot && ((e.control >> 16) & 31u) == dci) {
                uint32_t code = e.status >> 24, residual = e.status & 0xffffffu;
                if (e.parameter != ptr)
                    return NOVA_XHCI_CORRELATION;
                if ((code != 1u && code != 13u) || residual > length)
                    return NOVA_XHCI_TRANSFER; /* y compris STALL (6) */
                if (actual)
                    *actual = length - residual;
                return 0;
            }
            if (et == 33u)
                return NOVA_XHCI_CORRELATION;
            nova_xhci_defer(x, &e);
        }
        int s = nova_xhci_time(x, begin, NOVA_XHCI_WAIT_MS * 3u);
        if (s)
            return nova_xhci_wait_failure(x, s, NOVA_XHCI_TRANSFER, UINT32_C(0x90000000) | dci, begin);
    }
}
/* Une commande SCSI en lecture : CBW (31 octets), donnees IN, CSW (13 octets).
 * SEULES les commandes 0x00, 0x03, 0x12, 0x25 et 0x28 sont autorisees ici. */
static inline int nova_xhci_scsi_in(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, const uint8_t *cdb, uint8_t cdb_len,
                                    uint32_t length, uint32_t *got, uint8_t *csw_status) {
    uint8_t op = cdb[0];
    if (op != 0x00u && op != 0x03u && op != 0x12u && op != 0x25u && op != 0x28u)
        return NOVA_XHCI_ARGUMENT; /* garde-fou : jamais d'ecriture */
    if (length > 2048u || cdb_len > 16u)
        return NOVA_XHCI_ARGUMENT;
    uint8_t *cbw = d->sector + 2048u, *csw = d->sector + 3072u;
    nova_xhci_zero(cbw, 64);
    nova_xhci_zero(csw, 64);
    uint32_t tag = ++d->msc_tag;
    cbw[0] = 0x55; cbw[1] = 0x53; cbw[2] = 0x42; cbw[3] = 0x43; /* "USBC" */
    for (unsigned i = 0; i < 4u; i++) {
        cbw[4 + i] = (uint8_t)(tag >> (8u * i));
        cbw[8 + i] = (uint8_t)(length >> (8u * i));
    }
    cbw[12] = length ? 0x80u : 0u;
    cbw[13] = d->msc_lun;
    cbw[14] = cdb_len;
    for (unsigned i = 0; i < cdb_len; i++)
        cbw[15 + i] = cdb[i];
    uint32_t n = 0;
    int s = nova_xhci_bulk(x, d, &d->bulk_out, d->msc_out, cbw, 31, &n);
    if (s || n != 31)
        return s ? s : NOVA_XHCI_TRANSFER;
    if (length) {
        nova_xhci_zero(d->sector, 2048);
        s = nova_xhci_bulk(x, d, &d->bulk_in, d->msc_in, d->sector, length, &n);
        if (s)
            return s;
        if (got)
            *got = n;
    }
    s = nova_xhci_bulk(x, d, &d->bulk_in, d->msc_in, csw, 13, &n);
    if (s || n != 13)
        return s ? s : NOVA_XHCI_TRANSFER;
    uint32_t sig = (uint32_t)csw[0] | ((uint32_t)csw[1] << 8) | ((uint32_t)csw[2] << 16) | ((uint32_t)csw[3] << 24);
    uint32_t rtag = (uint32_t)csw[4] | ((uint32_t)csw[5] << 8) | ((uint32_t)csw[6] << 16) | ((uint32_t)csw[7] << 24);
    if (sig != 0x53425355u || rtag != tag || csw[12] > 1u)
        return NOVA_XHCI_DESCRIPTOR;
    *csw_status = csw[12];
    return 0;
}
static inline int nova_xhci_msc_probe(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d) {
    uint8_t st = 0;
    uint32_t got = 0;
    const uint8_t inquiry[6] = {0x12, 0, 0, 0, 36, 0};
    int s = nova_xhci_scsi_in(x, d, inquiry, 6, 36, &got, &st);
    if (s)
        return s;
    if (got >= 32u) {
        unsigned j = 0;
        for (unsigned i = 8; i < 32u && j < 24u; i++) {
            char c = (char)d->sector[i];
            x->disk_name[j++] = (c >= 32 && c < 127) ? (c >= 'a' && c <= 'z' ? (char)(c - 32) : c) : ' ';
        }
        while (j && x->disk_name[j - 1] == ' ')
            j--;
        x->disk_name[j] = 0;
    }
    /* La cle peut demander un peu de temps (retour "unit attention"). */
    const uint8_t tur[6] = {0, 0, 0, 0, 0, 0}, sense[6] = {0x03, 0, 0, 0, 18, 0};
    for (unsigned attempt = 0; attempt < 5u; attempt++) {
        s = nova_xhci_scsi_in(x, d, tur, 6, 0, 0, &st);
        if (s)
            return s;
        if (!st)
            break;
        s = nova_xhci_scsi_in(x, d, sense, 6, 18, &got, &st);
        if (s)
            return s;
        nova_xhci_settle(x, 100u);
    }
    const uint8_t capacity[10] = {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    s = nova_xhci_scsi_in(x, d, capacity, 10, 8, &got, &st);
    if (s)
        return s;
    if (st || got != 8u)
        return NOVA_XHCI_DESCRIPTOR;
    uint32_t last = ((uint32_t)d->sector[0] << 24) | ((uint32_t)d->sector[1] << 16) |
                    ((uint32_t)d->sector[2] << 8) | d->sector[3];
    uint32_t bs = ((uint32_t)d->sector[4] << 24) | ((uint32_t)d->sector[5] << 16) |
                  ((uint32_t)d->sector[6] << 8) | d->sector[7];
    if (bs != 512u && bs != 1024u && bs != 2048u)
        return NOVA_XHCI_UNSUPPORTED;
    const uint8_t read0[10] = {0x28, 0, 0, 0, 0, 0, 0, 0, 1, 0}; /* READ(10), LBA 0, 1 bloc */
    s = nova_xhci_scsi_in(x, d, read0, 10, bs, &got, &st);
    if (s)
        return s;
    if (st || got != bs)
        return NOVA_XHCI_DESCRIPTOR;
    x->disk_blocks = last + 1u;
    x->disk_block_bytes = bs;
    x->disk_signature = (uint16_t)(d->sector[510] | ((uint16_t)d->sector[511] << 8));
    x->disk_port = d->port;
    x->disk_speed = d->speed;
    x->disk_count++;
    x->disk_status = 0;
    return 0;
}
static inline int nova_xhci_enumerate(NOVA_XHCI *x, uint8_t port) {
    uint64_t pr = x->op + 0x400u + 16u * (port - 1u);
    uint32_t ps = nova_xhci_read(x, pr);
    if (!(ps & 1u))
        return 0;
    uint8_t speed = (uint8_t)((ps >> 10) & 15u);
    if (speed < 1u || speed > 4u) /* L25 : 4 = USB 3 SuperSpeed */
        return NOVA_XHCI_UNSUPPORTED;
    /* PORTSC RW1C change bits and PED must not be copied into reset writes. */
    nova_xhci_write(x, pr, (ps & 0x00000200u) | 16u);
    int s = nova_xhci_wait(x, pr, 16u, 0, NOVA_XHCI_RESET);
    if (s)
        return s;
    if (x->generic)
        nova_xhci_settle(x, 20u); /* recuperation apres reset (USB 2.0, 7.1.7.5) */
    ps = nova_xhci_read(x, pr);
    if ((ps & 3u) != 3u)
        return NOVA_XHCI_DISCONNECTED;
    speed = (uint8_t)((ps >> 10) & 15u);
    uint8_t slot = 0;
    s = nova_xhci_command(x, 9, 0, 0, &slot);
    if (s)
        return s;
    if (!slot || slot > x->slots)
        return NOVA_XHCI_LIMIT;
    NOVA_XHCI_DEVICE *d = x->devices + slot - 1u;
    if (d->slot)
        return NOVA_XHCI_CORRELATION;
    nova_xhci_device_clear(d);
    d->slot = slot;
    d->port = port;
    d->speed = speed;
    d->input = nova_xhci_reuse(x, d->input, 33u * x->context_bytes, 4096);
    d->output = nova_xhci_reuse(x, d->output, 32u * x->context_bytes, 2048);
    d->buffer = nova_xhci_reuse(x, d->buffer, 512, 512);
    if (!d->input || !d->output || !d->buffer || !nova_xhci_ring_reuse(x, &d->control))
        return NOVA_XHCI_DMA;
    for (unsigned i = 0; i < 2u; i++) {
        d->f[i].report = nova_xhci_reuse(x, d->f[i].report, 512, 512);
        if (!d->f[i].report || !nova_xhci_ring_reuse(x, &d->f[i].interrupt))
            return NOVA_XHCI_DMA;
    }
    x->dcbaa[slot] = nova_xhci_address(d->output);
    uint32_t *ctl = nova_xhci_context(x, d->input, 0), *sc = nova_xhci_context(x, d->input, 1),
             *ep = nova_xhci_context(x, d->input, 2);
    ctl[1] = 3;
    sc[0] = (1u << 27) | ((uint32_t)speed << 20);
    sc[1] = (uint32_t)port << 16;
    d->packet = speed == 4 ? 512 : speed == 3 ? 64 : 8;
    ep[1] = ((uint32_t)d->packet << 16) | (4u << 3) | (3u << 1);
    uint64_t rp = nova_xhci_address(d->control.trbs) | 1u;
    ep[2] = (uint32_t)rp;
    ep[3] = (uint32_t)(rp >> 32);
    ep[4] = 8;
    s = nova_xhci_command(x, 11, slot, nova_xhci_address(d->input), 0);
    if (s)
        return s;
    uint16_t actual = 0;
    NOVA_USB_DEVICE descriptor;
    s = nova_xhci_control(x, d, 128, 6, 256, 0, 8, &actual);
    if (s)
        return s;
    if (actual != 8 || nova_usb_device_descriptor(d->buffer, actual, speed, &descriptor))
        return NOVA_XHCI_DESCRIPTOR;
    if (descriptor.max_packet0 != d->packet) {
        d->packet = descriptor.max_packet0;
        nova_xhci_zero(d->input, 33u * x->context_bytes);
        ctl = nova_xhci_context(x, d->input, 0);
        ctl[1] = 2;
        nova_xhci_copy_context(x, d->input, 2, d->output, 1);
        ep = nova_xhci_context(x, d->input, 2);
        ep[1] = (ep[1] & 65535u) | ((uint32_t)d->packet << 16);
        s = nova_xhci_command(x, 13, slot, nova_xhci_address(d->input), 0);
        if (s)
            return s;
    }
    s = nova_xhci_control(x, d, 128, 6, 256, 0, 18, &actual);
    if (s)
        return s;
    if (actual != 18 || nova_usb_device_descriptor(d->buffer, actual, speed, &descriptor) ||
        descriptor.configurations != 1 || descriptor.max_packet0 != d->packet)
        return NOVA_XHCI_DESCRIPTOR;
    s = nova_xhci_control(x, d, 128, 6, 512, 0, 9, &actual);
    if (s)
        return s;
    if (actual != 9 || d->buffer[0] != 9 || d->buffer[1] != 2)
        return NOVA_XHCI_DESCRIPTOR;
    uint16_t total = (uint16_t)(d->buffer[2] | ((uint16_t)d->buffer[3] << 8));
    if (total < 9 || total > 512)
        return NOVA_XHCI_DESCRIPTOR;
    s = nova_xhci_control(x, d, 128, 6, 512, 0, total, &actual);
    if (s)
        return s;
    NOVA_USB_HID_CONFIGURATION cfg;
    int ps_desc = actual == total ? nova_usb_hid_configuration(d->buffer, actual, speed, &cfg)
                                  : NOVA_USB_DESC_TRUNCATED;
    if (ps_desc) {
        nova_xhci_trace(x, "NOVA6_USB_IGNORE", port, (uint32_t)ps_desc,
                        ((uint32_t)descriptor.vendor << 16) | descriptor.product);
        return ps_desc == NOVA_USB_DESC_UNSUPPORTED ? NOVA_XHCI_UNSUPPORTED : NOVA_XHCI_DESCRIPTOR;
    }
    s = nova_xhci_control(x, d, 0, 9, cfg.configuration_value, 0, 0, 0);
    if (s)
        return s;
    nova_xhci_zero(d->input, 33u * x->context_bytes);
    ctl = nova_xhci_context(x, d->input, 0);
    ctl[1] = 1u;
    nova_xhci_copy_context(x, d->input, 1, d->output, 0);
    unsigned last = 1;
    for (unsigned i = 0; i < cfg.count; i++) {
        NOVA_XHCI_FUNCTION *fn = d->f + i;
        const NOVA_USB_HID_FUNCTION *hf = cfg.f + i;
        /* Protocole d'amorcage : rapports clavier/souris simples et standard. */
        s = nova_xhci_control(x, d, 0x21, 11, 0, hf->interface_number, 0, 0);
        if (s)
            return s;
        fn->protocol = hf->protocol;
        fn->endpoint = (uint8_t)((hf->endpoint_address & 15u) * 2u + 1u);
        fn->report_length = hf->max_packet;
        if (fn->endpoint < 3 || fn->endpoint > 31 || fn->report_length > 512)
            return NOVA_XHCI_DESCRIPTOR;
        if (fn->endpoint > last)
            last = fn->endpoint;
        ctl[1] |= 1u << fn->endpoint;
        ep = nova_xhci_context(x, d->input, fn->endpoint + 1u);
        unsigned interval = 0;
        if (speed >= 3)
            interval = hf->interval - 1u;
        else {
            unsigned frames = hf->interval;
            while (frames > 1u) {
                frames >>= 1;
                interval++;
            }
            interval += 3u;
        }
        ep[0] = interval << 16;
        ep[1] = ((uint32_t)hf->max_packet << 16) | (7u << 3) | (3u << 1);
        rp = nova_xhci_address(fn->interrupt.trbs) | 1u;
        ep[2] = (uint32_t)rp;
        ep[3] = (uint32_t)(rp >> 32);
        ep[4] = hf->max_packet | ((uint32_t)hf->max_packet << 16);
    }
    if (!cfg.count && cfg.msc.present) {
        /* L25 : deux points d'acces bulk (IN type 6, OUT type 2). */
        d->sector = nova_xhci_reuse(x, d->sector, 4096, 4096);
        if (!d->sector || !nova_xhci_ring_reuse(x, &d->bulk_in) || !nova_xhci_ring_reuse(x, &d->bulk_out))
            return NOVA_XHCI_DMA;
        d->msc_in = (uint8_t)((cfg.msc.ep_in & 15u) * 2u + 1u);
        d->msc_out = (uint8_t)((cfg.msc.ep_out & 15u) * 2u);
        if (d->msc_in < 3 || d->msc_out < 2 || d->msc_in > 31 || d->msc_out > 31)
            return NOVA_XHCI_DESCRIPTOR;
        const uint8_t dcis[2] = {d->msc_in, d->msc_out};
        const uint16_t mps[2] = {cfg.msc.max_in, cfg.msc.max_out};
        NOVA_XHCI_RING *rings[2] = {&d->bulk_in, &d->bulk_out};
        for (unsigned k = 0; k < 2u; k++) {
            ctl[1] |= 1u << dcis[k];
            if (dcis[k] > last)
                last = dcis[k];
            ep = nova_xhci_context(x, d->input, dcis[k] + 1u);
            ep[0] = 0;
            ep[1] = ((uint32_t)mps[k] << 16) | ((k ? 2u : 6u) << 3) | (3u << 1);
            rp = nova_xhci_address(rings[k]->trbs) | 1u;
            ep[2] = (uint32_t)rp;
            ep[3] = (uint32_t)(rp >> 32);
            ep[4] = 3072u;
        }
        d->msc = 1;
    }
    sc = nova_xhci_context(x, d->input, 1);
    sc[0] = (sc[0] & 0x07ffffffu) | ((uint32_t)last << 27);
    s = nova_xhci_command(x, 12, slot, nova_xhci_address(d->input), 0);
    if (s)
        return s;
    /* Publish identity only after the full descriptor and HID configuration
     * have succeeded. */
    d->vendor_id = descriptor.vendor;
    d->product_id = descriptor.product;
    d->identity_valid = 1;
    d->functions = cfg.count;
    d->active = 1;
    for (unsigned i = 0; i < cfg.count; i++) {
        NOVA_XHCI_FUNCTION *fn = d->f + i;
        fn->active = 1;
        if (fn->protocol == 1) {
            nova_hid_keyboard_init(&fn->keyboard, NOVA_HID_FR_AZERTY);
            x->keyboard_count++;
        } else {
            nova_hid_mouse_init(&fn->mouse);
            x->mouse_count++;
        }
        nova_xhci_trace(x, "NOVA6_USB_ENUM", port, fn->protocol, fn->report_length);
    }
    nova_xhci_trace(x, "NOVA6_USB_DEVICE", port, cfg.count, ((uint32_t)descriptor.vendor << 16) | descriptor.product);
    if (d->msc) {
        int ms = nova_xhci_msc_probe(x, d);
        nova_xhci_trace(x, "NOVA6_USB_DISQUE", port, (uint32_t)ms, x->disk_blocks);
    }
    return 0;
}
/* Libere l'emplacement d'un appareil non configure (ou debranche) sur ce port. */
static inline int nova_xhci_cleanup_port(NOVA_XHCI *x, uint8_t port) {
    for (unsigned i = 0; i < x->slots; i++) {
        NOVA_XHCI_DEVICE *d = x->devices + i;
        if (d->port == port && d->slot && !d->active) {
            int ds = nova_xhci_command(x, 10, d->slot, 0, 0);
            if (ds)
                return ds;
            x->dcbaa[d->slot] = 0;
            nova_xhci_device_clear(d);
        }
    }
    return 0;
}
static inline int nova_xhci_start(NOVA_XHCI *x, const NOVA_XHCI_PLATFORM *p, NOVA_ARENA *arena,
                                  const NOVA_BOOT_INFO *boot) {
    if (!x)
        return NOVA_XHCI_ARGUMENT;
    nova_xhci_zero(x, sizeof(*x));
    x->status = NOVA_XHCI_ARGUMENT;
    if (!p || !arena || !boot || !p->pci_read32 || !p->pci_write32 || !p->mmio_read32 ||
        !p->mmio_write32 || !p->now_ms || !arena->base || arena->used > arena->capacity ||
        arena->base != boot->arena_base || arena->capacity > boot->arena_bytes ||
        !nova_memory_map_valid(boot->memory_map, boot->memory_map_bytes, boot->descriptor_size,
                               boot->descriptor_version))
        return x->status;
    x->io = *p;
    x->arena = arena;
    x->started = p->now_ms(p->context);
    x->last_time = x->started;
    x->initializing = 1; /* L48 : budget global 30 s actif jusqu'a la fin de start */
    int moving = 0;
    for (unsigned i = 0; i < 1000000u; i++) {
        uint64_t n = p->now_ms(p->context);
        if (n < x->started) {
            x->status = NOVA_XHCI_CLOCK;
            return x->status;
        }
        if (n > x->started) {
            x->last_time = n;
            moving = 1;
            break;
        }
    }
    if (!moving) {
        x->status = NOVA_XHCI_CLOCK;
        return x->status;
    }
    int found = 0, unsupported = 0;
    for (unsigned b = 0; b < 256u && !found; b++) {
        for (unsigned d = 0; d < 32u && !found; d++) {
            for (unsigned f = 0; f < 8u; f++) {
                uint32_t id = p->pci_read32(p->context, (uint8_t)b, (uint8_t)d, (uint8_t)f, 0);
                if ((id & 65535u) == 65535u)
                    continue;
                uint32_t cls = p->pci_read32(p->context, (uint8_t)b, (uint8_t)d, (uint8_t)f, 8);
                if ((cls >> 8) != 0x0c0330u)
                    continue;
                /* L23 : tout controleur xHCI standard est accepte ; QEMU reste
                 * le seul valide de bout en bout, les autres sont marques generiques. */
                (void)unsupported;
                x->generic = (uint8_t)(id != 0x000d1b36u);
                x->pci_id = id;
                x->bus = (uint8_t)b;
                x->dev = (uint8_t)d;
                x->fn = (uint8_t)f;
                found = 1;
                break;
            }
        }
        int clock_status = nova_xhci_time(x, x->started, NOVA_XHCI_INIT_MS);
        if (clock_status) {
            x->status = clock_status;
            nova_xhci_error(x, clock_status, UINT32_C(0x30000001),
                            nova_xhci_elapsed(x, x->started));
            return x->status;
        }
    }
    if (!found) {
        x->status = unsupported ? NOVA_XHCI_UNSUPPORTED : NOVA_XHCI_NO_CONTROLLER;
        return x->status;
    }
    int status = NOVA_XHCI_BAR, pci_touched = 0, run_attempted = 0;
    if (nova_xhci_intel_switchable(x->pci_id)) {
        uint32_t m3 = nova_xhci_pci(x, 0xdc) & 0x3fu, m2 = nova_xhci_pci(x, 0xd4) & 0x7fffu;
        nova_xhci_pci_write(x, 0xd8, m3);
        nova_xhci_pci_write(x, 0xd0, m2);
        x->route_usb3 = nova_xhci_pci(x, 0xd8) & 0x3fu;
        x->route_usb2 = nova_xhci_pci(x, 0xd0) & 0x7fffu;
        x->routed = 1;
        nova_xhci_trace(x, "NOVA6_XHCI_ROUTE", x->pci_id >> 16, x->route_usb2, x->route_usb3);
    }
    uint32_t low = nova_xhci_pci(x, 0x10), high = 0, type = (low >> 1) & 3u;
    if ((low & 1u) || (type != 0 && type != 2))
        goto fail;
    if (type == 2)
        high = nova_xhci_pci(x, 0x14);
    x->base = (low & ~15ull) | ((uint64_t)high << 32);
    if (!x->base)
        goto fail;
    x->pci_command = nova_xhci_pci(x, 4) & 65535u;
    /* PCI status is RW1C: all command writes have upper 16 bits zero. */
    pci_touched = 1;
    nova_xhci_pci_write(x, 4, x->pci_command & ~6u);
    nova_xhci_pci_write(x, 0x10, UINT32_MAX);
    if (type == 2)
        nova_xhci_pci_write(x, 0x14, UINT32_MAX);
    uint32_t masklo = nova_xhci_pci(x, 0x10),
             maskhi = type == 2 ? nova_xhci_pci(x, 0x14) : UINT32_MAX;
    nova_xhci_pci_write(x, 0x10, low);
    if (type == 2)
        nova_xhci_pci_write(x, 0x14, high);
    nova_xhci_pci_write(x, 4, (x->pci_command & ~4u) | 2u);
    uint64_t mask = ((uint64_t)maskhi << 32) | (masklo & ~15ull);
    x->bar_bytes = (~mask) + 1u;
    if (x->bar_bytes < 4096u || x->bar_bytes > UINT64_C(1048576) ||
        (x->bar_bytes & (x->bar_bytes - 1u)) || (x->base & (x->bar_bytes - 1u)) ||
        !nova_xhci_bar_safe(boot, x->base, x->bar_bytes))
        goto fail;
    status = NOVA_XHCI_CAPS;
    uint32_t cap = nova_xhci_read(x, x->base), hcs = nova_xhci_read(x, x->base + 4),
             hcs2 = nova_xhci_read(x, x->base + 8), hcc = nova_xhci_read(x, x->base + 16);
    uint32_t len = cap & 255u, db = nova_xhci_read(x, x->base + 20),
             rt = nova_xhci_read(x, x->base + 24);
    uint32_t ports = hcs >> 24, slots = hcs & 255u;
    if (len < 32u || (len & 3u) || (cap >> 16) < 0x100u || (cap >> 16) > 0x120u || !ports ||
        ports > 32 || !slots || !((hcs >> 8) & 2047u) || (db & 3u) || (rt & 31u) ||
        db < len + 0x400u + 16u * ports || rt < len + 0x400u + 16u * ports ||
        (uint64_t)db + 4u * (slots + 1u) > x->bar_bytes || (uint64_t)rt + 64u > x->bar_bytes ||
        nova_xhci_overlap(db, 4u * (slots + 1u), rt, 64))
        goto fail;
    x->ports = (uint8_t)ports;
    x->slots = (uint8_t)(slots > 8u ? 8u : slots);
    x->context_bytes = (hcc & 4u) ? 64 : 32;
    x->ac64 = (uint8_t)(hcc & 1u);
    x->op = x->base + len;
    x->runtime = x->base + rt;
    x->doorbell = x->base + db;
    if (!(nova_xhci_read(x, x->op + 8) & 1u) ||
        (!x->ac64 && (nova_xhci_address(arena->base) > UINT32_MAX ||
                      arena->capacity - 1u > UINT32_MAX - nova_xhci_address(arena->base))))
        goto fail;
    /* Bound and validate every extended capability before accessing it. */
    {
        uint32_t off = (hcc >> 16) * 4u;
        unsigned count = 0;
        while (off) {
            if (++count > 64u || off < 32u || (uint64_t)off + 8u > x->bar_bytes) {
                status = NOVA_XHCI_CAPS;
                goto fail;
            }
            uint32_t c = nova_xhci_read(x, x->base + off), next = (c >> 8) & 255u;
            if ((c & 255u) == 1u) {
                nova_xhci_write(x, x->base + off, c | (1u << 24));
                status = nova_xhci_wait(x, x->base + off, 1u << 16, 0, NOVA_XHCI_OWNERSHIP);
                if (status == NOVA_XHCI_OWNERSHIP) {
                    /* L37b : le BIOS de la tour (Dell Precision 5810) ne rend jamais la
                     * main (photo du 10/11 : attente de 2 s depassee). Comme les autres
                     * systemes, on reprend alors le controleur de force : bit "BIOS"
                     * efface, bit "systeme" mis, interruptions SMI du BIOS coupees. */
                    uint32_t cur = nova_xhci_read(x, x->base + off);
                    nova_xhci_write(x, x->base + off, (cur & ~(1u << 16)) | (1u << 24));
                    nova_xhci_trace(x, "NOVA6_XHCI_BIOS_FORCE", cur, nova_xhci_read(x, x->base + off), 0);
                    if (x->errors) x->errors--;
                    status = 0;
                }
                if (status)
                    goto fail;
                {
                    /* Coupe les SMI USB du BIOS : bits d'activation a 0, evenements acquittes. */
                    uint32_t v = nova_xhci_read(x, x->base + off + 4);
                    v = (v & ((7u << 1) | (0xffu << 5) | (7u << 17))) | (7u << 29);
                    nova_xhci_write(x, x->base + off + 4, v);
                }
            } else if ((c & 255u) == 2u) {
                if ((uint64_t)off + 16u > x->bar_bytes) {
                    status = NOVA_XHCI_CAPS;
                    goto fail;
                }
                uint32_t pr = nova_xhci_read(x, x->base + off + 8);
                uint32_t first = pr & 255u, n = (pr >> 8) & 255u;
                if (!first || !n || first + n - 1u > ports) {
                    status = NOVA_XHCI_CAPS;
                    goto fail;
                }
            }
            if (!next)
                break;
            uint32_t target = off + next * 4u;
            if (target <= off) {
                status = NOVA_XHCI_CAPS;
                goto fail;
            }
            off = target;
        }
    }
    status = nova_xhci_wait(x, x->op + 4, 1u << 11, 0, NOVA_XHCI_RESET);
    if (status)
        goto fail;
    nova_xhci_write(x, x->op, 0);
    status = nova_xhci_wait(x, x->op + 4, 1, 1, NOVA_XHCI_RESET);
    if (status)
        goto fail;
    nova_xhci_write(x, x->op, 2);
    status = nova_xhci_wait(x, x->op, 2, 0, NOVA_XHCI_RESET);
    if (status)
        goto fail;
    status = nova_xhci_wait(x, x->op + 4, 1u << 11, 0, NOVA_XHCI_RESET);
    if (status)
        goto fail;
    status = NOVA_XHCI_DMA;
    x->dcbaa = nova_xhci_alloc(x, ((uint64_t)x->slots + 1u) * 8u, 128);
    x->events = nova_xhci_alloc(x, NOVA_XHCI_EVENT_TRBS * 16u, 4096);
    x->erst = nova_xhci_alloc(x, 16, 64);
    if (!x->dcbaa || !x->events || !x->erst || !nova_xhci_ring_init(x, &x->commands))
        goto fail;
    uint32_t scratch = ((hcs2 >> 27) & 31u) | ((hcs2 >> 16) & 0x3e0u);
    if (scratch > 32u)
        goto fail;
    if (scratch) {
        uint64_t *array = nova_xhci_alloc(x, scratch * 8u, 256);
        if (!array)
            goto fail;
        x->dcbaa[0] = nova_xhci_address(array);
        for (unsigned i = 0; i < scratch; i++) {
            void *page = nova_xhci_alloc(x, 4096, 4096);
            if (!page)
                goto fail;
            array[i] = nova_xhci_address(page);
        }
    }
    x->event_cycle = 1;
    x->erst[0] = nova_xhci_address(x->events);
    x->erst[1] = NOVA_XHCI_EVENT_TRBS;
    nova_xhci_fence();
    /* ERSTBA publication can immediately fetch DMA while the HC is halted. */
    nova_xhci_pci_write(x, 4, (x->pci_command | 6u | 1024u));
    nova_xhci_write(x, x->op + 0x38, x->slots);
    nova_xhci_write64(x, x->op + 0x30, nova_xhci_address(x->dcbaa));
    nova_xhci_write64(x, x->op + 0x18, nova_xhci_address(x->commands.trbs) | 1u);
    nova_xhci_write(x, x->runtime + 0x20, 1);
    nova_xhci_write(x, x->runtime + 0x24, 0);
    nova_xhci_write(x, x->runtime + 0x28, 1);
    nova_xhci_write64(x, x->runtime + 0x38, nova_xhci_address(x->events));
    nova_xhci_write64(x, x->runtime + 0x30, nova_xhci_address(x->erst));
    /* ERST cache/DMA faults are fatal before Run or any command doorbell. */
    uint32_t initialization_status = nova_xhci_read(x, x->op + 4);
    if (initialization_status & ((1u << 2) | (1u << 12))) {
        status = NOVA_XHCI_DMA;
        nova_xhci_error(x, status, UINT32_C(0x30000002), initialization_status);
        goto fail;
    }
    run_attempted = 1;
    nova_xhci_write(x, x->op, 1);
    status = nova_xhci_wait(x, x->op + 4, 1, 0, NOVA_XHCI_RESET);
    if (status)
        goto fail;
    x->running = 1;
    nova_xhci_trace(x, "NOVA6_XHCI_PCI", x->pci_id, (uint32_t)x->base, x->generic);
    if (x->generic) {
        /* Materiel reel : alimenter les ports si le controleur le demande (PPC),
         * puis laisser aux peripheriques le temps de se signaler (et aux ports
         * Intel bascules depuis EHCI de se reconnecter). */
        uint32_t hccp = nova_xhci_read(x, x->base + 16);
        if (hccp & 8u)
            for (uint8_t port = 1; port <= x->ports; port++) {
                uint64_t pr = x->op + 0x400u + 16u * (port - 1u);
                uint32_t ps = nova_xhci_read(x, pr);
                if (!(ps & 0x200u))
                    nova_xhci_write(x, pr, (ps & 0x0e00c3e0u & ~0x2u) | 0x200u);
            }
        nova_xhci_settle(x, 400u);
        unsigned connected = 0;
        for (uint8_t port = 1; port <= x->ports; port++)
            connected += nova_xhci_read(x, x->op + 0x400u + 16u * (port - 1u)) & 1u;
        nova_xhci_trace(x, "NOVA6_XHCI_PORTS", x->ports, connected, (hccp >> 3) & 1u);
    }
    nova_xhci_trace(x, "NOVA6_XHCI_RUN", x->ports, x->slots, x->context_bytes);
    /* L44 (Construction, PROVISOIRE, a relire par COCO/PILOTES).
     * Essai portable 11/11 : la cle USB (port 1, haute vitesse) ne repond pas a
     * Address Device juste apres la prise en main du controleur (5 s, abandon).
     * 1) anti-rebond de 150 ms avant la premiere enumeration, comme pour un
     *    branchement a chaud (USB 2.0, 7.1.7.3) ;
     * 2) UNE nouvelle tentative par port apres une erreur d'appareil (Linux en
     *    fait plusieurs), seulement s'il reste du temps (< 12 s ecoulees). */
    nova_xhci_settle(x, 150u);
    for (uint8_t port = 1; port <= x->ports; port++) {
        status = nova_xhci_enumerate(x, port);
        if (status && status != NOVA_XHCI_COMMAND && status != NOVA_XHCI_CLOCK &&
            status != NOVA_XHCI_CORRELATION && status != NOVA_XHCI_DMA && status != NOVA_XHCI_UNSUPPORTED &&
            nova_xhci_elapsed(x, x->started) < UINT64_C(12000)) {
            nova_xhci_trace(x, "NOVA6_USB_RETRY", port, (uint32_t)status,
                            nova_xhci_read(x, x->op + 0x400u + 16u * (port - 1u)));
            int rs = nova_xhci_cleanup_port(x, port);
            if (rs) {
                status = rs;
                goto fail;
            }
            nova_xhci_settle(x, 300u);
            status = nova_xhci_enumerate(x, port);
        }
        if (status) {
            nova_xhci_error(x, status, port, 0);
            nova_xhci_trace(x, "NOVA6_USB_PORTSC", port, nova_xhci_read(x, x->op + 0x400u + 16u * (port - 1u)), 0);
            if (status == NOVA_XHCI_COMMAND || status == NOVA_XHCI_CLOCK ||
                status == NOVA_XHCI_CORRELATION || status == NOVA_XHCI_DMA)
                goto fail;
            x->port_failed |= 1u << (port - 1u);
            int ds = nova_xhci_cleanup_port(x, port);
            if (ds) {
                status = ds;
                goto fail;
            }
        }
        status = nova_xhci_time(x, x->started, NOVA_XHCI_INIT_MS);
        if (status) {
            nova_xhci_error(x, status, UINT32_C(0x30010000) | port,
                            nova_xhci_elapsed(x, x->started));
            goto fail;
        }
    }
    for (unsigned i = 0; i < x->slots; i++)
        nova_xhci_arm(x, x->devices + i);
    x->initializing = 0; /* L48 : fin de la mise en route, delais par operation */
    x->status = 0;
    return 0;
fail:
    x->initializing = 0;
    x->status = status;
    if (run_attempted) {
        nova_xhci_write(x, x->op, 0);
        x->running = 0;
    }
    if (pci_touched)
        nova_xhci_pci_write(x, 4, (x->pci_command & ~4u));
    nova_xhci_error(x, status, 0, 0);
    return status;
}
static inline void nova_xhci_retire(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, NOVA_XHCI_FUNCTION *fn) {
    if (!fn->active)
        return;
    fn->active = fn->armed = 0;
    if (fn->protocol == 1) {
        if (x->keyboard_count)
            x->keyboard_count--;
    } else if (x->mouse_count)
        x->mouse_count--;
    (void)d;
}
/* L24 : traite un evenement (direct ou differe). */
static inline void nova_xhci_handle(NOVA_XHCI *x, const NOVA_XHCI_TRB *e, NOVA_HID_EMIT emit,
                                    void *context) {
    uint32_t type = (e->control >> 10) & 63u;
    if (type == 34u) {
        unsigned port = (unsigned)(e->parameter >> 24) & 255u;
        if (!port || port > x->ports) {
            nova_xhci_error(x, NOVA_XHCI_CORRELATION, type, port);
            return;
        }
        uint64_t pr = x->op + 0x400u + 16u * (port - 1u);
        uint32_t ps = nova_xhci_read(x, pr);
        /* Acquitte les bits de changement (RW1C) sans toucher PED ni l'alimentation. */
        if (ps & 0x00fe0000u)
            nova_xhci_write(x, pr, (ps & 0x0e00c3e0u) | (ps & 0x00fe0000u));
        uint32_t bit = 1u << (port - 1u);
        if (!(ps & 1u)) {
            x->connect_pending &= ~bit;
            x->port_failed &= ~bit;
            for (unsigned i = 0; i < x->slots; i++) {
                NOVA_XHCI_DEVICE *d = x->devices + i;
                if (d->port == port && d->slot) {
                    if (d->active) {
                        if (d->msc && x->disk_port == port) {
                            if (x->disk_count)
                                x->disk_count--;
                            x->disk_port = 0;
                        }
                        for (unsigned k = 0; k < d->functions && k < 2u; k++)
                            nova_xhci_retire(x, d, d->f + k);
                        d->active = 0;
                        nova_xhci_trace(x, "NOVA6_USB_DISCONNECT", port, d->functions, 0);
                    }
                    x->disable_pending |= 1u << i;
                }
            }
            return;
        }
        int present = 0;
        for (unsigned i = 0; i < x->slots; i++)
            if (x->devices[i].port == port && x->devices[i].slot)
                present = 1;
        if (!present && !(x->port_failed & bit) && !x->in_maintenance)
            x->connect_pending |= bit;
        return;
    }
    if (type != 32u) {
        if (type != 33u)
            nova_xhci_error(x, NOVA_XHCI_CORRELATION, type, 0);
        return;
    }
    unsigned slot = e->control >> 24, ep = (e->control >> 16) & 31u;
    if (!slot || slot > x->slots) {
        nova_xhci_error(x, NOVA_XHCI_CORRELATION, slot, ep);
        return;
    }
    NOVA_XHCI_DEVICE *d = x->devices + slot - 1u;
    if (!d->active)
        return;
    NOVA_XHCI_FUNCTION *fn = 0;
    for (unsigned k = 0; k < d->functions && k < 2u; k++)
        if (d->f[k].endpoint == ep)
            fn = d->f + k;
    if (!fn || !fn->active)
        return;
    if (!fn->armed || e->parameter != fn->pending || (e->control & 4u)) {
        nova_xhci_error(x, NOVA_XHCI_CORRELATION, slot, ep);
        return;
    }
    fn->armed = 0;
    uint32_t code = e->status >> 24, residual = e->status & 0xffffffu;
    if ((code != 1u && code != 13u) || residual > fn->report_length || (code == 1u && residual)) {
        nova_xhci_error(x, NOVA_XHCI_TRANSFER, slot, code);
        nova_xhci_retire(x, d, fn);
        return;
    }
    size_t length = fn->report_length - residual;
    if (length > 64u)
        length = 64u; /* rapport d'amorcage : 8 octets au plus utiles */
    NOVA_HID_STATUS hs = fn->protocol == 1
                             ? nova_hid_keyboard_report(&fn->keyboard, fn->report, length, emit, context)
                             : nova_hid_mouse_report(&fn->mouse, fn->report, length, emit, context);
    if (hs == NOVA_HID_OK) {
        x->report_count++;
        nova_xhci_trace(x, "NOVA6_USB_REPORT", fn->protocol, (uint32_t)length, x->report_count);
    } else
        nova_xhci_error(x, NOVA_XHCI_DESCRIPTOR, slot, (uint32_t)hs);
    nova_xhci_arm_function(x, d, fn);
}
/* L24 : nouvelle fenetre de temps pour une operation au fil de l'eau
 * (les delais de demarrage sont comptes depuis x->started). */
static inline int nova_xhci_runtime_budget(NOVA_XHCI *x) {
    uint64_t n = x->io.now_ms(x->io.context);
    if (n < x->last_time)
        return NOVA_XHCI_CLOCK;
    x->started = x->last_time = n;
    x->stagnant_reads = 0;
    return 0;
}
/* L24 : debranchements (liberation des emplacements) puis UN branchement par
 * appel, pour ne jamais bloquer l'interface plus d'une fraction de seconde. */
static inline void nova_xhci_maintenance(NOVA_XHCI *x) {
    if (!x->disable_pending && !x->connect_pending)
        return;
    if (nova_xhci_runtime_budget(x)) {
        x->status = NOVA_XHCI_CLOCK;
        return;
    }
    x->in_maintenance = 1;
    for (unsigned i = 0; i < x->slots && x->disable_pending; i++) {
        if (!(x->disable_pending & (1u << i)))
            continue;
        x->disable_pending &= ~(1u << i);
        NOVA_XHCI_DEVICE *d = x->devices + i;
        if (!d->slot || d->active)
            continue;
        int ds = nova_xhci_command(x, 10, d->slot, 0, 0);
        if (ds) {
            x->status = ds;
            x->in_maintenance = 0;
            return;
        }
        x->dcbaa[d->slot] = 0;
        nova_xhci_device_clear(d);
    }
    for (uint8_t port = 1; port <= x->ports && x->connect_pending; port++) {
        uint32_t bit = 1u << (port - 1u);
        if (!(x->connect_pending & bit))
            continue;
        x->connect_pending &= ~bit;
        nova_xhci_settle(x, 100u); /* anti-rebond du branchement (USB 2.0, 7.1.7.3) */
        if (nova_xhci_runtime_budget(x)) {
            x->status = NOVA_XHCI_CLOCK;
            break;
        }
        int s = nova_xhci_enumerate(x, port);
        x->hotplug_count++;
        nova_xhci_trace(x, "NOVA6_USB_HOTPLUG", port, (uint32_t)s, x->hotplug_count);
        if (s) {
            nova_xhci_error(x, s, port, 1);
            if (s == NOVA_XHCI_COMMAND || s == NOVA_XHCI_CLOCK || s == NOVA_XHCI_CORRELATION ||
                s == NOVA_XHCI_DMA) {
                x->status = s;
                break;
            }
            x->port_failed |= bit;
            int ds = nova_xhci_cleanup_port(x, port);
            if (ds) {
                x->status = ds;
                break;
            }
        } else {
            for (unsigned i = 0; i < x->slots; i++)
                if (x->devices[i].port == port && x->devices[i].active)
                    nova_xhci_arm(x, x->devices + i);
        }
        break; /* un seul branchement par appel */
    }
    x->in_maintenance = 0;
}
/* max_events limits event TRBs consumed, not emitted HID edges (<=20/report).
 * L24 : les evenements differes passent d'abord, puis l'anneau ; ensuite la
 * maintenance (debranchement, branchement a chaud). */
static inline unsigned nova_xhci_poll(NOVA_XHCI *x, NOVA_HID_EMIT emit, void *context,
                                      unsigned max_events) {
    if (!x || !x->running || x->status || !emit || x->busy || !max_events)
        return 0;
    if (max_events > 256u)
        max_events = 256u;
    uint32_t host_status = nova_xhci_read(x, x->op + 4);
    if (host_status & ((1u << 2) | (1u << 12))) {
        x->status = NOVA_XHCI_TRANSFER;
        x->running = 0;
        nova_xhci_write(x, x->op, 0);
        nova_xhci_pci_write(x, 4, x->pci_command & ~4u);
        nova_xhci_error(x, x->status, host_status, 0);
        return 0;
    }
    x->busy = 1;
    unsigned done = 0;
    while (done < max_events && x->deferred_count) {
        NOVA_XHCI_TRB e = x->deferred[x->deferred_head];
        x->deferred_head = (uint8_t)((x->deferred_head + 1u) % NOVA_XHCI_DEFERRED);
        x->deferred_count--;
        done++;
        nova_xhci_handle(x, &e, emit, context);
    }
    while (done < max_events) {
        NOVA_XHCI_TRB e;
        if (!nova_xhci_event(x, &e))
            break;
        done++;
        nova_xhci_handle(x, &e, emit, context);
    }
    nova_xhci_maintenance(x);
    x->busy = 0;
    return done;
}
#endif
