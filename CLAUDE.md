# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository Overview

This is a QMK userspace repository containing custom keyboard configurations and keymaps. The userspace pattern allows maintaining personal keyboard customizations separately from the main QMK firmware repository while enabling code reuse across multiple keyboards.

**Critical Architecture Principle**: This repository is an *overlay system*. Keymaps and user code here extend the main QMK firmware without modifying it. Only keymaps, layouts and `users/` are picked up (see "What userspace can and cannot override" below).

## Working with Two Directories

**qmk_userspace** (this repository):
- Location: `~/qmk_userspace`
- Contains: Custom keymaps, configurations, user-specific code
- All changes are made here, except new boards (below)

**qmk_firmware** (QMK core):
- Location: `~/qmk_firmware` (set as `qmk config user.qmk_home`)
- Contains: Main QMK codebase
- Checked out on the `lysp` branch: upstream `master` plus the custom boards (`kinesis/thirteen37`, `ergodox_ez/thirteen37`). To update, pull `master` and rebase `lysp` onto it.
- **Only change files here to add or fix a custom board**; everything else stays upstream

**What userspace can and cannot override:** the build only reads keymaps (`keyboards/*/keymaps/*`), `layouts/<layout>/<keymap>` and `users/*` from here. Board-level files such as `keyboards/<kb>/config.h`, `rules.mk` or `info.json` are silently ignored, and new boards cannot be defined. Put board tweaks in the keymap's `config.h`/`rules.mk`, and new boards on the `lysp` branch of `qmk_firmware`.

## Essential Build Commands

### Compiling Firmware

```bash
# From anywhere (if userspace is configured globally):
qmk compile -kb <keyboard> -km <keymap>

# Examples:
qmk compile -kb crkbd/rev4_1/standard -km manna-harbour_miryoku
qmk compile -kb atreus -km lysp

# Build all configured targets:
qmk userspace-compile
```

### Managing Build Targets

```bash
# Add a keyboard/keymap to build targets:
qmk userspace-add -kb <keyboard> -km <keymap>

# Remove from build targets:
qmk userspace-remove -kb <keyboard> -km <keymap>

# List current build targets:
qmk userspace-list
```

### Creating New Keymaps

```bash
# Create a new keymap for a keyboard:
qmk new-keymap -kb <keyboard> -km <keymap_name>

# This creates: keyboards/<keyboard>/keymaps/<keymap_name>/
```

## File Hierarchy and Configuration Inheritance

QMK searches for configuration in this order (later overrides earlier):

1. QMK firmware defaults
2. Keyboard defaults (in firmware)
3. Userspace user config (`users/<username>/`)
4. Userspace keyboard config (`keyboards/<keyboard>/`)
5. Userspace keymap config (`keyboards/<keyboard>/keymaps/<keymap>/`)

### Key Configuration Files

**rules.mk** - Build feature flags:
```makefile
# Enable/disable QMK features
MOUSEKEY_ENABLE = yes
ENCODER_ENABLE = yes
RGB_MATRIX_ENABLE = yes
```

**config.h** - C preprocessor definitions:
```c
// Timing, hardware settings, feature parameters
#define TAPPING_TERM 200
#define ENCODER_RESOLUTION 2
```

**keymap.c** - Keymap implementation:
```c
// Layer definitions, custom keycodes, callback functions
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = { ... };
```

## Architecture Patterns

### User-Centric Code Sharing

The `users/` directory contains code shared across multiple keyboards:

```
users/manna-harbour_miryoku/
├── manna-harbour_miryoku.c    # Shared implementation
├── manna-harbour_miryoku.h    # Shared definitions
├── config.h                   # Global timing/settings
├── rules.mk                   # Features enabled globally
├── custom_rules.mk            # Build-time layout options
└── post_rules.mk              # Conditional compilation logic
```

Each keymap includes this via:
```c
#include "manna-harbour_miryoku.h"  // In keymap.c
```

### Platform-Specific Compilation

Use Make variables to control compilation:

```makefile
# In custom_rules.mk:
MIRYOKU_CLIPBOARD = MAC  # or WIN, FUN

# In post_rules.mk (converts to C defines):
ifneq ($(strip $(MIRYOKU_CLIPBOARD)),)
  OPT_DEFS += -DMIRYOKU_CLIPBOARD_$(MIRYOKU_CLIPBOARD)
endif
```

