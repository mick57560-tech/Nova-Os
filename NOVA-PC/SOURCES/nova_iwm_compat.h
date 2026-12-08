#ifndef NOVA_IWM_COMPAT_H
#define NOVA_IWM_COMPAT_H
/* MJOS NOVA - adaptation minimale pour reutiliser les definitions de
 * registres du pilote OpenBSD iwm (licence ISC / BSD, voir mentions). */
typedef uint64_t bus_addr_t;
#define __packed __attribute__((packed))
#define __aligned(x) __attribute__((aligned(x)))
#define ETHER_ADDR_LEN 6
#define IEEE80211_NWID_LEN 32
struct ieee80211_frame { uint8_t i_fc[2],i_dur[2],i_addr1[6],i_addr2[6],i_addr3[6],i_seq[2]; } __packed;
#define htole16(x) ((uint16_t)(x))
#define htole32(x) ((uint32_t)(x))
#define htole64(x) ((uint64_t)(x))
#define le16toh(x) ((uint16_t)(x))
#define le32toh(x) ((uint32_t)(x))
#define le64toh(x) ((uint64_t)(x))
static inline uint32_t le32_to_cpup(const uint32_t *p){return *p;}
#define nitems(a) (sizeof(a)/sizeof((a)[0]))
/* repris de if_iwmvar.h (OpenBSD, ISC) */
enum { IWM_UCODE_TYPE_REGULAR=0, IWM_UCODE_TYPE_INIT=1, IWM_UCODE_TYPE_WOW=2, IWM_UCODE_TYPE_REGULAR_USNIFFER=3, IWM_UCODE_TYPE_MAX=4 };
#define IWM_FWDMASEGSZ (192*1024)
#define IWM_INIT_COMPLETE 0x01
#define IWM_CALIB_COMPLETE 0x02
#define IWM_AUX_STA_ID 1
#endif
