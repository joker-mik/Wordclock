#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>

/*
 * Wordclock button pin scanner
 *
 * Keeps the existing 10x12 LED matrix alive and watches only pins that are
 * inputs in the current Wordclock hardware setup. All candidates use the
 * ATmega8 internal pull-up and are therefore expected to be pulled to GND by
 * a pressed button.
 *
 * Candidate pins:
 *   PD0, PD1, PD2, PD3, PC4, PC5, PB5
 *
 * PB0..PB4, PC0..PC3 and PD4..PD7 are used by the LED matrix / shift register.
 * PB6/PB7 are intentionally not touched because they may be used by the
 * asynchronous 32.768 kHz clock crystal. PC6/RESET is intentionally not used.
 */

#define DATA_SET       (PORTB |=  (1U << PB4))
#define DATA_CLR       (PORTB &= ~(1U << PB4))
#define CLK_SET        (PORTB |=  (1U << PB3))
#define CLK_CLR        (PORTB &= ~(1U << PB3))
#define STROBE_SET     (PORTB |=  (1U << PB2))
#define STROBE_CLR     (PORTB &= ~(1U << PB2))

#define CANDIDATE_COUNT 7U
#define DEBOUNCE_TICKS  3U
#define STARTUP_TICKS   50U
#define HOLD_TICKS      250U

typedef enum
{
    PIN_D0 = 0,
    PIN_D1,
    PIN_D2,
    PIN_D3,
    PIN_C4,
    PIN_C5,
    PIN_B5
} candidate_pin_t;

typedef struct
{
    uint8_t last_raw;
    uint8_t stable;
    uint8_t count;
} debounce_t;

static volatile uint16_t display_led[12];
static volatile uint8_t column_index;
static volatile uint8_t sample_tick;

static const uint8_t glyph_B[5]    = {0x7F, 0x49, 0x49, 0x49, 0x36};
static const uint8_t glyph_C[5]    = {0x3E, 0x41, 0x41, 0x41, 0x22};
static const uint8_t glyph_D[5]    = {0x7F, 0x41, 0x41, 0x22, 0x1C};
static const uint8_t glyph_0[5]    = {0x3E, 0x45, 0x49, 0x51, 0x3E};
static const uint8_t glyph_1[5]    = {0x00, 0x21, 0x7F, 0x01, 0x00};
static const uint8_t glyph_2[5]    = {0x23, 0x45, 0x49, 0x51, 0x21};
static const uint8_t glyph_3[5]    = {0x22, 0x41, 0x49, 0x49, 0x36};
static const uint8_t glyph_4[5]    = {0x0C, 0x14, 0x24, 0x7F, 0x04};
static const uint8_t glyph_5[5]    = {0x72, 0x51, 0x51, 0x51, 0x4E};
static const uint8_t glyph_dash[5] = {0x08, 0x08, 0x08, 0x08, 0x08};

static void clear_buffer(uint16_t *buffer)
{
    uint8_t i;
    for (i = 0; i < 12U; ++i)
    {
        buffer[i] = 0U;
    }
}

static void draw_glyph(uint16_t *buffer, uint8_t x, const uint8_t *glyph)
{
    uint8_t i;
    for (i = 0; i < 5U; ++i)
    {
        if ((uint8_t)(x + i) < 12U)
        {
            /* Center the 7-pixel glyph vertically in the 10-pixel matrix. */
            buffer[x + i] |= ((uint16_t)glyph[i] << 1);
        }
    }
}

static const uint8_t *digit_glyph(uint8_t digit)
{
    switch (digit)
    {
        case 0U: return glyph_0;
        case 1U: return glyph_1;
        case 2U: return glyph_2;
        case 3U: return glyph_3;
        case 4U: return glyph_4;
        default: return glyph_5;
    }
}

static void publish_buffer(const uint16_t *buffer)
{
    uint8_t i;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        for (i = 0; i < 12U; ++i)
        {
            display_led[i] = buffer[i];
        }
    }
}

static void show_ready(void)
{
    uint16_t buffer[12];
    clear_buffer(buffer);
    draw_glyph(buffer, 0U, glyph_dash);
    draw_glyph(buffer, 6U, glyph_dash);
    publish_buffer(buffer);
}

static void show_pin(candidate_pin_t pin)
{
    uint16_t buffer[12];
    const uint8_t *letter;
    uint8_t number;

    switch (pin)
    {
        case PIN_D0: letter = glyph_D; number = 0U; break;
        case PIN_D1: letter = glyph_D; number = 1U; break;
        case PIN_D2: letter = glyph_D; number = 2U; break;
        case PIN_D3: letter = glyph_D; number = 3U; break;
        case PIN_C4: letter = glyph_C; number = 4U; break;
        case PIN_C5: letter = glyph_C; number = 5U; break;
        default:     letter = glyph_B; number = 5U; break;
    }

    clear_buffer(buffer);
    draw_glyph(buffer, 0U, letter);
    draw_glyph(buffer, 6U, digit_glyph(number));
    publish_buffer(buffer);
}

