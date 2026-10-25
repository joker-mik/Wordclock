#include "clock_core.h"

uint8_t clock_is_leap_year(uint16_t year)
{
    return (uint8_t)((year % 4U) == 0U);
}

uint8_t clock_days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };

    if (month < 1U || month > 12U)
        return 31U;

    if (month == 2U && clock_is_leap_year(year))
        return 29U;

    return days[month - 1U];
}

uint8_t clock_day_of_week(uint16_t year, uint8_t month, uint8_t day)
{
    uint16_t y = year;
    uint8_t m = month;
    uint16_t result;

    if (m < 3U)
    {
        m = (uint8_t)(m + 12U);
        y--;
    }

    /* Zeller's congruence, converted to 0=Sunday. Valid for Gregorian dates. */
    result = (uint16_t)(day + (13U * (uint16_t)(m + 1U)) / 5U + (y % 100U)
             + (y % 100U) / 4U + (y / 100U) / 4U + 5U * (y / 100U));
    return (uint8_t)((result + 6U) % 7U);
}

uint8_t clock_last_sunday(uint16_t year, uint8_t month)
{
    uint8_t last = clock_days_in_month(year, month);
    uint8_t dow = clock_day_of_week(year, month, last);
    return (uint8_t)(last - dow);
}

void clock_normalize_date(clock_state_t *clock)
{
    uint8_t max_day;

    if (clock->year < 2000U) clock->year = 2000U;
    if (clock->year > 2099U) clock->year = 2099U;
    if (clock->month < 1U) clock->month = 1U;
    if (clock->month > 12U) clock->month = 12U;

    max_day = clock_days_in_month(clock->year, clock->month);
    if (clock->day < 1U) clock->day = 1U;
    if (clock->day > max_day) clock->day = max_day;

    if (clock->hour > 23U) clock->hour = 23U;
    if (clock->minute > 59U) clock->minute = 59U;
    if (clock->second > 59U) clock->second = 59U;
}

static void clock_advance_day(clock_state_t *clock)
{
    clock->day++;
    if (clock->day > clock_days_in_month(clock->year, clock->month))
    {
        clock->day = 1U;
        clock->month++;
        if (clock->month > 12U)
        {
            clock->month = 1U;
            clock->year++;
            if (clock->year > 2099U)
                clock->year = 2000U;
        }
    }
}

/* Derive the EU CET/CEST state after manual time/date changes or a day change.
   The repeated 02:00 hour on the last Sunday in October is ambiguous, so
   preserve the current state there to avoid a second fall-back. */
void clock_sync_dst_state(clock_state_t *clock)
{
    uint8_t transition_day;

    if (!clock->dst_enabled)
    {
        clock->dst_active = 0U;
        return;
    }

    if (clock->month < 3U || clock->month > 10U)
        clock->dst_active = 0U;
    else if (clock->month > 3U && clock->month < 10U)
        clock->dst_active = 1U;
    else if (clock->month == 3U)
    {
        transition_day = clock_last_sunday(clock->year, 3U);
        clock->dst_active = (uint8_t)(clock->day > transition_day ||
            (clock->day == transition_day && clock->hour >= 3U));
    }
    else
    {
        transition_day = clock_last_sunday(clock->year, 10U);
        if (clock->day < transition_day ||
            (clock->day == transition_day && clock->hour < 2U))
            clock->dst_active = 1U;
        else if (clock->day > transition_day ||
                 (clock->day == transition_day && clock->hour >= 3U))
            clock->dst_active = 0U;
    }
}

void clock_update_dst(clock_state_t *clock)
{
    uint8_t transition_day;

    if (!clock->dst_enabled)
        return;

    if (!clock->dst_active && clock->month == 3U)
    {
        transition_day = clock_last_sunday(clock->year, 3U);
        if (clock->day == transition_day && clock->hour == 2U)
        {
            clock->hour = 3U;
            clock->dst_active = 1U;
        }
    }
    else if (clock->dst_active && clock->month == 10U)
    {
        transition_day = clock_last_sunday(clock->year, 10U);
        if (clock->day == transition_day && clock->hour == 3U)
        {
            clock->hour = 2U;
            clock->dst_active = 0U;
        }
    }
}

void clock_advance_second(clock_state_t *clock)
{
    clock->second++;
    if (clock->second < 60U)
        return;

    clock->second = 0U;
    clock->minute++;
    if (clock->minute < 60U)
        return;

    clock->minute = 0U;
    clock->hour++;
    if (clock->hour >= 24U)
    {
        clock->hour = 0U;
        clock_advance_day(clock);
        clock_sync_dst_state(clock);
    }

    clock_update_dst(clock);
}

void clock_tick_1hz(clock_state_t *clock)
{
    uint8_t seconds_to_advance = 1U;

    clock->correction_accumulator += clock->correction_ppm;

    if (clock->correction_accumulator >= 1000000L)
    {
        clock->correction_accumulator -= 1000000L;
        seconds_to_advance = 2U;
    }
    else if (clock->correction_accumulator <= -1000000L)
    {
        clock->correction_accumulator += 1000000L;
        seconds_to_advance = 0U;
    }

    while (seconds_to_advance-- > 0U)
        clock_advance_second(clock);
}
