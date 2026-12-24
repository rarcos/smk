#include "kbdef.h"
#include "layout.h"
#include "user_layout.h"
#include "report.h"
#include "ledtest.h"
#include <stdint.h>

// clang-format off

// Matrix positions from the stock firmware's keymap tables (0xB400: 4 bytes a key, 24 a
// column). K<col>_<row>; the knob's push switch is K15_0.
#define LAYOUT_75( \
    K00_0,        K02_0, K03_0, K04_0, K05_0, K06_0, K07_0, K08_0, K09_0, K10_0, K11_0, K12_0, K13_0, K14_0, K15_0, \
    K00_1, K01_1, K02_1, K03_1, K04_1, K05_1, K06_1, K07_1, K08_1, K09_1, K10_1, K11_1, K12_1, K13_1,        K15_1, \
    K00_2, K01_2, K02_2, K03_2, K04_2, K05_2, K06_2, K07_2, K08_2, K09_2, K10_2, K11_2, K12_2, K13_2,        K15_2, \
    K00_3, K01_3, K02_3, K03_3, K04_3, K05_3, K06_3, K07_3, K08_3, K09_3, K10_3, K11_3,        K13_3,        K15_3, \
    K00_4, K01_4, K02_4, K03_4, K04_4, K05_4, K06_4, K07_4, K08_4, K09_4, K10_4,               K13_4, K14_4, K15_4, \
    K00_5, K01_5, K02_5,               K05_5,               K08_5, K09_5, K10_5,               K13_5, K14_5, K15_5  \
) { \
    { K00_0, KC_NO, K02_0, K03_0, K04_0, K05_0, K06_0, K07_0, K08_0, K09_0, K10_0, K11_0, K12_0, K13_0, K14_0, K15_0 }, \
    { K00_1, K01_1, K02_1, K03_1, K04_1, K05_1, K06_1, K07_1, K08_1, K09_1, K10_1, K11_1, K12_1, K13_1, KC_NO, K15_1 }, \
    { K00_2, K01_2, K02_2, K03_2, K04_2, K05_2, K06_2, K07_2, K08_2, K09_2, K10_2, K11_2, K12_2, K13_2, KC_NO, K15_2 }, \
    { K00_3, K01_3, K02_3, K03_3, K04_3, K05_3, K06_3, K07_3, K08_3, K09_3, K10_3, K11_3, KC_NO, K13_3, KC_NO, K15_3 }, \
    { K00_4, K01_4, K02_4, K03_4, K04_4, K05_4, K06_4, K07_4, K08_4, K09_4, K10_4, KC_NO, KC_NO, K13_4, K14_4, K15_4 }, \
    { K00_5, K01_5, K02_5, KC_NO, KC_NO, K05_5, KC_NO, KC_NO, K08_5, K09_5, K10_5, KC_NO, KC_NO, K13_5, K14_5, K15_5 }  \
}

#define _BL 0
#define _FL 1

#define FN MO(_FL)

enum ledtest_keycodes {
    LT_OFF = KB_SAFE_RANGE,
    LT_CH0,
    LT_CH1,
    LT_CH2,
    LT_WHT,
    LT_REACT,
    LT_C16,
    LT_SLOT,
    LT_C17,
    LT_ROW,
    LT_COLS,
    LT_PREV,
    LT_NEXT,
};

const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /* Keymap _BL: Windows base layer (Win/Mac switch on Win)
     * ,-------------------------------------------------------------------.
     * |Esc|  |F1 |F2 |F3 |F4 |F5 |F6 |F7 |F8 |F9 |F10|F11|F12|Del |  |Knob|
     * |-------------------------------------------------------------------|
     * | ` | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 0 | - | = |Backsp   |Home|
     * |-------------------------------------------------------------------|
     * |Tab  | Q | W | E | R | T | Y | U | I | O | P | [ | ] |  \     |PgUp|
     * |-------------------------------------------------------------------|
     * |Caps  | A | S | D | F | G | H | J | K | L | ; | ' |  Enter    |PgDn|
     * |-------------------------------------------------------------------|
     * |Shift   | Z | X | C | V | B | N | M | , | . | / |Shift | Up  |End |
     * |-------------------------------------------------------------------|
     * |Ctrl|Win |Alt |        Space         |Alt|Fn |Ctl|   |Lft|Dwn|Rght|
     * `-------------------------------------------------------------------'
     */
    [_BL] = LAYOUT_75(
        KC_ESC,           KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_DEL,  KC_MUTE,
        KC_GRV,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,  KC_BSPC,          KC_HOME,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC, KC_BSLS,          KC_PGUP,
        KC_CAPS, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,          KC_ENT,           KC_PGDN,
        KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,                   KC_RSFT, KC_UP,   KC_END,
        KC_LCTL, KC_LGUI, KC_LALT,                   KC_SPC,                    KC_RALT, FN,      KC_RCTL,                   KC_LEFT, KC_DOWN, KC_RGHT
    ),

    /* Keymap _FL: Function Layer (hold Fn): the stock Fn layer's media keys, and the LED test:
     * Fn+1/2/3 = colour 0/1/2 only, Fn+4 = white, Fn+5 = light pressed keys, Fn+6 = the
     * LED-only column P4.6, Fn+8 = the LED-only column P7.4, Fn+7 = keyless slots one at a
     * time (Fn+Left/Right step), Fn+9 = one row at a time, Fn+- = one column at a time
     * (both stepped with Fn+Left/Right, from row/column 0), Fn+0 = off. The Win/Mac switch
     * is ignored here.
     */
    [_FL] = LAYOUT_75(
        _______,          KC_MYCM, KC_WHOM, KC_MAIL, KC_CALC, KC_MSEL, KC_MSTP, KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_VOLD, KC_VOLU, KC_INS,  _______,
        _______, LT_CH0,  LT_CH1,  LT_CH2,  LT_WHT,  LT_REACT,LT_C16,  LT_SLOT, LT_C17,  LT_ROW,  LT_OFF,  LT_COLS, _______, _______,          _______,
        _______, _______, _______, _______, _______, _______, _______, KC_PSCR, KC_SCRL, KC_PAUS, _______, _______, _______, _______,          _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,          _______,          _______,
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,                   _______, _______, _______,
        _______, _______, _______,                   _______,                   _______, _______, _______,                   LT_PREV, _______, LT_NEXT
    ),
};

// clang-format on

#ifdef VIA_ENABLE
const uint8_t keymap_layer_count = sizeof(keymaps) / sizeof(keymaps[0]);
#endif

bool layout_process_record(uint16_t keycode, bool key_pressed)
{
    if (keycode < LT_OFF || keycode > LT_NEXT) {
        return true;
    }
    if (key_pressed) {
        if (keycode == LT_NEXT) {
            ledtest_slot_step(1);
        } else if (keycode == LT_PREV) {
            ledtest_slot_step(-1);
        } else {
            ledtest_set_mode((uint8_t)(keycode - LT_OFF));
        }
    }
    return false;
}

uint8_t layout_os_base_layer(bool is_mac)
{
    (void)is_mac;
    return _BL;
}
