#include "button_input.h"

#define BUTTON_DEBOUNCE_TICKS 3U
#define BUTTON_OK_LONG_TICKS 100U
#define BUTTON_REPEAT_DELAY_TICKS 50U
#define BUTTON_REPEAT_INTERVAL_TICKS 8U

static void debounce_init(button_debounce_t *button, uint8_t pressed)
{
    button->stable = pressed ? 1U : 0U;
    button->candidate = button->stable;
    button->count = 0U;
}

static uint8_t debounce_update(button_debounce_t *button, uint8_t pressed,
                               uint8_t *changed)
{
    uint8_t value = pressed ? 1U : 0U;

    *changed = 0U;

    if (value != button->candidate)
    {
        button->candidate = value;
        button->count = 1U;
    }
    else if (button->count < BUTTON_DEBOUNCE_TICKS)
    {
        button->count++;
    }

    if (button->count >= BUTTON_DEBOUNCE_TICKS &&
        button->stable != button->candidate)
    {
        button->stable = button->candidate;
        *changed = 1U;
    }

    return button->stable;
}

static uint8_t repeat_due(uint8_t stable, uint8_t changed, uint8_t *hold_ticks)
{
    if (changed)
    {
        *hold_ticks = 0U;
        return 0U;
    }

    if (!stable)
    {
        *hold_ticks = 0U;
        return 0U;
    }

    if (*hold_ticks < 0xFFU)
        (*hold_ticks)++;

    if (*hold_ticks < BUTTON_REPEAT_DELAY_TICKS)
        return 0U;

    return (uint8_t)((uint8_t)(*hold_ticks - BUTTON_REPEAT_DELAY_TICKS) %
                     BUTTON_REPEAT_INTERVAL_TICKS == 0U);
}

void button_input_init(button_input_t *buttons,
                       uint8_t minus_pressed,
                       uint8_t ok_pressed,
                       uint8_t plus_pressed)
{
    debounce_init(&buttons->minus_button, minus_pressed);
    debounce_init(&buttons->ok_button, ok_pressed);
    debounce_init(&buttons->plus_button, plus_pressed);
    buttons->ok_hold_ticks = 0U;
    buttons->minus_hold_ticks = 0U;
    buttons->plus_hold_ticks = 0U;
    buttons->ok_long_sent = 0U;
}

button_event_t button_input_sample(button_input_t *buttons,
                                  uint8_t minus_pressed,
                                  uint8_t ok_pressed,
                                  uint8_t plus_pressed)
{
    uint8_t minus_changed;
    uint8_t ok_changed;
    uint8_t plus_changed;
    uint8_t minus_stable;
    uint8_t ok_stable;
    uint8_t plus_stable;
    uint8_t minus_repeat;
    uint8_t plus_repeat;

    minus_stable = debounce_update(&buttons->minus_button, minus_pressed,
                                   &minus_changed);
    ok_stable = debounce_update(&buttons->ok_button, ok_pressed, &ok_changed);
    plus_stable = debounce_update(&buttons->plus_button, plus_pressed,
                                  &plus_changed);

    minus_repeat = repeat_due(minus_stable, minus_changed,
                              &buttons->minus_hold_ticks);
    plus_repeat = repeat_due(plus_stable, plus_changed,
                             &buttons->plus_hold_ticks);

    if (ok_changed && ok_stable)
    {
        buttons->ok_hold_ticks = 0U;
        buttons->ok_long_sent = 0U;
    }

    if (ok_stable)
    {
        if (buttons->ok_hold_ticks < 0xFFFFU)
            buttons->ok_hold_ticks++;

        if (!buttons->ok_long_sent &&
            buttons->ok_hold_ticks >= BUTTON_OK_LONG_TICKS)
        {
            buttons->ok_long_sent = 1U;
            return BUTTON_EVENT_OK_LONG;
        }
    }
    else if (ok_changed)
    {
        if (!buttons->ok_long_sent)
            return BUTTON_EVENT_OK_SHORT;
    }

    if (minus_changed && minus_stable)
        return BUTTON_EVENT_MINUS;

    if (plus_changed && plus_stable)
        return BUTTON_EVENT_PLUS;

    if (minus_repeat)
        return BUTTON_EVENT_MINUS_REPEAT;

    if (plus_repeat)
        return BUTTON_EVENT_PLUS_REPEAT;

    return BUTTON_EVENT_NONE;
}
