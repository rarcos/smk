#pragma once

#include <stdint.h>

enum ledtest_mode {
    LEDTEST_OFF = 0,
    LEDTEST_CH0,      // colour index 0 only, every LED
    LEDTEST_CH1,      // colour index 1 only
    LEDTEST_CH2,      // colour index 2 only
    LEDTEST_WHITE,    // all three
    LEDTEST_REACTIVE, // white under each pressed key: maps key positions to LEDs
    LEDTEST_C16,      // only the LED-only column on P4.6
    LEDTEST_SLOT,     // one keyless matrix slot at a time, all three channels
    LEDTEST_C17,      // only the LED-only column on P7.4
    LEDTEST_ROW,      // one whole row at a time, every column (Fn+Left/Right step)
    LEDTEST_COL,      // one whole column at a time, the LED-only ones too (Fn+Left/Right step)
};

#define LEDTEST_SLOT_COUNT 13

void ledtest_slot_step(int8_t delta);

void ledtest_set_mode(uint8_t mode);
