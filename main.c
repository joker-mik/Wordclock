//------------------------------------------------------------------------------
// Wordclock firmware - based on the original EMSYSTECH LED-Paint example
// Original copyright and non-commercial-use notice retained from the source.
//------------------------------------------------------------------------------

#ifndef F_CPU
#define F_CPU 8000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include "std_c.h"
#include "wordclock_logic.h"
#include "clock_core.h"
#include "config_eeprom.h"
#include "display_control.h"
#include "wordclock_settings.h"
#include "menu.h"
#include "button_input.h"

#define DATA_SET        PORTB |=  (1<<4)
#define DATA_CLR        PORTB &= ~(1<<4)
#define CLK_SET         PORTB |=  (1<<3)
#define CLK_CLR         PORTB &= ~(1<<3)
#define STROBE_SET      PORTB |=  (1<<2)
#define STROBE_CLR      PORTB &= ~(1<<2)

#define BUTTON_OK       (!(PIND & (1<<0)))
#define BUTTON_MINUS    (!(PIND & (1<<1)))
#define BUTTON_PLUS     (!(PIND & (1<<2)))

#define MENU_TIMEOUT_SECONDS 30U
#define SECONDS_DISPLAY_SECONDS 5U

#define CLEAR_ALL do { uint8 _i; for (_i = 0U; _i < 12U; ++_i) render[_i] = 0U; } while (0)
#define WORD_ES_IST           render[0]|=1; render[1]|=1; render[3]|=1; render[4]|=1; render[5]|=1
#define WORD_FUENF            render[7]|=1; render[8]|=1; render[9]|=1; render[10]|=1
#define WORD_ZEHN             render[0]|=0x02; render[1]|=0x02; render[2]|=0x02; render[3]|=0x02
#define WORD_ZWANZIG          render[4]|=0x02; render[5]|=0x02; render[6]|=0x02; render[7]|=0x02; render[8]|=0x02; render[9]|=0x02; render[10]|=0x02
#define WORD_VOR              render[7]|=0x04; render[8]|=0x04; render[9]|=0x04
#define WORD_NACH             render[2]|=0x04; render[3]|=0x04; render[4]|=0x04; render[5]|=0x04
#define WORD_DREIVIERTEL      render[1]|=0x08; render[2]|=0x08; render[3]|=0x08; render[4]|=0x08; render[5]|=0x08; render[6]|=0x08; render[7]|=0x08; render[8]|=0x08; render[9]|=0x08; render[10]|=0x08; render[11]|=0x08
#define WORD_VIERTEL          render[5]|=0x08; render[6]|=0x08; render[7]|=0x08; render[8]|=0x08; render[9]|=0x08; render[10]|=0x08; render[11]|=0x08
#define WORD_DELUEKS          render[3]|=0x10; render[4]|=0x10; render[5]|=0x10; render[6]|=0x10; render[7]|=0x10; render[8]|=0x10
#define WORD_HALB             render[0]|=0x20; render[1]|=0x20; render[2]|=0x20; render[3]|=0x20
#define WORD_11               render[5]|=0x20; render[6]|=0x20; render[7]|=0x20
#define WORD_5                render[7]|=0x20; render[8]|=0x20; render[9]|=0x20; render[10]|=0x20
#define WORD_2                render[1]|=0x40; render[2]|=0x40; render[3]|=0x40; render[4]|=0x40
#define WORD_1                render[3]|=0x40; render[4]|=0x40; render[5]|=0x40
#define WORD_1S               render[3]|=0x40; render[4]|=0x40; render[5]|=0x40; render[6]|=0x40
#define WORD_7                render[6]|=0x40; render[7]|=0x40; render[8]|=0x40; render[9]|=0x40; render[10]|=0x40; render[11]|=0x40
#define WORD_12               render[1]|=0x80; render[2]|=0x80; render[3]|=0x80; render[4]|=0x80; render[5]|=0x80
#define WORD_6                render[7]|=0x80; render[8]|=0x80; render[9]|=0x80; render[10]|=0x80; render[11]|=0x80
#define WORD_10               render[0]|=0x100; render[1]|=0x100; render[2]|=0x100; render[3]|=0x100
#define WORD_9                render[3]|=0x100; render[4]|=0x100; render[5]|=0x100; render[6]|=0x100
#define WORD_8                render[7]|=0x100; render[8]|=0x100; render[9]|=0x100; render[10]|=0x100
#define WORD_3                render[0]|=0x200; render[1]|=0x200; render[2]|=0x200; render[3]|=0x200
#define WORD_4                render[4]|=0x200; render[5]|=0x200; render[6]|=0x200; render[7]|=0x200
#define WORD_UHR              render[9]|=0x200; render[10]|=0x200; render[11]|=0x200

