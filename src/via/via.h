#pragma once

// VIA support (https://www.caniusevia.com): a raw HID interface the VIA app talks to,
// and a keymap held in RAM that it edits and that is kept in flash.
//
// Optional: a board turns it on with the 'via' option in its meson.build, which defines
// VIA_ENABLE and reserves VIA_STORE_SIZE bytes of flash at VIA_STORE_ADDR. The USB side
// (descriptors, the OUT data stage, sending replies) lives in usb.c under VIA_ENABLE;
// this module only sees whole 32-byte reports.
//
// SMK keycodes are QMK's, so they go to VIA as they are, except the board and layout
// keycodes: SMK numbers them from SAFE_RANGE (QK_USER), and VIA's "customKeycodes" are
// QK_KB_0 onwards, so SAFE_RANGE + n is shown to VIA as QK_KB_n.

#include "kbdef.h"
#include <stdint.h>
#include <stdbool.h>

#define VIA_REPORT_SIZE 32

#ifndef VIA_LAYERS
#    define VIA_LAYERS 4
#endif

// The board's compiled keymap has this many layers (its layout defines it); the
// layers past it start out transparent.
extern const uint8_t keymap_layer_count;

// Loads the keymap from flash, or the compiled one when flash holds none (or an
// unusable one). Call before the first matrix scan.
void via_init(void);

// The keycode at a position; KC_TRANSPARENT for a layer past VIA_LAYERS.
uint16_t via_keymap_get(uint8_t layer, uint8_t row, uint8_t col);

// Back to the compiled keymap, saved to flash on the next via_task().
void via_keymap_reset(void);

// Custom values, for the "menus" of a VIA definition (e.g. a lighting page). A board
// that has some defines VIA_CUSTOM_VALUES (kbdef.h) and implements this for every
// layout. data[0] is the command (VIA_CUSTOM_SET, VIA_CUSTOM_GET or VIA_CUSTOM_SAVE),
// data[1] the channel, data[2] the value id and data[3..] the value, which a get fills
// in. Returns false for what it does not know, and VIA is told so.
#define VIA_CUSTOM_SET  0x07
#define VIA_CUSTOM_GET  0x08
#define VIA_CUSTOM_SAVE 0x09
bool via_custom_value_command(__xdata uint8_t *data);

// Main loop: answers a report the host sent and saves the keymap when it changed.
void via_task(void);

// Shared with usb.c: the report being received from (and answered to) the host, and
// whether it is complete and waiting for via_task(). usb.c only writes the buffer
// while via_pending is false.
extern __xdata uint8_t via_report[VIA_REPORT_SIZE];
extern volatile bool   via_pending;
