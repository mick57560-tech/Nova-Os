#ifndef NOVA_WIFI_HOST_IO_L11_H
#define NOVA_WIFI_HOST_IO_L11_H
/* COM3 only: QEMU loopback host bridge. COM1 diagnostics and COM2 synthetic
 * tests are untouched. Never use this experimental profile on physical PC. */
#define NOVA_WIFI_COM3 0x3E8u
static int nova_wifi_com3_ready;
static uint64_t nova_wifi_request_ms;
static void nova_wifi_io_init(void){
  /* QEMU ISA COM3 probe: 0xff means port absent. No probe writes in that case. */
  unsigned before=in8(NOVA_WIFI_COM3+5u);
  if(before==0xffu){nova_wifi_com3_ready=0;return;}
  out8(NOVA_WIFI_COM3+1u,0u);
  out8(NOVA_WIFI_COM3+3u,0x80u);
  out8(NOVA_WIFI_COM3+0u,1u);
  out8(NOVA_WIFI_COM3+1u,0u);
  out8(NOVA_WIFI_COM3+3u,3u);
  out8(NOVA_WIFI_COM3+2u,0xc7u);
  out8(NOVA_WIFI_COM3+4u,3u);
  nova_wifi_com3_ready=(in8(NOVA_WIFI_COM3+5u)!=0xffu);
}
static void nova_wifi_host_request(void){
  nova_host_wifi_begin(&nova_wifi_host);
  nova_wifi_choice_reset(&nova_wifi_choice_l14);
  nova_wifi_form_reset(&nova_wifi_form_l14);
  nova_wifi_page_l13=0;
  nova_wifi_request_ms=nova_clock_at(nova_read_tsc());
  if(!nova_is_autonomous||!nova_wifi_com3_ready){
    nova_wifi_host.state=NOVA_HOST_WIFI_ABSENT;nova_wifi_host.ready=1;
    nova_r7_trace("WIFI_TX",0u,0u,(uint32_t)nova_wifi_com3_ready);return;
  }
  const char *cmd="LIST\n";
  for(int i=0;cmd[i];i++){
    unsigned spin=0;
    while(spin<10000u && !(in8(NOVA_WIFI_COM3+5u)&0x20u))spin++;
    if(spin==10000u){nova_wifi_host.state=NOVA_HOST_WIFI_ERROR;nova_wifi_host.ready=1;
      nova_r7_trace("WIFI_TX",0u,(uint32_t)i,(uint32_t)in8(NOVA_WIFI_COM3+5u));return;}
    out8(NOVA_WIFI_COM3,(uint8_t)cmd[i]);
  }
  nova_r7_trace("WIFI_TX",1u,5u,(uint32_t)nova_wifi_com3_ready);
}
static int nova_wifi_host_step(void){
  if(!nova_wifi_com3_ready||!nova_is_autonomous||nova_wifi_host.state!=NOVA_HOST_WIFI_SCANNING)return 0;
  uint64_t now=nova_clock_at(nova_read_tsc());
  if(now>=nova_wifi_request_ms&&now-nova_wifi_request_ms>35000u){
    nova_wifi_host.state=NOVA_HOST_WIFI_ERROR;nova_wifi_host.ready=1;
    nova_r7_trace("WIFI_TIMEOUT",35u,(uint32_t)nova_wifi_host.rxlen,(uint32_t)nova_wifi_host.received);return 1;
  }
  for(unsigned j=0;j<128u;j++){
    unsigned lsr=in8(NOVA_WIFI_COM3+5u);
    if(lsr==0xffu){nova_wifi_host.state=NOVA_HOST_WIFI_ABSENT;nova_wifi_host.ready=1;break;}
    if(!(lsr&1u))break;
    uint8_t c=in8(NOVA_WIFI_COM3);
    if(nova_host_wifi_byte(&nova_wifi_host,c))break;
  }
  return nova_wifi_host.ready;
}
#endif
