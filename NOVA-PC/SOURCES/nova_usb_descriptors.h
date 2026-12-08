#ifndef NOVA_USB_DESCRIPTORS_H
#define NOVA_USB_DESCRIPTORS_H

/* Bounded USB 2 descriptor validation for the initial root-port HID Boot path.
 * This does not enumerate USB, parse Report descriptors, or perform any I/O.
 * References: USB 2.0, 9.6.1/9.6.3/9.6.5/9.6.6; HID 1.11, 4.2/4.3/6.2.1/B.
 * https://www.usb.org/document-library/usb-20-specification
 * https://www.usb.org/sites/default/files/documents/hid1_11.pdf
 */
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint16_t vendor, product, max_packet0;
    uint8_t configurations, device_class;
} NOVA_USB_DEVICE;
typedef struct {
    uint8_t configuration_value, interface_number, protocol, endpoint_address, interval;
    uint16_t max_packet, total_length;
} NOVA_USB_BOOT_INTERFACE;

enum {
    NOVA_USB_DESC_OK = 0,
    NOVA_USB_DESC_ARGUMENT = 1,
    NOVA_USB_DESC_TRUNCATED = 2,
    NOVA_USB_DESC_MALFORMED = 3,
    NOVA_USB_DESC_UNSUPPORTED = 4,
    NOVA_USB_DESC_LIMIT = 5
};

static uint16_t nova_usb_desc_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

/* speed is the xHCI speed ID: full=1, low=2, high=3. SuperSpeed is outside R6.
 * Exactly eight bytes is an intentional first EP0 read: absent identity and
 * configuration fields are zero, and must be fetched with a full second read.
 * Other incomplete lengths are errors. Bytes after the first 18 are ignored.
 * Both entry points publish their output only after complete validation.
 */
static int nova_usb_device_descriptor(const uint8_t *bytes, size_t len, uint8_t speed,
                                      NOVA_USB_DEVICE *out) {
    NOVA_USB_DEVICE result = {0};
    uint8_t packet;
    if (!bytes || !out) return NOVA_USB_DESC_ARGUMENT;
    if (speed < 1 || speed > 4) return NOVA_USB_DESC_UNSUPPORTED; /* L25 : 4 = USB 3 */
    if (len < 8 || (len != 8 && len < 18)) return NOVA_USB_DESC_TRUNCATED;
    if (bytes[0] != 18 || bytes[1] != 1) return NOVA_USB_DESC_MALFORMED;
    /* HID class selection belongs to the interface, not bDeviceClass.
     * L24 : classe 0xEF/2/1 (appareil composite avec IAD) aussi acceptee. */
    if (bytes[4] == 0xEF) {
        if (bytes[5] != 2 || bytes[6] != 1) return NOVA_USB_DESC_UNSUPPORTED;
    } else {
        if (bytes[4] != 0) return NOVA_USB_DESC_UNSUPPORTED;
        if (bytes[5] || bytes[6]) return NOVA_USB_DESC_MALFORMED;
    }
    packet = bytes[7];
    if (speed == 4) {
        /* USB 3 : bMaxPacketSize0 est un exposant, 9 = 512 octets. */
        if (packet != 9) return NOVA_USB_DESC_MALFORMED;
        result.max_packet0 = 512;
    } else {
        if (packet != 8 && packet != 16 && packet != 32 && packet != 64)
            return NOVA_USB_DESC_MALFORMED;
        if ((speed == 2 && packet != 8) || (speed == 3 && packet != 64))
            return NOVA_USB_DESC_MALFORMED;
        result.max_packet0 = packet;
    }
    result.device_class = bytes[4];
    if (len >= 18) {
        if (!bytes[17]) return NOVA_USB_DESC_MALFORMED;
        result.vendor = nova_usb_desc_le16(bytes + 8);
        result.product = nova_usb_desc_le16(bytes + 10);
        result.configurations = bytes[17];
    }
    *out = result;
    return NOVA_USB_DESC_OK;
}

/* Only one interface/alternate/interrupt-IN endpoint and the basic HID
 * descriptor are supported. Unknown, bounded extension descriptors are skipped;
 * descriptors identifying composites, hubs, or a different speed are rejected.
 * The 64-byte endpoint limit is the driver's DMA/report bound, not a USB limit.
 * wTotalLength determines the descriptor stream; control-buffer padding is not
 * interpreted. The caller must pass actual received length, not buffer capacity.
 */
