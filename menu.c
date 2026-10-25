#include "menu.h"

#define CAL_MIN_PPM (-999)
#define CAL_MAX_PPM 999

static uint8_t wrap_inc_u8(uint8_t value, uint8_t min_value, uint8_t max_value)
{
    return (value >= max_value) ? min_value : (uint8_t)(value + 1U);
}

static uint8_t wrap_dec_u8(uint8_t value, uint8_t min_value, uint8_t max_value)
{
    return (value <= min_value) ? max_value : (uint8_t)(value - 1U);
}

static uint8_t field_count(menu_item_t item)
{
    switch (item)
    {
        case MENU_ITEM_TIME:  return 3U;
        case MENU_ITEM_DATE:  return 3U;
        case MENU_ITEM_NIGHT: return 7U;
        default:              return 1U;
    }
}

static void adjust_current(menu_state_t *menu, clock_state_t *clock,
                           wordclock_settings_t *settings, int8_t direction)
{
    uint8_t max_day;

    switch (menu->item)
    {
        case MENU_ITEM_TIME:
            if (menu->field == 0U)
                clock->hour = (direction > 0) ? wrap_inc_u8(clock->hour, 0U, 23U) : wrap_dec_u8(clock->hour, 0U, 23U);
            else if (menu->field == 1U)
                clock->minute = (direction > 0) ? wrap_inc_u8(clock->minute, 0U, 59U) : wrap_dec_u8(clock->minute, 0U, 59U);
            else
            {
                clock->second = 0U;
                clock->correction_accumulator = 0L;
            }
            clock_sync_dst_state(clock);
            break;

        case MENU_ITEM_DATE:
            if (menu->field == 0U)
            {
                max_day = clock_days_in_month(clock->year, clock->month);
                clock->day = (direction > 0) ? wrap_inc_u8(clock->day, 1U, max_day) : wrap_dec_u8(clock->day, 1U, max_day);
            }
            else if (menu->field == 1U)
            {
                clock->month = (direction > 0) ? wrap_inc_u8(clock->month, 1U, 12U) : wrap_dec_u8(clock->month, 1U, 12U);
                clock_normalize_date(clock);
            }
            else
            {
                if (direction > 0)
                    clock->year = (clock->year >= 2099U) ? 2000U : (uint16_t)(clock->year + 1U);
                else
                    clock->year = (clock->year <= 2000U) ? 2099U : (uint16_t)(clock->year - 1U);
                clock_normalize_date(clock);
            }
            clock_sync_dst_state(clock);
            break;

        case MENU_ITEM_DST:
            clock->dst_enabled = (uint8_t)!clock->dst_enabled;
            clock_sync_dst_state(clock);
            break;

        case MENU_ITEM_CAL:
            if (direction > 0 && clock->correction_ppm < CAL_MAX_PPM) clock->correction_ppm++;
            else if (direction < 0 && clock->correction_ppm > CAL_MIN_PPM) clock->correction_ppm--;
            clock->correction_accumulator = 0L;
            break;

        case MENU_ITEM_ES_IST:
            settings->es_ist_enabled = (uint8_t)!settings->es_ist_enabled;
            break;

        case MENU_ITEM_UHR:
            if (direction > 0)
                settings->uhr_mode = (uint8_t)((settings->uhr_mode + 1U) % (uint8_t)UHR_MODE_COUNT);
            else
                settings->uhr_mode = (settings->uhr_mode == 0U) ? (uint8_t)(UHR_MODE_COUNT - 1U) : (uint8_t)(settings->uhr_mode - 1U);
            break;

        case MENU_ITEM_REGION:
            if (direction > 0)
                settings->word_mode = (uint8_t)((settings->word_mode + 1U) % (uint8_t)WORD_MODE_COUNT);
            else
                settings->word_mode = (settings->word_mode == 0U) ? (uint8_t)(WORD_MODE_COUNT - 1U) : (uint8_t)(settings->word_mode - 1U);
            break;

        case MENU_ITEM_NIGHT:
            if (menu->field == 0U)
                settings->night_enabled = (uint8_t)!settings->night_enabled;
            else if (menu->field == 2U)
                settings->night_off_hour = (direction > 0) ? wrap_inc_u8(settings->night_off_hour, 0U, 23U) : wrap_dec_u8(settings->night_off_hour, 0U, 23U);
            else if (menu->field == 3U)
                settings->night_off_minute = (direction > 0) ? wrap_inc_u8(settings->night_off_minute, 0U, 59U) : wrap_dec_u8(settings->night_off_minute, 0U, 59U);
            else if (menu->field == 5U)
                settings->night_on_hour = (direction > 0) ? wrap_inc_u8(settings->night_on_hour, 0U, 23U) : wrap_dec_u8(settings->night_on_hour, 0U, 23U);
            else if (menu->field == 6U)
                settings->night_on_minute = (direction > 0) ? wrap_inc_u8(settings->night_on_minute, 0U, 59U) : wrap_dec_u8(settings->night_on_minute, 0U, 59U);
            break;

        case MENU_ITEM_DEMO:
            settings->demo_enabled = (uint8_t)!settings->demo_enabled;
            break;

        case MENU_ITEM_LED:
            settings->led_mode = (uint8_t)!settings->led_mode;
            break;

        case MENU_ITEM_LED_TEST:
            if (direction > 0)
                settings->led_test_mode = (uint8_t)((settings->led_test_mode + 1U) % (uint8_t)LED_TEST_COUNT);
            else
                settings->led_test_mode = (settings->led_test_mode == 0U) ? (uint8_t)(LED_TEST_COUNT - 1U) : (uint8_t)(settings->led_test_mode - 1U);
            break;

        default:
            break;
    }
}