Then in C code:
```c
#if defined(MIRYOKU_CLIPBOARD_MAC)
    #define U_RDO SCMD(KC_Z)  // macOS: Cmd+Shift+Z
#elif defined(MIRYOKU_CLIPBOARD_WIN)
    #define U_RDO C(KC_Y)     // Windows: Ctrl+Y
#endif
```

With `OS_DETECTION_ENABLE = yes` (set for all Miryoku keyboards in `users/manna-harbour_miryoku/rules.mk`), the clipboard keys (`U_RDO`, `U_PST`, `U_CPY`, `U_CUT`, `U_UND`) instead become custom keycodes resolved at runtime from the detected host OS (`users/manna-harbour_miryoku/custom_keys.c`). `MIRYOKU_CLIPBOARD` is then only the fallback while the OS is undetected. To send one from C code, use `tap_code16(u_clipboard_keycode(U_UND))`.

### Multi-Revision Hardware Support

Handle different hardware revisions conditionally:

```c
#if defined(KEYBOARD_crkbd_rev4_1_standard) || defined(KEYBOARD_crkbd_rev4_1_mini)
    // Rev 4.1 specific code (has extra keys and encoders)
    #define LAYOUT_miryoku(...) LAYOUT_split_3x6_3_ex2(...)
#else
    // Standard CRKBD code
    #define LAYOUT_miryoku(...) LAYOUT_split_3x6_3(...)
#endif
```

### QMK Callback Chain

Customize behavior by implementing these callbacks (called in order):

```c
// Initialization
void matrix_init_user(void) { }

// Layer changes
layer_state_t layer_state_set_user(layer_state_t state) { }

// Key processing (Miryoku keymaps: define process_record_keymap() instead;
// process_record_user() lives in users/manna-harbour_miryoku/custom_keys.c)
bool process_record_user(uint16_t keycode, keyrecord_t *record) { }

// Encoder rotation (for boards with encoders)
bool encoder_update_user(uint8_t index, bool clockwise) { }

// LED updates
bool led_update_user(led_t led_state) { }
```

## Encoder Implementation Pattern

For keyboards with rotary encoders (like CRKBD rev4.1), this codebase uses a sophisticated pattern:

