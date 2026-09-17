#include "display_control.h"

static uint16_t minute_of_day(uint8_t hour, uint8_t minute)
{
    return (uint16_t)hour * 60U + (uint16_t)minute;
}

uint8_t display_night_active(const clock_state_t *clock, const wordclock_settings_t *settings)
{
    uint16_t now;
    uint16_t off;
    uint16_t on;

    if (!settings->night_enabled)
        return 0U;

    now = minute_of_day(clock->hour, clock->minute);
    off = minute_of_day(settings->night_off_hour, settings->night_off_minute);
    on = minute_of_day(settings->night_on_hour, settings->night_on_minute);

    if (off == on)
        return 0U;

    if (off < on)
        return (uint8_t)(now >= off && now < on);

    return (uint8_t)(now >= off || now < on);
}

uint8_t display_uhr_visible(const wordclock_settings_t *settings, uint8_t exact_block)
{
    if (settings->uhr_mode == (uint8_t)UHR_MODE_ALWAYS)
        return 1U;
    if (settings->uhr_mode == (uint8_t)UHR_MODE_EXACT)
        return exact_block ? 1U : 0U;
    return 0U;
}

uint16_t display_demo_start_minute(const clock_state_t *clock)
{
    uint16_t now = minute_of_day(clock->hour, clock->minute);
    return (uint16_t)((now / 5U) * 5U);
}

uint16_t display_demo_advance(uint16_t minute_of_day_value)
{
    minute_of_day_value = (uint16_t)(minute_of_day_value + 5U);
    if (minute_of_day_value >= 1440U)
        minute_of_day_value = 0U;
    return minute_of_day_value;
}

void display_demo_time(uint16_t minute_of_day_value, uint8_t *hour, uint8_t *minute)
{
    minute_of_day_value %= 1440U;
    *hour = (uint8_t)(minute_of_day_value / 60U);
    *minute = (uint8_t)(minute_of_day_value % 60U);
}