void menu_init(menu_state_t *menu)
{
    menu->active = 0U;
    menu->editing = 0U;
    menu->field = 0U;
    menu->save_requested = 0U;
    menu->item = MENU_ITEM_TIME;
}

void menu_exit_and_save(menu_state_t *menu)
{
    menu->active = 0U;
    menu->editing = 0U;
    menu->field = 0U;
    menu->save_requested = 1U;
}

void menu_handle_event(menu_state_t *menu, clock_state_t *clock,
                       wordclock_settings_t *settings, menu_event_t event)
{
    if (!menu->active)
    {
        if (event == MENU_EVENT_LONG_OK)
        {
            menu->active = 1U;
            menu->editing = 0U;
            menu->field = 0U;
            menu->save_requested = 0U;
            menu->item = MENU_ITEM_TIME;
        }
        return;
    }

    if (event == MENU_EVENT_LONG_OK)
    {
        menu_exit_and_save(menu);
        return;
    }

    if (!menu->editing)
    {
        if (event == MENU_EVENT_OK)
        {
            menu->editing = 1U;
            menu->field = 0U;
        }
        else if (event == MENU_EVENT_PLUS)
            menu->item = (menu_item_t)(((uint8_t)menu->item + 1U) % (uint8_t)MENU_ITEM_COUNT);
        else if (event == MENU_EVENT_MINUS)
            menu->item = (menu->item == MENU_ITEM_TIME) ? (menu_item_t)(MENU_ITEM_COUNT - 1) : (menu_item_t)((uint8_t)menu->item - 1U);
        return;
    }

    if (event == MENU_EVENT_OK)
    {
        menu->field++;
        if (menu->field >= field_count(menu->item))
        {
            menu->field = 0U;
            menu->editing = 0U;
        }
        return;
    }

    if (event == MENU_EVENT_PLUS) adjust_current(menu, clock, settings, 1);
    else if (event == MENU_EVENT_MINUS) adjust_current(menu, clock, settings, -1);
}

uint8_t menu_take_save_request(menu_state_t *menu)
{
    uint8_t requested = menu->save_requested;
    menu->save_requested = 0U;
    return requested;
}

const char *menu_item_label(menu_item_t item)
{
    static const char labels[] = "ZEIDATDSTCALES UHRREGNGTDEMMINLED";
    return labels + ((uint8_t)item * 3U);
}

const char *menu_region_label(uint8_t word_mode)
{
    static const char labels[] = "OSTWESRUHSCHZUF";
    return labels + (word_mode * 3U);
}

int16_t menu_item_value(const menu_state_t *menu, const clock_state_t *clock,
                        const wordclock_settings_t *settings)
{
    switch (menu->item)
    {
        case MENU_ITEM_TIME:
            if (menu->field == 0U) return (int16_t)clock->hour;
            if (menu->field == 1U) return (int16_t)clock->minute;
            return (int16_t)clock->second;
        case MENU_ITEM_DATE:
            if (menu->field == 0U) return (int16_t)clock->day;
            if (menu->field == 1U) return (int16_t)clock->month;
            return (int16_t)(clock->year % 100U);
        case MENU_ITEM_DST: return (int16_t)clock->dst_enabled;
        case MENU_ITEM_CAL: return clock->correction_ppm;
        case MENU_ITEM_ES_IST: return (int16_t)settings->es_ist_enabled;
        case MENU_ITEM_UHR: return (int16_t)settings->uhr_mode;
        case MENU_ITEM_REGION: return (int16_t)settings->word_mode;
        case MENU_ITEM_NIGHT:
            if (menu->field == 0U) return (int16_t)settings->night_enabled;
            if (menu->field == 2U) return (int16_t)settings->night_off_hour;
            if (menu->field == 3U) return (int16_t)settings->night_off_minute;
            if (menu->field == 5U) return (int16_t)settings->night_on_hour;
            if (menu->field == 6U) return (int16_t)settings->night_on_minute;
            return 0;
        case MENU_ITEM_DEMO: return (int16_t)settings->demo_enabled;
        case MENU_ITEM_LED: return (int16_t)settings->led_mode;
        case MENU_ITEM_LED_TEST: return (int16_t)settings->led_test_mode;
        default: return 0;
    }
}
