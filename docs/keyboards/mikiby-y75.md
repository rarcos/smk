# Mikiby Y75

## Specs

- MCU: BYK916 ([SH68F90A](../platforms/sh68f90.md)), stock ISP bootloader MD5 `3e0ebd0c440af5236d7ff8872343f85d`
- USB: `258a:010c` (wired); the 2.4G dongle enumerates as `3554:fa09`
- Backlight: per-key RGB, multiplexed over the 16 key columns
- Knob: rotary encoder with push switch (switch is in the matrix)
- Switches: wired / 2.4G / Bluetooth, and Win / Mac
- Wireless: tri-mode, through a separate radio module on the EUART

It is a close relative of the [Leobog Hi75C Pro](leobog-hi75c-pro.md): same MCU, bootloader, USB
IDs, rows, RGB anodes and radio module. The two are **not** interchangeable: the switches, the
encoder, column 15 and P7.6 differ.

sinowisp has no profile for this board, so the Hi75C Pro's is used (`'sinowisp_device'` in the
board's `meson.build`). The flash targets do that by themselves; by hand it is
`sinowisp read -d leobog-hi75c-pro -s full`.

## VIA

Built with VIA ([via.md](../via.md)). To use it, open <https://usevia.app> in a Chromium-based
browser, turn on *Settings > Show Design tab*, load
[`src/keyboards/mikiby-y75/via.json`](../../src/keyboards/mikiby-y75/via.json) under
*Design > Load Draft Definition*, then *Configure > Authorize device*. On Linux the hidraw nodes
of `258a:010c` must be accessible to the user (a `uaccess` udev rule).

The Hi75C Pro has the same USB IDs, and VIA picks the definition by them: load this board's
definition again after using VIA with a Hi75C Pro.

- 4 layers, all in use: 0 = Windows, 1 = Windows Fn, 2 = Mac, 3 = Mac Fn. The Win/Mac switch
  picks 0 or 2
- the board's own keys (2.4G, BT1-3, Win lock, factory reset, backlight) are VIA's *Custom* keys
- *Lighting* page: effect, brightness (0-255), speed (1-16) and colour (Red, Pink, Purple, Blue,
  Cyan, Green, Lime, Orange, White), the same settings the Fn keys change; changes show at once
  and are saved when VIA saves them
- the knob's turn is fixed to volume; its push is the key at row 0, column 15
- the keymap lives in flash at `0xE800` (two sectors below the settings sector); Fn+Esc held 3 s
  restores the compiled one
- VIA only reaches the keyboard over USB; edits apply in every mode

## Pin map

Recovered from a USB dump of the stock application, by disassembly. Function addresses refer to
that image.

### Key matrix / LED columns

The PWM0 interrupt (`0x6685`) multiplexes 20 phases (`XDATA 0x0307`), each driving one line LOW.
The same line is the key column being scanned and the LED cathode common for that column.

| col | pin  | col | pin  | col | pin  |
| --- | ---- | --- | ---- | --- | ---- |
| 0   | P6.0 | 6   | P6.6 | 12  | P4.0 |
| 1   | P6.1 | 7   | P6.7 | 13  | P4.2 |
| 2   | P6.2 | 8   | P5.0 | 14  | P4.3 |
| 3   | P6.3 | 9   | P5.1 | 15  | P4.5 |
| 4   | P6.4 | 10  | P5.2 | 16  | P4.6 (nothing on it) |
| 5   | P6.5 | 11  | P5.7 | 17  | P7.4 (nothing on it) |

Idle (deselected) is HIGH. Phases 16 and 17 drive P4.6 and P7.4, which have neither keys nor LEDs
(checked with the `ledtest` layout). Phase 18 only writes the latch of P0.5, which is an input (the
Win/Mac switch), and phase 19 is blank.

Rows are inputs with pull-ups, read active-low as `(P7 & 0x0F) | ((P5 << 1) & 0x30)`:

| row | pin  |
| --- | ---- |
| 0   | P7.0 |
| 1   | P7.1 |
| 2   | P7.2 |
| 3   | P7.3 |
| 4   | P5.3 |
| 5   | P5.4 |

Matrix positions (from the stock keymap tables at `0xB400`: 4 bytes per key, 24 per column):