static uint8_t raw_pressed(candidate_pin_t pin)
{
    switch (pin)
    {
        case PIN_D0: return (PIND & (1U << PD0)) ? 0U : 1U;
        case PIN_D1: return (PIND & (1U << PD1)) ? 0U : 1U;
        case PIN_D2: return (PIND & (1U << PD2)) ? 0U : 1U;
        case PIN_D3: return (PIND & (1U << PD3)) ? 0U : 1U;
        case PIN_C4: return (PINC & (1U << PC4)) ? 0U : 1U;
        case PIN_C5: return (PINC & (1U << PC5)) ? 0U : 1U;
        default:     return (PINB & (1U << PB5)) ? 0U : 1U;
    }
}

static void init_hardware(void)
{
    uint8_t i;

    /* Existing matrix outputs; all candidate button pins stay inputs. */
    DDRC = 0x0FU;
    DDRD = 0xF0U;
    DDRB = 0x1FU;

    /* Enable global pull-ups and then pull up every candidate input. */
    SFIOR &= (uint8_t)~(1U << PUD);
    PORTD |= (1U << PD0) | (1U << PD1) | (1U << PD2) | (1U << PD3);
    PORTC |= (1U << PC4) | (1U << PC5);
    PORTB |= (1U << PB5);

    for (i = 0U; i < 12U; ++i)
    {
        display_led[i] = 0U;
    }

    /* 8 MHz / (6667 + 1) ~= 1.2 kHz -> about 100 Hz full matrix refresh. */
    TCCR1A = 0U;
    TCCR1B = (1U << WGM12) | (1U << CS10);
    OCR1A = 6667U;
    TCNT1 = 0U;
    TIMSK = (1U << OCIE1A);
}

int main(void)
{
    debounce_t debounce[CANDIDATE_COUNT];
    uint16_t startup_ticks = 0U;
    uint16_t hold_ticks = 0U;
    int8_t last_pin = -1;
    uint8_t i;

    init_hardware();

    for (i = 0U; i < CANDIDATE_COUNT; ++i)
    {
        uint8_t raw = raw_pressed((candidate_pin_t)i);
        debounce[i].last_raw = raw;
        debounce[i].stable = raw;
        debounce[i].count = 0U;
    }

    show_ready();
    sei();

    for (;;)
    {
        if (sample_tick)
        {
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
            {
                sample_tick = 0U;
            }

            if (startup_ticks < STARTUP_TICKS)
            {
                ++startup_ticks;
            }

            for (i = 0U; i < CANDIDATE_COUNT; ++i)
            {
                uint8_t raw = raw_pressed((candidate_pin_t)i);

                if (raw == debounce[i].last_raw)
                {
                    if (debounce[i].count < DEBOUNCE_TICKS)
                    {
                        ++debounce[i].count;
                    }
                }
                else
                {
                    debounce[i].last_raw = raw;
                    debounce[i].count = 0U;
                }

                if ((debounce[i].count >= DEBOUNCE_TICKS) &&
                    (debounce[i].stable != raw))
                {
                    debounce[i].stable = raw;

                    /* Report only a new press, not the release. */
                    if ((startup_ticks >= STARTUP_TICKS) && raw)
                    {
                        last_pin = (int8_t)i;
                        hold_ticks = HOLD_TICKS;
                        show_pin((candidate_pin_t)i);
                    }
                }
            }

            if (hold_ticks > 0U)
            {
                --hold_ticks;
            }
            else if (last_pin >= 0)
            {
                last_pin = -1;
                show_ready();
            }
        }
    }
}

ISR(TIMER1_COMPA_vect)
{
    uint16_t column;

    ++column_index;
    if (column_index > 11U)
    {
        sample_tick = 1U;
        column_index = 0U;
        DATA_CLR;
    }
    else
    {
        DATA_SET;
    }

    CLK_SET;
    CLK_CLR;

    PORTC &= (uint8_t)~0x0FU;
    PORTD &= (uint8_t)~0xF0U;
    PORTB &= (uint8_t)~0x03U;

    STROBE_SET;
    STROBE_CLR;

    column = display_led[column_index];
    PORTC |= (uint8_t)(column & 0x0FU);
    PORTD |= (uint8_t)(column & 0xF0U);
    PORTB |= (uint8_t)((column >> 8) & 0x03U);
}
