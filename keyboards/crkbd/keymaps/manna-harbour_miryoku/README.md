# CRKBD v4.1 Miryoku Contextual Encoder Configuration

This keymap adds comprehensive contextual encoder support to the Miryoku layout for the CRKBD v4.1 keyboard. The implementation provides three distinct behaviors per layer through encoder button states and contextual layer switching. Note this only works with the `rev4_1` versions, in either the mini or standard variants.

## Hardware Requirements

- CRKBD v4.1 PCB (supports up to 4 encoders)
- 2 rotary encoders for top row positions
- Encoders should be placed in the top extra key positions:
  - Left encoder: matrix position [0,0] (first encoder)
  - Right encoder: matrix position [2,0] (third encoder)

## Apple Globe (fn) Key

The second inner-column key on each half — matrix `[1,6]`, previously `KC_CAPS`
on both halves — is mapped to `AP_GLOB`, an Apple Globe key. It sends
Consumer Usage `0x029D` (`AC_NEXT_KEYBOARD_LAYOUT_SELECT`) via `host_consumer_send()`,
which macOS treats as a real fn modifier — including remapping in
System Settings → Keyboard → Modifier Keys. `KEYBOARD_SHARED_EP = yes` in the
shared `users/manna-harbour_miryoku/rules.mk` puts the consumer report on the
keyboard endpoint, which macOS requires for this.

`AP_GLOB` and `AP_GLCW` are shared Miryoku keycodes, defined in
`users/manna-harbour_miryoku/manna-harbour_miryoku.h` and handled in
`users/manna-harbour_miryoku/custom_keys.c`, so any Miryoku keyboard can map
them. The Keyboardio Atreus uses them for its two middle keys.

The right-hand key is `AP_GLCW` instead: **tap for Caps Word, hold for Globe**.
`MT()`/`LT()` cannot put a custom keycode in the hold position, so the tap-hold
is resolved manually in `custom_keys.c` — Globe is sent only once the
hold is confirmed, either by outlasting `TAPPING_TERM` or by any other key being
pressed first. Sending it eagerly on press would fire macOS's Globe action on
every tap.

The encoder push buttons are untouched — they remain `LT()` keys, so every
contextual encoder behavior documented below still works.

