#ifndef NOVA_VIRTUAL_KEYBOARD_H
#define NOVA_VIRTUAL_KEYBOARD_H

/* Reusable ASCII keyboard model. UI and target field are supplied by caller.
 * No key or text is emitted to diagnostics or any external interface. */
typedef struct { unsigned shifted; } NOVA_VIRTUAL_KEYBOARD;
enum { NOVA_VKEY_TEXT_COUNT = 43, NOVA_VKEY_SHIFT = 43,
       NOVA_VKEY_SPACE = 44, NOVA_VKEY_BACKSPACE = 45,
       NOVA_VKEY_CLEAR = 46, NOVA_VKEY_CLOSE = 47, NOVA_VKEY_COUNT = 48 };
enum { NOVA_VKEY_NONE = 0, NOVA_VKEY_CHANGED = 1, NOVA_VKEY_DONE = 2 };
static const char nova_vkey_lower[] = "1234567890./" "azertyuiop:-" "qsdfghjklm_?" "wxcvbn=";
static const char nova_vkey_upper[] = "@#%4567890./" "AZERTYUIOP:+" "QSDFGHJKLM&?" "WXCVBN=";

static char nova_vkey_character(const NOVA_VIRTUAL_KEYBOARD *keyboard, unsigned index) {
    if (!keyboard || index >= NOVA_VKEY_TEXT_COUNT) return 0;
    return keyboard->shifted ? nova_vkey_upper[index] : nova_vkey_lower[index];
}

static int nova_vkey_apply(NOVA_VIRTUAL_KEYBOARD *keyboard, char *text, int *length,
                           int capacity, unsigned index) {
    if (!keyboard || !text || !length || capacity < 1 || *length < 0 ||
        *length >= capacity || index >= NOVA_VKEY_COUNT) return NOVA_VKEY_NONE;
    if (index == NOVA_VKEY_SHIFT) { keyboard->shifted = !keyboard->shifted; return NOVA_VKEY_CHANGED; }
    if (index == NOVA_VKEY_CLOSE) return NOVA_VKEY_DONE;
    if (index == NOVA_VKEY_CLEAR) { *length = 0; text[0] = 0; return NOVA_VKEY_CHANGED; }
    if (index == NOVA_VKEY_BACKSPACE) {
        if (*length) text[--*length] = 0;
        return NOVA_VKEY_CHANGED;
    }
    if (*length >= capacity - 1) return NOVA_VKEY_NONE;
    char ch = index == NOVA_VKEY_SPACE ? ' ' : nova_vkey_character(keyboard, index);
    if (!ch) return NOVA_VKEY_NONE;
    text[(*length)++] = ch; text[*length] = 0;
    return NOVA_VKEY_CHANGED;
}
#endif
