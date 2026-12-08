#ifndef NOVA_READERS_R7_H
#define NOVA_READERS_R7_H
#include "nova_local_files.h"
#include "nova_bmp_r7.h"

/* Renderer-free readers over an immutable, caller-owned NOVARD1 RAM archive.
 * Catalog entries are full relative file paths, in stable archive TOC order.
 * kind 0: UTF8 TXT/MD/LOG; kind 1: BI_RGB24 BMP. Neither invents file content.
 * Every rejected request preserves the entire state. No heap, ports, firmware,
 * host filesystem, or network functions are reachable through this API.
 */
typedef struct {
    uint32_t kind;
    NOVA_RAMFS fs;
    uint32_t ids[64], total, selected, list_offset, opened, columns;
    NOVA_LOCAL_VIEW doc_view;
    uint32_t doc_anchor;
    NOVA_R7_BMP bmp;
    uint32_t zoom;
} NOVA_R7_READER;
_Static_assert(sizeof(NOVA_R7_READER) < 4096u, "Reader state exceeds 4 KiB");

static inline int nova_r7_reader_matches(const char *path, uint32_t kind) {
    size_t n;
    if (kind == 0u) return nova_local_text_extension(path);
    n = nova_ramfs_length(path);
    return n >= 4u && n < 96u && path[n - 4u] == '.' &&
           nova_ramfs_fold((uint8_t)path[n - 3u]) == 'b' &&
           nova_ramfs_fold((uint8_t)path[n - 2u]) == 'm' &&
           nova_ramfs_fold((uint8_t)path[n - 1u]) == 'p';
}

/* Verify the complete archive (including every CRC) before any state-changing
 * operation. Validation is bounded by RAMFS's 64 files / 2 MiB, never by I/O.
 */
static inline NOVA_LOCAL_RESULT nova_r7_reader_valid(const NOVA_R7_READER *s) {
    NOVA_RAMFS checked;
    uint32_t found = 0;
    if (!s || s->kind > 1u || s->columns < 16u || s->columns > 96u ||
        s->total > 64u || s->opened > 1u ||
        (s->zoom != 1u && s->zoom != 2u && s->zoom != 4u))
        return NOVA_LOCAL_CORRUPT;
    if ((!s->total && (s->selected != UINT32_MAX || s->list_offset || s->opened)) ||
        (s->total && (s->selected >= s->total || s->list_offset >= s->total ||
                     s->selected < s->list_offset || s->selected - s->list_offset >= 6u)) ||
        s->list_offset % 6u != 0u)
        return NOVA_LOCAL_CORRUPT;
    if (!nova_ramfs_mount(&checked, s->fs.bytes, s->fs.size) ||
        checked.count != s->fs.count) return NOVA_LOCAL_CORRUPT;
    for (uint32_t i = 0; i < checked.count; i++) {
        NOVA_RAMFS_ENTRY entry;
        if (!nova_ramfs_entry(&checked, i, &entry)) return NOVA_LOCAL_CORRUPT;
        if (nova_r7_reader_matches(entry.path, s->kind)) {
            if (found >= s->total || s->ids[found] != i) return NOVA_LOCAL_CORRUPT;
            found++;
        }
    }
    if (found != s->total) return NOVA_LOCAL_CORRUPT;
    return NOVA_LOCAL_OK;
}

static inline int nova_r7_reader_init(NOVA_R7_READER *s,const NOVA_RAMFS *fs,uint32_t kind,uint32_t columns) {
    NOVA_RAMFS checked;
    uint32_t ids[64], total = 0;
    if (!s || !fs || kind > 1u || columns < 16u || columns > 96u) return 0;
    if (!nova_ramfs_mount(&checked, fs->bytes, fs->size) || checked.count != fs->count)
        return 0;
    for (uint32_t i = 0; i < checked.count; i++) {
        NOVA_RAMFS_ENTRY entry;
        if (!nova_ramfs_entry(&checked, i, &entry)) return 0;
        if (nova_r7_reader_matches(entry.path, kind)) ids[total++] = i;
    }
    nova_local_zero(s, sizeof(*s));
    s->kind = kind;
    s->fs = checked;
    for (uint32_t i = 0; i < total; i++) s->ids[i] = ids[i];
    s->total = total;
    s->selected = total ? 0u : UINT32_MAX;
    s->columns = columns;
    s->zoom = 1u;
    return 1;
}

