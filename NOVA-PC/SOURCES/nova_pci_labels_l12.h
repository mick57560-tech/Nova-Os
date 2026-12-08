#ifndef NOVA_PCI_LABELS_L12_H
#define NOVA_PCI_LABELS_L12_H
/* Exact QEMU PCI IDs, user-readable hardware role, not proof of a driver. */
static inline const char *nova_l12_pci_name(unsigned vendor, unsigned device){
  if(vendor==0x8086u){
    switch(device){
    case 0x29c0u:return "PONT CARTE MERE Q35";
    case 0x100eu:return "CARTE RESEAU ETHERNET E1000";
    case 0x2918u:return "CONTROLEUR CARTE MERE (LPC)";
    case 0x2922u:return "CONTROLEUR DISQUE SATA (AHCI)";
    case 0x2930u:return "GESTION CARTE MERE (SMBUS)";
    case 0x153au:return "CARTE RESEAU INTEL I217-LM";
    case 0x153bu:return "CARTE RESEAU INTEL I217-V";
    case 0x155au:case 0x15a0u:case 0x15a2u:return "CARTE RESEAU INTEL I218-LM";
    case 0x1559u:case 0x15a1u:case 0x15a3u:return "CARTE RESEAU INTEL I218-V";
    case 0x10d3u:return "CARTE RESEAU INTEL 82574L (E1000E)";
    case 0x100fu:return "CARTE RESEAU INTEL 82545EM";
    case 0x100cu:return "CARTE RESEAU INTEL 82544GC";
    case 0x293eu:return "CARTE SON HD AUDIO (ICH9)";
    case 0x2668u:return "CARTE SON HD AUDIO (ICH6)";
    default:break;
    }
  }
  if(vendor==0x10ecu && device==0x8139u)return "CARTE RESEAU REALTEK RTL8139";
  if(vendor==0x1234u && device==0x1111u)return "CARTE GRAPHIQUE VIRTUELLE";
  if(vendor==0x1b36u && device==0x000du)return "CONTROLEUR USB 3 VIRTUEL";
  return 0;
}
#endif
