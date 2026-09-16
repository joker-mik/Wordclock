#ifndef WORDCLOCK_SETTINGS_H
#define WORDCLOCK_SETTINGS_H

#include <stdint.h>

typedef enum
{
    UHR_MODE_ALWAYS = 0,
    UHR_MODE_EXACT = 1,
    UHR_MODE_OFF = 2,
    UHR_MODE_COUNT
} uhr_mode_t;

typedef struct
{
    uint8_t es_ist_enabled;
    uint8_t uhr_mode;
    uint8_t night_enabled;
    uint8_t night_off_hour;
    uint8_t night_off_minute;
    uint8_t night_on_hour;
    uint8_t night_on_minute;
    uint8_t demo_enabled; /* runtime only; intentionally not stored in EEPROM */
} wordclock_settings_t;

#endif
