# Leobog Hi75C Pro — SMK firmware with VIA support

Built from the open-source **SMK** firmware, branch `leobog-hi75c-pro-via`
(PR karstx/smk#91 work), commit `b4b299b8adedaf12786432fae4c192314778be26`
(2026-12-22), GPL-2.0. Source clone: `C:\Users\Legioi7\Documents\DT1301\hi75c-pro-via-firmware`.

- MCU: SinoWealth SH68F90A / BYK916 (8051)
- USB IDs: `258a:010c`
- Board: Leobog Hi75C Pro, tri-mode (USB wired, 2.4 GHz, Bluetooth), 6x15 matrix,
  81 keys + rotary knob
- Build: release, SDCC 4.6.0 (#16555), Meson 1.13.1 / Ninja, default layout
  (`leobog-hi75c-pro_default_smk.hex`), VIA enabled

## Files

| File | What it is |
| --- | --- |
| `leobog-hi75c-pro_default_smk.hex` | Application-only firmware image (Intel HEX). Flash this over USB with sinowisp. |
| `via.json` | VIA definition (keymap/layout, Lighting menu, custom keycodes). Load in usevia.app. |
| `SHA256SUMS.txt` | Hashes of the files above. |

Image details: 29,209 payload bytes, addresses `0x0000`–`0x725B`. The stock
bootloader lives at `0xF000`–`0xFFFF`; the VIA keymap store is reserved at
`0xE800`–`0xEBFF` and settings at `0xEC00+`. This image touches none of those.

## Before flashing

> **Only for the Hi75C Pro (tri-mode, SH68F90A/BYK916, USB `258a:010c`).**
> Do not flash the wired-only Hi75C or any other board. Check `sinowisp list`
> while the keyboard is plugged in by USB cable (not through the 2.4 GHz dongle).

1. **Back up the stock firmware first** (keyboard in normal wired USB mode):

   ```powershell
   sinowisp.exe list
   sinowisp.exe read -d leobog-hi75c-pro -s full --format ihex stock-hi75cpro-full.hex
   sinowisp.exe read -d leobog-hi75c-pro -s firmware --format ihex stock-hi75cpro-app.hex
   sinowisp.exe read -d leobog-hi75c-pro -s bootloader --format ihex stock-hi75cpro-boot.hex
   ```

   Keep these files. The stock bootloader sector's known MD5 is
   `3e0ebd0c440af5236d7ff8872343f85d` and the stock application/whole-flash
   MD5s (of the bin dumps) are `caab2245d47dbc86233b017b57b846aa` /
   `bfcf966e71f39d4f644a6e8611c18232`.

2. Close VIA / usevia.app and any other program talking to the keyboard;
   leave exactly one wired USB connection. Do not unplug while flashing.

## Flashing

From the folder containing the hex and `sinowisp.exe`:

```powershell
sinowisp.exe write --format ihex -d leobog-hi75c-pro --reboot true --force leobog-hi75c-pro_default_smk.hex
```

(`--reboot true` asks the running firmware to enter the ISP bootloader;
`--force` is what SMK's own `*_flash` target uses.)

- This writes **application flash only** through the existing stock ISP
  bootloader. The stock bootloader at `0xF000`–`0xFFFF` is preserved.
- Do **not** flash `leobog-hi75c-pro_default_full.hex` with sinowisp. The
  `*_full.hex` image includes a replacement bootloader and is only for ICP
  programming with `sinodude` + an Arduino/SinoLink (see repo
  `docs/bootloader.md`). It is not needed for VIA.
- If a write is interrupted, the stock bootloader has no S+M+K key chord to
  re-enter ISP mode, so recovery may need ICP hardware. Flash from a stable
  machine and don't pull the cable. (Installing SMK's replacement bootloader
  once over ICP adds that S+M+K chord and makes USB recovery tool-free;
  optional, and requires ICP hardware.)

## Using VIA

1. Open <https://usevia.app> in Chrome/Edge (Chromium; WebHID).
2. **Settings** → enable **Show Design tab**.
3. **Design** → **Load Draft Definition** → choose `via.json`.
4. Plug in the keyboard via USB; **Configure** → **Authorize device** →
   pick the Hi75C Pro / SMK device (`258a:010c`).
5. Use one VIA tab only. VIA works only while wired over USB; keymap edits
   are stored in flash and apply in USB, 2.4 GHz and Bluetooth modes.

What works:

- 4 layers: base and Fn as compiled, plus two transparent layers reachable
  with `MO(2)` / `MO(3)` on the base layer.
- Key tester / matrix view.
- Custom keys for the board's own functions: `2.4G`, `BT 1`–`BT 3`,
  `Win lock`, `Factory reset` (hold 3 s), `Backlight effect`,
  `Backlight +/-`, `Effect speed +/-`, `Backlight colour`, `Knob light`.
- **Lighting** page: effect, brightness, speed, colour and knob light,
  applied immediately and saved with VIA's save.

Limits of this firmware/branch:

- Knob rotation is fixed to volume; it cannot be remapped in VIA. The knob
  press is the key at matrix row 0, column 14 and is remappable.
- No VIA layout options and no bootloader-jump command.
- SMK implements `MO(n)` on the base layer, plain keys, modifiers,
  system/consumer keys and the board's custom keys. Other QMK keycodes VIA
  offers (layer toggles, mod-tap, macros, etc.) do nothing. Macros are
  reported as unsupported.
- `Fn+Esc` held 3 s on the keyboard (factory reset) restores the compiled
  keymap/lighting defaults.

## Restoring the stock firmware

If you want to go back, write back the application backup you made first:

```powershell
sinowisp.exe write --format ihex -d leobog-hi75c-pro --reboot true --force stock-hi75cpro-app.hex
```

The bootloader is untouched by this firmware, so restoring the app-only
backup returns the keyboard to stock.