static const uint8 font[40] =
{
    0xFE,0x82,0x82,0xFE, 0x08,0x04,0xFE,0x00,
    0xC4,0xA2,0x92,0x8C, 0x82,0x92,0x92,0x7C,
    0x1E,0x10,0xF8,0x10, 0x9E,0x92,0x92,0x62,
    0x78,0x94,0x92,0x60, 0x02,0xF2,0x0A,0x06,
    0xFE,0x92,0x92,0xFE, 0x9E,0x92,0x92,0xFE
};

static volatile uint16 led[12];
static uint16 render[12];
static uint8 col_cnt;
static uint16 col;
static volatile uint8 pending_seconds;
static volatile uint8 key_flag;
static clock_state_t clock_state;
static wordclock_settings_t settings;
static menu_state_t menu_state;
static button_input_t button_state;
static uint16 demo_minute;
static uint8 startup_seconds;
static uint8 menu_idle_seconds;
static uint8 seconds_display_seconds;
static uint8 led_test_step;

static void set_minute_leds(uint8 count)
{
    PORTD &= ~(1<<3);
    PORTC &= ~(1<<4);
    PORTC &= ~(1<<5);
    PORTB &= ~(1<<5);
    if (count > 0U) PORTD |= (1<<3);
    if (count > 1U) PORTC |= (1<<4);
    if (count > 2U) PORTC |= (1<<5);
    if (count > 3U) PORTB |= (1<<5);
}

static void publish_render(void)
{
    uint8 i;
    uint8 sreg = SREG;
    cli();
    for (i = 0; i < 12; ++i) led[i] = render[i];
    SREG = sreg;
}

static void draw_digit_at(uint8 x, uint8 digit)
{
    uint8 i = (uint8)((digit % 10U) * 4U);
    if (x < 12U) render[x] = font[i];
    if ((uint8)(x + 1U) < 12U) render[x+1U] = font[i+1U];
    if ((uint8)(x + 2U) < 12U) render[x+2U] = font[i+2U];
    if ((uint8)(x + 3U) < 12U) render[x+3U] = font[i+3U];
}

static void draw_two_digits_at(uint8 x, uint8 value)
{
    value %= 100U;
    draw_digit_at(x, (uint8)(value / 10U));
    draw_digit_at((uint8)(x + 5U), (uint8)(value % 10U));
}

static void draw_two_digits(uint8 value)
{
    draw_two_digits_at(1U, value);
}

static void draw_colon(uint8 x)
{
    if (x < 12U) render[x] |= 0x088U;
}

static void draw_dot(uint8 x)
{
    if (x < 12U) render[x] |= 0x100U;
}

static void draw_three_digits(uint16 value, uint8 negative)
{
    value %= 1000U;
    draw_digit_at(0U, (uint8)(value / 100U));
    draw_digit_at(4U, (uint8)((value / 10U) % 10U));
    draw_digit_at(8U, (uint8)(value % 10U));
    if (negative) render[0] |= 0x200U;
}

