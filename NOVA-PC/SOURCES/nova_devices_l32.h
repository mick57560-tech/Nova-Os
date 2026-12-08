#ifndef NOVA_DEVICES_L32_H
#define NOVA_DEVICES_L32_H
/* MJOS NOVA - L32 : Gestionnaire de peripheriques redessine (code MJ Technology).
 * Meme style que NOVA WEB : theme clair, police lisse, pastilles d'etat,
 * phrases en francais simple. La detection et les verifications restent
 * celles de NOVA UPDATE (lecture seule, aucun materiel modifie). */

#define DM_BG     0xf6f8fb
#define DM_CARD   0xffffff
/* Contraste eleve : textes et bords plus sombres, dessines directement (pas de filtre). */
#define DM_LINE   (nova_high_contrast?0x202124u:0xdadce0u)
#define DM_TEXT   (nova_high_contrast?0x000000u:0x202124u)
#define DM_GREY   (nova_high_contrast?0x202124u:0x5f6368u)
#define DM_LIGHT  (nova_high_contrast?0x3c4043u:0x9aa0a6u)
#define DM_ROWLINE (nova_high_contrast?0x202124u:0xe3e6eau)
#define DM_SOON   (nova_high_contrast?0xe8eaedu:0xf1f3f4u) /* L33 : fonctions a venir, grisees */
#define DM_SOONSW (nova_high_contrast?0x9aa0a6u:0xdadce0u)
#define DM_BLUE   0x1a73e8
#define DM_TITLE  0x15375a

/* ---------- geometrie ---------- */
static int nova_l32_list_top(int y){return y+150;}
static unsigned nova_l32_rows(const NOVA_FRAMEBUFFER *f){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)x;(void)w;
    int avail=(y+h-84)-nova_l32_list_top(y);int n=avail/66;if(n<1)n=1;if(n>12)n=12;return (unsigned)n;
}
static NOVA_UI_RECT nova_l32_tab_rect(const NOVA_FRAMEBUFFER *f,unsigned i){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)w;(void)h;
    static const int tw[3]={128,72,150};int tx=x+24;for(unsigned k=0;k<i;k++)tx+=tw[k]+8;
    NOVA_UI_RECT r={tx,y+108,tw[i],32};return r;
}

