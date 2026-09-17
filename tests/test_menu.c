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

static wordclock_settings_t make_settings(void)
{
    wordclock_settings_t s;
    s.es_ist_enabled = 1U;
    s.uhr_mode = UHR_MODE_EXACT;
    s.night_enabled = 0U;
    s.night_off_hour = 23U;
    s.night_off_minute = 0U;
    s.night_on_hour = 6U;
    s.night_on_minute = 0U;
    s.demo_enabled = 0U;
    s.led_test_mode = LED_TEST_OFF;
    return s;
}

static void enter_edit(menu_state_t *menu, clock_state_t *c,
                       wordclock_settings_t *s, menu_item_t item)
{
    menu->active = 1U;
    menu->editing = 0U;
    menu->item = item;
    menu_handle_event(menu, c, s, MENU_EVENT_OK);
    assert(menu->editing == 1U);
}

static void test_enter_select_edit_back_and_exit(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    assert(menu.active == 0U);
    assert(menu.editing == 0U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_LONG_OK);
    assert(menu.active == 1U);
    assert(menu.editing == 0U);
    assert(menu.item == MENU_ITEM_HOUR);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(menu.item == MENU_ITEM_MINUTE);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(menu.item == MENU_ITEM_HOUR);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(menu.item == MENU_ITEM_LED_TEST);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 1U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 0U);
    assert(menu.item == MENU_ITEM_LED_TEST);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_LONG_OK);
    assert(menu.active == 0U);
    assert(menu.editing == 0U);
    assert(menu_take_save_request(&menu) == 1U);
    assert(menu_take_save_request(&menu) == 0U);
}

static void test_forced_save_exit(void)
{
    menu_state_t menu;
    menu_init(&menu);
    menu.active = 1U;
    menu.editing = 1U;
    menu_exit_and_save(&menu);
    assert(menu.active == 0U);
    assert(menu.editing == 0U);
    assert(menu_take_save_request(&menu) == 1U);
}

static void test_hour_minute_and_seconds(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    c.hour = 23U;
    enter_edit(&menu, &c, &s, MENU_ITEM_HOUR);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.hour == 0U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(c.hour == 23U);

    menu.editing = 0U;
    c.minute = 59U;
    enter_edit(&menu, &c, &s, MENU_ITEM_MINUTE);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.minute == 0U);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_SECOND);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.second == 0U);
    assert(c.correction_accumulator == 0L);
}

static void test_date_dst_and_calibration(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    c.year = 2026U;
    c.month = 1U;
    c.day = 31U;
    enter_edit(&menu, &c, &s, MENU_ITEM_MONTH);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.month == 2U && c.day == 28U);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_DST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.dst_enabled == 1U);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_CAL);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(c.correction_ppm == -1);
}

static void test_display_options(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    enter_edit(&menu, &c, &s, MENU_ITEM_ES_IST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.es_ist_enabled == 0U);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_UHR);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.uhr_mode == UHR_MODE_OFF);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.uhr_mode == UHR_MODE_ALWAYS);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.uhr_mode == UHR_MODE_OFF);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_NIGHT);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.night_enabled == 1U);

    menu.editing = 0U;
    enter_edit(&menu, &c, &s, MENU_ITEM_DEMO);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.demo_enabled == 1U);
}

static void test_led_modes(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    enter_edit(&menu, &c, &s, MENU_ITEM_LED_TEST);

    assert(s.led_test_mode == LED_TEST_OFF);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.led_test_mode == LED_TEST_ALL);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.led_test_mode == LED_TEST_ROWS);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.led_test_mode == LED_TEST_ALL);
}

int main(void)
{
    test_enter_select_edit_back_and_exit();
    test_forced_save_exit();
    test_hour_minute_and_seconds();
    test_date_dst_and_calibration();
    test_display_options();
    test_led_modes();
    puts("menu tests passed");
    return 0;
}
