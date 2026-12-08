#ifndef NOVA_HID_H
#define NOVA_HID_H
/* USB HID Boot report parser, independent of the transport backend.
 * R6 native enumeration/transfers live in nova_xhci.h; the actual USB-only
 * path is verified with QEMU 1b36:000d, not with a physical USB controller.
 * This parser itself performs no controller, MMIO or port access.
 * USB-IF HID 1.11 Appendix B/C; HID Usage Tables 1.7 Keyboard page 0x07.
 * The caller must already know the Boot report format; arbitrary HID Report
 * descriptors and report IDs are not supported. CapsLock and dead keys are
 * not supported; FR AltGr provides a bounded ASCII subset only.
 * All validation precedes state changes and callbacks. An invalid report leaves
 * the previous state intact, including rollover; init is the explicit reset.
 * State and callbacks are synchronous, single-owner; do not mutate/reset state
 * from a callback. Recursive report calls are rejected while emitting.
 */
#include <stddef.h>
#include <stdint.h>

#define NOVA_HID_KEYBOARD_MAGIC UINT32_C(0x4B484431)
#define NOVA_HID_MOUSE_MAGIC UINT32_C(0x4D484431)

typedef enum {
    NOVA_HID_OK = 0, NOVA_HID_ARGUMENT = 1, NOVA_HID_SIZE = 2,
    NOVA_HID_ROLLOVER = 3, NOVA_HID_STATE = 4, NOVA_HID_MALFORMED = 5
} NOVA_HID_STATUS;
typedef enum { NOVA_HID_FR_AZERTY = 0, NOVA_HID_US_QWERTY = 1 } NOVA_HID_LAYOUT;
typedef enum { NOVA_HID_KEY = 1, NOVA_HID_POINTER = 2 } NOVA_HID_EVENT_TYPE;
/* Transport is a separate domain from the journal's keyboard/mouse ORIGIN. */
typedef enum { NOVA_HID_TRANSPORT_USB_HID = 1 } NOVA_HID_TRANSPORT;
typedef struct {
    uint32_t type, transport;
    uint16_t usage;
    uint8_t modifiers, down;
    uint32_t codepoint;
    int16_t dx, dy;
    uint8_t buttons, reserved[3];
} NOVA_HID_EVENT;
typedef void (*NOVA_HID_EMIT)(void *context, const NOVA_HID_EVENT *event);
typedef struct {
    uint32_t magic;
    uint8_t layout, modifiers, keys[6], busy, reserved[3];
} NOVA_HID_KEYBOARD;
typedef struct {
    uint32_t magic;
    uint8_t buttons, busy, reserved[6];
} NOVA_HID_MOUSE;

static inline NOVA_HID_STATUS nova_hid_keyboard_init(NOVA_HID_KEYBOARD *state, NOVA_HID_LAYOUT layout) {
    size_t i;
    uint8_t *bytes = (uint8_t *)state;
    if (!state || (layout != NOVA_HID_FR_AZERTY && layout != NOVA_HID_US_QWERTY)) return NOVA_HID_ARGUMENT;
    for (i = 0; i < sizeof(*state); i++) bytes[i] = 0;
    state->magic = NOVA_HID_KEYBOARD_MAGIC;
    state->layout = (uint8_t)layout;
    return NOVA_HID_OK;
}

static inline NOVA_HID_STATUS nova_hid_mouse_init(NOVA_HID_MOUSE *state) {
    size_t i;
    uint8_t *bytes = (uint8_t *)state;
    if (!state) return NOVA_HID_ARGUMENT;
    for (i = 0; i < sizeof(*state); i++) bytes[i] = 0;
    state->magic = NOVA_HID_MOUSE_MAGIC;
    return NOVA_HID_OK;
}

static inline NOVA_HID_STATUS nova_hid_keys_valid(const uint8_t keys[6]) {
    size_t i, j;
    for (i = 0; i < 6; i++) {
        if (keys[i] >= 1 && keys[i] <= 3) return NOVA_HID_ROLLOVER;
        if (keys[i] >= 0xE0 && keys[i] <= 0xE7) return NOVA_HID_MALFORMED;
        if (keys[i]) for (j = 0; j < i; j++) if (keys[j] == keys[i]) return NOVA_HID_MALFORMED;
    }
    return NOVA_HID_OK;
}