/* ---------- textes en francais simple ---------- */
static const char *nova_l32_cat_name(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "Stockage";
    case NOVA_UPDATE_R81_NETWORK:return "Réseau";case NOVA_UPDATE_R81_USB:return "USB";
    case NOVA_UPDATE_R81_AUDIO:return "Son";case NOVA_UPDATE_R81_VIDEO:return "Affichage";
    default:return "Carte mère";
    }
}
static char nova_l32_cat_letter(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return 'D';
    case NOVA_UPDATE_R81_NETWORK:return 'R';case NOVA_UPDATE_R81_USB:return 'U';
    case NOVA_UPDATE_R81_AUDIO:return 'S';case NOVA_UPDATE_R81_VIDEO:return 'A';default:return 'C';
    }
}
static uint32_t nova_l32_cat_color(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return 0x188038;
    case NOVA_UPDATE_R81_NETWORK:return 0x1a73e8;case NOVA_UPDATE_R81_USB:return 0x00897b;
    case NOVA_UPDATE_R81_AUDIO:return 0xe37400;case NOVA_UPDATE_R81_VIDEO:return 0x8430ce;default:return 0x80868b;
    }
}
static const char *nova_l32_role(NOVA_UPDATE_R81_CATEGORY c){
    switch(c){
    case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "Accès aux disques durs et SSD.";
    case NOVA_UPDATE_R81_NETWORK:return "Connexion Internet par câble.";
    case NOVA_UPDATE_R81_USB:return "Prises USB : clavier, souris, clés USB.";
    case NOVA_UPDATE_R81_AUDIO:return "Son : haut-parleurs et casque.";
    case NOVA_UPDATE_R81_VIDEO:return "Écran et affichage.";
    default:return "Composant interne de la carte mère.";
    }
}
typedef struct { const char *text; uint32_t fg,bg; } NOVA_L32_PILL;
static NOVA_L32_PILL nova_l32_status(NOVA_UPDATE_R81_ASSESSMENT a){
    NOVA_L32_PILL p;
    if(a.state==NOVA_UPDATE_R81_ACTIVE){p.text="Fonctionne";p.fg=0x137333;p.bg=0xe6f4ea;}
    else if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE){p.text="Pilote prêt";p.fg=0xb06000;p.bg=0xfef7e0;}
    else if(a.entry&&a.state!=NOVA_UPDATE_R81_UNSUPPORTED&&a.state!=NOVA_UPDATE_R81_DRIVER_UNKNOWN){p.text="Pas démarré";p.fg=0xb06000;p.bg=0xfef7e0;}
    else if(a.state==NOVA_UPDATE_R81_DRIVER_UNKNOWN){p.text="Inconnu";p.fg=DM_GREY;p.bg=0xf1f3f4;}
    else {p.text="Pas de pilote";p.fg=DM_GREY;p.bg=0xf1f3f4;}
    return p;
}
static const char *nova_l32_driver_sentence(NOVA_UPDATE_R81_ASSESSMENT a,NOVA_UPDATE_R81_CATEGORY c){
    if(a.state==NOVA_UPDATE_R81_ACTIVE){
        switch(c){
        case NOVA_UPDATE_R81_AUDIO:return "Le son fonctionne avec le pilote NOVA.";
        case NOVA_UPDATE_R81_STORAGE:case NOVA_UPDATE_R81_NVME:case NOVA_UPDATE_R81_AHCI:return "Les disques sont lus par NOVA (lecture seule, aucune écriture).";
        case NOVA_UPDATE_R81_NETWORK:return "La carte réseau fonctionne avec le pilote NOVA.";
        case NOVA_UPDATE_R81_USB:return "Le pilote USB de NOVA est actif.";
        default:return "Le pilote NOVA est actif.";
        }
    }
    if(a.state==NOVA_UPDATE_R81_CLASS_CANDIDATE)return "Un pilote NOVA existe, mais il n'est pas encore démarré sur ce PC.";
    if(a.state==NOVA_UPDATE_R81_DRIVER_UNKNOWN)return "Ce composant n'a pas pu être identifié.";
    if(a.state==NOVA_UPDATE_R81_UNSUPPORTED)return "NOVA n'a pas encore de pilote pour ce composant.";
    if(a.entry)return "Le pilote NOVA est présent, mais pas encore démarré.";
    return "NOVA n'a pas encore de pilote pour ce composant.";
}
static int nova_l32_acronym(const char *w,int n){
    static const char *list[]={"USB","PCI","SATA","NVME","AHCI","HDA","HD","LAN","VGA","SSD","PS/2","SMBUS","LPC","XHCI","EHCI","RAID","AMD","QEMU","ACPI"};
    for(unsigned i=0;i<sizeof(list)/sizeof(list[0]);i++){int k=0;while(list[i][k]&&k<n&&list[i][k]==w[k])k++;if(k==n&&!list[i][k])return 1;}
    return 0;
}
/* "CARTE RESEAU INTEL I217-LM" -> "Carte réseau Intel I217-LM" */
static void nova_l32_nice_name(const char *src,char *out,int cap){
    static const struct {const char *up,*nice;} words[]={
        {"RESEAU","réseau"},{"MERE","mère"},{"CONTROLEUR","contrôleur"},{"INTEL","Intel"},{"REALTEK","Realtek"},
        {"BROADCOM","Broadcom"},{"ETHERNET","Ethernet"},{"NVIDIA","NVIDIA"},{"PERIPHERIQUE","périphérique"},{"INTEGRE","intégré"},
        {"GRAPHIQUE","graphique"},{"VIRTUEL","virtuel"},{"VIRTUELLE","virtuelle"}};
    int o=0,first=1;
    for(int i=0;src[i]&&o<cap-8;){
        if(src[i]==' '||src[i]=='('||src[i]==')'){out[o++]=src[i];i++;continue;}
        int j=i;while(src[j]&&src[j]!=' '&&src[j]!='('&&src[j]!=')')j++;int n=j-i,digit=0;
        for(int k=i;k<j;k++)if(src[k]>='0'&&src[k]<='9')digit=1;
        const char *rep=0;
        for(unsigned w=0;w<sizeof(words)/sizeof(words[0]);w++){int k=0;while(words[w].up[k]&&k<n&&words[w].up[k]==src[i+k])k++;if(k==n&&!words[w].up[k]){rep=words[w].nice;break;}}
        if(rep){for(int k=0;rep[k]&&o<cap-4;k++)out[o++]=rep[k];}
        else if(digit||nova_l32_acronym(src+i,n)){for(int k=i;k<j&&o<cap-2;k++)out[o++]=src[k];}
        else{for(int k=i;k<j&&o<cap-2;k++){char c=src[k];if(!(first&&k==i)&&c>='A'&&c<='Z')c+=32;out[o++]=c;}}
        first=0;i=j;
    }
    out[o]=0;if(out[0]>='a'&&out[0]<='z')out[0]-=32;
}
static void nova_l32_pill(const NOVA_FRAMEBUFFER *f,int rx,int y,NOVA_L32_PILL p,uint32_t bg){
    const NOVA_NF_FACE *face=nova_nf_face(13,1);int tw=nova_nf_width(face,p.text),w=tw+24;
    nova_aa_round(f,rx-w,y,w,26,13,p.bg,bg);
    nova_nf_text(f,rx-w+12,y+5,tw+2,p.text,13,1,p.fg,p.bg);
}
static void nova_l32_button(const NOVA_FRAMEBUFFER *f,NOVA_UI_RECT r,const char *label,int primary,int enabled){
    uint32_t bg=primary?(enabled?DM_BLUE:0xc6dafc):DM_CARD,fg=primary?0xffffff:(enabled?DM_BLUE:DM_LIGHT);
    if(primary)nova_aa_round(f,r.x,r.y,r.w,r.h,r.h/2,bg,DM_BG);
    else nova_aa_frame(f,r.x,r.y,r.w,r.h,r.h/2,1,enabled?DM_LINE:0xe8eaed,DM_CARD,DM_BG);
    nova_nf_center(f,r.x,r.y,r.w,r.h,label,15,1,fg,bg);
}