/* 3x5 glyph packed as column0 | (column1 << 5) | (column2 << 10). */
static uint16 small_glyph(char c)
{
    switch (c)
    {
        case 'A': return 0x78BEU;
        case 'C': return 0x463FU;
        case 'D': return 0x3A3FU;
        case 'E': return 0x46BFU;
        case 'F': return 0x14BFU;
        case 'G': return 0x763FU;
        case 'H': return 0x7C9FU;
        case 'I': return 0x47F1U;
        case 'L': return 0x421FU;
        case 'M': return 0x7CDFU;
        case 'N': return 0x7DDFU;
        case 'O': return 0x7E3FU;
        case 'R': return 0x68BFU;
        case 'S': return 0x76B7U;
        case 'T': return 0x07E1U;
        case 'U': return 0x7E1FU;
        case 'W': return 0x3F0FU;
        case 'Z': return 0x4EB9U;
        default:  return 0U;
    }
}

static void draw_small_char(uint8 x, char c)
{
    uint16 glyph = small_glyph(c);
    uint8 k;
    for (k = 0U; k < 3U; ++k)
        if ((uint8)(x + k) < 12U)
            render[x+k] |= (uint16)(((glyph >> (k*5U)) & 0x1FU) << 2);
}

static void draw_label_text(const char *label)
{
    uint8 len = 0U;
    uint8 x;

    while (label[len] && len < 3U) len++;
    x = (len == 1U) ? 4U : ((len == 2U) ? 2U : 0U);
    if (len > 0U) draw_small_char(x, label[0]);
    if (len > 1U) draw_small_char((uint8)(x + 4U), label[1]);
    if (len > 2U) draw_small_char((uint8)(x + 8U), label[2]);
}

static void draw_menu_label(void)
{
    draw_label_text(menu_item_label(menu_state.item));
}

static void draw_hour_word(const wordclock_view_t *view)
{
    switch (view->display_hour)
    {
        case 1: if (view->use_ein) { WORD_1; } else { WORD_1S; } break;
        case 2: WORD_2; break; case 3: WORD_3; break; case 4: WORD_4; break;
        case 5: WORD_5; break; case 6: WORD_6; break; case 7: WORD_7; break;
        case 8: WORD_8; break; case 9: WORD_9; break; case 10: WORD_10; break;
        case 11: WORD_11; break; default: WORD_12; break;
    }
}

static void draw_phrase(const wordclock_view_t *view)
{
    switch (view->phrase)
    {
        case WC_EXACT: break;
        case WC_FIVE_AFTER: WORD_FUENF; WORD_NACH; break;
        case WC_TEN_AFTER: WORD_ZEHN; WORD_NACH; break;
        case WC_QUARTER_AFTER: WORD_VIERTEL; WORD_NACH; break;
        case WC_TEN_BEFORE_HALF: WORD_ZEHN; WORD_VOR; WORD_HALB; break;
        case WC_FIVE_BEFORE_HALF: WORD_FUENF; WORD_VOR; WORD_HALB; break;
        case WC_HALF: WORD_HALB; break;
        case WC_FIVE_AFTER_HALF: WORD_FUENF; WORD_NACH; WORD_HALB; break;
        case WC_TEN_AFTER_HALF: WORD_ZEHN; WORD_NACH; WORD_HALB; break;
        case WC_QUARTER_BEFORE: WORD_VIERTEL; WORD_VOR; break;
        case WC_QUARTER_NEXT: WORD_VIERTEL; break;
        case WC_THREE_QUARTERS: WORD_DREIVIERTEL; break;
        case WC_TEN_BEFORE: WORD_ZEHN; WORD_VOR; break;
        case WC_FIVE_BEFORE: WORD_FUENF; WORD_VOR; break;
        case WC_TWENTY_AFTER: WORD_ZWANZIG; WORD_NACH; break;
        case WC_TWENTY_BEFORE: WORD_ZWANZIG; WORD_VOR; break;
    }
}

