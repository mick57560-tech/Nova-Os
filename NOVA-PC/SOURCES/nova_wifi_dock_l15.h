#ifndef NOVA_WIFI_DOCK_L15_H
#define NOVA_WIFI_DOCK_L15_H
/* Windows host association information, never NOVA Wi-Fi connectivity.
   The name comes exclusively from Native WLAN API/host COM3 response. */
static inline int nova_l15_windows_connected(const NOVA_HOST_WIFI *w){
  return w&&w->active_state==1&&w->active_ssid[0]!=0;
}
static inline const char *nova_l15_dock_wifi_line(const NOVA_HOST_WIFI *w){
  if(!w)return "ETAT INDISPONIBLE";
  if(nova_l15_windows_connected(w))return w->active_ssid;
  if(w->active_state==2)return "NON CONNECTE SUR WINDOWS";
  if(w->state==NOVA_HOST_WIFI_SCANNING)return "RECHERCHE WINDOWS...";
  if(w->state==NOVA_HOST_WIFI_PERMISSION)return "AUTORISATION WINDOWS";
  if(w->state==NOVA_HOST_WIFI_NO_ADAPTER)return "ADAPTATEUR ABSENT";
  if(w->state==NOVA_HOST_WIFI_NO_SERVICE)return "SERVICE WI-FI ARRETE";
  if(w->state==NOVA_HOST_WIFI_ERROR||w->state==NOVA_HOST_WIFI_FORMAT)return "ETAT WINDOWS INCONNU";
  return "OUVRIR RESEAU POUR VOIR";
}
#endif
