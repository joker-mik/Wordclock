#include "wordclock_logic.h"

static const uint8_t ost_phrases[12] = {
    WC_EXACT, WC_FIVE_AFTER, WC_TEN_AFTER, WC_QUARTER_NEXT,
    WC_TEN_BEFORE_HALF, WC_FIVE_BEFORE_HALF, WC_HALF, WC_FIVE_AFTER_HALF,
    WC_TEN_AFTER_HALF, WC_THREE_QUARTERS, WC_TEN_BEFORE, WC_FIVE_BEFORE
};

static const uint8_t west_phrases[12] = {
    WC_EXACT, WC_FIVE_AFTER, WC_TEN_AFTER, WC_QUARTER_AFTER,
    WC_TEN_BEFORE_HALF, WC_FIVE_BEFORE_HALF, WC_HALF, WC_FIVE_AFTER_HALF,
    WC_TEN_AFTER_HALF, WC_QUARTER_BEFORE, WC_TEN_BEFORE, WC_FIVE_BEFORE
};

static const uint8_t ruhr_phrases[12] = {
    WC_EXACT, WC_FIVE_AFTER, WC_TEN_AFTER, WC_QUARTER_AFTER,
    WC_TEN_BEFORE_HALF, WC_FIVE_BEFORE_HALF, WC_HALF, WC_FIVE_AFTER_HALF,
    WC_TEN_AFTER_HALF, WC_QUARTER_BEFORE, WC_TEN_BEFORE, WC_FIVE_BEFORE
};

static uint8_t effective_mode(uint8_t mode, uint8_t hour, uint8_t block, uint8_t seed)
{
    if (mode != WORD_MODE_RANDOM) return mode;
    return (uint8_t)((hour + block + seed) % 4U);
}

void wordclock_build_view_mode(uint8_t hour, uint8_t minute, uint8_t mode,
                               uint8_t random_seed, wordclock_view_t *view)
{
    uint8_t block = (uint8_t)(minute / 5U);
    uint8_t h = (uint8_t)(hour % 12U);
    const uint8_t *phrases;

    mode = effective_mode(mode, hour, block, random_seed);
    if (mode == WORD_MODE_OST) phrases = ost_phrases;
    else if (mode == WORD_MODE_WEST) phrases = west_phrases;
    else if (mode == WORD_MODE_RUHR || mode == WORD_MODE_SCHWAB) phrases = ruhr_phrases;
    else phrases = ost_phrases;

    view->minute_leds = (uint8_t)(minute % 5U);
    view->phrase = (wordclock_phrase_t)phrases[block];

    if (view->phrase == WC_TEN_BEFORE_HALF || view->phrase == WC_FIVE_BEFORE_HALF ||
        view->phrase == WC_HALF || view->phrase == WC_FIVE_AFTER_HALF ||
        view->phrase == WC_TEN_AFTER_HALF || view->phrase == WC_QUARTER_BEFORE ||
        view->phrase == WC_QUARTER_NEXT || view->phrase == WC_THREE_QUARTERS ||
        view->phrase == WC_TEN_BEFORE || view->phrase == WC_FIVE_BEFORE)
        h = (uint8_t)((h + 1U) % 12U);

    view->display_hour = (h == 0U) ? 12U : h;
    view->use_ein = (uint8_t)((view->display_hour == 1U) && (view->phrase == WC_EXACT));
}

void wordclock_build_view(uint8_t hour, uint8_t minute, wordclock_view_t *view)
{
    wordclock_build_view_mode(hour, minute, (uint8_t)WORD_MODE_OST, 0U, view);
}
