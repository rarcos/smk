#include "via.h"
#include "layout.h"
#include "keycodes.h"
#include "usb.h"
#include "flash.h"
#include "settings.h"
#include "watchdog.h"
#include "debug.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// VIA protocol 12, the one QMK speaks since its keycodes were renumbered (0.19).
#define VIA_PROTOCOL_VERSION 0x000Cu

enum via_command {
    ID_GET_PROTOCOL_VERSION          = 0x01,
    ID_GET_KEYBOARD_VALUE            = 0x02,
    ID_SET_KEYBOARD_VALUE            = 0x03,
    ID_DYNAMIC_KEYMAP_GET_KEYCODE    = 0x04,
    ID_DYNAMIC_KEYMAP_SET_KEYCODE    = 0x05,
    ID_DYNAMIC_KEYMAP_RESET          = 0x06,
    ID_EEPROM_RESET                  = 0x0A,
    ID_DYNAMIC_KEYMAP_MACRO_COUNT    = 0x0C,
    ID_DYNAMIC_KEYMAP_MACRO_SIZE     = 0x0D,
    ID_DYNAMIC_KEYMAP_MACRO_GET      = 0x0E,
    ID_DYNAMIC_KEYMAP_MACRO_SET      = 0x0F,
    ID_DYNAMIC_KEYMAP_MACRO_RESET    = 0x10,
    ID_DYNAMIC_KEYMAP_LAYER_COUNT    = 0x11,
    ID_DYNAMIC_KEYMAP_GET_BUFFER     = 0x12,
    ID_DYNAMIC_KEYMAP_SET_BUFFER     = 0x13,
    ID_UNHANDLED                     = 0xFF,
};

enum via_keyboard_value {
    ID_UPTIME              = 0x01,
    ID_LAYOUT_OPTIONS      = 0x02,
    ID_SWITCH_MATRIX_STATE = 0x03,
    ID_FIRMWARE_VERSION    = 0x04,
};

// The keymap as VIA sees it: layer, row, column order, each keycode big-endian and in
// VIA's numbering (see to_via). Kept that way so the buffer commands are plain copies.
#define KEYMAP_KEYS  ((uint16_t)VIA_LAYERS * MATRIX_ROWS * MATRIX_COLS)
#define KEYMAP_BYTES (KEYMAP_KEYS * 2u)

// Flash record: a header, then the keymap bytes. The header goes in last, so a save
// cut short leaves no valid record and the compiled keymap is used.
#define STORE_MAGIC0  'V'
#define STORE_MAGIC1  'I'
#define STORE_VERSION 1u
#define STORE_HDR     8u
#define STORE_CHUNK   240u // flash_* take an 8-bit length

_Static_assert(STORE_HDR + KEYMAP_BYTES <= VIA_STORE_SIZE, "the VIA keymap does not fit the flash reserved for it");
_Static_assert((VIA_STORE_ADDR % FLASH_CFG_SIZE) == 0, "the VIA store must start on a flash sector boundary");
_Static_assert(MATRIX_ROWS <= 8, "the matrix tester reads one byte of rows per column");

__xdata uint8_t via_report[VIA_REPORT_SIZE];
volatile bool   via_pending;

static __xdata uint8_t via_keymap[KEYMAP_BYTES];
static __xdata uint8_t header[STORE_HDR];

static bool keymap_dirty;
static bool save_deferred; // the host is part way through writing the whole buffer

extern uint8_t matrix[MATRIX_COLS]; // matrix.c: one byte per column, a bit per row

static uint16_t to_via(uint16_t keycode)
{
    if (keycode >= SAFE_RANGE && keycode < SAFE_RANGE + (QK_KB_MAX - QK_KB + 1)) {
        return keycode - SAFE_RANGE + QK_KB;
    }
    return keycode;
}

static uint16_t from_via(uint16_t keycode)
{
    if (keycode >= QK_KB && keycode <= QK_KB_MAX) {
        return keycode - QK_KB + SAFE_RANGE;
    }
    return keycode;
}

static uint16_t key_index(uint8_t layer, uint8_t row, uint8_t col)
{
    return (((uint16_t)layer * MATRIX_ROWS + row) * MATRIX_COLS + col) * 2u;
}

static uint16_t get_raw(uint16_t i)
{
    return ((uint16_t)via_keymap[i] << 8) | via_keymap[i + 1];
}

static void set_raw(uint16_t i, uint16_t keycode)
{
    via_keymap[i]     = (uint8_t)(keycode >> 8);
    via_keymap[i + 1] = (uint8_t)keycode;
}

uint16_t via_keymap_get(uint8_t layer, uint8_t row, uint8_t col)
{
    if (layer >= VIA_LAYERS) {
        return KC_TRANSPARENT;
    }
    return from_via(get_raw(key_index(layer, row, col)));
}

