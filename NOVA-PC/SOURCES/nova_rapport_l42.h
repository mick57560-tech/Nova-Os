#ifndef NOVA_RAPPORT_L42_H
#define NOVA_RAPPORT_L42_H
/* MJOS NOVA - L42 : rapport de diagnostic ECRIT SUR LA CLE USB (code MJ Technology).
 *
 * But : Michel n'a plus a photographier l'ecran a la bonne seconde. NOVA ecrit
 * lui-meme ce qu'il a trouve dans le fichier  EFI\NOVA\RAPPORT.TXT  de la cle.
 *
 * L43 : cles FAT16 acceptees aussi (petites cles).
 *
 * Securite (la cle est le SEUL support jamais ecrit, et tres peu) :
 *  - le fichier RAPPORT.TXT existe DEJA sur la cle (livre dans le ZIP, 64 Ko
 *    d'espaces) ; NOVA ne cree rien, n'agrandit rien, ne touche ni a la table
 *    FAT ni aux dossiers : il remplace seulement le CONTENU de ce fichier ;
 *  - avant d'ecrire, NOVA relit le debut du fichier et exige la signature
 *    "NOVA-RAPPORT-V1" ; sinon il n'ecrit rien ;
 *  - la fonction d'ecriture ne recoit pas d'adresse de secteur : elle recoit
 *    un NUMERO de secteur du fichier (0..N-1). Elle ne peut donc pas ecrire
 *    ailleurs que dans ce fichier ;
 *  - seule la cle USB lue par le pilote xHCI est concernee. Les disques
 *    internes (SATA / NVMe) ont un autre pilote, en lecture seule, non utilise ici.
 *
 * nova_xhci.h n'est PAS modifie : ce module n'utilise que ses fonctions
 * existantes (nova_xhci_scsi_in pour lire, nova_xhci_bulk pour ecrire). */

#define NOVA_RAP_MAGIC "NOVA-RAPPORT-V1"
#define NOVA_RAP_MAX_SECTORS 128u               /* 64 Ko */
#define NOVA_RAP_TEXT_BYTES (NOVA_RAP_MAX_SECTORS * 512u)

enum {
    NOVA_RAP_OK = 0,
    NOVA_RAP_NO_USB = 1,      /* pilote USB natif pas en marche */
    NOVA_RAP_NO_KEY = 2,      /* aucune cle USB lue */
    NOVA_RAP_BLOCK = 3,       /* secteurs differents de 512 octets */
    NOVA_RAP_READ = 4,        /* lecture impossible */
    NOVA_RAP_NOT_FAT32 = 5,   /* cle pas en FAT32 */
    NOVA_RAP_NO_FILE = 6,     /* EFI\NOVA\RAPPORT.TXT absent */
    NOVA_RAP_BAD_FILE = 7,    /* fichier trop petit / signature absente */
    NOVA_RAP_WRITE = 8,       /* ecriture refusee par la cle */
    NOVA_RAP_VERIFY = 9       /* relecture differente */
};

typedef struct {
    int status;                 /* dernier resultat (NOVA_RAP_...) */
    uint32_t detail;            /* code du pilote ou etape, pour le diagnostic */
    uint32_t sectors;           /* secteurs du fichier */
    uint32_t written;           /* secteurs ecrits */
    uint32_t writes;            /* nombre de rapports ecrits depuis le demarrage */
    uint32_t lba[NOVA_RAP_MAX_SECTORS];
    /* FAT32 */
    uint32_t part, fat_start, data_start, spc, root;
    /* L43 : FAT16 (petites cles) : dossier racine a part, FAT sur 16 bits */
    uint32_t fat16, root_start, root_sectors;
} NOVA_RAP;
static NOVA_RAP nova_rap;
static char nova_rap_text[NOVA_RAP_TEXT_BYTES];
static uint32_t nova_rap_len;

