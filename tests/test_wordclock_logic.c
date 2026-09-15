#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "../Wordclock_geaendert/wordclock_logic.h"

static void assert_view(uint8_t hour, uint8_t minute,
                        wordclock_phrase_t phrase,
                        uint8_t display_hour,
                        uint8_t minute_leds,
                        uint8_t use_ein)
{
    wordclock_view_t view;

    wordclock_build_view(hour, minute, &view);

    assert(view.phrase == phrase);
    assert(view.display_hour == display_hour);
    assert(view.minute_leds == minute_leds);
    assert(view.use_ein == use_ein);
}

static void test_regression_0554_to_0603(void)
{
    assert_view(5, 54, WC_TEN_BEFORE, 6, 4, 0);
    assert_view(5, 55, WC_FIVE_BEFORE, 6, 0, 0);
    assert_view(5, 56, WC_FIVE_BEFORE, 6, 1, 0);
    assert_view(5, 57, WC_FIVE_BEFORE, 6, 2, 0);
    assert_view(5, 58, WC_FIVE_BEFORE, 6, 3, 0);
    assert_view(5, 59, WC_FIVE_BEFORE, 6, 4, 0);
    assert_view(6,  0, WC_EXACT,       6, 0, 0);
    assert_view(6,  1, WC_EXACT,       6, 1, 0);
    assert_view(6,  2, WC_EXACT,       6, 2, 0);
    assert_view(6,  3, WC_EXACT,       6, 3, 0);
}

static void test_ein_eins(void)
{
    assert_view(1, 0,  WC_EXACT,      1, 0, 1);
    assert_view(1, 4,  WC_EXACT,      1, 4, 1);
    assert_view(1, 5,  WC_FIVE_AFTER, 1, 0, 0);
    assert_view(12,55, WC_FIVE_BEFORE,1, 0, 0);
    assert_view(13,0,  WC_EXACT,       1, 0, 1);
}

static void test_all_minutes_have_valid_output(void)
{
    uint16_t total;

    for (total = 0; total < 1440U; ++total)
    {
        uint8_t hour = (uint8_t)(total / 60U);
        uint8_t minute = (uint8_t)(total % 60U);
        wordclock_view_t view;

        wordclock_build_view(hour, minute, &view);

        assert(view.phrase <= WC_FIVE_BEFORE);
        assert(view.display_hour >= 1U && view.display_hour <= 12U);
        assert(view.minute_leds <= 4U);
    }
}

int main(void)
{
    test_regression_0554_to_0603();
    test_ein_eins();
    test_all_minutes_have_valid_output();

    puts("wordclock logic tests passed");
    return 0;
}