static void draw_word_time(uint8 hour, uint8 minute)
{
    wordclock_view_t view;
    if (settings.es_ist_enabled)
    {
        WORD_ES_IST;
    }
    wordclock_build_view_mode(hour, minute, settings.word_mode, clock_state.day, &view);
    set_minute_leds(view.minute_leds);
    draw_phrase(&view);
    draw_hour_word(&view);
    if (display_uhr_visible(&settings, (uint8)(view.phrase == WC_EXACT)))
    {
        WORD_UHR;
    }
}

static void draw_time_field(void)
{
    if (menu_state.field == 0U)
    {
        draw_two_digits_at(1U, clock_state.hour);
        draw_colon(11U);
    }
    else if (menu_state.field == 1U)
    {
        draw_colon(0U);
        draw_two_digits_at(1U, clock_state.minute);
        draw_colon(11U);
    }
    else
    {
        draw_colon(0U);
        draw_two_digits_at(1U, clock_state.second);
    }
}

static void draw_date_field(void)
{
    if (menu_state.field == 0U)
    {
        draw_two_digits_at(1U, clock_state.day);
        draw_dot(11U);
    }
    else if (menu_state.field == 1U)
    {
        draw_dot(0U);
        draw_two_digits_at(1U, clock_state.month);
        draw_dot(11U);
    }
    else
    {
        draw_dot(0U);
        draw_two_digits_at(1U, (uint8)(clock_state.year % 100U));
    }
}

static void draw_night_field(void)
{
    switch (menu_state.field)
    {
        case 0: draw_two_digits(settings.night_enabled ? 1U : 0U); break;
        case 1: draw_label_text("AUS"); break;
        case 2: draw_two_digits_at(1U, settings.night_off_hour); draw_colon(11U); break;
        case 3: draw_colon(0U); draw_two_digits_at(1U, settings.night_off_minute); break;
        case 4: draw_label_text("AN"); break;
        case 5: draw_two_digits_at(1U, settings.night_on_hour); draw_colon(11U); break;
        default: draw_colon(0U); draw_two_digits_at(1U, settings.night_on_minute); break;
    }
}

static void draw_menu_value(void)
{
    int16_t value;
    if (menu_state.item == MENU_ITEM_TIME) { draw_time_field(); return; }
    if (menu_state.item == MENU_ITEM_DATE) { draw_date_field(); return; }
    if (menu_state.item == MENU_ITEM_NIGHT) { draw_night_field(); return; }
    if (menu_state.item == MENU_ITEM_REGION) { draw_label_text(menu_region_label(settings.word_mode)); return; }

    value = menu_item_value(&menu_state, &clock_state, &settings);
    if (menu_state.item == MENU_ITEM_CAL)
    {
        uint8 negative = (uint8)(value < 0);
        uint16 magnitude = (uint16)(negative ? -value : value);
        draw_three_digits(magnitude, negative);
        return;
    }
    if (value < 0) value = (int16_t)-value;
    draw_two_digits((uint8_t)(value % 100));
}

static void draw_led_test(void)
{
    uint8 i, row, column, pixel;
    switch ((led_test_mode_t)settings.led_test_mode)
    {
        case LED_TEST_ALL:
            for (i = 0U; i < 12U; ++i) render[i] = 0x03FFU;
            break;
        case LED_TEST_ROWS:
            row = (uint8)(led_test_step % 10U);
            for (i = 0U; i < 12U; ++i) render[i] = (uint16)(1U << row);
            break;
        case LED_TEST_COLUMNS:
            column = (uint8)(led_test_step % 12U);
            render[column] = 0x03FFU;
            break;
        case LED_TEST_PIXELS:
            pixel = (uint8)(led_test_step % 120U);
            column = (uint8)(pixel % 12U);
            row = (uint8)(pixel / 12U);
            render[column] = (uint16)(1U << row);
            break;
        case LED_TEST_UHR: WORD_UHR; break;
        default: draw_menu_value(); break;
    }
}

