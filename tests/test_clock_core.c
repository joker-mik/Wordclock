#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "../clock_core.h"

static clock_state_t make_clock(uint16_t year, uint8_t month, uint8_t day,
                                uint8_t hour, uint8_t minute, uint8_t second)
{
    clock_state_t c;
    c.year = year;
    c.month = month;
    c.day = day;
    c.hour = hour;
    c.minute = minute;
    c.second = second;
    c.dst_enabled = 0;
    c.dst_active = 0;
    c.correction_ppm = 0;
    c.correction_accumulator = 0;
    return c;
}

static void test_calendar_rollover(void)
{
    clock_state_t c = make_clock(2028, 2, 28, 23, 59, 59);
    clock_advance_second(&c);
    assert(c.year == 2028 && c.month == 2 && c.day == 29);
    assert(c.hour == 0 && c.minute == 0 && c.second == 0);

    c = make_clock(2027, 2, 28, 23, 59, 59);
    clock_advance_second(&c);
    assert(c.year == 2027 && c.month == 3 && c.day == 1);
}

static void test_last_sunday(void)
{
    assert(clock_last_sunday(2026, 3) == 29);
    assert(clock_last_sunday(2026, 10) == 25);
}

static void test_dst_start(void)
{
    clock_state_t c = make_clock(2026, 3, 29, 1, 59, 59);
    c.dst_enabled = 1;
    c.dst_active = 0;

    clock_advance_second(&c);
    assert(c.hour == 3 && c.minute == 0 && c.second == 0);
    assert(c.dst_active == 1);
}

static void test_dst_end_only_once(void)
{
    clock_state_t c = make_clock(2026, 10, 25, 2, 59, 59);
    c.dst_enabled = 1;
    c.dst_active = 1;

    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);
    clock_advance_second(&c);
    assert(c.hour == 2 && c.minute == 0 && c.second == 0);
    assert(c.dst_active == 0);

    c.hour = 2;
    c.minute = 59;
    c.second = 59;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 0);
    clock_advance_second(&c);
    assert(c.hour == 3);
    assert(c.dst_active == 0);
}

static void test_dst_sync_after_manual_setting(void)
{
    clock_state_t c = make_clock(2026, 7, 15, 12, 0, 0);
    c.dst_enabled = 1;

    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);

    c.month = 3; c.day = 29; c.hour = 1;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 0);

    c.hour = 3;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);

    c.month = 10; c.day = 24; c.hour = 23;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);

    c.day = 25; c.hour = 1;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);

    c.hour = 2;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 1);

    c.hour = 3;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 0);

    c.month = 11; c.day = 1; c.hour = 12;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 0);

    c.month = 7; c.dst_enabled = 0;
    clock_sync_dst_state(&c);
    assert(c.dst_active == 0);
}

static void test_dst_sync_at_midnight(void)
{
    clock_state_t c = make_clock(2026, 7, 15, 23, 59, 59);
    c.dst_enabled = 1;
    c.dst_active = 0; /* stale state after setting a summer date */
    clock_advance_second(&c);
    assert(c.day == 16 && c.hour == 0);
    assert(c.dst_active == 1);

    c = make_clock(2026, 10, 24, 23, 59, 59);
    c.dst_enabled = 1;
    c.dst_active = 0;
    clock_advance_second(&c);
    assert(c.day == 25 && c.hour == 0);
    assert(c.dst_active == 1);

    c = make_clock(2026, 10, 25, 23, 59, 59);
    c.dst_enabled = 1;
    c.dst_active = 1;
    clock_advance_second(&c);
    assert(c.day == 26 && c.hour == 0);
    assert(c.dst_active == 0);
}

static void test_ppm_correction(void)
{
    clock_state_t fast = make_clock(2026, 1, 1, 0, 0, 0);
    clock_state_t slow = make_clock(2026, 1, 1, 0, 0, 0);
    uint32_t i;

    fast.correction_ppm = 100;
    slow.correction_ppm = -100;

    for (i = 0; i < 10000UL; ++i)
    {
        clock_tick_1hz(&fast);
        clock_tick_1hz(&slow);
    }

    /* 100 ppm over 10,000 nominal seconds means one corrected second. */
    assert(fast.hour == 2 && fast.minute == 46 && fast.second == 41);
    assert(slow.hour == 2 && slow.minute == 46 && slow.second == 39);
}

int main(void)
{
    test_calendar_rollover();
    test_last_sunday();
    test_dst_start();
    test_dst_end_only_once();
    test_dst_sync_after_manual_setting();
    test_dst_sync_at_midnight();
    test_ppm_correction();
    puts("clock core tests passed");
    return 0;
}