/* ---------- acces a la cle ---------- */
static NOVA_XHCI_DEVICE *nova_rap_device(NOVA_XHCI *x) {
    if (!x->running || x->status || !x->disk_count)
        return 0;
    for (unsigned i = 0; i < NOVA_XHCI_MAX_SLOTS; i++) {
        NOVA_XHCI_DEVICE *d = x->devices + i;
        if (d->active && d->msc && d->sector && d->port == x->disk_port)
            return d;
    }
    return 0;
}
/* Lit 1 secteur de 512 octets ; le resultat est dans d->sector[0..511]. */
static int nova_rap_read(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, uint32_t lba) {
    uint8_t cdb[10] = {0x28, 0, (uint8_t)(lba >> 24), (uint8_t)(lba >> 16), (uint8_t)(lba >> 8), (uint8_t)lba, 0, 0, 1, 0};
    uint32_t got = 0;
    uint8_t st = 1;
    if (lba >= x->disk_blocks)
        return NOVA_XHCI_ARGUMENT;
    int s = nova_xhci_scsi_in(x, d, cdb, 10, 512, &got, &st);
    if (s)
        return s;
    return (st || got != 512u) ? NOVA_XHCI_DESCRIPTOR : 0;
}
/* Ecrit le secteur numero `index` DU FICHIER RAPPORT.TXT (jamais une adresse libre).
 * Les 512 octets a ecrire sont pris dans `data`. */
static int nova_rap_write_file_sector(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, uint32_t index, const uint8_t *data) {
    if (index >= nova_rap.sectors || nova_rap.sectors > NOVA_RAP_MAX_SECTORS)
        return NOVA_XHCI_ARGUMENT;
    uint32_t lba = nova_rap.lba[index];
    if (lba < nova_rap.data_start || lba >= x->disk_blocks || x->disk_block_bytes != 512u)
        return NOVA_XHCI_ARGUMENT; /* garde-fou : uniquement la zone des donnees de la cle */
    uint8_t *cbw = d->sector + 2048u, *csw = d->sector + 3072u;
    for (unsigned i = 0; i < 512u; i++)
        d->sector[i] = data[i];
    nova_xhci_zero(cbw, 64);
    nova_xhci_zero(csw, 64);
    uint32_t tag = ++d->msc_tag, length = 512u;
    cbw[0] = 0x55; cbw[1] = 0x53; cbw[2] = 0x42; cbw[3] = 0x43; /* "USBC" */
    for (unsigned i = 0; i < 4u; i++) {
        cbw[4 + i] = (uint8_t)(tag >> (8u * i));
        cbw[8 + i] = (uint8_t)(length >> (8u * i));
    }
    cbw[12] = 0;            /* sens : vers la cle */
    cbw[13] = d->msc_lun;
    cbw[14] = 10;
    cbw[15] = 0x2a;         /* WRITE(10) */
    cbw[17] = (uint8_t)(lba >> 24); cbw[18] = (uint8_t)(lba >> 16); cbw[19] = (uint8_t)(lba >> 8); cbw[20] = (uint8_t)lba;
    cbw[23] = 1;            /* 1 secteur */
    uint32_t n = 0;
    int s = nova_xhci_bulk(x, d, &d->bulk_out, d->msc_out, cbw, 31, &n);
    if (s || n != 31u)
        return s ? s : NOVA_XHCI_TRANSFER;
    s = nova_xhci_bulk(x, d, &d->bulk_out, d->msc_out, d->sector, 512, &n);
    if (s || n != 512u)
        return s ? s : NOVA_XHCI_TRANSFER;
    s = nova_xhci_bulk(x, d, &d->bulk_in, d->msc_in, csw, 13, &n);
    if (s || n != 13u)
        return s ? s : NOVA_XHCI_TRANSFER;
    uint32_t sig = (uint32_t)csw[0] | ((uint32_t)csw[1] << 8) | ((uint32_t)csw[2] << 16) | ((uint32_t)csw[3] << 24);
    uint32_t rtag = (uint32_t)csw[4] | ((uint32_t)csw[5] << 8) | ((uint32_t)csw[6] << 16) | ((uint32_t)csw[7] << 24);
    if (sig != 0x53425355u || rtag != tag || csw[12] != 0u)
        return NOVA_XHCI_DESCRIPTOR;
    return 0;
}

/* L49 : demande a la cle d'enregistrer pour de bon ce qu'elle garde en memoire
 * de passage (SCSI SYNCHRONIZE CACHE(10), sans donnees), comme Linux avant
 * d'eteindre. Essai portable L48 (12/11) : bandeau vert (relecture conforme)
 * mais RAPPORT.TXT vide sous Windows apres << Redemarrer >>. Une cle qui ne
 * connait pas cette commande la refuse : ce n'est pas une erreur du rapport. */
