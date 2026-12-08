#ifndef NOVA_NETDIAG_R8_H
#define NOVA_NETDIAG_R8_H
#include "nova_net_r8.h"
/* Explicit local DHCP diagnostic, single owner in the UI translation unit.
 * init() is silent. Only an authorized button/action may call start(). The UI
 * must refuse start while an HTTP transaction is active, and refuse a new HTTP
 * transaction while busy(). This module never changes the HTTP static IP or
 * routing, and never starts DNS. A lease obtained here is diagnostic only.
 *
 * receive() borrows one RX frame. tick() must run even when Web is idle: it
 * handles retries/expiry and reports a visible state/configuration change
 * since the previous tick, including changes made by start()/receive().
 * Counters and retry timestamps alone do not request a UI redraw.
 *
 * XIDs are deterministic per-kernel diagnostic generations, not entropy and
 * not authentication. All DHCP limitations in nova_net_r8.h still apply.
 * A second header inclusion in another translation unit creates another owner;
 * production integrates this header exactly once beside its native UI owner.
 */
static NOVA_R8_DHCP nova_r8_netdiag_client;
static NOVA_R8_IPV4_CONFIG nova_r8_netdiag_reported_config;
static unsigned nova_r8_netdiag_reported_state,nova_r8_netdiag_reported_error;
static uint32_t nova_r8_netdiag_generation;
static inline unsigned nova_r8_netdiag_state(void){return nova_r8_netdiag_client.state;}
static inline unsigned nova_r8_netdiag_error(void){return nova_r8_netdiag_client.error;}
static inline int nova_r8_netdiag_busy(void){
    unsigned s=nova_r8_netdiag_client.state;return s==NOVA_R8_DHCP_SELECTING||s==NOVA_R8_DHCP_REQUESTING;
}
static inline const NOVA_R8_IPV4_CONFIG *nova_r8_netdiag_config(void){return &nova_r8_netdiag_client.config;}
static inline void nova_r8_netdiag_init(const uint8_t mac[6],NOVA_NET_R7_SEND send,void *ctx){
    nova_r8_dhcp_init(&nova_r8_netdiag_client,mac,send,ctx);
    nova_r8_zero(&nova_r8_netdiag_reported_config,sizeof(nova_r8_netdiag_reported_config));
    nova_r8_netdiag_reported_state=NOVA_R8_DHCP_IDLE;nova_r8_netdiag_reported_error=NOVA_R8_OK;
    /* Preserve generation across reinitialization so a late old ACK cannot
     * accidentally match the next diagnostic during the same kernel session. */
}
static inline int nova_r8_netdiag_start(uint64_t now){
    if(nova_r8_netdiag_busy())return 0;
    nova_r8_netdiag_generation++;
    uint32_t xid=0x4e443800u+nova_r8_netdiag_generation;
    if(!xid){nova_r8_netdiag_generation++;xid=0x4e443800u+nova_r8_netdiag_generation;}
    /* A new explicit diagnostic may replace a completed diagnostic lease.
     * It does not apply/release that lease to any other transport. */
    nova_r8_netdiag_client.state=NOVA_R8_DHCP_IDLE;
    return nova_r8_dhcp_start(&nova_r8_netdiag_client,xid,now);
}
static inline void nova_r8_netdiag_receive(const uint8_t *p,size_t n,uint64_t now){
    nova_r8_dhcp_receive(&nova_r8_netdiag_client,p,n,now);
}
static inline int nova_r8_netdiag_config_equal(const NOVA_R8_IPV4_CONFIG *a,const NOVA_R8_IPV4_CONFIG *b){
    return a->address==b->address&&a->mask==b->mask&&a->router==b->router&&a->dns==b->dns&&a->server==b->server&&a->lease_s==b->lease_s;
}
static inline int nova_r8_netdiag_tick(uint64_t now){
    nova_r8_dhcp_tick(&nova_r8_netdiag_client,now);
    if(nova_r8_netdiag_client.state==nova_r8_netdiag_reported_state&&nova_r8_netdiag_client.error==nova_r8_netdiag_reported_error&&
       nova_r8_netdiag_config_equal(&nova_r8_netdiag_client.config,&nova_r8_netdiag_reported_config))return 0;
    nova_r8_netdiag_reported_state=nova_r8_netdiag_client.state;nova_r8_netdiag_reported_error=nova_r8_netdiag_client.error;
    nova_r8_netdiag_reported_config=nova_r8_netdiag_client.config;return 1;
}
static inline const char *nova_r8_netdiag_status(void){
    switch(nova_r8_netdiag_client.state){
    case NOVA_R8_DHCP_IDLE:return "DHCP LOCAL : NON LANCE. IP HTTP STATIQUE CONSERVEE.";
    case NOVA_R8_DHCP_SELECTING:return "DHCP LOCAL : RECHERCHE SERVEUR. IP HTTP STATIQUE CONSERVEE.";
    case NOVA_R8_DHCP_REQUESTING:return "DHCP LOCAL : OFFRE RECUE, BAIL DEMANDE. CONFIG NON APPLIQUEE.";
    case NOVA_R8_DHCP_BOUND:return "DHCP LOCAL : BAIL RECU. DIAGNOSTIC SEUL, CONFIG NON APPLIQUEE.";
    case NOVA_R8_DHCP_EXPIRED:return "DHCP LOCAL : BAIL EXPIRE. CONFIG NON APPLIQUEE.";
    default:break;
    }
    switch(nova_r8_netdiag_client.error){
    case NOVA_R8_TIMEOUT:return "DHCP LOCAL : DELAI DEPASSE. IP HTTP STATIQUE CONSERVEE.";
    case NOVA_R8_CLOCK:return "DHCP LOCAL : HORLOGE INVALIDE. CONFIG NON APPLIQUEE.";
    case NOVA_R8_SEND_ERROR:return "DHCP LOCAL : ENVOI ETHERNET IMPOSSIBLE. CONFIG NON APPLIQUEE.";
    case NOVA_R8_DHCP_NAK:return "DHCP LOCAL : BAIL REFUSE PAR LE SERVEUR. CONFIG NON APPLIQUEE.";
    default:return "DHCP LOCAL : CONFIGURATION INVALIDE. IP HTTP STATIQUE CONSERVEE.";
    }
}
static inline const char *nova_r8_netdiag_source(void){
    return nova_r8_netdiag_client.state==NOVA_R8_DHCP_BOUND?"ACK DHCP NATIF - DIAGNOSTIC NON APPLIQUE":"AUCUNE CONFIGURATION DHCP ACTIVE";
}
#endif
