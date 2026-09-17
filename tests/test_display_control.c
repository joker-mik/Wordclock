#include <assert.h>
#include <stdio.h>

#include "../Wordclock_geaendert/display_control.h"

static clock_state_t make_clock(uint8_t hour, uint8_t minute)
{
    clock_state_t c;
    c.year = 2026U;
    c.month = 9U;
    c.day = 16U;
    c.hour = hour;
    c.minute = minute;
    c.second = 0U;
    c.dst_enabled = 0U;
    c.dst_active = 0U;
    c.correction_ppm = 0;
    c.correction_accumulator = 0L;
    return c;
}

static wordclock_settings_t make_settings(void)
{
    wordclock_settings_t s;
    s.es_ist_enabled = 1U;
    s.uhr_mode = UHR_MODE_EXACT;
    s.night_enabled = 1U;
    s.night_off_hour = 23U;
    s.night_off_minute = 0U;
    s.night_on_hour = 6U;
    s.night_on_minute = 0U;
    s.demo_enabled = 0U;
    return s;
}

static void test_night_across_midnight(void)
{
    wordclock_settings_t s = make_settings();
    clock_state_t c;

    c = make_clock(22U, 59U);
    assert(display_night_active(&c, &s) == 0U);
    c = make_clock(23U, 0U);
    assert(display_night_active(&c, &s) == 1U);
    c = make_clock(5U, 59U);
    assert(display_night_active(&c, &s) == 1U);
    c = make_clock(6U, 0U);
    assert(display_night_active(&c, &s) == 0U);
}

static void test_daytime_interval(void)
{
    wordclock_settings_t s = make_settings();
    clock_state_t c;

    s.night_off_hour = 12U;
    s.night_on_hour = 14U;
    c = make_clock(13U, 0U);
    assert(display_night_active(&c, &s) == 1U);
    c = make_clock(14U, 0U);
    assert(display_night_active(&c, &s) == 0U);
}

static void test_disabled_and_equal_times(void)
{
    wordclock_settings_t s = make_settings();
    clock_state_t c = make_clock(23U, 30U);

    s.night_enabled = 0U;
    assert(display_night_active(&c, &s) == 0U);

    s.night_enabled = 1U;
    s.night_off_hour = 6U;
    s.night_on_hour = 6U;
    assert(display_night_active(&c, &s) == 0U);
}

static void test_uhr_modes(void)
{
    wordclock_settings_t s = make_settings();

    s.uhr_mode = UHR_MODE_ALWAYS;
    assert(display_uhr_visible(&s, 1U) == 1U);
    assert(display_uhr_visible(&s, 0U) == 1U);

    s.uhr_mode = UHR_MODE_EXACT;
    assert(display_uhr_visible(&s, 1U) == 1U);
    assert(display_uhr_visible(&s, 0U) == 0U);

    s.uhr_mode = UHR_MODE_OFF;
    assert(display_uhr_visible(&s, 1U) == 0U);
    assert(display_uhr_visible(&s, 0U) == 0U);
}

static void test_demo_progression(void)
{
    clock_state_t c = make_clock(5U, 57U);
    uint16_t demo = display_demo_start_minute(&c);
    uint8_t hour;
    uint8_t minute;

    assert(demo == 355U); /* 05:55 */
    demo = display_demo_advance(demo);
    display_demo_time(demo, &hour, &minute);
    assert(hour == 6U && minute == 0U);

    demo = 1435U;
    demo = display_demo_advance(demo);
    assert(demo == 0U);
}

int main(void)
{
    test_night_across_midnight();
    test_daytime_interval();
    test_disabled_and_equal_times();
    test_uhr_modes();
    test_demo_progression();
    puts("display control tests passed");
    return 0;
}
