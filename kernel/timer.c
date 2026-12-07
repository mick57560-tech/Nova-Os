/* Hermès OS - minuterie PIT 8253 et horloge temps réel CMOS */
#include "hermes.h"

static volatile u32 ticks;
static u32 hz;

static void tick(struct regs *r) { (void)r; ticks++; task_tick(); }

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
    task_sleep_until(ticks + (ms * hz + 999) / 1000);
}

/* Jours depuis 1970 pour une date civile (algorithme de H. Hinnant) */
static i32 days_from_civil(int y, int m, int d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
void time_from_unix(u32 t, struct rtc_time *o) {
    i32 z = (i32)(t / 86400) + 719468; u32 s = t % 86400;
    o->hour = (int)(s / 3600); o->min = (int)(s / 60 % 60); o->sec = (int)(s % 60);
    int era = z / 146097, doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    o->day = doy - (153 * mp + 2) / 5 + 1; o->mon = mp < 10 ? mp + 3 : mp - 9;
    o->year = yoe + era * 400 + (o->mon <= 2);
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

u32 time_unix(void) {
    struct rtc_time t; rtc_read(&t);
    return (u32)days_from_civil(t.year, t.mon, t.day) * 86400u + (u32)(t.hour * 3600 + t.min * 60 + t.sec);
}