Paired with [hyper](https://github.com/thirteen37/hyper), which can take
`key: "globe"` as its leader: hold Globe for the leader modal, tap it for the
native macOS Globe action.

## Contextual Encoder System Overview

The contextual encoder system provides two distinct behaviors per encoder per layer:

1. **Normal encoder rotation**: Standard behavior when encoder button is not held
2. **Encoder button held + rotation**: Each encoder's button only affects that encoder

**Key constraint**: Each encoder button only affects its own encoder. You cannot hold the left encoder button while rotating the right encoder (and vice versa). This hardware limitation allows for a much simpler implementation.

### Architecture

The implementation uses QMK's built-in layer-tap (`LT`) functionality combined with "proxy layers":

- `U_ENC_LEFT`: Active when left encoder button is held (only affects left encoder)
- `U_ENC_RIGHT`: Active when right encoder button is held (only affects right encoder)

### Pure LT Implementation

The system leverages QMK's proven `LT` (Layer-Tap) functionality exclusively:
- **Tap behavior**: Encoder buttons act as Mute (left) and Space (right)
- **Hold behavior**: Activates proxy layers for contextual encoder rotation
- **No custom timing**: QMK handles tap vs hold detection automatically
- **Simplified architecture**: Each encoder independently checks its own button state

### Smart Modifier Management

Enhanced state tracking manages:
- Modifier hold states for window switching, app switching, and tab switching
- Encoder button hold detection through proxy layers
- Base layer context preservation during proxy activation
- Automatic modifier cleanup on layer transitions
- Platform-specific modifier selection (Alt on Base, CMD/Alt on NUM depending on platform)

## Platform Adaptation

The implementation adapts to different platforms through compile-time configuration:

### macOS (`MIRYOKU_CLIPBOARD_MAC`)
- Browser navigation: `CMD+[` / `CMD+]`
- App switching: `CMD+Tab` / `CMD+Shift+Tab`
- Window switching: `CMD+`` / `CMD+Shift+``
- Tab switching: `CTRL+Tab` / `CTRL+Shift+Tab`

### Windows/Linux (Default)
- Browser navigation: Media keys (`KC_WBAK` / `KC_WFWD`)
- App switching: `ALT+Tab` / `ALT+Shift+Tab`
- Tab switching: `CTRL+Tab` / `CTRL+Shift+Tab`

## Comprehensive Encoder Behaviors

All encoder behavior is handled through a single `encoder_update_user()` callback function with contextual layer detection. The system automatically determines the effective layer context and provides appropriate behaviors.

### Enhanced Summary Table

| Layer | Left Encoder (Normal) | Left Encoder (Button Held) | Right Encoder (Normal) | Right Encoder (Button Held) |
|-------|---------------------|---------------------------|----------------------|----------------------------|
| **Base/Extra/Tap** | App Switching (Platform Modifier) | Volume Control | Vertical Scroll | Page Navigation (PgUp/PgDn) |
| **Button** | Browser Forward/Back | App Switching | Undo/Redo | Page Navigation |
| **Nav** | Left/Right Cursor | Word Navigation (Option+Arrow on Mac, Ctrl+Arrow elsewhere) | Undo/Redo | Page Navigation |
| **Mouse** | Horizontal Scroll | Volume Control | Vertical Scroll | Horizontal Scroll |
| **Media** | Volume Control | Volume Control | Volume Control | Track Prev/Next |
| **Num** | Window Switching (Alt+Tab / Option+Tab) | Window Management (CMD+` / ALT+Tab) | Vertical Scroll | Vertical Scroll |
| **Sym** | Tab Switching (Enhanced) | Recent Tabs (Ctrl+Tab) | Vertical Scroll | Vertical Scroll |
| **Fun** | RGB Animation (Direct) | RGB Animation Speed | RGB Brightness (Direct) | RGB Hue |

*Note: Each encoder button only affects its own encoder - you cannot hold one encoder's button while rotating the other encoder.*

### Key Implementation Features

#### Single Callback Architecture
- `encoder_update_user()` function handles ALL encoder behavior for every layer
- Each encoder independently checks if its own button proxy layer is active
- Context preservation during proxy layer activation via `enc_state.base_layer`
- No encoder maps used - complete control through callback
- Simplified logic: no cross-encoder button interactions

#### Modifier Hold Logic
For NUM and SYM layers with enhanced app/tab switching:
1. **Layer Entry**: No modifiers held initially
2. **Encoder Rotation**: Modifier automatically held during rotation
3. **Continuous Rotation**: Smooth multi-step navigation
4. **Layer Exit**: Modifiers automatically released

#### Context-Aware Behavior
- Proxy layers (`U_ENC_LEFT`, `U_ENC_RIGHT`) provide contextual markers
- Base layer context preserved during encoder button holds
- `layer_state_set_user()` manages state transitions and cleanup
- Different behaviors activate based on combination of base layer and button state

## Undo/Redo Functionality

The navigation and button layers feature undo/redo using Miryoku's clipboard system (`U_UND`/`U_RDO`). The shortcut follows the host OS detected over USB (falling back to `MIRYOKU_CLIPBOARD` until detected), as do all of Miryoku's cut/copy/paste keys:

- **Linux/Default**: `Ctrl+Z` (undo) and `Ctrl+Shift+Z` (redo)
- **macOS**: `Cmd+Z` (undo) and `Cmd+Shift+Z` (redo) 
- **Windows**: `Ctrl+Z` (undo) and `Ctrl+Y` (redo)

## Configuration Files

### keymap.c
Contains comprehensive contextual encoder implementation:

**Core Functions**:
- `encoder_update_user()`: Central encoder behavior dispatcher - checks encoder index and current layer
- `layer_state_set_user()`: Base layer capture and modifier state management
- `handle_encoder_no_button()`: Handles normal encoder rotation without button held
- `handle_left_encoder_with_button()`: Handles left encoder when left button is held
- `handle_right_encoder_with_button()`: Handles right encoder when right button is held
- Uses different function types optimally:
  - `tap_code()`: Basic keycodes (volume, media, scrolling)
  - `tap_code16()`: Keycodes with modifiers (undo/redo, navigation)
  - Direct functions: RGB matrix controls for immediate effect

**Encoder Button Mapping**:
- Left encoder button: `LT(U_ENC_LEFT, KC_MUTE)` - Mute on tap, proxy layer on hold
- Right encoder button: `LT(U_ENC_RIGHT, KC_SPC)` - Space on tap, proxy layer on hold

### config.h
- Maps Miryoku layout to `LAYOUT_split_3x6_3_ex2` for extra key positions
- Sets encoder resolution to 2 for smooth operation
- Configures encoder positions and proxy layer definitions

### rules.mk
- Enables RGB matrix support for 46 LEDs on CRKBD v4.1
- Configures split keyboard features
- **Important**: `ENCODER_MAP_ENABLE` is NOT set (uses callback instead)

## Hardware Compatibility

### Standard CRKBD (rev1, rev4_0)
- Basic encoder rotation support only
- No encoder button functionality
- Uses `LAYOUT_split_3x6_3` with `WS2812_DRIVER = bitbang`

### CRKBD v4.1 (standard/mini)  
- Full contextual encoder support with button functionality
- Uses `LAYOUT_split_3x6_3_ex2` with `WS2812_DRIVER = vendor`
- Encoder buttons in top extra positions provide tap/hold functionality

## Installation

1. Ensure your CRKBD v4.1 has encoders with buttons soldered in top extra positions
2. Compile the firmware:
   ```bash
   qmk compile -kb crkbd/rev4_1/standard -km manna-harbour_miryoku
   ```
3. Flash the resulting `crkbd_rev4_1_standard_manna-harbour_miryoku.uf2` file to both halves

## Usage Examples

### App Switching (Base Layer + Left Encoder)
1. Rotate left encoder: Switch between applications
2. Platform modifier is automatically held (CMD on Mac, Alt on Windows/Linux)
3. Continue rotating to cycle through applications
4. **Stop rotating**: Modifier automatically released after 500ms, selected app is activated

**macOS**: CMD+Tab / CMD+Shift+Tab
**Windows/Linux**: Alt+Tab / Alt+Shift+Tab

**Multiple Release Methods**:
- **Automatic timeout**: Stop rotating for 500ms → Modifier releases automatically
- **Layer change**: Leave Base layer → Modifier releases immediately

Each rotation resets the timeout timer, allowing smooth continuous app cycling.

**Customization**: The timeout duration can be adjusted by changing `WINDOW_SWITCH_TIMEOUT_MS` in `keymap.c` (default: 500ms).

### Volume Control (Base Layer + Left Encoder Button Held)
1. Hold left encoder button
2. Rotate left encoder: Adjust volume up/down
3. Release encoder button: Return to normal app switching behavior

### Window Switching (NUM Layer + Left Encoder)
1. Hold NUM layer key
2. Rotate left encoder: Switch windows with Alt+Tab (Option+Tab on Mac)
3. Alt modifier is automatically registered on first rotation
4. Continue rotating to cycle through windows
5. **Release NUM layer**: Alt modifier automatically released, selected window is activated

**Release Method**:
- **Layer change**: Release NUM layer → Alt releases immediately (no timeout on NUM layer)

### Window Management (NUM Layer + Left Encoder Button Held)
1. Hold NUM layer key + left encoder button
2. Rotate left encoder: Platform-specific window management
   - **macOS**: CMD+` / CMD+Shift+` (switch windows within the same app)
   - **Windows/Linux**: Alt+Tab / Alt+Shift+Tab (switch between all windows)
3. Release: All modifiers automatically cleaned up

### Contextual Navigation Examples

#### Word Navigation (NAV Layer + Left Encoder Button)
1. Hold NAV layer key + left encoder button
2. Rotate left encoder: Jump by words (Option+Left/Right on Mac, Ctrl+Left/Right on Windows/Linux; host OS auto-detected)
3. Normal NAV + left encoder: Character-by-character movement
4. Release encoder button: Return to character navigation

#### Page Navigation (Base Layer + Right Encoder Button)
1. Hold right encoder button (activates `U_ENC_RIGHT` proxy layer)
2. Rotate right encoder: Navigate by pages (Page Up/Down)
3. Release button: Return to normal scroll behavior
4. Note: While holding right button, you can only affect the right encoder

### Advanced RGB Control (FUN Layer + Encoder Buttons)
1. Hold FUN layer key
2. Left encoder (normal): RGB animation modes
3. Left encoder (button held): RGB animation speed
4. Right encoder (normal): RGB brightness
5. Right encoder (button held): RGB hue

## Troubleshooting

### Contextual Behaviors Not Working
- **Encoder buttons not responding**: Verify CRKBD v4.1 hardware and `LAYOUT_split_3x6_3_ex2` mapping
- **Context not switching**: Check proxy layer definitions and `encoder_update_user()` logic
- **Base layer context lost**: Verify `layer_state_set_user()` captures base layer on proxy activation
- **Wrong encoder affected**: Remember that each encoder button only affects its own encoder

### Standard Encoder Issues
- **No response**: Check encoder wiring, ensure `ENCODER_MAP_ENABLE` is NOT set
- **Wrong direction**: Modify clockwise/counter-clockwise logic in `encoder_update_user()`
- **Modifiers stuck**: Exit and re-enter layer; check modifier cleanup in `layer_state_set_user()`

### Layer-Tap Issues
- **Buttons not tapping Enter/Space**: Verify `LT()` configuration in keymap
- **Hold not activating proxy layers**: Check `U_ENC_LEFT`/`U_ENC_RIGHT` layer definitions
- **Timing issues**: QMK handles timing automatically - check for conflicting custom timing code

### Compilation Issues
- **Memory constraints**: Current implementation uses ~99% of AVR memory on some revisions
- **Layout errors**: Ensure using `LAYOUT_split_3x6_3_ex2` for v4.1
- **Missing dependencies**: Verify all Miryoku userspace components are present

## Technical Implementation Details

### QMK APIs Used
- `encoder_update_user()`: Core encoder callback with context detection
- `layer_state_set_user()`: State management and base layer capture  
- `get_highest_layer()`: Layer state queries
- `layer_state_cmp()`: Layer state comparisons
- `register_mods()` / `unregister_mods()`: Modifier management
- `LT()`: Built-in layer-tap functionality for encoder buttons

### Memory Efficiency
- Single state structure manages all encoder behavior
- Conditional compilation for revision-specific features
- Optimized for microcontroller memory constraints
- Pure LT implementation reduces code complexity significantly

### Performance Considerations
- Encoder callbacks optimized for frequent rotation events
- Direct RGB matrix functions for immediate visual feedback
- Minimal processing overhead: each encoder only checks its own button state
- No custom timing functions needed (QMK handles LT timing)
- Simplified logic reduces CPU cycles per encoder event

## Future Enhancements

### Potential Improvements
- User-configurable rotation behaviors per layer
- Application-specific encoder mappings based on active window
- Dynamic sensitivity adjustment
- Audio feedback for encoder state changes

### Framework Expansion
- Generic contextual encoder framework for other keyboards
- Runtime configuration system for behavior changes
- Integration with other QMK advanced features like combos and tap dance

This implementation demonstrates advanced QMK techniques including contextual layer management, state tracking, platform adaptation, and hardware abstraction, providing a robust foundation for sophisticated encoder behavior in any QMK-powered keyboard.