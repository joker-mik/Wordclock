#include "wordclock_logic.h"

void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view)
{
    uint8_t block;
    uint8_t h;

    block = (uint8_t)(minute / 5U);
    h = (uint8_t)(hour % 12U);

    view->minute_leds = (uint8_t)(minute % 5U);
    view->phrase = (wordclock_phrase_t)block;

    if (block >= WC_QUARTER)
    {
        h = (uint8_t)((h + 1U) % 12U);
    }

    view->display_hour = (h == 0U) ? 12U : h;
    view->use_ein = (uint8_t)((view->display_hour == 1U) && (block == WC_EXACT));
}
