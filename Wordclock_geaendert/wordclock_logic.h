#ifndef WORDCLOCK_LOGIC_H
#define WORDCLOCK_LOGIC_H

#include <stdint.h>
#include "wordclock_settings.h"

typedef enum
{
    WC_EXACT = 0,
    WC_FIVE_AFTER,
    WC_TEN_AFTER,
    WC_QUARTER_AFTER,
    WC_TWENTY_AFTER,
    WC_TEN_BEFORE_HALF,
    WC_FIVE_BEFORE_HALF,
    WC_HALF,
    WC_FIVE_AFTER_HALF,
    WC_TEN_AFTER_HALF,
    WC_TWENTY_BEFORE,
    WC_QUARTER_BEFORE,
    WC_QUARTER_NEXT,
    WC_THREE_QUARTERS,
    WC_TEN_BEFORE,
    WC_FIVE_BEFORE
} wordclock_phrase_t;

/* Compatibility name for the clock's established eastern-style quarter phrase. */
#define WC_QUARTER WC_QUARTER_NEXT

typedef struct
{
    wordclock_phrase_t phrase;
    uint8_t display_hour;
    uint8_t minute_leds;
    uint8_t use_ein;
} wordclock_view_t;

/* Existing firmware API: keep the established OST wording. */
void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view);

/* Regional-mode engine for future menu integration. */
void wordclock_build_view_mode(uint8_t hour, uint8_t minute, uint8_t mode,
                               uint8_t random_seed, wordclock_view_t *view);

#endif