static void draw_time(void)
{
    uint8 demo_hour, demo_min;
    CLEAR_ALL;
    set_minute_leds(0U);

    if (startup_seconds > 0U)
    {
        WORD_DELUEKS;
        publish_render();
        return;
    }

    if (menu_state.active)
    {
        if (!menu_state.editing) draw_menu_label();
        else if (menu_state.item == MENU_ITEM_LED_TEST && settings.led_test_mode != LED_TEST_OFF) draw_led_test();
        else draw_menu_value();
        publish_render();
        return;
    }

    if (seconds_display_seconds > 0U)
    {
        draw_two_digits(clock_state.second);
        publish_render();
        return;
    }

    if (settings.demo_enabled)
    {
        display_demo_time(demo_minute, &demo_hour, &demo_min);
        draw_word_time(demo_hour, demo_min);
        publish_render();
        return;
    }

    if (display_night_active(&clock_state, &settings))
    {
        publish_render();
        return;
    }

    draw_word_time(clock_state.hour, clock_state.minute);
    publish_render();
}

static void init_clock(void)
{
    clock_state.year = 2026U; clock_state.month = 1U; clock_state.day = 1U;
    clock_state.hour = 0U; clock_state.minute = 0U; clock_state.second = 0U;
    clock_state.dst_enabled = CONFIG_DEFAULT_DST_ENABLED;
    clock_state.dst_active = 0U;
    clock_state.correction_ppm = CONFIG_DEFAULT_CAL_PPM;
    clock_state.correction_accumulator = 0L;
}

static void init_settings(void)
{
    settings.es_ist_enabled = CONFIG_DEFAULT_ES_IST_ENABLED;
    settings.uhr_mode = CONFIG_DEFAULT_UHR_MODE;
    settings.word_mode = CONFIG_DEFAULT_WORD_MODE;
    settings.night_enabled = CONFIG_DEFAULT_NIGHT_ENABLED;
    settings.night_off_hour = CONFIG_DEFAULT_NIGHT_OFF_HOUR;
    settings.night_off_minute = CONFIG_DEFAULT_NIGHT_OFF_MINUTE;
    settings.night_on_hour = CONFIG_DEFAULT_NIGHT_ON_HOUR;
    settings.night_on_minute = CONFIG_DEFAULT_NIGHT_ON_MINUTE;
    settings.demo_enabled = 0U;
    settings.led_test_mode = LED_TEST_OFF;
}

static void save_if_requested(void)
{
    if (menu_take_save_request(&menu_state))
        (void)config_eeprom_save(&clock_state, &settings);
}

static void handle_button_event(button_event_t event)
{
    uint8 old_demo = settings.demo_enabled;
    uint8 old_editing = menu_state.editing;
    menu_item_t old_item = menu_state.item;

    if (event == BUTTON_EVENT_NONE) return;
    if (menu_state.active) menu_idle_seconds = 0U;

    if (!menu_state.active)
    {
        if (event == BUTTON_EVENT_OK_SHORT)
        {
            seconds_display_seconds = SECONDS_DISPLAY_SECONDS;
        }
        else if (event == BUTTON_EVENT_OK_LONG)
        {
            seconds_display_seconds = 0U;
            menu_handle_event(&menu_state, &clock_state, &settings, MENU_EVENT_LONG_OK);
            menu_idle_seconds = 0U;
        }
    }
    else
    {
        switch (event)
        {
            case BUTTON_EVENT_MINUS: menu_handle_event(&menu_state, &clock_state, &settings, MENU_EVENT_MINUS); break;
            case BUTTON_EVENT_PLUS: menu_handle_event(&menu_state, &clock_state, &settings, MENU_EVENT_PLUS); break;
            case BUTTON_EVENT_OK_SHORT:
                menu_handle_event(&menu_state, &clock_state, &settings, MENU_EVENT_OK);
                if (old_editing && old_item == MENU_ITEM_LED_TEST) settings.led_test_mode = LED_TEST_OFF;
                break;
            case BUTTON_EVENT_OK_LONG:
                settings.led_test_mode = LED_TEST_OFF;
                menu_handle_event(&menu_state, &clock_state, &settings, MENU_EVENT_LONG_OK);
                break;
            default: break;
        }
    }

    if (menu_state.editing && menu_state.item == MENU_ITEM_LED_TEST &&
        (old_item != MENU_ITEM_LED_TEST || !old_editing || event == BUTTON_EVENT_PLUS || event == BUTTON_EVENT_MINUS))
        led_test_step = 0U;

    if (!old_demo && settings.demo_enabled) demo_minute = display_demo_start_minute(&clock_state);
    save_if_requested();
    draw_time();
}

