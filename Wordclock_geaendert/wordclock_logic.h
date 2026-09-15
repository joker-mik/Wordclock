#ifndef WORDCLOCK_LOGIC_H
#define WORDCLOCK_LOGIC_H

#include <stdint.h>

typedef enum
{
    WC_EXACT = 0,
    WC_FIVE_AFTER,
    WC_TEN_AFTER,
    WC_QUARTER,
    WC_TEN_BEFORE_HALF,
    WC_FIVE_BEFORE_HALF,
    WC_HALF,
    WC_FIVE_AFTER_HALF,
    WC_TEN_AFTER_HALF,
    WC_THREE_QUARTERS,
    WC_TEN_BEFORE,
    WC_FIVE_BEFORE
} wordclock_phrase_t;

typedef struct
{
    wordclock_phrase_t phrase;
    uint8_t display_hour;       /* 1..12 */
    uint8_t minute_leds;        /* 0..4 */
    uint8_t use_ein;            /* EIN UHR instead of EINS */
} wordclock_view_t;

/*
 * Convert a real 24-hour time into the words shown by the clock.
 *
 * The text display always uses the lower five-minute boundary. The remainder
 * is represented by the four minute LEDs. Therefore the function never rounds
 * across an hour boundary.
 */
void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view);

#endif