static __attribute__((unused)) int nova_usb_boot_configuration(const uint8_t *bytes, size_t len, uint8_t speed,
                                      NOVA_USB_BOOT_INTERFACE *out) {
    NOVA_USB_BOOT_INTERFACE result = {0};
    size_t cursor, total;
    unsigned interfaces = 0, hid = 0, endpoints = 0;
    if (!bytes || !out) return NOVA_USB_DESC_ARGUMENT;
    if (speed < 1 || speed > 3) return NOVA_USB_DESC_UNSUPPORTED;
    if (len < 9) return NOVA_USB_DESC_TRUNCATED;
    if (bytes[0] != 9 || bytes[1] != 2) return NOVA_USB_DESC_MALFORMED;
    total = nova_usb_desc_le16(bytes + 2);
    if (total < 9) return NOVA_USB_DESC_MALFORMED;
    if (total > 512) return NOVA_USB_DESC_LIMIT;
    if (len < total) return NOVA_USB_DESC_TRUNCATED;
    if (!bytes[4] || !bytes[5] || !(bytes[7] & 0x80u) ||
        (bytes[7] & 0x1fu) || bytes[8] > 250) return NOVA_USB_DESC_MALFORMED;
    if (bytes[4] != 1) return NOVA_USB_DESC_UNSUPPORTED;
    result.configuration_value = bytes[5];
    result.total_length = (uint16_t)total;
    cursor = 9;
    while (cursor < total) {
        const uint8_t *d;
        uint8_t size, type;
        if (total - cursor < 2) return NOVA_USB_DESC_MALFORMED;
        d = bytes + cursor;
        size = d[0];
        type = d[1];
        if (size < 2 || (size_t)size > total - cursor) return NOVA_USB_DESC_MALFORMED;
        if (type == 4) {
            if (size != 9) return NOVA_USB_DESC_MALFORMED;
            if (interfaces) return NOVA_USB_DESC_UNSUPPORTED;
            if (d[2] != 0 || !d[4]) return NOVA_USB_DESC_MALFORMED;
            if (d[3] != 0 || d[4] != 1 || d[5] != 3 || d[6] != 1 ||
                (d[7] != 1 && d[7] != 2)) return NOVA_USB_DESC_UNSUPPORTED;
            result.interface_number = d[2];
            result.protocol = d[7];
            interfaces = 1;
        } else if (type == 0x21) {
            if (!interfaces || hid || endpoints || size != 9 || d[5] != 1 ||
                d[6] != 0x22 || !nova_usb_desc_le16(d + 7))
                return NOVA_USB_DESC_MALFORMED;
            hid = 1;
        } else if (type == 5) {
            uint16_t packet_word, packet;
            if (!interfaces || !hid || endpoints || size != 7) return NOVA_USB_DESC_MALFORMED;
            if (!(d[2] & 0x0fu) || (d[2] & 0x70u) || (d[3] & 0xfcu))
                return NOVA_USB_DESC_MALFORMED;
            if (!(d[2] & 0x80u) || (d[3] & 3u) != 3) return NOVA_USB_DESC_UNSUPPORTED;
            packet_word = nova_usb_desc_le16(d + 4);
            packet = (uint16_t)(packet_word & 0x7ffu);
            if ((packet_word & 0xe000u) || (packet_word & 0x1800u) == 0x1800u ||
                (speed != 3 && (packet_word & 0x1800u))) return NOVA_USB_DESC_MALFORMED;
            if (packet_word & 0x1800u) return NOVA_USB_DESC_UNSUPPORTED;
            if (packet < (result.protocol == 1 ? 8u : 3u) ||
                (speed == 2 && packet > 8) || (speed == 1 && packet > 64) ||
                (speed == 3 && packet > 1024)) return NOVA_USB_DESC_MALFORMED;
            if (packet > 64) return NOVA_USB_DESC_LIMIT;
            if (!d[6] || (speed == 2 && d[6] < 10) || (speed == 3 && d[6] > 16))
                return NOVA_USB_DESC_MALFORMED;
            result.endpoint_address = d[2];
            result.interval = d[6];
            result.max_packet = packet;
            endpoints = 1;
        } else if (type == 1 || type == 2 || type == 3 || type == 6 || type == 7 || type == 8) {
            return NOVA_USB_DESC_MALFORMED;
        } else if (type == 11 || type == 0x22 || type == 0x23 || type == 0x29 ||
                   type == 0x2a || type == 0x30 || type == 0x31) {
            return NOVA_USB_DESC_UNSUPPORTED;
        }
        cursor += size;
    }
    if (interfaces != 1 || hid != 1 || endpoints != 1) return NOVA_USB_DESC_MALFORMED;
    *out = result;
    return NOVA_USB_DESC_OK;
}
/* L24 : configuration composite. Parcourt TOUTES les interfaces (reglage
 * alternatif 0) et retient jusqu'a deux fonctions HID d'amorcage : un clavier
 * (protocole 1) et une souris (protocole 2), chacune avec son premier point
 * d'acces interruption IN. Les autres interfaces (media, HID++, audio,
 * stockage...) sont ignorees sans erreur. Exemple : recepteur sans fil
 * clavier+souris, clavier avec touches multimedia. */
