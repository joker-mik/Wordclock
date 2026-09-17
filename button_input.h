#ifndef WORDCLOCK_BUTTON_INPUT_H
#define WORDCLOCK_BUTTON_INPUT_H

#include <stdint.h>

typedef enum
{
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_MINUS,
    BUTTON_EVENT_MINUS_REPEAT,
    BUTTON_EVENT_OK_SHORT,
    BUTTON_EVENT_OK_LONG,
    BUTTON_EVENT_PLUS,
    BUTTON_EVENT_PLUS_REPEAT
} button_event_t;

typedef struct
{
    uint8_t stable;
    uint8_t candidate;
    uint8_t count;
} button_debounce_t;

typedef struct
{
    button_debounce_t minus_button;
    button_debounce_t ok_button;
    button_debounce_t plus_button;
    uint16_t ok_hold_ticks;
    uint8_t minus_hold_ticks;
    uint8_t plus_hold_ticks;
    uint8_t ok_long_sent;
} button_input_t;

/* Called once with the current raw button levels (1 = pressed). */
void button_input_init(button_input_t *buttons,
                       uint8_t minus_pressed,
                       uint8_t ok_pressed,
                       uint8_t plus_pressed);

/*
 * Call at approximately 100 Hz.
 * Inputs are logical pressed states (1 = pressed, 0 = released).
 * Minus/plus emit a normal event once when pressed, then a distinct repeat
 * event after about 0.5 s and roughly four times per second while held.
 * OK emits short on release or long after about 1 s.
 */
button_event_t button_input_sample(button_input_t *buttons,
                                  uint8_t minus_pressed,
                                  uint8_t ok_pressed,
                                  uint8_t plus_pressed);

#endif
