# VIA

Optional support for the [VIA](https://www.caniusevia.com) configurator: the VIA app reads and
changes the keymap over USB, and the keyboard keeps it in flash. Code in `src/via`, with the
USB side in `src/smk/usb.c` under `VIA_ENABLE`.

## Turning it on

In the board's `meson.build`:

```meson
'options' : {
    ...
    'via' : '1',
},
```

That defines `VIA_ENABLE`, builds `src/via`, and reserves two flash sectors just below the
settings sector for the keymap (`VIA_STORE_ADDR`, `VIA_STORE_SIZE`; the application's code
limit moves down by the same amount). It needs a platform that keeps settings in program
flash (`'settings_store' : 'flash'`). Each layout of the board must also define

```c
#ifdef VIA_ENABLE
const uint8_t keymap_layer_count = sizeof(keymaps) / sizeof(keymaps[0]);
#endif
```

and the board needs a VIA definition (JSON) to load in the app, e.g.
`src/keyboards/leobog-hi75c-pro/via.json`. Boards without the option build exactly as before.

## USB

VIA talks to QMK's raw HID interface: usage page `0xFF60`, usage `0x61`, 32-byte input and
output reports and no report IDs. The SH68F90 has two interrupt IN endpoints, and sinowisp
expects the ISP feature report on interface 1, so a VIA build lays the interfaces out as:

| Interface | Without VIA | With VIA |
| --- | --- | --- |
| 0 | boot keyboard, EP1 IN (16 B) | VIA raw HID, EP1 IN (16 B) |
| 1 | system, consumer, ISP, console, NKRO with report IDs, EP2 IN (64 B) | the keyboard (report ID 3, boot subclass) plus the same reports, EP2 IN (64 B) |

- The host sends a VIA report with SET_REPORT(Output) on EP0, four 8-byte packets; the reply
  goes out on EP1 as two 16-byte packets.
- Interface 1 starts in report protocol, so keyboard reports carry report ID 3. A host that sets
  boot protocol on it (a BIOS) gets plain 8-byte keyboard reports and nothing else on EP2.
- NKRO still only turns on after the host sets report protocol on the keyboard's interface,
  as without VIA.

## Keymap

`VIA_LAYERS` layers (default 4) in XRAM; the compiled keymap fills the first ones and the rest
start transparent. `matrix.c` reads keycodes through `via_keymap_get()` instead of `keymaps[]`.
VIA's keymap buffer is kept as-is (layer, row, column, big-endian), so the buffer commands are
copies.

SMK keycodes are QMK's (VIA protocol 12 numbering), with one translation: SMK numbers the board
and layout keycodes from `SAFE_RANGE` (`QK_USER`), while VIA's *customKeycodes* are `QK_KB_0`
onwards, so `SAFE_RANGE + n` is shown to VIA as `QK_KB_n`. The definition's `customKeycodes`
must therefore list the board's keycodes, then the layout's, in enum order.

The keymap is saved after each key change, after a reset, and once at the end of a whole-buffer
write (VIA writes the buffer in order, so the part that reaches the end is the last). The record
has a header with the layer and matrix sizes and a checksum, written last; anything that does
not match is ignored and the compiled keymap is used.

## Supported commands

Protocol version (12), layer count, get/set keycode, get/set keymap buffer, keymap reset,
EEPROM reset, and the switch matrix state for VIA's key tester. Macros are reported as none.
Not supported: encoder mapping, layout options, bootloader jump.

Custom values (set, get, save) are what a definition's `menus` use, e.g. a lighting page. A
board that has some defines `VIA_CUSTOM_VALUES` in its `kbdef.h` and implements
`via_custom_value_command()` (see `via.h`) in every layout; without it VIA is told they are
unhandled. The Hi75C Pro's and the Y75's default
layouts answer their Lighting menu on channel 0.

SMK itself only implements `MO(n)` on the base layer, plain keys, modifiers, system/consumer
keys and the board's keycodes; other QMK keycodes VIA offers (layer toggles, mod-tap, ...) do
nothing.

## Tests

`tests/test_via.py` runs in the patched uCsim (see `tests/sim.py`) against a VIA build:

    SMK_FIRMWARE=build/leobog-hi75c-pro_default_smk.hex \
        python3 -m unittest discover -s tests -t tests -p test_via.py
