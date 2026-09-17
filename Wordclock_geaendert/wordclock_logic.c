#include "wordclock_logic.h"

static uint8_t effective_mode(uint8_t mode, uint8_t hour, uint8_t block, uint8_t seed)
{
    if (mode != WORD_MODE_RANDOM) return mode;
    return (uint8_t)((hour + block + seed) & 3U);
}

void wordclock_build_view_mode(uint8_t hour, uint8_t minute, uint8_t mode,
                               uint8_t random_seed, wordclock_view_t *view)
{
    uint8_t block = (uint8_t)(minute / 5U);
    uint8_t h = (uint8_t)(hour % 12U);
    wordclock_phrase_t phrase = (wordclock_phrase_t)block;

    mode = effective_mode(mode, hour, block, random_seed);

    /* West/Ruhr/Schwab share the faceplate-compatible wording. */
    if (mode != WORD_MODE_OST)
    {
        if (block == 3U) phrase = WC_QUARTER_AFTER;
        else if (block == 9U) phrase = WC_QUARTER_BEFORE;
    }

    view->minute_leds = (uint8_t)(minute % 5U);
    view->phrase = phrase;

    if ((block >= 4U && block <= 11U) ||
        phrase == WC_QUARTER_NEXT || phrase == WC_THREE_QUARTERS)
        h = (uint8_t)((h + 1U) % 12U);

    view->display_hour = (h == 0U) ? 12U : h;
    view->use_ein = (uint8_t)((view->display_hour == 1U) && (phrase == WC_EXACT));
}

void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view)
{
    wordclock_build_view_mode(hour, minute, (uint8_t)WORD_MODE_OST, 0U, view);
}
