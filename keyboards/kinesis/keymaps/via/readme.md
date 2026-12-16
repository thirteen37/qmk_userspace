# VIA keymap for the thirteen37 Kinesis

VIA-enabled firmware for `kinesis/thirteen37` (the board lives on the `lysp` branch of `~/qmk_firmware`).

```bash
qmk compile -kb kinesis/thirteen37 -km via
```

- 8 dynamic layers, with emulated EEPROM raised to 4 KB in `config.h` to fit them.
- Mouse keys are off.
- Default layers: QWERTY base, keypad (toggle with the second-to-last function key), and a program layer (hold the last function key) with `QK_BOOT` and the audio clicky toggle.

## Loading in VIA

The board uses QMK's placeholder USB IDs (`0xFEED:0x6060`), so VIA does not recognise it on its own:

1. In VIA, open Settings and turn on **Show Design tab**.
2. In the Design tab, load `kinesis_thirteen37.via.json` from this folder.
3. The Configure tab then shows the keyboard.
