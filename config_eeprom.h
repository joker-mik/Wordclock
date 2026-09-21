#ifndef WORDCLOCK_CONFIG_EEPROM_H
#define WORDCLOCK_CONFIG_EEPROM_H

#include <stdint.h>
#include "clock_core.h"
#include "wordclock_settings.h"

#define CONFIG_DEFAULT_CAL_PPM 61
#define CONFIG_DEFAULT_DST_ENABLED 0U
#define CONFIG_DEFAULT_ES_IST_ENABLED 1U
#define CONFIG_DEFAULT_UHR_MODE UHR_MODE_EXACT
#define CONFIG_DEFAULT_WORD_MODE WORD_MODE_OST
#define CONFIG_DEFAULT_NIGHT_ENABLED 0U
#define CONFIG_DEFAULT_NIGHT_OFF_HOUR 23U
#define CONFIG_DEFAULT_NIGHT_OFF_MINUTE 0U
#define CONFIG_DEFAULT_NIGHT_ON_HOUR 6U
#define CONFIG_DEFAULT_NIGHT_ON_MINUTE 0U
#define CONFIG_DEFAULT_LED_MODE LED_MODE_MINUTES

uint8_t config_eeprom_load(clock_state_t *clock, wordclock_settings_t *settings);
uint8_t config_eeprom_save(const clock_state_t *clock, const wordclock_settings_t *settings);

#endif
