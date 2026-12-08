#ifndef NOVA_BMP_R7_H
#define NOVA_BMP_R7_H
#include <stdint.h>

/* BI_RGB 24-bit, BITMAPINFOHEADER (40 bytes), maximum 512 KiB file.
 * Successful views borrow the exact caller buffer: keep it alive and immutable.
 * There is no heap, firmware, host I/O, unaligned load, or byte-order assumption.
 * Visual coordinates start at the top left; RGB565 uses high-bit truncation.
 * Nonzero padding is legal and is never interpreted as a color.
 */
typedef struct {
    const uint8_t *bytes;
    uint32_t length, width, height, stride, offset;
    uint8_t top_down;
} NOVA_R7_BMP;
typedef enum {
    NOVA_R7_BMP_OK = 0, NOVA_R7_BMP_ARGUMENT, NOVA_R7_BMP_TRUNCATED,
    NOVA_R7_BMP_UNSUPPORTED, NOVA_R7_BMP_MALFORMED, NOVA_R7_BMP_LIMIT
} NOVA_R7_BMP_RESULT;
#define NOVA_R7_BMP_MAX_BYTES (512u*1024u)

/* These helpers are called only after a complete 54-byte header is present. */
static inline uint32_t nova_r7_bmp_le16(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}
static inline uint32_t nova_r7_bmp_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Failure never changes *view. A supplied length must describe accessible memory.
 * Strict policy: bfSize equals length, reserved fields zero, no palette, and
 * biSizeImage either zero (legal for BI_RGB) or exactly stride*height. Gaps before
 * pixels and trailing declared bytes are permitted; all image rows must fit.
 */
static inline NOVA_R7_BMP_RESULT nova_r7_bmp_open(
    NOVA_R7_BMP *view, const void *bytes, uint32_t length) {
    const uint8_t *p = (const uint8_t *)bytes;
    uint32_t declared, width, raw_height, offset, image_size;
    uint64_t height, stride, span, end;
    NOVA_R7_BMP next = {0};
    if (!view || !p) return NOVA_R7_BMP_ARGUMENT;
    if (length > NOVA_R7_BMP_MAX_BYTES) return NOVA_R7_BMP_LIMIT;
    if (length < 54u) return NOVA_R7_BMP_TRUNCATED;
    if (p[0] != (uint8_t)'B' || p[1] != (uint8_t)'M')
        return NOVA_R7_BMP_MALFORMED;
    declared = nova_r7_bmp_le32(p + 2);
    if (declared > length) return NOVA_R7_BMP_TRUNCATED;
    if (declared != length || nova_r7_bmp_le32(p + 6) != 0u)
        return NOVA_R7_BMP_MALFORMED;
    if (nova_r7_bmp_le32(p + 14) != 40u ||
        nova_r7_bmp_le16(p + 26) != 1u ||
        nova_r7_bmp_le16(p + 28) != 24u ||
        nova_r7_bmp_le32(p + 30) != 0u ||
        nova_r7_bmp_le32(p + 46) != 0u ||
        nova_r7_bmp_le32(p + 50) != 0u)
        return NOVA_R7_BMP_UNSUPPORTED;
    width = nova_r7_bmp_le32(p + 18);
    raw_height = nova_r7_bmp_le32(p + 22);
    if (width == 0u || (width & 0x80000000u) != 0u || raw_height == 0u)
        return NOVA_R7_BMP_MALFORMED;
    /* No signed conversion or negation: INT32_MIN is handled without UB. */
    next.top_down = (uint8_t)((raw_height & 0x80000000u) != 0u);
    height = next.top_down ? 0x100000000ULL - raw_height : raw_height;
    if (width > 512u || height > 320u) return NOVA_R7_BMP_LIMIT;
    stride = (((uint64_t)width * 3u) + 3u) & ~3ULL;
    span = stride * height;
    offset = nova_r7_bmp_le32(p + 10);
    end = (uint64_t)offset + span;
    if (offset < 54u || end > (uint64_t)declared)
        return NOVA_R7_BMP_MALFORMED;
    image_size = nova_r7_bmp_le32(p + 34);
    if (image_size != 0u && (uint64_t)image_size != span)
        return NOVA_R7_BMP_MALFORMED;
    next.bytes = p;
    next.length = length;
    next.width = width;
    next.height = (uint32_t)height;
    next.stride = (uint32_t)stride;
    next.offset = offset;
    *view = next;
    return NOVA_R7_BMP_OK;
}

/* Safe zero for absent/invalid metadata or coordinates. This can bound a view's
 * advertised range, but cannot validate a forged pointer or a freed allocation.
 */
static inline uint16_t nova_r7_bmp_pixel(
    const NOVA_R7_BMP *view, uint32_t x, uint32_t y) {
    uint64_t row, position, end, stride;
    const uint8_t *p;
    if (!view || !view->bytes || view->length > NOVA_R7_BMP_MAX_BYTES ||
        view->width == 0u || view->width > 512u ||
        view->height == 0u || view->height > 320u || view->top_down > 1u ||
        x >= view->width || y >= view->height || view->offset < 54u)
        return 0;
    stride = (((uint64_t)view->width * 3u) + 3u) & ~3ULL;
    end = (uint64_t)view->offset + stride * view->height;
    if ((uint64_t)view->stride != stride || end > view->length) return 0;
    row = view->top_down ? y : view->height - 1u - y;
    position = (uint64_t)view->offset + row * stride + (uint64_t)x * 3u;
    if (position + 3u > view->length) return 0;
    p = view->bytes + (uint32_t)position;
    return (uint16_t)(((uint32_t)(p[2] >> 3) << 11) |
                      ((uint32_t)(p[1] >> 2) << 5) | (uint32_t)(p[0] >> 3));
}
#endif