static int nova_rap_sync_status = -1;
static int nova_rap_sync(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d) {
    uint8_t *cbw = d->sector + 2048u, *csw = d->sector + 3072u;
    nova_xhci_zero(cbw, 64);
    nova_xhci_zero(csw, 64);
    uint32_t tag = ++d->msc_tag, n = 0;
    cbw[0] = 0x55; cbw[1] = 0x53; cbw[2] = 0x42; cbw[3] = 0x43; /* "USBC", aucune donnee */
    for (unsigned i = 0; i < 4u; i++)
        cbw[4 + i] = (uint8_t)(tag >> (8u * i));
    cbw[13] = d->msc_lun;
    cbw[14] = 10;
    cbw[15] = 0x35;         /* SYNCHRONIZE CACHE(10), toute la cle */
    int s = nova_xhci_bulk(x, d, &d->bulk_out, d->msc_out, cbw, 31, &n);
    if (!s && n != 31u) s = NOVA_XHCI_TRANSFER;
    if (!s) {
        s = nova_xhci_bulk(x, d, &d->bulk_in, d->msc_in, csw, 13, &n);
        if (!s && n != 13u) s = NOVA_XHCI_TRANSFER;
    }
    if (s) { nova_rap_sync_status = 100 + s; return s; }
    uint32_t rtag = (uint32_t)csw[4] | ((uint32_t)csw[5] << 8) | ((uint32_t)csw[6] << 16) | ((uint32_t)csw[7] << 24);
    nova_rap_sync_status = rtag != tag ? 99 : (int)csw[12]; /* 0 = fait, 1 = refusee par la cle */
    return 0;
}

