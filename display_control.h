#ifndef WORDCLOCK_DISPLAY_CONTROL_H
#define WORDCLOCK_DISPLAY_CONTROL_H

#include <stdint.h>
#include "clock_core.h"
#include "wordclock_settings.h"

uint8_t display_night_active(const clock_state_t *clock, const wordclock_settings_t *settings);
uint8_t display_uhr_visible(const wordclock_settings_t *settings, uint8_t exact_block);
uint16_t display_demo_start_minute(const clock_state_t *clock);
uint16_t display_demo_advance(uint16_t minute_of_day);
void display_demo_time(uint16_t minute_of_day, uint8_t *hour, uint8_t *minute);

#endif
