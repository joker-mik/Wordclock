#ifndef WORDCLOCK_SETTINGS_H
#define WORDCLOCK_SETTINGS_H

#include <stdint.h>

typedef struct
{
    uint8_t es_ist_enabled;
    uint8_t uhr_enabled;
    uint8_t night_enabled;
    uint8_t night_off_hour;
    uint8_t night_off_minute;
    uint8_t night_on_hour;
    uint8_t night_on_minute;
    uint8_t demo_enabled; /* runtime only; intentionally not stored in EEPROM */
} wordclock_settings_t;

#endif