/* ---------- FAT32 (lecture seule) ---------- */
static uint32_t nova_rap_le32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint32_t nova_rap_le16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
/* Le secteur courant est-il le debut d'un volume FAT32 ou FAT16 ? Si oui, note sa geometrie. */
static int nova_rap_is_fat32(const uint8_t *b, uint32_t part) {
    if (b[510] != 0x55u || b[511] != 0xaau || (b[0] != 0xebu && b[0] != 0xe9u))
        return 0;
    if (nova_rap_le16(b + 11) != 512u)
        return 0;
    uint32_t spc = b[13], rsvd = nova_rap_le16(b + 14), nfat = b[16];
    if (!spc || (spc & (spc - 1u)) || !rsvd || !nfat || nfat > 2u)
        return 0;
    uint32_t fat16sz = nova_rap_le16(b + 22);
    if (fat16sz) { /* FAT16 (FAT12 refuse) */
        uint32_t rootent = nova_rap_le16(b + 17), total = nova_rap_le16(b + 19);
        if (!total)
            total = nova_rap_le32(b + 32);
        uint32_t rootsec = (rootent * 32u + 511u) / 512u, first = rsvd + nfat * fat16sz + rootsec;
        if (!rootent || total <= first)
            return 0;
        uint32_t clusters = (total - first) / spc;
        if (clusters < 4085u || clusters >= 65525u)
            return 0;
        nova_rap.fat16 = 1;
        nova_rap.part = part;
        nova_rap.fat_start = part + rsvd;
        nova_rap.root_start = part + rsvd + nfat * fat16sz;
        nova_rap.root_sectors = rootsec;
        nova_rap.data_start = part + first;
        nova_rap.spc = spc;
        nova_rap.root = 0;
        return 1;
    }
    uint32_t fatsz = nova_rap_le32(b + 36), root = nova_rap_le32(b + 44);
    if (!fatsz || root < 2u)
        return 0;
    if (b[82] != 'F' || b[83] != 'A' || b[84] != 'T' || b[85] != '3' || b[86] != '2')
        return 0;
    nova_rap.fat16 = 0;
    nova_rap.part = part;
    nova_rap.fat_start = part + rsvd;
    nova_rap.data_start = part + rsvd + nfat * fatsz;
    nova_rap.spc = spc;
    nova_rap.root = root;
    return 1;
}
static int nova_rap_mount(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d) {
    int s = nova_rap_read(x, d, 0);
    if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
    if (nova_rap_is_fat32(d->sector, 0))
        return NOVA_RAP_OK; /* cle sans table de partitions */
    if (d->sector[510] != 0x55u || d->sector[511] != 0xaau)
        return NOVA_RAP_NOT_FAT32;
    uint32_t starts[8];
    unsigned count = 0;
    int gpt = 0;
    for (unsigned i = 0; i < 4u; i++) {
        const uint8_t *e = d->sector + 446u + 16u * i;
        if (e[4] == 0xeeu) gpt = 1;
        else if (e[4] && nova_rap_le32(e + 8)) starts[count++] = nova_rap_le32(e + 8);
    }
    if (gpt) {
        count = 0;
        s = nova_rap_read(x, d, 1);
        if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
        if (nova_rap_le32(d->sector) != 0x20494645u || nova_rap_le32(d->sector + 4) != 0x54524150u) /* "EFI PART" */
            return NOVA_RAP_NOT_FAT32;
        uint32_t table = nova_rap_le32(d->sector + 72), esize = nova_rap_le32(d->sector + 84);
        if (nova_rap_le32(d->sector + 76) || esize != 128u)
            return NOVA_RAP_NOT_FAT32;
        for (unsigned sec = 0; sec < 2u; sec++) { /* 8 premieres partitions */
            s = nova_rap_read(x, d, table + sec);
            if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
            for (unsigned i = 0; i < 4u; i++) {
                const uint8_t *e = d->sector + 128u * i;
                if (!nova_rap_le32(e + 36) && nova_rap_le32(e + 32)) /* debut sur 32 bits */
                    starts[count++] = nova_rap_le32(e + 32);
            }
        }
    }
    for (unsigned i = 0; i < count; i++) {
        s = nova_rap_read(x, d, starts[i]);
        if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
        if (nova_rap_is_fat32(d->sector, starts[i]))
            return NOVA_RAP_OK;
    }
    return NOVA_RAP_NOT_FAT32;
}
static int nova_rap_next_cluster(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, uint32_t c, uint32_t *next) {
    if (nova_rap.fat16) {
        int s16 = nova_rap_read(x, d, nova_rap.fat_start + c / 256u);
        if (s16)
            return s16;
        uint32_t v = nova_rap_le16(d->sector + (c % 256u) * 2u);
        *next = v >= 0xfff8u ? 0x0fffffffu : v; /* meme marque de fin que FAT32 */
        return 0;
    }
    int s = nova_rap_read(x, d, nova_rap.fat_start + c / 128u);
    if (s)
        return s;
    *next = nova_rap_le32(d->sector + (c % 128u) * 4u) & 0x0fffffffu;
    return 0;
}
/* Cherche un nom court (11 caracteres, format 8.3) dans un dossier. */
static int nova_rap_find(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d, uint32_t dir, const char *name11, int want_dir,
                         uint32_t *cluster, uint32_t *size) {
    uint32_t c = dir;
    int flat = nova_rap.fat16 && dir == 0u; /* racine FAT16 : zone fixe, sans chaine */
    if (flat)
        c = 2u;
    for (unsigned guard = 0; guard < 512u && c >= 2u && c < 0x0ffffff8u; guard++) {
        uint32_t per = flat ? nova_rap.root_sectors : nova_rap.spc;
        for (uint32_t k = 0; k < per; k++) {
            int s = nova_rap_read(x, d, flat ? nova_rap.root_start + k : nova_rap.data_start + (c - 2u) * nova_rap.spc + k);
            if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
            for (unsigned i = 0; i < 16u; i++) {
                const uint8_t *e = d->sector + 32u * i;
                if (!e[0])
                    return NOVA_RAP_NO_FILE; /* fin du dossier */
                if (e[0] == 0xe5u || (e[11] & 0x0fu) == 0x0fu || (e[11] & 0x08u))
                    continue;
                unsigned j = 0;
                while (j < 11u && e[j] == (uint8_t)name11[j])
                    j++;
                if (j != 11u || (((e[11] & 0x10u) != 0u) != (want_dir != 0)))
                    continue;
                *cluster = (nova_rap.fat16 ? 0u : (nova_rap_le16(e + 20) << 16)) | nova_rap_le16(e + 26);
                if (size)
                    *size = nova_rap_le32(e + 28);
                return NOVA_RAP_OK;
            }
        }
        if (flat)
            break;
        uint32_t next = 0;
        int s = nova_rap_next_cluster(x, d, c, &next);
        if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
        c = next;
    }
    return NOVA_RAP_NO_FILE;
}
/* Repere les secteurs du fichier EFI\NOVA\RAPPORT.TXT et verifie sa signature. */
static int nova_rap_locate(NOVA_XHCI *x, NOVA_XHCI_DEVICE *d) {
    nova_rap.sectors = 0;
    int r = nova_rap_mount(x, d);
    if (r)
        return r;
    uint32_t c = 0, size = 0;
    nova_rap.detail = 1; r = nova_rap_find(x, d, nova_rap.root, "EFI        ", 1, &c, 0);
    if (r) return r;
    nova_rap.detail = 2; r = nova_rap_find(x, d, c, "NOVA       ", 1, &c, 0);
    if (r) return r;
    nova_rap.detail = 3; r = nova_rap_find(x, d, c, "RAPPORT TXT", 0, &c, &size);
    if (r) return r;
    uint32_t want = size / 512u;
    if (want < 8u || c < 2u)
        return NOVA_RAP_BAD_FILE;
    if (want > NOVA_RAP_MAX_SECTORS)
        want = NOVA_RAP_MAX_SECTORS;
    uint32_t n = 0;
    for (unsigned guard = 0; guard < 4096u && n < want && c >= 2u && c < 0x0ffffff8u; guard++) {
        for (uint32_t k = 0; k < nova_rap.spc && n < want; k++)
            nova_rap.lba[n++] = nova_rap.data_start + (c - 2u) * nova_rap.spc + k;
        if (n < want) {
            uint32_t next = 0;
            int s = nova_rap_next_cluster(x, d, c, &next);
            if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
            c = next;
        }
    }
    if (n < 8u)
        return NOVA_RAP_BAD_FILE;
    int s = nova_rap_read(x, d, nova_rap.lba[0]);
    if (s) { nova_rap.detail = (uint32_t)s; return NOVA_RAP_READ; }
    const char *m = NOVA_RAP_MAGIC;
    for (unsigned i = 0; m[i]; i++)
        if (d->sector[i] != (uint8_t)m[i]) { nova_rap.detail = 4; return NOVA_RAP_BAD_FILE; }
    nova_rap.sectors = n;
    nova_rap.detail = 0;
    return NOVA_RAP_OK;
}

