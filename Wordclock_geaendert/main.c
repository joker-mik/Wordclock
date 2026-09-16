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
#include "uart.h"
#include "wordclock_logic.h"
#include "clock_core.h"
#include "config_eeprom.h"
#include "display_control.h"
#include "wordclock_settings.h"

//=== Portpins ===
#define DATA_SET        PORTB |=  (1<<4)
#define DATA_CLR        PORTB &= ~(1<<4)
#define CLK_SET         PORTB |=  (1<<3)
#define CLK_CLR         PORTB &= ~(1<<3)
#define STROBE_SET      PORTB |=  (1<<2)
#define STROBE_CLR      PORTB &= ~(1<<2)
#define BUTTON          (!(PIND & (1<<2)))

//=== Pixels ===
#define CLEAR_ALL            render[0]=0; render[1]=0; render[2]=0; render[3]=0; render[4]=0; render[5]=0; render[6]=0; render[7]=0; render[8]=0; render[9]=0; render[10]=0; render[11]=0
#define WORD_ES_IST           render[0]|=1; render[1]|=1; render[3]|=1; render[4]|=1; render[5]|=1
#define WORD_FUENF            render[7]|=1; render[8]|=1; render[9]|=1; render[10]|=1
#define WORD_ZEHN             render[0]|=0x02; render[1]|=0x02; render[2]|=0x02; render[3]|=0x02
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
    0xFE,0x82,0x82,0xFE,
    0x08,0x04,0xFE,0x00,
    0xC4,0xA2,0x92,0x8C,
    0x82,0x92,0x92,0x7C,
    0x1E,0x10,0xF8,0x10,
    0x9E,0x92,0x92,0x62,
    0x78,0x94,0x92,0x60,
    0x02,0xF2,0x0A,0x06,
    0xFE,0x92,0x92,0xFE,
    0x9E,0x92,0x92,0xFE
};

static volatile uint16 led[12];
static uint16 render[12];
static uint8 col_cnt;
static uint16 col;
static uint8 button_mem;
static uint8 time_setup;
static uint8 time_setup_cnt0;
static uint8 time_setup_cnt1;
static volatile uint8 pending_seconds;
static volatile uint8 key_flag;
static clock_state_t clock_state;
static wordclock_settings_t settings;
static uint16 demo_minute;
static uint8 startup_seconds;

static void publish_render(void)
{
    uint8 i;
    uint8 sreg = SREG;

    cli();
    for (i = 0; i < 12; ++i)
        led[i] = render[i];
    SREG = sreg;
}

static void draw_hour_word(const wordclock_view_t *view)
{
    switch (view->display_hour)
    {
        case 1:  if (view->use_ein) { WORD_1; } else { WORD_1S; } break;
        case 2:  WORD_2;  break;
        case 3:  WORD_3;  break;
        case 4:  WORD_4;  break;
        case 5:  WORD_5;  break;
        case 6:  WORD_6;  break;
        case 7:  WORD_7;  break;
        case 8:  WORD_8;  break;
        case 9:  WORD_9;  break;
        case 10: WORD_10; break;
        case 11: WORD_11; break;
        default: WORD_12; break;
    }
}

static void draw_phrase(const wordclock_view_t *view)
{
    switch (view->phrase)
    {
        case WC_EXACT:            break;
        case WC_FIVE_AFTER:       WORD_FUENF; WORD_NACH; break;
        case WC_TEN_AFTER:        WORD_ZEHN; WORD_NACH; break;
        case WC_QUARTER:          WORD_VIERTEL; break;
        case WC_TEN_BEFORE_HALF:  WORD_ZEHN; WORD_VOR; WORD_HALB; break;
        case WC_FIVE_BEFORE_HALF: WORD_FUENF; WORD_VOR; WORD_HALB; break;
        case WC_HALF:             WORD_HALB; break;
        case WC_FIVE_AFTER_HALF:  WORD_FUENF; WORD_NACH; WORD_HALB; break;
        case WC_TEN_AFTER_HALF:   WORD_ZEHN; WORD_NACH; WORD_HALB; break;
        case WC_THREE_QUARTERS:   WORD_DREIVIERTEL; break;
        case WC_TEN_BEFORE:       WORD_ZEHN; WORD_VOR; break;
        case WC_FIVE_BEFORE:      WORD_FUENF; WORD_VOR; break;
    }
}

static void draw_word_time(uint8 hour, uint8 minute)
{
    wordclock_view_t view;

    if (settings.es_ist_enabled)
        WORD_ES_IST;

    wordclock_build_view(hour, minute, &view);
    draw_phrase(&view);
    draw_hour_word(&view);

    if (display_uhr_visible(&settings, (uint8)(view.phrase == WC_EXACT)))
        WORD_UHR;
}