/* ---------- habillage : titre, fermer, retour (dessines apres la fenetre) ---------- */
static void nova_l32_chrome(const NOVA_FRAMEBUFFER *f,const char *title,const char *back){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);(void)h;
    fill(f,x+12,y+8,w-70,34,DM_TITLE);
    nova_nf_text(f,x+18,y+15,w-90,title,16,1,0xeafaff,DM_TITLE);
    fill(f,x+w-50,y+5,38,36,DM_TITLE);nova_aa_round(f,x+w-46,y+8,32,30,8,0x24527c,DM_TITLE);
    float qx=(float)(x+w-30),qy=(float)(y+23);
    nova_aa_line(f,qx-6,qy-6,qx+6,qy+6,2.2f,0xeafaff,0x24527c);nova_aa_line(f,qx+6,qy-6,qx-6,qy+6,2.2f,0xeafaff,0x24527c);
    int bx,by,bw,bh;return_button_rect(f,&bx,&by,&bw,&bh);
    fill(f,bx-4,by-4,bw+8,bh+8,DM_BG);
    NOVA_UI_RECT r={bx+20,by+6,bw-40,bh-12};
    nova_l32_button(f,r,back,0,1);
}
static void nova_l32_dm_chrome(const NOVA_FRAMEBUFFER *f){
    nova_l32_chrome(f,"Gestionnaire de périphériques",nova_r81_update_ui.detail_open?"Retour à la liste":"Retour aux paramètres");
}

