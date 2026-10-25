#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../menu.h"

static clock_state_t make_clock(void)
{
    clock_state_t c;
    c.year = 2026U; c.month = 9U; c.day = 15U;
    c.hour = 12U; c.minute = 34U; c.second = 27U;
    c.dst_enabled = 0U; c.dst_active = 0U;
    c.correction_ppm = 0; c.correction_accumulator = 12345L;
    return c;
}

static wordclock_settings_t make_settings(void)
{
    wordclock_settings_t s;
    s.es_ist_enabled = 1U;
    s.uhr_mode = UHR_MODE_EXACT;
    s.word_mode = WORD_MODE_OST;
    s.night_enabled = 0U;
    s.night_off_hour = 23U; s.night_off_minute = 0U;
    s.night_on_hour = 6U; s.night_on_minute = 0U;
    s.demo_enabled = 0U;
    s.led_mode = LED_MODE_MINUTES;
    s.led_test_mode = LED_TEST_OFF;
    return s;
}

static void enter_item(menu_state_t *menu, clock_state_t *c,
                       wordclock_settings_t *s, menu_item_t item)
{
    menu->active = 1U;
    menu->editing = 0U;
    menu->field = 0U;
    menu->item = item;
    menu_handle_event(menu, c, s, MENU_EVENT_OK);
    assert(menu->editing == 1U);
    assert(menu->field == 0U);
}

static void test_main_menu_navigation(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_LONG_OK);
    assert(menu.active == 1U);
    assert(menu.item == MENU_ITEM_TIME);
    assert(menu.editing == 0U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(menu.item == MENU_ITEM_DATE);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(menu.item == MENU_ITEM_TIME);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(menu.item == MENU_ITEM_LED_TEST);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_LONG_OK);
    assert(menu.active == 0U);
    assert(menu_take_save_request(&menu) == 1U);
}

static void test_time_group(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    c.hour = 23U;
    c.minute = 59U;
    enter_item(&menu, &c, &s, MENU_ITEM_TIME);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.hour == 0U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 1U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.minute == 0U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 2U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.second == 0U);
    assert(c.correction_accumulator == 0L);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 0U);
    assert(menu.item == MENU_ITEM_TIME);
}

static void test_date_group(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    c.year = 2026U; c.month = 1U; c.day = 31U;
    enter_item(&menu, &c, &s, MENU_ITEM_DATE);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 1U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.month == 2U && c.day == 28U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 2U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.year == 2027U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 0U);
}

static void test_night_group(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    enter_item(&menu, &c, &s, MENU_ITEM_NIGHT);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.night_enabled == 1U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 1U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.night_off_hour == 23U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 2U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.night_off_hour == 0U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 3U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.night_off_minute == 59U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 4U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 5U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.night_on_hour == 7U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.field == 6U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.night_on_minute == 59U);

    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 0U);
}

static void test_single_value_items(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    menu_init(&menu);
    enter_item(&menu, &c, &s, MENU_ITEM_DST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.dst_enabled == 1U);
    assert(c.dst_active == 1U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_OK);
    assert(menu.editing == 0U);

    enter_item(&menu, &c, &s, MENU_ITEM_UHR);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.uhr_mode == UHR_MODE_OFF);

    menu.editing = 0U;
    enter_item(&menu, &c, &s, MENU_ITEM_REGION);
    assert(s.word_mode == WORD_MODE_OST);
    assert(menu_item_value(&menu, &c, &s) == WORD_MODE_OST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.word_mode == WORD_MODE_WEST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.word_mode == WORD_MODE_OST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_MINUS);
    assert(s.word_mode == WORD_MODE_RANDOM);
    assert(strncmp(menu_region_label(WORD_MODE_OST), "OST", 3U) == 0);
    assert(strncmp(menu_region_label(WORD_MODE_SCHWAB), "SCH", 3U) == 0);
    assert(strncmp(menu_item_label(MENU_ITEM_LED), "MIN", 3U) == 0);
    assert(LED_MODE_ROUND == 0U);
    assert(LED_MODE_MINUTES == 1U);
    assert(strncmp(menu_item_label(MENU_ITEM_LED_TEST), "LED", 3U) == 0);

    menu.editing = 0U;
    enter_item(&menu, &c, &s, MENU_ITEM_LED);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.led_mode == LED_MODE_ROUND);
    assert(menu_item_value(&menu, &c, &s) == LED_MODE_ROUND);

    menu.editing = 0U;
    enter_item(&menu, &c, &s, MENU_ITEM_LED_TEST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(s.led_test_mode == LED_TEST_ALL);
}

static void test_dst_state_updates_from_menu(void)
{
    menu_state_t menu;
    clock_state_t c = make_clock();
    wordclock_settings_t s = make_settings();

    c.dst_enabled = 1U;
    c.dst_active = 0U; /* wrong for September */
    menu_init(&menu);
    enter_item(&menu, &c, &s, MENU_ITEM_DATE);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.day == 16U && c.dst_active == 1U);

    /* Editing the hour past the October transition must select winter time. */
    c.month = 10U; c.day = 25U; c.hour = 2U; c.dst_active = 1U;
    menu_init(&menu);
    enter_item(&menu, &c, &s, MENU_ITEM_TIME);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.hour == 3U && c.dst_active == 0U);

    menu_init(&menu);
    enter_item(&menu, &c, &s, MENU_ITEM_DST);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.dst_enabled == 0U && c.dst_active == 0U);
    menu_handle_event(&menu, &c, &s, MENU_EVENT_PLUS);
    assert(c.dst_enabled == 1U && c.dst_active == 0U);
}

static void test_forced_save_exit(void)
{
    menu_state_t menu;
    menu_init(&menu);
    menu.active = 1U;
    menu.editing = 1U;
    menu.field = 2U;
    menu_exit_and_save(&menu);
    assert(menu.active == 0U);
    assert(menu.editing == 0U);
    assert(menu.field == 0U);
    assert(menu_take_save_request(&menu) == 1U);
}

int main(void)
{
    test_main_menu_navigation();
    test_time_group();
    test_date_group();
    test_night_group();
    test_single_value_items();
    test_dst_state_updates_from_menu();
    test_forced_save_exit();
    puts("menu tests passed");
    return 0;
}
