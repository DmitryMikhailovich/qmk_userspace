# Silakka54 Miryoku-like key usage counters

This keymap counts each resolved keycode once per press and stores the totals
in the RP2040's wear-levelled flash EEPROM. Different keycodes on different
layers have separate counts. Mod-tap keys count as their tap key when tapped
and as their modifier when held; layer-tap keys count as their tap key or the
held layer action.

To export the totals:

1. Flash this keymap and run `qmk console`.
2. Hold the base home-row Esc key to activate `HOLD_ESC`, then press the sixth
   key on the left half of the top row (`USAGE_DUMP`).
3. Copy the tab-separated `keycode`, `count`, and `name` output from the
   console.

To clear the totals, hold the base home-row Esc key and press the leftmost key
on the top row (`USAGE_RESET`).

Key presses are checkpointed to flash every 60 seconds. Dumping or resetting
also saves immediately. If power is lost, up to 60 seconds of recent counts
may not have been saved.

## Enable or disable the analyzer

Set `KEY_ANALYZER_ENABLE` in `config.h`:

```c
#define KEY_ANALYZER_ENABLE 1
```

Use `1` to include counting, dump/reset controls, and periodic saving in the
firmware. Change it to `0` and rebuild to compile out the analyzer. The
EEPROM data area remains reserved so disabling and later re-enabling the
feature does not change the stored-data layout.
