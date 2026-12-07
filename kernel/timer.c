/* Hermès OS - minuterie PIT 8253 et horloge temps réel CMOS */
#include "hermes.h"

static volatile u32 ticks;
static u32 hz;

static void tick(struct regs *r) { (void)r; ticks++; }

void timer_init(u32 freq) {
    hz = freq;
    u32 div = 1193182 / freq;
    outb(0x43, 0x36);
    outb(0x40, div & 0xFF);
    outb(0x40, (div >> 8) & 0xFF);
    irq_install(0, tick);
}
u32 timer_ticks(void) { return ticks; }
u32 timer_hz(void) { return hz; }
void sleep_ms(u32 ms) {
    u32 end = ticks + (ms * hz + 999) / 1000;
    while ((i32)(end - ticks) > 0) hlt();
}

static u8 cmos(u8 reg) { outb(0x70, reg); return inb(0x71); }
static int bcd(int v) { return (v & 0x0F) + (v >> 4) * 10; }

void rtc_read(struct rtc_time *t) {
    while (cmos(0x0A) & 0x80) ;              /* attend la fin d'une mise à jour */
    t->sec = cmos(0x00); t->min = cmos(0x02); t->hour = cmos(0x04);
    t->day = cmos(0x07); t->mon = cmos(0x08); t->year = cmos(0x09);
    u8 b = cmos(0x0B);
    if (!(b & 0x04)) {
        t->sec = bcd(t->sec); t->min = bcd(t->min); t->hour = bcd(t->hour & 0x7F) | (t->hour & 0x80);
        t->day = bcd(t->day); t->mon = bcd(t->mon); t->year = bcd(t->year);
    }
    if (!(b & 0x02) && (t->hour & 0x80)) t->hour = ((t->hour & 0x7F) + 12) % 24;
    t->year += 2000;
}
