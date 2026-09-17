#include <assert.h>
#include <stdio.h>

#include "../button_input.h"

static button_event_t sample_n(button_input_t *b, uint8_t minus, uint8_t ok,
                               uint8_t plus, unsigned count)
{
    button_event_t event = BUTTON_EVENT_NONE;
    unsigned i;
    for (i = 0U; i < count; ++i)
    {
        button_event_t current = button_input_sample(b, minus, ok, plus);
        if (current != BUTTON_EVENT_NONE)
            event = current;
    }
    return event;
}

static unsigned count_events(button_input_t *b, uint8_t minus, uint8_t ok,
                             uint8_t plus, unsigned count,
                             button_event_t expected)
{
    unsigned events = 0U;
    unsigned i;
    for (i = 0U; i < count; ++i)
    {
        if (button_input_sample(b, minus, ok, plus) == expected)
            events++;
    }
    return events;
}

static void test_minus_plus_auto_repeat(void)
{
    button_input_t b;
    button_input_init(&b, 0U, 0U, 0U);

    assert(sample_n(&b, 1U, 0U, 0U, 3U) == BUTTON_EVENT_MINUS);
    assert(sample_n(&b, 1U, 0U, 0U, 49U) == BUTTON_EVENT_NONE);
    assert(button_input_sample(&b, 1U, 0U, 0U) == BUTTON_EVENT_MINUS_REPEAT);
    assert(count_events(&b, 1U, 0U, 0U, 100U, BUTTON_EVENT_MINUS_REPEAT) == 4U);
    assert(sample_n(&b, 0U, 0U, 0U, 3U) == BUTTON_EVENT_NONE);

    assert(sample_n(&b, 0U, 0U, 1U, 3U) == BUTTON_EVENT_PLUS);
    assert(sample_n(&b, 0U, 0U, 1U, 49U) == BUTTON_EVENT_NONE);
    assert(button_input_sample(&b, 0U, 0U, 1U) == BUTTON_EVENT_PLUS_REPEAT);
    assert(count_events(&b, 0U, 0U, 1U, 100U, BUTTON_EVENT_PLUS_REPEAT) == 4U);
    assert(sample_n(&b, 0U, 0U, 0U, 3U) == BUTTON_EVENT_NONE);
}

static void test_repeat_delay_restarts_after_release(void)
{
    button_input_t b;
    button_input_init(&b, 0U, 0U, 0U);

    assert(sample_n(&b, 0U, 0U, 1U, 3U) == BUTTON_EVENT_PLUS);
    assert(sample_n(&b, 0U, 0U, 1U, 30U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 0U, 0U, 3U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 0U, 1U, 3U) == BUTTON_EVENT_PLUS);
    assert(sample_n(&b, 0U, 0U, 1U, 30U) == BUTTON_EVENT_NONE);
}

static void test_ok_short_on_release(void)
{
    button_input_t b;
    button_input_init(&b, 0U, 0U, 0U);

    assert(sample_n(&b, 0U, 1U, 0U, 3U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 1U, 0U, 20U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 0U, 0U, 3U) == BUTTON_EVENT_OK_SHORT);
}

static void test_ok_long_once_without_short(void)
{
    button_input_t b;
    button_input_init(&b, 0U, 0U, 0U);

    assert(sample_n(&b, 0U, 1U, 0U, 3U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 1U, 0U, 99U) == BUTTON_EVENT_OK_LONG);
    assert(sample_n(&b, 0U, 1U, 0U, 20U) == BUTTON_EVENT_NONE);
    assert(sample_n(&b, 0U, 0U, 0U, 3U) == BUTTON_EVENT_NONE);
}

int main(void)
{
    test_minus_plus_auto_repeat();
    test_repeat_delay_restarts_after_release();
    test_ok_short_on_release();
    test_ok_long_once_without_short();
    puts("button input tests passed");
    return 0;
}
