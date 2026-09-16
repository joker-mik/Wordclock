#ifndef WORDCLOCK_CONFIG_EEPROM_H
#define WORDCLOCK_CONFIG_EEPROM_H

#include <stdint.h>
#include "clock_core.h"

#define CONFIG_DEFAULT_CAL_PPM 61
#define CONFIG_DEFAULT_DST_ENABLED 0U

/*
 * Load persistent settings into the clock state.
 * Returns 1 when a valid EEPROM record was loaded.
 * Returns 0 when defaults had to be applied and written to EEPROM.
 */
uint8_t config_eeprom_load(clock_state_t *clock);

/*
 * Store DST and calibration settings using EEPROM update semantics.
 * The written record is read back and validated before success is returned.
 */
uint8_t config_eeprom_save(const clock_state_t *clock);

#endif
