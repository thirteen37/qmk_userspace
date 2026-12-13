// Miryoku's custom keys (Apple Globe, host-OS-aware clipboard) and the shared
// process_record_user().
//
// Kept out of manna-harbour_miryoku.c because that file is compiled in the same
// translation unit as each keymap.c (INTROSPECTION_KEYMAP_C), where the weak
// process_record_keymap() default would clash with a keymap's own definition.

#include QMK_KEYBOARD_H

#include "manna-harbour_miryoku.h"

#if defined (OS_DETECTION_ENABLE)
// The host OS. Until it is detected, fall back to the build's MIRYOKU_CLIPBOARD
// setting.
static os_variant_t u_host_os(void) {
  os_variant_t os = detected_host_os();
  if (os == OS_UNSURE) {
  #if defined (MIRYOKU_CLIPBOARD_MAC)
    return OS_MACOS;
  #else
    return OS_WINDOWS;
  #endif
  }
  return os;
}

bool u_host_is_apple(void) {
  os_variant_t os = u_host_os();
  return os == OS_MACOS || os == OS_IOS;
}
#endif

#if defined (OS_DETECTION_ENABLE) && !defined (MIRYOKU_CLIPBOARD_FUN)
// Pick the clipboard shortcut for the host OS.
uint16_t u_clipboard_keycode(uint16_t keycode) {
  bool apple = u_host_is_apple();
  switch (keycode) {
    case U_RDO: return apple ? SCMD(KC_Z) : u_host_os() == OS_LINUX ? C(S(KC_Z)) : C(KC_Y);
    case U_PST: return apple ? LCMD(KC_V) : C(KC_V);
    case U_CPY: return apple ? LCMD(KC_C) : C(KC_C);
    case U_CUT: return apple ? LCMD(KC_X) : C(KC_X);
    case U_UND: return apple ? LCMD(KC_Z) : C(KC_Z);
  }
  return keycode;
}
#endif

// Apple Globe (fn) key: Consumer Usage 0x029D. macOS treats this as a real
// modifier, remappable in System Settings > Keyboard > Modifier Keys.
// Requires KEYBOARD_SHARED_EP = yes so the consumer report shares the keyboard
// endpoint (macOS only honours fn from the keyboard interface).
//
// AP_GLCW is a tap-hold: tap = Caps Word, hold = Globe. QMK's MT()/LT() cannot
// put a custom keycode in the hold position, so it is resolved here with
// deferred exec. Globe is only sent once the hold is confirmed: sending it
// eagerly on press would fire macOS's Globe action on every tap.
static deferred_token glob_hold_token = INVALID_DEFERRED_TOKEN;
static bool glob_hold_sent = false;

// Confirm the hold: send Globe and stop waiting on the tapping term.
static void glob_resolve_hold(void) {
  if (glob_hold_token != INVALID_DEFERRED_TOKEN) {
    cancel_deferred_exec(glob_hold_token);
    glob_hold_token = INVALID_DEFERRED_TOKEN;
  }
  if (!glob_hold_sent) {
    glob_hold_sent = true;
    host_consumer_send(AC_NEXT_KEYBOARD_LAYOUT_SELECT);
  }
}

static uint32_t glob_hold_callback(uint32_t trigger_time, void *cb_arg) {
  glob_hold_token = INVALID_DEFERRED_TOKEN;
  glob_resolve_hold();
  return 0; // Don't repeat
}

__attribute__((weak)) bool process_record_keymap(uint16_t keycode, keyrecord_t *record) {
  return true;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
  // Any other key pressed while AP_GLCW is still undecided resolves it as a
  // hold, so Globe chords work without waiting out the tapping term. This is
  // the same intent as HOLD_ON_OTHER_KEY_PRESS.
  if (record->event.pressed && keycode != AP_GLCW && glob_hold_token != INVALID_DEFERRED_TOKEN) {
    glob_resolve_hold();
  }

  if (!process_record_keymap(keycode, record)) {
    return false;
  }

  switch (keycode) {
    case AP_GLOB:
      host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
      return false;

    case AP_GLCW:
      if (record->event.pressed) {
        glob_hold_sent = false;
        glob_hold_token = defer_exec(TAPPING_TERM, glob_hold_callback, NULL);
      } else if (glob_hold_sent) {
        host_consumer_send(0); // Release Globe
        glob_hold_sent = false;
      } else {
        // Released before the tapping term and before any other key
        cancel_deferred_exec(glob_hold_token);
        glob_hold_token = INVALID_DEFERRED_TOKEN;
        caps_word_toggle();
      }
      return false;
  }

#if defined (OS_DETECTION_ENABLE) && !defined (MIRYOKU_CLIPBOARD_FUN)
  switch (keycode) {
    case U_RDO: case U_PST: case U_CPY: case U_CUT: case U_UND:
      if (record->event.pressed) {
        register_code16(u_clipboard_keycode(keycode));
      } else {
        unregister_code16(u_clipboard_keycode(keycode));
      }
      return false;
  }
#endif
  return true;
}
