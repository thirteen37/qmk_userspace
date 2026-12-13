# Copyright 2019 Manna Harbour
# https://github.com/manna-harbour/miryoku

MOUSEKEY_ENABLE = yes
EXTRAKEY_ENABLE = yes
AUTO_SHIFT_ENABLE = yes
TAP_DANCE_ENABLE = yes
CAPS_WORD_ENABLE = yes
KEY_OVERRIDE_ENABLE = yes
LEADER_ENABLE = yes
OS_DETECTION_ENABLE = yes  # clipboard keys follow the host OS (custom_keys.c)
DEFERRED_EXEC_ENABLE = yes # AP_GLCW tap/hold (custom_keys.c)
KEYBOARD_SHARED_EP = yes   # macOS only honours Globe from the keyboard interface

INTROSPECTION_KEYMAP_C = manna-harbour_miryoku.c # keymaps
SRC += custom_keys.c

include $(QMK_USERSPACE)/users/manna-harbour_miryoku/custom_rules.mk

include $(QMK_USERSPACE)/users/manna-harbour_miryoku/post_rules.mk
