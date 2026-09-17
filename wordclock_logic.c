#include "wordclock_logic.h"

void wordclock_build_view_mode(uint8_t hour, uint8_t minute, uint8_t mode,
                               uint8_t random_seed, wordclock_view_t *view)
{
    uint8_t block = (uint8_t)(minute / 5U);
    uint8_t h = (uint8_t)(hour % 12U);
    uint8_t phrase = block;

    if (mode == WORD_MODE_RANDOM)
        mode = (uint8_t)((hour + block + random_seed) & 3U);

    if (mode == WORD_MODE_RUHR)
    {
        if (block == 4U) phrase = WC_TWENTY_AFTER;
        else if (block == 8U) phrase = WC_TWENTY_BEFORE;
    }

    if (mode != WORD_MODE_OST)
    {
        if (block == 3U) phrase = WC_QUARTER_AFTER;
        else if (block == 9U) phrase = WC_QUARTER_BEFORE;
    }

    view->minute_leds = (uint8_t)(minute % 5U);
    view->phrase = phrase;

    if ((block >= 4U && phrase != WC_TWENTY_AFTER) || phrase == WC_QUARTER_NEXT)
        h = (uint8_t)((h + 1U) % 12U);

    view->display_hour = (h == 0U) ? 12U : h;
    view->use_ein = (uint8_t)((view->display_hour == 1U) && (phrase == WC_EXACT));
}

void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view)
{
    wordclock_build_view_mode(hour, minute, (uint8_t)WORD_MODE_OST, 0U, view);
}
