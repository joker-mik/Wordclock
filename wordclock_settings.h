#ifndef WORDCLOCK_SETTINGS_H
#define WORDCLOCK_SETTINGS_H

#include <stdint.h>

typedef enum
{
    UHR_MODE_OFF = 0,
    UHR_MODE_ALWAYS = 1,
    UHR_MODE_EXACT = 2,
    UHR_MODE_COUNT
} uhr_mode_t;

typedef enum
{
    WORD_MODE_OST = 0,
    WORD_MODE_WEST,
    WORD_MODE_RUHR,
    WORD_MODE_SCHWAB,
    WORD_MODE_RANDOM,
    WORD_MODE_COUNT
} word_mode_t;

#define LED_MODE_MINUTES 0U
#define LED_MODE_ROUND   1U

typedef enum
{
    LED_TEST_OFF = 0,
    LED_TEST_ALL,
    LED_TEST_ROWS,
    LED_TEST_COLUMNS,
    LED_TEST_PIXELS,
    LED_TEST_UHR,
    LED_TEST_COUNT
} led_test_mode_t;

typedef struct
{
    uint8_t es_ist_enabled;
    uint8_t uhr_mode;
    uint8_t word_mode;
    uint8_t night_enabled;
    uint8_t night_off_hour;
    uint8_t night_off_minute;
    uint8_t night_on_hour;
    uint8_t night_on_minute;
    uint8_t demo_enabled;
    uint8_t led_mode;
    uint8_t led_test_mode;
} wordclock_settings_t;

#endif
