#ifndef NOVA_NETDIAG_UI_R8_H
#define NOVA_NETDIAG_UI_R8_H
/* Same native UI owner as the network module. No request is emitted at boot.
 * The explicit local diagnostic never configures or replaces HTTP's static IP. */
static int nova_r8_diag_request(uint64_t now){
    if(!nova_r7_ethernet.running||nova_r7_ethernet.status||!nova_r7_ethernet.link||
       nova_r7_pending||nova_r8_netdiag_busy())return 0;
    return nova_r8_netdiag_start(now);
}
static int nova_r8_diag_step(uint64_t now){
    int changed=nova_r8_netdiag_tick(now);
    if(changed){
        nova_r7_trace("DHCP_STATE",nova_r8_netdiag_state(),nova_r8_netdiag_error(),nova_r8_netdiag_config()->lease_s);
        if(nova_r8_netdiag_state()==NOVA_R8_DHCP_BOUND){
            const NOVA_R8_IPV4_CONFIG *cfg=nova_r8_netdiag_config();
            /* Addresses are private QEMU guest network data; no passwords. */
            nova_r7_trace("DHCP_IPV4",cfg->address,cfg->router,cfg->dns);
            /* L26 : configuration APPLIQUEE au transport HTTP (adresse, masque, box). */
            if(nova_net_r7_configure(&nova_r7_transport,cfg->address,cfg->mask,cfg->router)){
                nova_l26_net_ready=1;nova_l26_dns_server=cfg->dns?cfg->dns:cfg->router;
                nova_l26_gateway=cfg->router;nova_l26_mask=cfg->mask;
                nova_r7_trace("NET_APPLIQUE",cfg->mask,cfg->router,nova_l26_dns_server);
            }
        }
    }
    return changed;
}
static int nova_r8_diag_mouse(const NOVA_FRAMEBUFFER *f,int mx,int my){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    if(!inside(mx,my,x+24,y+402,w-48,30))return 0;
    (void)nova_r8_diag_request(nova_usb_now_ms(0));return 1;
}
static void nova_r8_diag_ip(char *out,int *at,uint32_t ip){
    for(unsigned i=0;i<4;i++){if(i)out[(*at)++]='.';append_uint(out,at,(ip>>(24u-8u*i))&255u);}
}
static void nova_r8_diag_draw(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fit_text(f,x+24,y+310,w-48,nova_r8_netdiag_status(),1,0xffcf7a);
    char line[96];int at=0;
    if(nova_r8_netdiag_state()==NOVA_R8_DHCP_BOUND){
        const NOVA_R8_IPV4_CONFIG *c=nova_r8_netdiag_config();
        copy_text(line,sizeof(line),"BAIL IP ");at=8;nova_r8_diag_ip(line,&at,c->address);
        copy_text(line+at,(int)sizeof(line)-at," | SERVEUR ");at+=11;nova_r8_diag_ip(line,&at,c->server);line[at]=0;
    }else copy_text(line,sizeof(line),"BAIL DIAGNOSTIQUE NON APPLIQUE A HTTP.");
    fit_text(f,x+24,y+332,w-48,line,1,0x9abbd0);
    if(nova_r8_netdiag_state()==NOVA_R8_DHCP_BOUND){
        const NOVA_R8_IPV4_CONFIG *cfg=nova_r8_netdiag_config();
        char routes[96];int next=0;
        copy_text(routes,sizeof(routes),"ROUTEUR ");next=8;
        if(cfg->router)nova_r8_diag_ip(routes,&next,cfg->router);
        else{copy_text(routes+next,(int)sizeof(routes)-next,"NON FOURNI");next+=10;}
        copy_text(routes+next,(int)sizeof(routes)-next," | DNS ");next+=7;
        if(cfg->dns)nova_r8_diag_ip(routes,&next,cfg->dns);
        else{copy_text(routes+next,(int)sizeof(routes)-next,"NON FOURNI");next+=10;}
        routes[next]=0;
        fit_text(f,x+24,y+354,w-48,routes,1,0xffcf7a);
    }else fit_text(f,x+24,y+354,w-48,"ROUTEUR / DNS : AUCUN BAIL CONFIRME",1,0x9abbd0);
    fit_text(f,x+24,y+376,w-48,"BAIL DHCP = DIAGNOSTIC | INTERNET ET WIFI NON VALIDES",1,0x9abbd0);
    int busy=nova_r8_netdiag_busy();
    int enabled=nova_r7_ethernet.running&&!nova_r7_ethernet.status&&nova_r7_ethernet.link&&!nova_r7_pending&&!busy;
    nova_r7_button(f,x+24,y+402,w-48,30,busy?"DETECTION DHCP EN COURS":"RELANCER TEST DHCP QEMU",enabled);
}
#endif
