#include <assert.h>
#include <stdio.h>

#include "../Wordclock_geaendert/menu.h"

static clock_state_t make_clock(void)
{
    clock_state_t c;
    c.year = 2026U;
    c.month = 9U;
    c.day = 15U;
    c.hour = 12U;
    c.minute = 34U;
    c.second = 27U;
    c.dst_enabled = 0U;
    c.dst_active = 0U;
    c.correction_ppm = 0;
    c.correction_accumulator = 12345L;
    return c;
}

static void test_enter_navigate_exit(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();

    menu_init(&menu);
    assert(menu.active == 0U);
    assert(menu.save_requested == 0U);

    menu_handle_event(&menu, &c, MENU_EVENT_LONG_OK);
    assert(menu.active == 1U && menu.item == MENU_ITEM_HOUR);
    assert(menu.save_requested == 0U);

    menu_handle_event(&menu, &c, MENU_EVENT_OK);
    assert(menu.item == MENU_ITEM_MINUTE);

    menu_handle_event(&menu, &c, MENU_EVENT_LONG_OK);
    assert(menu.active == 0U);
    assert(menu_take_save_request(&menu) == 1U);
    assert(menu_take_save_request(&menu) == 0U);
}

static void test_hour_and_minute_wrap(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();

    menu_init(&menu);
    menu.active = 1U;
    menu.item = MENU_ITEM_HOUR;
    c.hour = 23U;
    menu_handle_event(&menu, &c, MENU_EVENT_PLUS);
    assert(c.hour == 0U);
    menu_handle_event(&menu, &c, MENU_EVENT_MINUS);
    assert(c.hour == 23U);

    menu.item = MENU_ITEM_MINUTE;
    c.minute = 59U;
    menu_handle_event(&menu, &c, MENU_EVENT_PLUS);
    assert(c.minute == 0U);
}

static void test_seconds_reset(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();

    menu_init(&menu);
    menu.active = 1U;
    menu.item = MENU_ITEM_SECOND;
    menu_handle_event(&menu, &c, MENU_EVENT_PLUS);
    assert(c.second == 0U);
    assert(c.correction_accumulator == 0L);
}

static void test_date_normalization(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();

    menu_init(&menu);
    menu.active = 1U;
    c.year = 2026U;
    c.month = 1U;
    c.day = 31U;
    menu.item = MENU_ITEM_MONTH;
    menu_handle_event(&menu, &c, MENU_EVENT_PLUS);
    assert(c.month == 2U && c.day == 28U);
}

static void test_dst_and_calibration(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();

    menu_init(&menu);
    menu.active = 1U;
    menu.item = MENU_ITEM_DST;
    menu_handle_event(&menu, &c, MENU_EVENT_PLUS);
    assert(c.dst_enabled == 1U);

    menu.item = MENU_ITEM_CAL;
    menu_handle_event(&menu, &c, MENU_EVENT_MINUS);
    assert(c.correction_ppm == -1);
    assert(c.correction_accumulator == 0L);
}

int main(void)
{
    test_enter_navigate_exit();
    test_hour_and_minute_wrap();
    test_seconds_reset();
    test_date_normalization();
    test_dst_and_calibration();
    puts("menu tests passed");
    return 0;
}
