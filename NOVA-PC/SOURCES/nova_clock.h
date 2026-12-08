#ifndef NOVA_CLOCK_H
#define NOVA_CLOCK_H
#include "nova_uefi.h"
/* Read-only UEFI 2.11 sections4.5/8.3.1; no firmware calls after exit.
 * https://uefi.org/specs/UEFI/2.11/08_Services_Runtime_Services.html
 * Firmware local fields are displayed as supplied. No inferred time zone,
 * host synchronization, DST switching or suspend-time correction is claimed. */
typedef struct {
    uint16_t Year;uint8_t Month,Day,Hour,Minute,Second,Pad1;
    uint32_t Nanosecond;int16_t TimeZone;uint8_t Daylight,Pad2;
} NOVA_EFI_TIME;
typedef struct {
    EFI_TABLE_HEADER Hdr;
    EFI_STATUS (*GetTime)(NOVA_EFI_TIME *,void *);
} NOVA_RUNTIME_TIME_PREFIX;
typedef struct {NOVA_EFI_TIME initial;uint64_t ticks;int valid;} NOVA_WALL_CLOCK;
_Static_assert(sizeof(NOVA_EFI_TIME)==16,"UEFI time layout");
_Static_assert(offsetof(NOVA_EFI_TIME,Nanosecond)==8,"UEFI nanoseconds offset");
_Static_assert(offsetof(NOVA_EFI_TIME,TimeZone)==12,"UEFI zone offset");
_Static_assert(offsetof(NOVA_RUNTIME_TIME_PREFIX,GetTime)==24,"UEFI GetTime offset");
static inline int nova_wall_leap(unsigned year){return year%4u==0u&&(year%100u!=0u||year%400u==0u);}
static inline unsigned nova_wall_days(unsigned year,unsigned month){
    static const uint8_t days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(month<1u||month>12u)return 0;
    return days[month-1u]+(month==2u&&nova_wall_leap(year)?1u:0u);
}
static inline int nova_wall_valid(const NOVA_EFI_TIME *t){
    return t&&t->Year>=1900u&&t->Year<=9999u&&t->Month>=1u&&t->Month<=12u&&
        t->Day>=1u&&t->Day<=nova_wall_days(t->Year,t->Month)&&t->Hour<24u&&
        t->Minute<60u&&t->Second<60u&&t->Nanosecond<1000000000u&&
        ((t->TimeZone>=-1440&&t->TimeZone<=1440)||t->TimeZone==2047)&&t->Daylight<=3u;
}
static inline int nova_wall_start(NOVA_WALL_CLOCK *clock,const NOVA_EFI_TIME *t,uint64_t ticks){
    if(!clock)return 0;clock->valid=0;
    if(!nova_wall_valid(t))return 0;
    clock->initial=*t;clock->ticks=ticks;clock->valid=1;return 1;
}
static inline int nova_wall_sample(const EFI_SYSTEM_TABLE *sys,NOVA_EFI_TIME *out,uint64_t *ticks){
    if(!sys||!sys->RuntimeServices||!out||!ticks)return 0;
    const NOVA_RUNTIME_TIME_PREFIX *rt=(const NOVA_RUNTIME_TIME_PREFIX *)sys->RuntimeServices;
    if(rt->Hdr.HeaderSize<32u||!rt->GetTime)return 0;
    NOVA_EFI_TIME sample;
    if(rt->GetTime(&sample,0)!=EFI_SUCCESS||!nova_wall_valid(&sample))return 0;
    *ticks=nova_read_tsc();*out=sample;return 1;
}
static inline int nova_wall_read(const NOVA_WALL_CLOCK *clock,uint64_t now,uint64_t rate,NOVA_EFI_TIME *out){
    if(!clock||!clock->valid||!out||rate<1000u||rate>100000000u||now<clock->ticks)return 0;
    uint64_t ms=(now-clock->ticks)/rate;
    /* Bound arithmetic and work to one century of continuous calibrated TSC. */
    if(ms>3155760000000ULL)return 0;
    uint64_t seconds=(ms+(uint64_t)clock->initial.Nanosecond/1000000u)/1000u;
    NOVA_EFI_TIME value=clock->initial;
    uint64_t day_seconds=(uint64_t)value.Hour*3600u+(uint64_t)value.Minute*60u+value.Second+seconds;
    uint64_t days=day_seconds/86400u;day_seconds%=86400u;
    value.Hour=(uint8_t)(day_seconds/3600u);value.Minute=(uint8_t)((day_seconds/60u)%60u);value.Second=(uint8_t)(day_seconds%60u);
    while(days){
        unsigned remaining=nova_wall_days(value.Year,value.Month)-value.Day;
        if(days<=remaining){value.Day=(uint8_t)(value.Day+days);days=0;}
        else {
            days-=remaining+1u;value.Day=1;
            if(value.Month==12u){if(value.Year==9999u)return 0;value.Year++;value.Month=1;}
            else value.Month++;
        }
    }
    value.Nanosecond=0;*out=value;return 1;
}
static inline void nova_wall_two(unsigned value,char *out){out[0]=(char)('0'+value/10u);out[1]=(char)('0'+value%10u);}
static inline void nova_wall_format(const NOVA_EFI_TIME *t,char time[6],char date[11]){
    nova_wall_two(t->Hour,time);time[2]=':';nova_wall_two(t->Minute,time+3);time[5]=0;
    nova_wall_two(t->Day,date);date[2]='/';nova_wall_two(t->Month,date+3);date[5]='/';
    date[6]=(char)('0'+t->Year/1000u);date[7]=(char)('0'+(t->Year/100u)%10u);
    date[8]=(char)('0'+(t->Year/10u)%10u);date[9]=(char)('0'+t->Year%10u);date[10]=0;
}
static inline int nova_wall_greeting(const NOVA_EFI_TIME *t){return t->Hour>=6u&&t->Hour<12u?0:t->Hour>=12u&&t->Hour<18u?1:2;}
void nova_kernel_set_wall_clock(const NOVA_EFI_TIME *sample,uint64_t ticks);
#endif
