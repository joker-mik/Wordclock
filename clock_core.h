#ifndef CLOCK_CORE_H
#define CLOCK_CORE_H

#include <stdint.h>

typedef struct
{
    uint16_t year;       /* 2000..2099 */
    uint8_t month;       /* 1..12 */
    uint8_t day;         /* 1..31 */
    uint8_t hour;        /* 0..23 */
    uint8_t minute;      /* 0..59 */
    uint8_t second;      /* 0..59 */
    uint8_t dst_enabled; /* automatic EU CET/CEST switch */
    uint8_t dst_active;  /* current state */
    int16_t correction_ppm;
    int32_t correction_accumulator;
} clock_state_t;

uint8_t clock_is_leap_year(uint16_t year);
uint8_t clock_days_in_month(uint16_t year, uint8_t month);
uint8_t clock_day_of_week(uint16_t year, uint8_t month, uint8_t day); /* 0=Sun */
uint8_t clock_last_sunday(uint16_t year, uint8_t month);

void clock_normalize_date(clock_state_t *clock);
void clock_sync_dst_state(clock_state_t *clock);
void clock_advance_second(clock_state_t *clock);
void clock_tick_1hz(clock_state_t *clock);
void clock_update_dst(clock_state_t *clock);

#endif