static inline NOVA_LOCAL_RESULT nova_r7_reader_select(NOVA_R7_READER *s,uint32_t index) {
    NOVA_LOCAL_RESULT valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (s->opened) return NOVA_LOCAL_FORMAT;
    if (index >= s->total) return NOVA_LOCAL_NOTFOUND;
    s->selected = index;
    s->list_offset = (index / 6u) * 6u;
    return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_r7_reader_open(NOVA_R7_READER *s) {
    NOVA_LOCAL_RESULT valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (s->opened) return NOVA_LOCAL_FORMAT;
    if (!s->total) return NOVA_LOCAL_NOTFOUND;
    if (s->kind == 0u) {
        NOVA_LOCAL_VIEW next;
        uint32_t anchor = 0;
        NOVA_LOCAL_RESULT result = nova_local_text(&s->fs, s->ids[s->selected],
            s->columns, 0, 0, 0, &next, &anchor);
        if (result != NOVA_LOCAL_OK) return result;
        nova_local_copy(&s->doc_view, &next, sizeof(next));
        s->doc_anchor = anchor;
    } else {
        NOVA_RAMFS_ENTRY entry;
        NOVA_R7_BMP next;
        size_t got = 0;
        if (!nova_ramfs_entry(&s->fs, s->ids[s->selected], &entry) ||
            !nova_ramfs_read(&s->fs, &entry, 0, 0, 0, &got)) return NOVA_LOCAL_CORRUPT;
        if (nova_r7_bmp_open(&next, s->fs.bytes + entry.offset, entry.size) != NOVA_R7_BMP_OK)
            return NOVA_LOCAL_FORMAT;
        s->bmp = next;
    }
    s->opened = 1u;
    s->zoom = 1u;
    return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_r7_reader_back(NOVA_R7_READER *s) {
    NOVA_LOCAL_RESULT valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (!s->opened) return NOVA_LOCAL_OK;
    s->opened = 0u;
    s->zoom = 1u;
    s->doc_anchor = 0u;
    nova_local_zero(&s->doc_view, sizeof(s->doc_view));
    nova_local_zero(&s->bmp, sizeof(s->bmp));
    return NOVA_LOCAL_OK;
}

/* Direction is exactly +1 or -1. List and text pages contain at most 6 rows.
 * Reflow can leave a text offset between page boundaries; previous clamps to 0.
 */
static inline NOVA_LOCAL_RESULT nova_r7_reader_page(NOVA_R7_READER *s,int direction) {
    NOVA_LOCAL_RESULT valid;
    uint32_t offset, total, next;
    if (direction != -1 && direction != 1) return NOVA_LOCAL_BOUNDS;
    valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (s->opened && s->kind == 1u) return NOVA_LOCAL_FORMAT;
    offset = s->opened ? s->doc_view.offset : s->list_offset;
    total = s->opened ? s->doc_view.total : s->total;
    if (direction > 0) {
        if ((uint64_t)offset + 6u >= total) return NOVA_LOCAL_BOUNDS;
        next = offset + 6u;
    } else {
        if (!offset) return NOVA_LOCAL_BOUNDS;
        next = offset >= 6u ? offset - 6u : 0u;
    }
    if (s->opened) {
        NOVA_LOCAL_VIEW view;
        uint32_t anchor = 0;
        NOVA_LOCAL_RESULT result = nova_local_text(&s->fs, s->ids[s->selected],
            s->columns, next, 0, 0, &view, &anchor);
        if (result != NOVA_LOCAL_OK) return result;
        nova_local_copy(&s->doc_view, &view, sizeof(view));
        s->doc_anchor = anchor;
    } else {
        s->list_offset = next;
        s->selected = next;
    }
    return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_r7_reader_zoom(NOVA_R7_READER *s,int direction) {
    NOVA_LOCAL_RESULT valid;
    if (direction != -1 && direction != 1) return NOVA_LOCAL_BOUNDS;
    valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (!s->opened || s->kind != 1u) return NOVA_LOCAL_FORMAT;
    if ((direction > 0 && s->zoom == 4u) || (direction < 0 && s->zoom == 1u))
        return NOVA_LOCAL_BOUNDS;
    s->zoom = direction > 0 ? s->zoom * 2u : s->zoom / 2u;
    return NOVA_LOCAL_OK;
}

static inline NOVA_LOCAL_RESULT nova_r7_reader_set_columns(NOVA_R7_READER *s,uint32_t columns) {
    NOVA_LOCAL_RESULT valid;
    if (columns < 16u || columns > 96u) return NOVA_LOCAL_BOUNDS;
    valid = nova_r7_reader_valid(s);
    if (valid != NOVA_LOCAL_OK) return valid;
    if (columns == s->columns) return NOVA_LOCAL_OK;
    if (s->opened && s->kind == 0u) {
        NOVA_LOCAL_VIEW view;
        uint32_t anchor = 0;
        NOVA_LOCAL_RESULT result = nova_local_text(&s->fs, s->ids[s->selected],
            columns, 0, 1, s->doc_anchor, &view, &anchor);
        if (result != NOVA_LOCAL_OK) return result;
        nova_local_copy(&s->doc_view, &view, sizeof(view));
        s->doc_anchor = anchor;
    }
    s->columns = columns;
    return NOVA_LOCAL_OK;
}

/* Nearest-neighbor 1x/2x/4x source sampling; UI performs fitting/cropping.
 * Does not rescan archive CRC per pixel: the source is owned immutably by caller.
 */
static inline uint16_t nova_r7_reader_pixel(const NOVA_R7_READER *s,uint32_t x,uint32_t y) {
    if (!s || s->kind != 1u || s->opened != 1u ||
        (s->zoom != 1u && s->zoom != 2u && s->zoom != 4u)) return 0;
    return nova_r7_bmp_pixel(&s->bmp, x / s->zoom, y / s->zoom);
}
#endif