typedef struct {
    uint8_t interface_number, protocol, endpoint_address, interval;
    uint16_t max_packet;
} NOVA_USB_HID_FUNCTION;
/* L25 : stockage de masse Bulk-Only (classe 8, sous-classe 6 SCSI, protocole 0x50). */
typedef struct {
    uint8_t present, interface_number, ep_in, ep_out;
    uint16_t max_in, max_out;
} NOVA_USB_MSC_FUNCTION;
typedef struct {
    uint8_t configuration_value, count;
    uint16_t total_length;
    NOVA_USB_HID_FUNCTION f[2];
    NOVA_USB_MSC_FUNCTION msc;
} NOVA_USB_HID_CONFIGURATION;
static int nova_usb_hid_configuration(const uint8_t *bytes, size_t len, uint8_t speed,
                                      NOVA_USB_HID_CONFIGURATION *out) {
    NOVA_USB_HID_CONFIGURATION result;
    size_t cursor, total;
    int candidate = 0, have_endpoint = 0, msc_candidate = 0;
    uint8_t cur_if = 0, cur_proto = 0;
    unsigned i;
    if (!bytes || !out) return NOVA_USB_DESC_ARGUMENT;
    for (i = 0; i < sizeof(result); i++) ((uint8_t *)&result)[i] = 0;
    if (speed < 1 || speed > 4) return NOVA_USB_DESC_UNSUPPORTED;
    if (len < 9) return NOVA_USB_DESC_TRUNCATED;
    if (bytes[0] != 9 || bytes[1] != 2) return NOVA_USB_DESC_MALFORMED;
    total = nova_usb_desc_le16(bytes + 2);
    if (total < 9) return NOVA_USB_DESC_MALFORMED;
    if (total > 512) return NOVA_USB_DESC_LIMIT;
    if (len < total) return NOVA_USB_DESC_TRUNCATED;
    if (!bytes[4] || !bytes[5] || !(bytes[7] & 0x80u) || (bytes[7] & 0x1fu))
        return NOVA_USB_DESC_MALFORMED;
    result.configuration_value = bytes[5];
    result.total_length = (uint16_t)total;
    cursor = 9;
    while (cursor < total) {
        const uint8_t *d;
        uint8_t size, type;
        if (total - cursor < 2) return NOVA_USB_DESC_MALFORMED;
        d = bytes + cursor;
        size = d[0];
        type = d[1];
        if (size < 2 || (size_t)size > total - cursor) return NOVA_USB_DESC_MALFORMED;
        if (type == 4) {
            if (size < 9) return NOVA_USB_DESC_MALFORMED;
            cur_if = d[2];
            cur_proto = d[7];
            have_endpoint = 0;
            candidate = d[3] == 0 && d[5] == 3 && d[6] == 1 && (d[7] == 1 || d[7] == 2);
            msc_candidate = d[3] == 0 && d[5] == 8 && d[6] == 6 && d[7] == 0x50 && !result.msc.present;
            if (msc_candidate) {
                result.msc.interface_number = d[2];
                result.msc.ep_in = result.msc.ep_out = 0;
            }
            for (i = 0; candidate && i < result.count; i++)
                if (result.f[i].protocol == d[7] || result.f[i].interface_number == d[2])
                    candidate = 0; /* une seule fonction par type */
        } else if (type == 5) {
            uint16_t packet;
            if (size < 7) return NOVA_USB_DESC_MALFORMED;
            if (msc_candidate && (d[3] & 3u) == 2u && (d[2] & 0x0fu)) {
                packet = (uint16_t)(nova_usb_desc_le16(d + 4) & 0x7ffu);
                if (!packet || packet > 1024) return NOVA_USB_DESC_MALFORMED;
                if ((d[2] & 0x80u) && !result.msc.ep_in) {
                    result.msc.ep_in = d[2];
                    result.msc.max_in = packet;
                } else if (!(d[2] & 0x80u) && !result.msc.ep_out) {
                    result.msc.ep_out = d[2];
                    result.msc.max_out = packet;
                }
                if (result.msc.ep_in && result.msc.ep_out) {
                    result.msc.present = 1;
                    msc_candidate = 0;
                }
            }
            if (candidate && !have_endpoint && (d[2] & 0x80u) && (d[3] & 3u) == 3u &&
                (d[2] & 0x0fu) && result.count < 2) {
                have_endpoint = 1;
                packet = (uint16_t)(nova_usb_desc_le16(d + 4) & 0x7ffu);
                if (!packet || packet > 512) return NOVA_USB_DESC_MALFORMED;
                if (!d[6] || (speed >= 3 && d[6] > 16)) return NOVA_USB_DESC_MALFORMED;
                result.f[result.count].interface_number = cur_if;
                result.f[result.count].protocol = cur_proto;
                result.f[result.count].endpoint_address = d[2];
                result.f[result.count].interval = d[6];
                result.f[result.count].max_packet = packet;
                result.count++;
            }
        }
        cursor += size;
    }
    if (!result.count && !result.msc.present) return NOVA_USB_DESC_UNSUPPORTED;
    *out = result;
    return NOVA_USB_DESC_OK;
}
#endif
