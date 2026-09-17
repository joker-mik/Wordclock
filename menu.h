#ifndef WORDCLOCK_MENU_H
#define WORDCLOCK_MENU_H

#include <stdint.h>
#include "clock_core.h"
#include "wordclock_settings.h"

typedef enum
{
    MENU_ITEM_TIME = 0,
    MENU_ITEM_DATE,
    MENU_ITEM_DST,
    MENU_ITEM_CAL,
    MENU_ITEM_ES_IST,
    MENU_ITEM_UHR,
    MENU_ITEM_REGION,
    MENU_ITEM_NIGHT,
    MENU_ITEM_DEMO,
    MENU_ITEM_LED_TEST,
    MENU_ITEM_COUNT
} menu_item_t;

typedef enum
{
    MENU_EVENT_NONE = 0,
    MENU_EVENT_MINUS,
    MENU_EVENT_OK,
    MENU_EVENT_PLUS,
    MENU_EVENT_LONG_OK,
    MENU_EVENT_MINUS_FAST,
    MENU_EVENT_PLUS_FAST
} menu_event_t;

typedef struct
{
    uint8_t active;
    uint8_t editing;
    uint8_t field;
    uint8_t save_requested;
    menu_item_t item;
} menu_state_t;

void menu_init(menu_state_t *menu);
void menu_handle_event(menu_state_t *menu, clock_state_t *clock,
                       wordclock_settings_t *settings, menu_event_t event);
void menu_exit_and_save(menu_state_t *menu);
uint8_t menu_take_save_request(menu_state_t *menu);
const char *menu_item_label(menu_item_t item);
const char *menu_region_label(uint8_t word_mode);
int16_t menu_item_value(const menu_state_t *menu, const clock_state_t *clock,
                        const wordclock_settings_t *settings);

#endif