static void load_defaults(void)
{
    for (uint8_t layer = 0; layer < VIA_LAYERS; layer++) {
        for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
            for (uint8_t col = 0; col < MATRIX_COLS; col++) {
                uint16_t keycode = (layer < keymap_layer_count) ? keymaps[layer][row][col] : KC_TRANSPARENT;
                set_raw(key_index(layer, row, col), to_via(keycode));
            }
        }
    }
}

static uint16_t keymap_sum(void)
{
    uint16_t sum = 0;
    for (uint16_t i = 0; i < KEYMAP_BYTES; i++) {
        sum += via_keymap[i];
    }
    return sum;
}

static void fill_header(uint16_t sum)
{
    header[0] = STORE_MAGIC0;
    header[1] = STORE_MAGIC1;
    header[2] = STORE_VERSION;
    header[3] = VIA_LAYERS;
    header[4] = MATRIX_ROWS;
    header[5] = MATRIX_COLS;
    header[6] = (uint8_t)sum;
    header[7] = (uint8_t)(sum >> 8);
}

static bool store_load(void)
{
    flash_read_into(FLASH_CODE, VIA_STORE_ADDR, header, STORE_HDR);
    if (header[0] != STORE_MAGIC0 || header[1] != STORE_MAGIC1 || header[2] != STORE_VERSION ||
        header[3] != VIA_LAYERS || header[4] != MATRIX_ROWS || header[5] != MATRIX_COLS) {
        return false;
    }
    const uint16_t sum = header[6] | ((uint16_t)header[7] << 8);

    for (uint16_t done = 0; done < KEYMAP_BYTES;) {
        uint16_t left = KEYMAP_BYTES - done;
        uint8_t  len  = (left > STORE_CHUNK) ? STORE_CHUNK : (uint8_t)left;
        flash_read_into(FLASH_CODE, VIA_STORE_ADDR + STORE_HDR + done, via_keymap + done, len);
        done += len;
    }
    return keymap_sum() == sum;
}

static bool store_matches(void)
{
    fill_header(keymap_sum());
    if (!flash_matches(FLASH_CODE, VIA_STORE_ADDR, header, STORE_HDR)) {
        return false;
    }
    for (uint16_t done = 0; done < KEYMAP_BYTES;) {
        uint16_t left = KEYMAP_BYTES - done;
        uint8_t  len  = (left > STORE_CHUNK) ? STORE_CHUNK : (uint8_t)left;
        if (!flash_matches(FLASH_CODE, VIA_STORE_ADDR + STORE_HDR + done, via_keymap + done, len)) {
            return false;
        }
        done += len;
    }
    return true;
}

static void store_save(void)
{
    keymap_dirty = false;
    if (store_matches()) { // also fills the header
        return;
    }
    dprintf("via: saving keymap\r\n");

    // the board's hook for flash writes: on this board the LED scan stops meanwhile
    settings_save_pre();
    for (uint16_t off = 0; off < STORE_HDR + KEYMAP_BYTES; off += FLASH_CFG_SIZE) {
        flash_erase(FLASH_CODE, VIA_STORE_ADDR + off);
        watchdog_kick();
    }
    for (uint16_t done = 0; done < KEYMAP_BYTES;) {
        uint16_t left = KEYMAP_BYTES - done;
        uint8_t  len  = (left > STORE_CHUNK) ? STORE_CHUNK : (uint8_t)left;
        flash_program_from(FLASH_CODE, VIA_STORE_ADDR + STORE_HDR + done, via_keymap + done, len);
        done += len;
        watchdog_kick();
    }
    flash_program_from(FLASH_CODE, VIA_STORE_ADDR, header, STORE_HDR);
    settings_save_post();
}

void via_init(void)
{
    via_pending   = false;
    keymap_dirty  = false;
    save_deferred = false;
    if (!store_load()) {
        dprintf("via: no saved keymap\r\n");
        load_defaults();
    }
}

void via_keymap_reset(void)
{
    load_defaults();
    keymap_dirty  = true;
    save_deferred = false;
}