static void draw_time(void)
{
    uint8 i;
    uint8 demo_hour;
    uint8 demo_min;

    CLEAR_ALL;

    if (startup_seconds > 0U)
    {
        WORD_DELUEKS;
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

    if (time_setup == 2)
    {
        i = (uint8)((clock_state.hour / 10U) * 4U);
        render[0] = font[i]; render[1] = font[i+1];
        render[2] = font[i+2]; render[3] = font[i+3];
        i = (uint8)((clock_state.hour % 10U) * 4U);
        render[5] = font[i]; render[6] = font[i+1];
        render[7] = font[i+2]; render[8] = font[i+3];
        if (clock_state.second & 1U) render[10] = 0x44;
        else render[11] = 0x44;
    }
    else if (time_setup == 1)
    {
        if (clock_state.second & 1U) render[0] = 0x44;
        else render[1] = 0x44;
        i = (uint8)((clock_state.minute / 10U) * 4U);
        render[3] = font[i]; render[4] = font[i+1];
        render[5] = font[i+2]; render[6] = font[i+3];
        i = (uint8)((clock_state.minute % 10U) * 4U);
        render[8] = font[i]; render[9] = font[i+1];
        render[10] = font[i+2]; render[11] = font[i+3];
    }
    else
    {
        draw_word_time(clock_state.hour, clock_state.minute);
        /* minute LEDs will use minute % 5 after the real output pins are known. */
    }

    publish_render();
}

static void init_clock(void)
{
    clock_state.year = 2026U;
    clock_state.month = 1U;
    clock_state.day = 1U;
    clock_state.hour = 0U;
    clock_state.minute = 0U;
    clock_state.second = 0U;
    clock_state.dst_enabled = CONFIG_DEFAULT_DST_ENABLED;
    clock_state.dst_active = 0U;
    clock_state.correction_ppm = CONFIG_DEFAULT_CAL_PPM;
    clock_state.correction_accumulator = 0L;
}

static void init_settings(void)
{
    settings.es_ist_enabled = CONFIG_DEFAULT_ES_IST_ENABLED;
    settings.uhr_mode = CONFIG_DEFAULT_UHR_MODE;
    settings.night_enabled = CONFIG_DEFAULT_NIGHT_ENABLED;
    settings.night_off_hour = CONFIG_DEFAULT_NIGHT_OFF_HOUR;
    settings.night_off_minute = CONFIG_DEFAULT_NIGHT_OFF_MINUTE;
    settings.night_on_hour = CONFIG_DEFAULT_NIGHT_ON_HOUR;
    settings.night_on_minute = CONFIG_DEFAULT_NIGHT_ON_MINUTE;
    settings.demo_enabled = 0U;
}

int main(void)
{
    uint8 config_loaded;

    DDRC = 0x0F;
    DDRD = 0xF0;
    DDRB = 0x03 + (1<<2) + (1<<3) + (1<<4);

    SFIOR &= ~(1<<PUD);
    PORTD |= (1<<2);

    ASSR |= (1<<AS2);
    TCCR2 = (1<<CS22) + (1<<CS20);

    TCCR1A = 0;
    TCCR1B = (1<<WGM12) + (1<<CS10);
    OCR1A = 6667;

    TIMSK = (1<<OCIE1A) + (1<<TOIE2);

    uart_init();
    uart_puts_p("\r\nWordClock V2 development build\r\n");

    init_clock();
    init_settings();
    config_loaded = config_eeprom_load(&clock_state, &settings);
    if (config_loaded)
        uart_puts_p("EEPROM config loaded\r\n");
    else
        uart_puts_p("EEPROM config initialized with defaults\r\n");

    time_setup = 0U;
    startup_seconds = 3U;
    demo_minute = display_demo_start_minute(&clock_state);
    draw_time();

    sei();

    while (1)
    {
        if (pending_seconds)
        {
            uint8 sreg = SREG;
            cli();
            pending_seconds--;
            SREG = sreg;

            clock_tick_1hz(&clock_state);

            if (startup_seconds > 0U)
            {
                startup_seconds--;
            }
            else if (settings.demo_enabled)
            {
                demo_minute = display_demo_advance(demo_minute);
            }
            else if (BUTTON)
            {
                time_setup_cnt1++;
                if (time_setup_cnt1 == 4U)
                {
                    time_setup++;
                    if (time_setup > 2U) time_setup = 0U;
                }
            }
            else
            {
                time_setup_cnt0++;
                if (time_setup_cnt0 > 5U) time_setup = 0U;
            }
            draw_time();
        }

        if (key_flag)
        {
            key_flag = false;
            if (!BUTTON && button_mem)
            {
                button_mem = false;
                if (time_setup == 1U)
                {
                    clock_state.minute = (clock_state.minute < 59U) ?
                        (uint8)(clock_state.minute + 1U) : 0U;
                }
                if (time_setup == 2U)
                {
                    clock_state.hour = (clock_state.hour < 23U) ?
                        (uint8)(clock_state.hour + 1U) : 0U;
                }
            }

            if (BUTTON)
            {
                button_mem = true;
                time_setup_cnt0 = 0U;
            }
            else
            {
                time_setup_cnt1 = 0U;
            }
            draw_time();
        }
    }
}

ISR(TIMER2_OVF_vect)
{
    if (pending_seconds < 255U)
        pending_seconds++;
}

ISR(TIMER1_COMPA_vect)
{
    col_cnt++;
    if (col_cnt > 11U)
    {
        key_flag = true;
        col_cnt = 0U;
        DATA_CLR;
    }
    else
    {
        DATA_SET;
    }

    CLK_SET;
    CLK_CLR;

    PORTC &= ~0x0F;
    PORTD &= ~0xF0;
    PORTB &= ~0x03;

    STROBE_SET;
    STROBE_CLR;

    col = led[col_cnt];
    PORTC |= col & 0x0F;
    PORTD |= col & 0xF0;
    PORTB |= (col >> 8) & 0x03;
}
