#ifndef NOVA_NET_AUTO_L09_H
#define NOVA_NET_AUTO_L09_H
/* L09: Decide whether an isolated native QEMU DHCP probe may run ONCE
 * after the actual E1000 driver boot. No host Windows APIs, no credentials,
 * no device driver replacement and no route/IP modification. */
static inline int nova_l09_can_probe(int driver_running,int driver_status,int link,
                                     int web_pending,int dhcp_busy){
    return driver_running && driver_status==0 && link && !web_pending && !dhcp_busy;
}
/* Return 0=no Ethernet,1=driver failed,2=link absent,3=DHCP inactive,
 * 4=DHCP pending,5=lease observed,6=DHCP failed,7=lease expired. */
static inline int nova_l09_network_state(int driver_running,int driver_status,int link,
                                         unsigned dhcp_state){
    if(!driver_running)return driver_status?1:0;
    if(driver_status)return 1;
    if(!link)return 2;
    switch(dhcp_state){
        case 1u:case 2u:return 4;
        case 3u:return 5;
        case 4u:return 7;
        case 5u:return 6;
        default:return 3;
    }
}
#endif