/* ---------- vues ---------- */
static void nova_l32_header(const NOVA_FRAMEBUFFER *f,const char *title,const char *sub){
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    fill(f,x+3,y+46,w-6,h-49,DM_BG);
    nova_nf_text(f,x+24,y+56,w-200,title,21,1,DM_TEXT,DM_BG);
    nova_nf_text(f,x+24,y+84,w-48,sub,14,0,DM_GREY,DM_BG);
    static const char *tabs[3]={"Composants","USB","Clavier et souris"};
    for(unsigned i=0;i<3u;i++){
        NOVA_UI_RECT r=nova_l32_tab_rect(f,i);int on=nova_r81_update_ui.usb_mode==i&&!nova_r81_update_ui.detail_open;
        if(on)nova_aa_round(f,r.x,r.y,r.w,r.h,16,DM_BLUE,DM_BG);
        else nova_aa_frame(f,r.x,r.y,r.w,r.h,16,1,DM_LINE,DM_CARD,DM_BG);
        nova_nf_center(f,r.x,r.y,r.w,r.h,tabs[i],14,1,on?0xffffff:DM_TEXT,on?DM_BLUE:DM_CARD);
    }
    NOVA_UI_RECT rr=nova_r81_update_button_rect(f,NOVA_R81_UPDATE_REFRESH);
    nova_l32_button(f,rr,"Actualiser",0,1);
}
static void nova_l32_row_frame(const NOVA_FRAMEBUFFER *f,NOVA_UI_RECT r,int selected){
    if(selected)nova_aa_frame(f,r.x,r.y,r.w,r.h,12,2,DM_BLUE,DM_CARD,DM_BG);
    else nova_aa_frame(f,r.x,r.y,r.w,r.h,12,1,DM_ROWLINE,DM_CARD,DM_BG);
}
static void nova_l32_icon(const NOVA_FRAMEBUFFER *f,int cx,int cy,char letter,uint32_t color,uint32_t bg){
    nova_aa_disk(f,(float)cx,(float)cy,18,color,bg);char l[2]={letter,0};nova_nf_center(f,cx-18,cy-18,36,36,l,17,1,0xffffff,color);
}
static void nova_l32_footer(const NOVA_FRAMEBUFFER *f,unsigned pages){
    for(unsigned a=NOVA_R81_UPDATE_PREV;a<=NOVA_R81_UPDATE_NEXT;a++){
        NOVA_UI_RECT r=nova_r81_update_button_rect(f,a);
        int en=a==NOVA_R81_UPDATE_PREV?nova_r81_update_ui.page>0u:nova_r81_update_ui.page+1u<pages;
        nova_l32_button(f,r,a==NOVA_R81_UPDATE_PREV?"← Précédent":"Suivant →",0,en);
    }
}
static void nova_l32_list_draw(const NOVA_FRAMEBUFFER *f){
    char sub[128];int p=0;unsigned total=nova_r81_update_ui.scan.record_count,ok=0;
    for(unsigned i=0;i<total;i++){NOVA_UPDATE_R81_ASSESSMENT a=nova_r81_update_assessment(&nova_r81_update_ui.scan.records[i]);if(a.state==NOVA_UPDATE_R81_ACTIVE)ok++;}
    unsigned pages=nova_r81_update_pages();if(nova_r81_update_ui.page>=pages)nova_r81_update_ui.page=pages-1u;
    if(nova_r81_update_ui.scan.state==NOVA_UPDATE_R81_SCANNING){copy_text(sub,sizeof(sub),"Recherche des composants en cours...");}
    else{sub[0]=0;append_uint(sub,&p,total);copy_text(sub+p,(int)sizeof(sub)-p," composants détectés - ");p=(int)nova_r7_len(sub,128);
        append_uint(sub,&p,ok);copy_text(sub+p,(int)sizeof(sub)-p," fonctionnent avec NOVA - page ");p=(int)nova_r7_len(sub,128);
        append_uint(sub,&p,nova_r81_update_ui.page+1u);sub[p++]='/';append_uint(sub,&p,pages);sub[p]=0;}
    nova_l32_header(f,"Périphériques de ce PC",sub);
    for(unsigned row=0;row<NOVA_R81_UPDATE_PAGE_SIZE;row++){
        unsigned idx=nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE+row;
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);
        if(idx>=total){
            if(!row&&!total){nova_l32_row_frame(f,r,0);nova_nf_text(f,r.x+20,r.y+18,r.w-40,
                nova_r81_update_ui.scan.state==NOVA_UPDATE_R81_SCANNING?"Recherche en cours...":"Aucun composant détecté.",15,0,DM_GREY,DM_CARD);}
            continue;
        }
        const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[idx];
        NOVA_UPDATE_R81_ASSESSMENT a=nova_r81_update_assessment(d);NOVA_UPDATE_R81_CATEGORY c=nova_update_r81_classify(d);
        nova_l32_row_frame(f,r,idx==nova_r81_update_ui.selected_index);
        nova_l32_icon(f,r.x+32,r.y+r.h/2,nova_l32_cat_letter(c),nova_l32_cat_color(c),DM_CARD);
        char name[96];const char *raw=nova_l12_pci_name(d->vendor_id,d->device_id);
        if(raw)nova_l32_nice_name(raw,name,sizeof(name));else copy_text(name,sizeof(name),nova_l32_cat_name(c));
        NOVA_L32_PILL pill=nova_l32_status(a);
        nova_nf_text(f,r.x+62,r.y+9,r.w-62-150,name,16,1,DM_TEXT,DM_CARD);
        nova_nf_text(f,r.x+62,r.y+33,r.w-62-150,nova_l32_cat_name(c),13,0,DM_GREY,DM_CARD);
        nova_l32_pill(f,r.x+r.w-16,r.y+(r.h-26)/2,pill,DM_CARD);
    }
    nova_l32_footer(f,pages);
}
static void nova_l32_detail_draw(const NOVA_FRAMEBUFFER *f){
    if(nova_r81_update_ui.detail_index>=nova_r81_update_ui.scan.record_count){nova_r81_update_ui.detail_open=0;return;}
    const NOVA_UPDATE_R81_DEVICE *d=&nova_r81_update_ui.scan.records[nova_r81_update_ui.detail_index];
    NOVA_UPDATE_R81_ASSESSMENT a=nova_r81_update_assessment(d);NOVA_UPDATE_R81_CATEGORY c=nova_update_r81_classify(d);
    char name[96];const char *raw=nova_l12_pci_name(d->vendor_id,d->device_id);
    if(raw)nova_l32_nice_name(raw,name,sizeof(name));else copy_text(name,sizeof(name),nova_l32_cat_name(c));
    nova_l32_header(f,"Fiche du composant","Détails en lecture seule : rien n'est modifié sur le PC.");
    int x,y,w,h;window_rect(f,&x,&y,&w,&h);
    NOVA_UI_RECT card={x+24,y+150,w-48,(y+h-84)-(y+150)};
    nova_aa_frame(f,card.x,card.y,card.w,card.h,14,1,DM_ROWLINE,DM_CARD,DM_BG);
    nova_l32_icon(f,card.x+38,card.y+38,nova_l32_cat_letter(c),nova_l32_cat_color(c),DM_CARD);
    nova_nf_text(f,card.x+70,card.y+16,card.w-230,name,20,1,DM_TEXT,DM_CARD);
    nova_nf_text(f,card.x+70,card.y+44,card.w-230,nova_l32_cat_name(c),14,0,DM_GREY,DM_CARD);
    nova_l32_pill(f,card.x+card.w-20,card.y+24,nova_l32_status(a),DM_CARD);
    int ty=card.y+82;
    nova_nf_text(f,card.x+24,ty,140,"À quoi il sert",13,1,DM_GREY,DM_CARD);
    nova_nf_text(f,card.x+180,ty,card.w-200,nova_l32_role(c),15,0,DM_TEXT,DM_CARD);ty+=30;
    nova_nf_text(f,card.x+24,ty,140,"Pilote NOVA",13,1,DM_GREY,DM_CARD);
    {const char *sentence=nova_l32_driver_sentence(a,c);
     /* L49 : la puce son qui ne sert pas (souvent le son par HDMI) ne doit pas faire croire que le son ne marche pas. */
     if(c==NOVA_UPDATE_R81_AUDIO&&a.state!=NOVA_UPDATE_R81_ACTIVE&&nova_l19_audio.running&&nova_l19_audio.status==NOVA_HDA_OK)
         sentence="Le son du PC passe par l'autre composant « Son », qui fonctionne.";
     nova_nf_text(f,card.x+180,ty,card.w-200,sentence,15,0,DM_TEXT,DM_CARD);ty+=30;}
    char line[128];nova_r81_update_identity(d,line);
    nova_nf_text(f,card.x+24,ty,140,"Identité",13,1,DM_GREY,DM_CARD);
    nova_nf_text(f,card.x+180,ty,card.w-200,line,13,0,DM_GREY,DM_CARD);ty+=22;
    nova_r81_update_identifiers(d,line);nova_nf_text(f,card.x+180,ty,card.w-200,line,13,0,DM_GREY,DM_CARD);ty+=30;
    if(nova_r81_update_ui.check_done&&(unsigned)nova_r81_update_ui.check_index==nova_r81_update_ui.detail_index){
        const char *res="Vérification non effectuée.";
        switch(nova_r81_update_ui.check_code){
        case 0:res="Pas de pilote réseau NOVA pour ce composant.";break;
        case 1:res="Pilote présent, pas encore démarré.";break;
        case 2:res="Pilote actif - câble réseau non branché.";break;
        case 3:res="Pilote actif - câble réseau branché, lien OK.";break;
        case 4:res="Le composant a changé : vérification annulée.";break;
        case 5:res="Son joué : deux notes. Si tu les as entendues, le son fonctionne.";break;
        case 6:res="Le son n'a pas pu être joué (la puce n'a pas répondu à temps).";break;
        case 8:res=a.state==NOVA_UPDATE_R81_ACTIVE?"Vérifié : le pilote NOVA de ce composant fonctionne.":
                   "Vérifié : NOVA n'a pas encore de pilote pour ce composant.";break;
        }
        int good=(nova_r81_update_ui.check_code>=2&&nova_r81_update_ui.check_code<=3)||nova_r81_update_ui.check_code==5||
                 (nova_r81_update_ui.check_code==8&&a.state==NOVA_UPDATE_R81_ACTIVE);
        nova_nf_text(f,card.x+24,ty,card.w-48,res,15,1,good?0x137333:0xb06000,DM_CARD);
    }
    NOVA_UI_RECT chk=nova_r81_update_button_rect(f,NOVA_R81_UPDATE_CHECK);
    nova_l32_button(f,chk,c==NOVA_UPDATE_R81_AUDIO&&nova_l49_audio_is(d)?"Tester le son":"Vérifier",1,1);
}
static void nova_l32_usb_draw(const NOVA_FRAMEBUFFER *f){
    unsigned pages=nova_r81_update_pages();if(nova_r81_update_ui.page>=pages)nova_r81_update_ui.page=pages-1u;
    int running=nova_usb_controller.running&&nova_usb_controller.status==NOVA_XHCI_OK;
    nova_l32_header(f,"Appareils USB",running?"Claviers et souris USB reconnus par le pilote NOVA.":
        "Le pilote USB de NOVA n'est pas actif : le clavier et la souris passent par le BIOS.");
    unsigned n=nova_r82_usb_count();
    for(unsigned row=0;row<NOVA_R81_UPDATE_PAGE_SIZE;row++){
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);
        const NOVA_XHCI_DEVICE *d=nova_r82_usb_at(nova_r81_update_ui.page*NOVA_R81_UPDATE_PAGE_SIZE+row);
        if(!d){if(!row&&!n){nova_l32_row_frame(f,r,0);nova_nf_text(f,r.x+20,r.y+18,r.w-40,
            running?"Aucun clavier ni souris USB détecté.":"Rien à afficher pour le moment.",15,0,DM_GREY,DM_CARD);}continue;}
        nova_l32_row_frame(f,r,0);
        int kbd=d->functions>1?2:d->f[0].protocol==1?1:0;
        nova_l32_icon(f,r.x+32,r.y+r.h/2,kbd==0?'S':'C',0x00897b,DM_CARD);
        nova_nf_text(f,r.x+62,r.y+9,r.w-220,kbd==2?"Clavier et souris USB":kbd==1?"Clavier USB":"Souris USB",16,1,DM_TEXT,DM_CARD);
        char line[64];int p=0;line[0]=0;nova_r81_update_add(line,&p,"Identifiant ");nova_r81_update_hex(line,&p,d->vendor_id,4);
        nova_r81_update_add(line,&p,":");nova_r81_update_hex(line,&p,d->product_id,4);nova_r81_update_add(line,&p," - prise ");append_uint(line,&p,d->port);line[p]=0;
        nova_nf_text(f,r.x+62,r.y+33,r.w-220,line,13,0,DM_GREY,DM_CARD);
        NOVA_L32_PILL ok={"Fonctionne",0x137333,0xe6f4ea};nova_l32_pill(f,r.x+r.w-16,r.y+(r.h-26)/2,ok,DM_CARD);
    }
    nova_l32_footer(f,pages);
}
static void nova_l32_ps2_draw(const NOVA_FRAMEBUFFER *f){
    nova_l32_header(f,"Clavier et souris","Branchés sur une prise PS/2, ou gérés par le BIOS du PC.");
    for(unsigned row=0;row<2u&&row<NOVA_R81_UPDATE_PAGE_SIZE;row++){
        NOVA_UI_RECT r=nova_r81_update_card_rect(f,row);nova_l32_row_frame(f,r,0);
        int st=row==0u?nova_r81_update_ui.ps2_controller:nova_r81_update_ui.ps2_mouse;
        nova_l32_icon(f,r.x+32,r.y+r.h/2,row==0u?'C':'S',0x5f6368,DM_CARD);
        nova_nf_text(f,r.x+62,r.y+9,r.w-220,row==0u?"Clavier":"Souris",16,1,DM_TEXT,DM_CARD);
        nova_nf_text(f,r.x+62,r.y+33,r.w-220,"Prise PS/2 ou émulation du BIOS",13,0,DM_GREY,DM_CARD);
        NOVA_L32_PILL p;if(st==0){p.text="Fonctionne";p.fg=0x137333;p.bg=0xe6f4ea;}else{p.text="Non confirmé";p.fg=0xb06000;p.bg=0xfef7e0;}
        nova_l32_pill(f,r.x+r.w-16,r.y+(r.h-26)/2,p,DM_CARD);
    }
}
static void nova_l32_dm_draw(const NOVA_FRAMEBUFFER *f){
    nova_r81_page_size=nova_l32_rows(f);
    if(nova_r81_update_ui.detail_open){nova_l32_detail_draw(f);return;}
    if(nova_r81_update_ui.usb_mode==1u){nova_l32_usb_draw(f);return;}
    if(nova_r81_update_ui.usb_mode==2u){nova_l32_ps2_draw(f);return;}
    nova_l32_list_draw(f);
}
#endif