**Key principle**: Each encoder button only affects its own encoder (you cannot hold one encoder's button while rotating the other).

**Architecture**:
1. Use QMK's `LT()` (Layer-Tap) for encoder buttons
2. Encoder buttons activate proxy layers when held
3. Left encoder button: `LT(U_ENC_LEFT, KC_MUTE)` - Mute on tap, proxy layer on hold
4. Right encoder button: `LT(U_ENC_RIGHT, KC_SPC)` - Space on tap, proxy layer on hold
5. `encoder_update_user()` checks which encoder and whether its button is held
6. Separate handler functions for each state:
   - `handle_encoder_no_button()` - Normal rotation (layer-contextual)
   - `handle_left_encoder_with_button()` - Left encoder with its button held (enhanced behavior)
   - `handle_right_encoder_with_button()` - Right encoder with its button held (enhanced behavior)

**Encoder Behaviors by Layer** (Base/Extra/Tap):
- **Left encoder normal rotation**: App switching with platform modifier (CMD on Mac, Alt on Windows/Linux)
- **Left encoder button held + rotation**: Volume control
- **Right encoder normal rotation**: Vertical scroll
- **Right encoder button held + rotation**: Page navigation

**NUM Layer**:
- **Left encoder normal rotation**: Alt+Tab window switching (Alt modifier held with 500ms timeout)
- **Left encoder button held**: Platform-specific window management with modifier hold:
  - macOS: CMD+` (switches windows within the same app)
  - Windows/Linux: Alt+Tab (switches between all windows)

**FUN Layer**:
- **Left encoder button held**: RGB animation speed
- **Right encoder button held**: RGB hue

**Modifier Hold Pattern**: The implementation uses state tracking with separate boolean flags for each layer's modifier state:
- `window_switching_active` - Alt held on NUM layer (no timeout - releases on layer change)
- `num_window_switching_active` - CMD/Alt held on NUM layer for window management (button held)
- `app_switching_active` - Platform modifier held for app switching on Base layer (with timeout)
- `tab_switching_active` - CTRL held for tab switching on SYM layer

**Automatic Modifier Release**: Modifiers are released in multiple scenarios:
1. **Timeout (Base layer app switching)**: 500ms after last encoder rotation using QMK's deferred execution
2. **Encoder button press**: When entering encoder proxy layers (switches to volume control)
3. **Encoder button release**: When exiting encoder proxy layers
4. **Layer change**: When the underlying layer changes

**Timeout Implementation**: Uses QMK's `defer_exec()` and `cancel_deferred_exec()`:
- Each encoder rotation on Base layer schedules/reschedules a timeout (default: 500ms)
- The timeout callback releases the platform modifier automatically
- Timeout is canceled when pressing encoder button or changing layers
- Timeout duration configurable via `WINDOW_SWITCH_TIMEOUT_MS` define in `keymap.c`
- Requires `DEFERRED_EXEC_ENABLE = yes` in `rules.mk`
- **Note**: NUM layer window switching does NOT use timeout - modifier releases when layer changes

See `keyboards/crkbd/keymaps/manna-harbour_miryoku/keymap.c` for a complete implementation.

## Important Keyboard-Specific Notes

### CRKBD (Corne) rev4.1
- **Two boards, both rev4.1 mini**: one with encoders, one without (encoders are optional parts). Both use the same firmware: `qmk flash -kb crkbd/rev4_1/mini -km manna-harbour_miryoku`. The `rev4_1/standard` and `rev1` builds are not for any board in use
- Has 2 extra keys per half (uses `LAYOUT_split_3x6_3_ex2`)
- Supports encoders with clickable buttons
- Encoder buttons mapped as `LT(U_ENC_LEFT, KC_MUTE)` and `LT(U_ENC_RIGHT, KC_SPC)`
- Left encoder button tap: Volume Mute
- Right encoder button tap: Space
- RGB matrix with 46 LEDs
- Uses RP2040 microcontroller (ARM)
- Handedness comes from a hardware pin (`GP21`), so both halves take the same firmware with a plain `qmk flash`

### Cantor
- Blackpill STM32F401 per half, flashed over DFU (`dfu-util`): hold the top-left key (right half: top-right) while plugging in, or hold BOOT0 and tap NRST
- macOS suspend/resume fixes (`USB_SUSPEND_WAKEUP_DELAY`, `NO_SUSPEND_POWER_DOWN`) are in the keymap's `config.h`/`rules.mk`, not at board level, which userspace ignores
- **Always flash each half with its side.** The shared Miryoku `custom_config.h` sets `EE_HANDS`, so each half reads its side from emulated EEPROM, and a plain `qmk flash` wipes it. A half with no stored side defaults to right, so a plainly flashed left half types the right hand's keys mirrored (top row reads `poiuy`):
  ```bash
  qmk flash -kb cantor -km manna-harbour_miryoku -bl dfu-util-split-left   # left half
  qmk flash -kb cantor -km manna-harbour_miryoku -bl dfu-util-split-right  # right half
  ```

### Keyboardio Atreus
- ATmega32U4 with the Caterina bootloader, flashed with `avrdude`. The bootloader only stays open for about 8 seconds, so start `qmk flash -kb keyboardio/atreus -km manna-harbour_miryoku` first and let it wait for the serial port
- To enter the bootloader: hold the **lower-left key** while plugging it in, or press the reset button on the underside
- Firmware is close to full (about 1 KB free), so watch the size when adding features

### Kinesis thirteen37
- Custom keyboard variant with audio and LED support
- Board (Proton C, STM32F303) lives in `qmk_firmware` on the `lysp` branch at `keyboards/kinesis/thirteen37/`, with `sounds.h`, `leds.c/h`, and `thirteen37.c/h`
- Keymap is here at `keyboards/kinesis/keymaps/lysp/` (sounds in `users/lysp/lysp_audio.h`); build with `qmk compile -kb kinesis/thirteen37 -km lysp`
- Usually runs VIA: `keyboards/kinesis/keymaps/via/` (`-km via`). Its VIA definition, `kinesis_thirteen37.via.json`, must be loaded in VIA's Design tab because the board uses placeholder USB IDs

### VIA keymaps
- QMK no longer accepts `via` keymaps upstream; they live in the VIA team's `the-via/qmk_userspace_via`. Ours are kept here
- `keyboards/ergodox_ez/keymaps/via/` is a copy of VIA's ErgoDox EZ keymap. It builds for `ergodox_ez/base` and `ergodox_ez/thirteen37`, which share USB IDs with the stock board, so VIA recognises them without a custom definition

### Miryoku Layout
- The primary layout used across multiple keyboards
- Home row mods with layer-tap functionality
- Configurable via `MIRYOKU_*` variables (ALPHAS, TAP, EXTRA, CLIPBOARD)
- Defined in `users/manna-harbour_miryoku/miryoku_babel/`

## Development Workflow

### Making Changes

1. **Edit files in qmk_userspace** (this repository)
   - Modify keymaps, configs, or user code
   - Add new keyboards/keymaps as needed

2. **Compile to test**:
   ```bash
   qmk compile -kb <keyboard> -km <keymap>
   ```

3. **Verify the build output**:
   - `.uf2` files for RP2040 boards (CRKBD rev4.1)
   - `.hex` files for AVR boards (Atreus, Ergodox)
   - `.bin` files for STM32 boards
   - Firmware appears in userspace root directory

4. **Flash to keyboard** (when ready):
   ```bash
   qmk flash -kb <keyboard> -km <keymap>
   ```

### Testing Encoder Code

When modifying encoder behavior:
1. Build with `qmk compile`
2. Check for compilation warnings about unused variables
3. Test on actual hardware - encoder behavior cannot be fully simulated
4. Verify both normal rotation and button-held rotation work correctly
5. Test across different layers to ensure contextual behavior works

### Memory Considerations

Some keyboards (especially AVR-based) have tight memory constraints:
- Check build output for memory usage warnings
- Disable unused features in `rules.mk` if needed
- Use `#ifdef` guards for optional features
- Consider using `LTO_ENABLE = yes` to reduce firmware size

## CI/CD Pipeline

GitHub Actions automatically builds firmware on push:
- Workflow: `.github/workflows/build_binaries.yaml`
- Uses official QMK workflow: `qmk/.github/.github/workflows/qmk_userspace_build.yml`
- Publishes compiled firmware to GitHub Releases
- Configure targets in `qmk.json` or use `qmk userspace-add`

## Code Style Preferences

### C Code
- 4-space indentation (no tabs)
- QMK naming: `SNAKE_CASE` for constants, `snake_case` for functions
- Descriptive variable names
- Comment complex logic, especially encoder and layer state management
- Use shorter keycode aliases (e.g., `KC_ENT` not `KC_ENTER`)

### Configuration
- Document non-obvious settings in comments
- Keep platform-specific code in conditional blocks
- Use semantic layer names (`U_BASE`, `U_NAV`, `U_NUM`, etc.)
- Group related functionality in layers

### Documentation
- Each keymap should have a `README.md` explaining:
  - Hardware requirements
  - Key features and behaviors
  - Usage examples
  - Troubleshooting
- Keep detailed docs in README, not inline comments
- Update README when refactoring code

## Common Issues and Solutions

### Build Failures
- Ensure `qmk_firmware` is up to date: `qmk git-submodule`
- Check for syntax errors in recent changes
- Verify `rules.mk` feature flags are valid
- Clear build cache: `qmk clean`

### Encoder Not Working
- Verify `ENCODER_ENABLE = yes` in `rules.mk`
- Check encoder pin definitions in `config.h`
- Ensure `encoder_update_user()` returns `false` to skip default handling
- Remember: **Do NOT use `ENCODER_MAP_ENABLE`** when using `encoder_update_user()`

### Layer State Issues
- Verify `layer_state_set_user()` returns the state parameter
- Check that proxy layers are defined with unique IDs
- Ensure base layer is captured when entering proxy layers
- Release any held modifiers when exiting layers

### Platform-Specific Behavior Not Working
- Verify `MIRYOKU_CLIPBOARD` is set in `custom_rules.mk`
- Check that `post_rules.mk` is converting it to `OPT_DEFS`
- Ensure conditional compilation blocks use correct defines
- Test compilation for each platform variant

## File Locations Reference

```
qmk_userspace/
├── keyboards/
│   ├── crkbd/keymaps/manna-harbour_miryoku/    # Corne Miryoku layout
│   ├── atreus/keymaps/lysp/                    # Atreus custom layout
│   ├── ergodox_ez/keymaps/via/                 # ErgoDox VIA keymap (copied from the-via)
│   ├── kinesis/keymaps/lysp/                   # Kinesis lysp layout (board is in qmk_firmware)
│   └── kinesis/keymaps/via/                    # Kinesis VIA keymap + VIA definition JSON
├── users/manna-harbour_miryoku/                # Shared Miryoku code
├── qmk.json                                    # Build target configuration
├── .rules                                      # AI agent guidelines
└── .github/workflows/build_binaries.yaml       # CI/CD configuration
```