int main(void)
{
    DDRC = 0x3F;
    DDRD = 0xF8;
    DDRB = 0x3F;
    SFIOR &= ~(1<<PUD);
    PORTD |= (1<<0) | (1<<1) | (1<<2);

    ASSR |= (1<<AS2);
    TCCR2 = (1<<CS22) | (1<<CS20);
    TCCR1A = 0;
    TCCR1B = (1<<WGM12) | (1<<CS10);
    OCR1A = 6667;
    TIMSK = (1<<OCIE1A) | (1<<TOIE2);

    init_clock();
    init_settings();
    (void)config_eeprom_load(&clock_state, &settings);
    menu_init(&menu_state);
    button_input_init(&button_state, BUTTON_MINUS, BUTTON_OK, BUTTON_PLUS);

    startup_seconds = 3U;
    menu_idle_seconds = 0U;
    seconds_display_seconds = 0U;
    led_test_step = 0U;
    demo_minute = display_demo_start_minute(&clock_state);
    draw_time();
    sei();

    while (1)
    {
        if (pending_seconds)
        {
            uint8 sreg = SREG;
            cli(); pending_seconds--; SREG = sreg;
            clock_tick_1hz(&clock_state);

            if (startup_seconds > 0U) startup_seconds--;
            else if (menu_state.active)
            {
                if (menu_state.editing && menu_state.item == MENU_ITEM_LED_TEST && settings.led_test_mode != LED_TEST_OFF)
                    led_test_step++;
                if (menu_idle_seconds < MENU_TIMEOUT_SECONDS) menu_idle_seconds++;
                if (menu_idle_seconds >= MENU_TIMEOUT_SECONDS)
                {
                    settings.led_test_mode = LED_TEST_OFF;
                    menu_exit_and_save(&menu_state);
                    save_if_requested();
                }
            }
            else
            {
                if (seconds_display_seconds > 0U) seconds_display_seconds--;
                if (settings.demo_enabled) demo_minute = display_demo_advance(demo_minute);
            }
            draw_time();
        }

        if (key_flag)
        {
            button_event_t event;
            uint8 sreg = SREG;
            cli(); key_flag = 0U; SREG = sreg;
            event = button_input_sample(&button_state, BUTTON_MINUS, BUTTON_OK, BUTTON_PLUS);
            handle_button_event(event);
        }
    }
}

ISR(TIMER2_OVF_vect)
{
    if (pending_seconds < 255U) pending_seconds++;
}

ISR(TIMER1_COMPA_vect)
{
    col_cnt++;
    if (col_cnt > 11U) { key_flag = 1U; col_cnt = 0U; DATA_CLR; }
    else DATA_SET;
    CLK_SET; CLK_CLR;
    PORTC &= ~0x0F; PORTD &= ~0xF0; PORTB &= ~0x03;
    STROBE_SET; STROBE_CLR;
    col = led[col_cnt];
    PORTC |= col & 0x0F;
    PORTD |= col & 0xF0;
    PORTB |= (col >> 8) & 0x03;
}
