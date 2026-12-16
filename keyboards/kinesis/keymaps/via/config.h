#pragma once

// 8 VIA layers (8 x 96 keys x 2 bytes) plus macros need more than the
// default 1 KB of emulated EEPROM.
#define WEAR_LEVELING_BACKING_SIZE 8192
#define WEAR_LEVELING_LOGICAL_SIZE 4096