static void get_keyboard_value(__xdata uint8_t *data)
{
    switch (data[1]) {
        case ID_UPTIME:
        case ID_LAYOUT_OPTIONS:
        case ID_FIRMWARE_VERSION:
            data[2] = 0;
            data[3] = 0;
            data[4] = 0;
            data[5] = 0;
            break;

        case ID_SWITCH_MATRIX_STATE: {
            // rows from data[2] on, each as a big-endian bitmap of its columns
            uint8_t i = 2;
            for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
                uint32_t bits = 0;
                for (uint8_t col = 0; col < MATRIX_COLS; col++) {
                    if (matrix[col] & (1u << row)) {
                        bits |= (uint32_t)1 << col;
                    }
                }
#if MATRIX_COLS > 16
                data[i++] = (uint8_t)(bits >> 16);
#endif
#if MATRIX_COLS > 8
                data[i++] = (uint8_t)(bits >> 8);
#endif
                data[i++] = (uint8_t)bits;
            }
            break;
        }

        default:
            data[0] = ID_UNHANDLED;
            break;
    }
}

static void handle(__xdata uint8_t *data)
{
    const uint8_t command = data[0];

    if (command != ID_DYNAMIC_KEYMAP_SET_BUFFER) {
        save_deferred = false;
    }

    switch (command) {
        case ID_GET_PROTOCOL_VERSION:
            data[1] = (uint8_t)(VIA_PROTOCOL_VERSION >> 8);
            data[2] = (uint8_t)VIA_PROTOCOL_VERSION;
            break;

        case ID_GET_KEYBOARD_VALUE:
            get_keyboard_value(data);
            break;

        case ID_SET_KEYBOARD_VALUE:
            if (data[1] != ID_LAYOUT_OPTIONS) { // no layout options: accept and ignore
                data[0] = ID_UNHANDLED;
            }
            break;

        case ID_DYNAMIC_KEYMAP_GET_KEYCODE:
            if (data[1] < VIA_LAYERS && data[2] < MATRIX_ROWS && data[3] < MATRIX_COLS) {
                uint16_t keycode = get_raw(key_index(data[1], data[2], data[3]));
                data[4]          = (uint8_t)(keycode >> 8);
                data[5]          = (uint8_t)keycode;
            } else {
                data[4] = 0;
                data[5] = 0;
            }
            break;

        case ID_DYNAMIC_KEYMAP_SET_KEYCODE:
            if (data[1] < VIA_LAYERS && data[2] < MATRIX_ROWS && data[3] < MATRIX_COLS) {
                set_raw(key_index(data[1], data[2], data[3]), ((uint16_t)data[4] << 8) | data[5]);
                keymap_dirty = true;
            }
            break;

        case VIA_CUSTOM_SET:
        case VIA_CUSTOM_GET:
        case VIA_CUSTOM_SAVE:
#ifdef VIA_CUSTOM_VALUES
            if (!via_custom_value_command(data)) {
                data[0] = ID_UNHANDLED;
            }
#else
            data[0] = ID_UNHANDLED;
#endif
            break;

        case ID_DYNAMIC_KEYMAP_RESET:
        case ID_EEPROM_RESET:
            via_keymap_reset();
            break;

        // no macros: VIA is told there are none
        case ID_DYNAMIC_KEYMAP_MACRO_COUNT:
            data[1] = 0;
            break;

        case ID_DYNAMIC_KEYMAP_MACRO_SIZE:
            data[1] = 0;
            data[2] = 0;
            break;

        case ID_DYNAMIC_KEYMAP_MACRO_GET:
        case ID_DYNAMIC_KEYMAP_MACRO_SET:
        case ID_DYNAMIC_KEYMAP_MACRO_RESET:
            break;

        case ID_DYNAMIC_KEYMAP_LAYER_COUNT:
            data[1] = VIA_LAYERS;
            break;

        case ID_DYNAMIC_KEYMAP_GET_BUFFER:
        case ID_DYNAMIC_KEYMAP_SET_BUFFER: {
            // data[1..2] offset (big-endian), data[3] size, data[4..] the bytes
            uint16_t offset = ((uint16_t)data[1] << 8) | data[2];
            uint8_t  size   = data[3];
            if (size > VIA_REPORT_SIZE - 4) {
                size = VIA_REPORT_SIZE - 4;
            }
            if (offset >= KEYMAP_BYTES) {
                size = 0;
            } else if (offset + size > KEYMAP_BYTES) {
                size = (uint8_t)(KEYMAP_BYTES - offset);
            }
            if (command == ID_DYNAMIC_KEYMAP_GET_BUFFER) {
                memcpy(data + 4, via_keymap + offset, size);
            } else if (size) {
                memcpy(via_keymap + offset, data + 4, size);
                keymap_dirty = true;
                // VIA writes the whole keymap in order: save once, after the last part
                save_deferred = (offset + size < KEYMAP_BYTES);
            }
            break;
        }

        default:
            data[0] = ID_UNHANDLED;
            break;
    }
}

void via_task(void)
{
    if (via_pending) {
        handle(via_report);
        usb_send_via(via_report);
        via_pending = false;
    }

    if (keymap_dirty && !save_deferred) {
        store_save();
    }
}