/* ---------- texte du rapport ---------- */
static void nova_rap_begin(void) {
    nova_rap_len = 0;
    const char *m = NOVA_RAP_MAGIC "\r\n";
    while (*m)
        nova_rap_text[nova_rap_len++] = *m++;
}
static void nova_rap_put(const char *s) {
    while (s && *s && nova_rap_len + 3u < NOVA_RAP_TEXT_BYTES)
        nova_rap_text[nova_rap_len++] = *s++;
}
static void nova_rap_nl(void) {
    if (nova_rap_len + 3u < NOVA_RAP_TEXT_BYTES) {
        nova_rap_text[nova_rap_len++] = '\r';
        nova_rap_text[nova_rap_len++] = '\n';
    }
}
static void nova_rap_line(const char *s) { nova_rap_put(s); nova_rap_nl(); }
static void nova_rap_dec(uint32_t v) {
    char t[12]; int k = 0;
    do { t[k++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (k && nova_rap_len + 3u < NOVA_RAP_TEXT_BYTES) nova_rap_text[nova_rap_len++] = t[--k];
}
static void nova_rap_int(int v) { if (v < 0) { nova_rap_put("-"); nova_rap_dec((uint32_t)(-v)); } else nova_rap_dec((uint32_t)v); }
static void nova_rap_hex(uint32_t v, int digits) {
    for (int i = digits - 1; i >= 0 && nova_rap_len + 3u < NOVA_RAP_TEXT_BYTES; i--) {
        unsigned n = (v >> (i * 4)) & 15u;
        nova_rap_text[nova_rap_len++] = (char)(n < 10 ? '0' + n : 'A' + n - 10);
    }
}
static void nova_rap_kv(const char *k, uint32_t v) { nova_rap_put(k); nova_rap_dec(v); }

/* ---------- ecriture ---------- */
/* Ecrit nova_rap_text dans RAPPORT.TXT (complete par des espaces). Renvoie NOVA_RAP_... */
static int nova_rap_save(NOVA_XHCI *x) {
    nova_rap.written = 0;
    NOVA_XHCI_DEVICE *d = nova_rap_device(x);
    if (!d) {
        nova_rap.detail = (uint32_t)x->status;
        return nova_rap.status = (!x->running || x->status) ? NOVA_RAP_NO_USB : NOVA_RAP_NO_KEY;
    }
    if (x->disk_block_bytes != 512u)
        return nova_rap.status = NOVA_RAP_BLOCK;
    /* L45 : le pilote refuse tout transfert plus de 30 s apres son dernier
     * << depart >> (garde-fou du demarrage). Essai portable L44 : rapport tente
     * 137 s apres le demarrage -> lecture refusee (code 4 / 11). On redonne donc
     * un budget de temps neuf, comme le fait la maintenance du pilote. */
#ifndef NOVA_TEST_SANS_CONTOURNEMENT_L45 /* L48 : essai QEMU du correctif pilote seulement */
    if (nova_xhci_runtime_budget(x)) {
        nova_rap.detail = (uint32_t)NOVA_XHCI_CLOCK;
        return nova_rap.status = NOVA_RAP_READ;
    }
#endif
    int r = nova_rap_locate(x, d);
    if (r)
        return nova_rap.status = r;
    uint32_t total = nova_rap.sectors * 512u;
    if (nova_rap_len > total - 2u)
        nova_rap_len = total - 2u; /* rapport tronque a la taille du fichier */
    static uint8_t block[512];
    for (uint32_t i = 0; i < nova_rap.sectors; i++) {
        for (uint32_t k = 0; k < 512u; k++) {
            uint32_t o = i * 512u + k;
            block[k] = o < nova_rap_len ? (uint8_t)nova_rap_text[o] : (o == total - 2u ? '\r' : o == total - 1u ? '\n' : ' ');
        }
        int s = nova_rap_write_file_sector(x, d, i, block);
        if (s) { nova_rap.detail = (uint32_t)s; return nova_rap.status = NOVA_RAP_WRITE; }
        nova_rap.written++;
    }
    (void)nova_rap_sync(x, d); /* L49 : non bloquant */
    /* relecture du premier secteur */
    int s = nova_rap_read(x, d, nova_rap.lba[0]);
    if (s) { nova_rap.detail = (uint32_t)s; return nova_rap.status = NOVA_RAP_VERIFY; }
    for (uint32_t k = 0; k < 512u; k++) {
        uint8_t want = k < nova_rap_len ? (uint8_t)nova_rap_text[k] : ' ';
        if (d->sector[k] != want) { nova_rap.detail = k; return nova_rap.status = NOVA_RAP_VERIFY; }
    }
    nova_rap.writes++;
    return nova_rap.status = NOVA_RAP_OK;
}
static const char *nova_rap_status_text(int s) {
    switch (s) {
    case NOVA_RAP_OK: return "RAPPORT ENREGISTRE SUR LA CLE : EFI\\NOVA\\RAPPORT.TXT";
    case NOVA_RAP_NO_USB: return "RAPPORT NON ECRIT : USB PAS PRET (PRENDS UNE PHOTO)";
    case NOVA_RAP_NO_KEY: return "RAPPORT NON ECRIT : CLE USB NON LUE (PRENDS UNE PHOTO)";
    case NOVA_RAP_BLOCK: return "RAPPORT NON ECRIT : TYPE DE CLE NON GERE (PHOTO)";
    case NOVA_RAP_READ: return "RAPPORT NON ECRIT : LECTURE DE LA CLE IMPOSSIBLE (PHOTO)";
    case NOVA_RAP_NOT_FAT32: return "RAPPORT NON ECRIT : CLE NI EN FAT32 NI EN FAT16 (PHOTO)";
    case NOVA_RAP_NO_FILE: return "RAPPORT NON ECRIT : FICHIER RAPPORT.TXT ABSENT DE LA CLE (PHOTO)";
    case NOVA_RAP_BAD_FILE: return "RAPPORT NON ECRIT : FICHIER RAPPORT.TXT NON RECONNU (PHOTO)";
    case NOVA_RAP_WRITE: return "RAPPORT NON ECRIT : LA CLE REFUSE L'ECRITURE (PHOTO)";
    default: return "RAPPORT A VERIFIER : RELECTURE DIFFERENTE (PHOTO)";
    }
}
#endif