static inline int nova_hid_contains(const uint8_t keys[6], uint8_t usage) {
    size_t i;
    for (i = 0; i < 6; i++) if (keys[i] == usage) return 1;
    return 0;
}

/* Bounded convenience text: letters, number row, FR punctuation and controls.
 * Raw usage is always retained. Unmapped/shortcut combinations produce zero.
 * Host lock LEDs and complete language input methods are deliberately absent.
 */
static inline uint32_t nova_hid_codepoint(uint8_t layout, uint8_t usage, uint8_t modifiers) {
    static const char qwerty[] = "abcdefghijklmnopqrstuvwxyz";
    static const char azerty[] = "qbcdefghijkl,noparstuvzxyw";
    static const char digits[] = "1234567890";
    static const char us_shift[] = "!@#$%^&*()";
    static const char fr_altgr_numbers[] = "~#{[|`\\^@";
    static const uint32_t fr_numbers[10] = {'&', 0xE9, '"', '\'', '(', '-', 0xE8, '_', 0xE7, 0xE0};
    uint32_t value = 0;
    int shift = (modifiers & 0x22) != 0;
    if (layout > NOVA_HID_US_QWERTY) return 0;
    /* Right Alt alone selects standard FR third-level ASCII symbols. Treat
     * Ctrl/GUI/left Alt and shifted AltGr as shortcuts, not text input. */
    if (layout == NOVA_HID_FR_AZERTY && modifiers == 0x40) {
        if (usage >= 31 && usage <= 39) return (uint8_t)fr_altgr_numbers[usage - 31];
        if (usage == 45) return ']';
        if (usage == 46) return '}';
        return 0;
    }
    if (modifiers & 0xDD) return 0;
    if (usage >= 4 && usage <= 29) {
        value = (uint8_t)(layout == NOVA_HID_FR_AZERTY ? azerty[usage - 4] : qwerty[usage - 4]);
        if (layout == NOVA_HID_FR_AZERTY && usage == 16) return shift ? '?' : ',';
        if (shift && value >= 'a' && value <= 'z') value -= 'a' - 'A';
        return value;
    }
    if (usage >= 30 && usage <= 39) {
        if (layout == NOVA_HID_FR_AZERTY) return shift ? (uint8_t)digits[usage - 30] : fr_numbers[usage - 30];
        return (uint8_t)(shift ? us_shift[usage - 30] : digits[usage - 30]);
    }
    if (layout == NOVA_HID_FR_AZERTY && usage == 51) return shift ? 'M' : 'm';
    if (layout == NOVA_HID_FR_AZERTY) {
        switch (usage) {
            case 45: return shift ? 0 : ')';
            case 46: return shift ? '+' : '=';
            case 52: return shift ? '%' : 0;
            case 54: return shift ? '.' : ';';
            case 55: return shift ? '/' : ':';
            case 56: return shift ? 0 : '!';
            default: break;
        }
    }
    if (usage == 40) return '\n';
    if (usage == 42) return '\b';
    if (usage == 43) return '\t';
    if (usage == 44) return ' ';
    return 0;
}

static inline NOVA_HID_EVENT nova_hid_key_event(uint8_t usage, uint8_t modifiers, uint8_t down, uint8_t layout) {
    NOVA_HID_EVENT event = {0};
    event.type = NOVA_HID_KEY;
    event.transport = NOVA_HID_TRANSPORT_USB_HID;
    event.usage = usage;
    event.modifiers = modifiers;
    event.down = down;
    if (down) event.codepoint = nova_hid_codepoint(layout, usage, modifiers);
    return event;
}

/* Keyboard report is exactly 8 bytes. Byte 1 is OEM-reserved and ignored.
 * Callbacks: old-key releases, modifier edges E0..E7, then new-key presses.
 * Every event carries the CURRENT report modifier snapshot. Held keys and
 * permutations of the six-key array never generate artificial repeats.
 * At most 20 events per call; an event pointer is valid only in its callback.
 */