```
       0      1    2    3    4    5     6    7    8    9    10   11   12   13    14   15
row 0  Esc    --   F1   F2   F3   F4    F5   F6   F7   F8   F9   F10  F11  F12   Del  Knob
row 1  `      1    2    3    4    5     6    7    8    9    0    -    =    Bksp  --   Home
row 2  Tab    Q    W    E    R    T     Y    U    I    O    P    [    ]    \     --   PgUp
row 3  Caps   A    S    D    F    G     H    J    K    L    ;    '    --   Enter --   PgDn
row 4  LShift Z    X    C    V    B     N    M    ,    .    /    --   --   RShft Up   End
row 5  LCtrl  LWin LAlt --   --   Space --   --   RAlt Fn   RCtl --   --   Left  Down Right
```

### RGB anodes (PWM)

18 PWM channels, one per LED row and colour, on the same pins as the Hi75C Pro:

| LED row | red           | green         | blue          |
| ------- | ------------- | ------------- | ------------- |
| 0       | PWM20 / P1.0  | PWM21 / P1.1  | PWM22 / P1.2  |
| 1       | PWM23 / P1.3  | PWM24 / P1.4  | PWM25 / P1.5  |
| 2       | PWM10 / P2.0  | PWM11 / P2.1  | PWM12 / P2.2  |
| 3       | PWM13 / P2.3  | PWM14 / P2.4  | PWM15 / P2.5  |
| 4       | PWM03 / P3.3  | PWM04 / P3.4  | PWM05 / P3.5  |
| 5       | PWM00 / P3.0  | PWM01 / P3.1  | PWM02 / P3.2  |

Each key's LED sits at the key's own matrix position.

### Indicators

Three single-colour LEDs on the RGB rails of the keyless matrix slot (row 5, col 4):

| rail  | LED               | lit |
| ----- | ----------------- | --- |
| red   | Caps Lock (white) | Caps Lock on |
| green | Win lock (white)  | Win lock on |
| blue  | Battery (red)     | on USB power: while charging; on battery: blinks fast below 10 % |

The other keyless slots have nothing on them, and the knob has no LEDs.

### Other pins

| pin       | direction         | use                                                           |
| --------- | ----------------- | ------------------------------------------------------------- |
| P0.3/P0.4 | in, pull-up       | encoder A/B, quadrature-decoded in `0x823C` as `(P0 >> 3) & 3`. It counts the other way round from the Hi75C Pro's |
| P0.5      | in, pull-up       | Win/Mac switch, debounced x10 in `0xA7A1`: low = Win, high = Mac. **Never drive it while awake.** |
| P0.6/P0.7 | in, pull-up       | 3-position mode switch, read in `0x7BCB`: P0.6 low = 2.4G, P0.7 low = Bluetooth, both high = wired. **Never drive these while awake.** |
| P5.5/P5.6 | EUART TXD/RXD     | radio module link |
| P0.2      | out while sending | driven low for the whole of each frame to the radio, then released |
| P4.7      | in, no pull-up    | radio ready: frames go out only while it is high |
| P4.4      | in, no pull-up    | high on USB power |
| P7.6      | out               | low whenever the board is awake, high only to sleep. High turns all the LEDs off. The Hi75C Pro drives this pin high on battery; doing that here leaves the board dark |
| P7.7      | in, pull-up       | charger CHRG: low while charging |
| P4.1      | out, low          | not identified |
| P7.5      | in, pull-up       | not identified; a low output in sleep |
| P0.0/P0.1 | in, no pull-up    | not identified; low outputs in sleep |

The stock reset init is at `0xA38A` (`PxCR`/`PxPCR`/`Px` values) and the sleep parking routine is at
`0x006E`.

### Battery level

The radio module reports a raw reading in its status frames: about 972-975 for a full battery at
rest, some 38 more while charging (30 when nearly full), and 5 or so less under load. Stock turns it into percent with
a straight line, `(raw - 715) * 10 / 22`, which stays at 100 % down to 935. SMK follows a lithium
discharge curve instead (`battery_curve_raw` in `kb.c`), scaled from the full reading; its lower
part has not been measured on the board.

### Sleep

Stock radio sleep (`0x76EA`), which SMK follows (`user_sleep.c`), is the Hi75C Pro's sequence:
[radio sleep frames](leobog-hi75c-pro.md#sleep), UART off, park the pins, arm INT4 on the rows
(`IENC = 0xF3`, `EXF0 = 0x40`), power down. The parked pins are:

- the 16 key columns, P4.6 and P7.4: low outputs;
- the rows: inputs with pull-ups, so any key wakes the board;
- P0.0, P0.1, the encoder, both switches, P7.5 and CHRG: low outputs with the pull-ups off;
- P7.6: high.

SMK sleeps only on battery in a radio position and never while connected, after its default
timeout (21000 LED frames, ~2 min 50 s here).

### Interrupt vectors in use

Timer2 `0xA003`, INT4 `0xB121`, INT3 `0xB127`, INT2 `0xB12D`, USB `0xA8F8`, PWM0 `0x6685` (LED + matrix
multiplex), PWM1 `0xAF9A`, PWM2 `0xAFAE`, PWM4 `0x7835`, EUART0 `0xA070`.

## Radio module

The module and its protocol are the Hi75C Pro's, see
[Radio module protocol](leobog-hi75c-pro.md#radio-module-protocol). `src/peripherals/rf_uart`
drives both.

The Bluetooth names are `Y75 BTn 5.0` (LE) and `Y75 BTn 3.0` (classic), *n* being the slot; the
prefix is `RF_UART_NAME_PREFIX` in `kbdef.h`. Stock uses `Y75 5.0 BT` and `Y75 3.0 BT`.

## Keymap

The Win/Mac switch selects the base layer, and each base layer has its own Fn layer, as stock. On
Mac, Option and Command are swapped, right Alt is right Command, and F1-F12 are display brightness,
Mission Control, Launchpad, F5, F6 and the media keys.

| Key | Function |
| --- | --- |
| Fn+1 / 2 / 3 | Bluetooth slot (switch on Bluetooth): tap selects, hold 3 s pairs |
| Fn+4 | 2.4G (switch on 2.4G): hold 3 s pairs the dongle |
| Fn+Esc | hold 3 s: factory reset (lighting defaults, Bluetooth slot 1, Win lock off, compiled keymap; pairings are kept) |
| Fn+LWin | Win lock (Win position only; not saved) |
| Fn+\\ | next effect |
| Fn+Enter | next colour |
| Fn+Up / Down | brightness |
| Fn+Left / Right | effect speed |
| Fn+F1-F12 | Win: My Computer, browser home, mail, calculator, media player, stop, then the media keys. Mac: F1-F12 |
| Fn+Del | Insert (SMK only) |
| Fn+U / I / O | Print Screen / Scroll Lock / Pause (SMK only) |

Stock functions not ported, purpose unknown: Fn+G (held 8 s), Fn+Bksp, Fn+RAlt and Fn+RCtl.