static inline NOVA_HID_STATUS nova_hid_keyboard_report(NOVA_HID_KEYBOARD *state,
        const uint8_t *report, size_t length, NOVA_HID_EMIT emit, void *context) {
    NOVA_HID_EVENT events[20];
    uint8_t keys[6], modifiers;
    NOVA_HID_STATUS status;
    size_t i, count = 0;
    if (!state || !report || !emit) return NOVA_HID_ARGUMENT;
    if (length != 8) return NOVA_HID_SIZE;
    if (state->magic != NOVA_HID_KEYBOARD_MAGIC || state->layout > NOVA_HID_US_QWERTY || state->busy) return NOVA_HID_STATE;
    for (i = 0; i < 3; i++) if (state->reserved[i]) return NOVA_HID_STATE;
    if (nova_hid_keys_valid(state->keys) != NOVA_HID_OK) return NOVA_HID_STATE;
    modifiers = report[0];
    for (i = 0; i < 6; i++) keys[i] = report[i + 2];
    status = nova_hid_keys_valid(keys);
    if (status != NOVA_HID_OK) return status;
    for (i = 0; i < 6; i++) if (state->keys[i] && !nova_hid_contains(keys, state->keys[i]))
        events[count++] = nova_hid_key_event(state->keys[i], modifiers, 0, state->layout);
    for (i = 0; i < 8; i++) if ((state->modifiers ^ modifiers) & (1u << i))
        events[count++] = nova_hid_key_event((uint8_t)(0xE0 + i), modifiers, (uint8_t)((modifiers >> i) & 1u), state->layout);
    for (i = 0; i < 6; i++) if (keys[i] && !nova_hid_contains(state->keys, keys[i]))
        events[count++] = nova_hid_key_event(keys[i], modifiers, 1, state->layout);
    state->modifiers = modifiers;
    for (i = 0; i < 6; i++) state->keys[i] = keys[i];
    state->busy = 1;
    for (i = 0; i < count; i++) emit(context, events + i);
    state->busy = 0;
    return NOVA_HID_OK;
}

/* Mouse: mandatory Boot prefix is 3 bytes, optional byte 4 is ignored OEM data
 * and is NEVER interpreted as a wheel. Only standard buttons 1..3 are kept.
 * Signed 8-bit displacement conversion also handles raw 0x80 as -128, without
 * implementation-defined unsigned-to-signed casts (descriptor min is -127).
 * Each relative movement is an event, even if its bytes repeat. A stationary
 * report emits only when buttons change; pointer down/modifiers/usage are zero.
 */
static inline NOVA_HID_STATUS nova_hid_mouse_report(NOVA_HID_MOUSE *state,
        const uint8_t *report, size_t length, NOVA_HID_EMIT emit, void *context) {
    NOVA_HID_EVENT event = {0};
    uint8_t buttons;
    int16_t dx, dy;
    size_t i;
    if (!state || !report || !emit) return NOVA_HID_ARGUMENT;
    if (length != 3 && length != 4) return NOVA_HID_SIZE;
    if (state->magic != NOVA_HID_MOUSE_MAGIC || state->busy || state->buttons > 7) return NOVA_HID_STATE;
    for (i = 0; i < 6; i++) if (state->reserved[i]) return NOVA_HID_STATE;
    buttons = report[0] & 7u;
    dx = report[1] < 128 ? (int16_t)report[1] : (int16_t)((int)report[1] - 256);
    dy = report[2] < 128 ? (int16_t)report[2] : (int16_t)((int)report[2] - 256);
    if (!dx && !dy && buttons == state->buttons) return NOVA_HID_OK;
    event.type = NOVA_HID_POINTER;
    event.transport = NOVA_HID_TRANSPORT_USB_HID;
    event.dx = dx;
    event.dy = dy;
    event.buttons = buttons;
    state->buttons = buttons;
    state->busy = 1;
    emit(context, &event);
    state->busy = 0;
    return NOVA_HID_OK;
}
#endif
