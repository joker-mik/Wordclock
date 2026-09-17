#include "config_eeprom.h"

#include <avr/eeprom.h>

#define CONFIG_MAGIC 0x5743U
#define CONFIG_VERSION 3U
#define CONFIG_CAL_MIN_PPM (-999)
#define CONFIG_CAL_MAX_PPM 999

typedef struct
{
    uint16_t magic;
    uint8_t version;
    uint8_t dst_enabled;
    int16_t correction_ppm;
    uint8_t es_ist_enabled;
    uint8_t uhr_mode;
    uint8_t night_enabled;
    uint8_t night_off_hour;
    uint8_t night_off_minute;
    uint8_t night_on_hour;
    uint8_t night_on_minute;
    uint8_t checksum;
} config_record_t;

static config_record_t EEMEM eeprom_config;
static uint8_t EEMEM eeprom_word_mode;

static uint8_t config_checksum(const config_record_t *record)
{
    const uint8_t *bytes = (const uint8_t *)record;
    uint8_t sum = 0U;
    uint8_t i;

    for (i = 0U; i < (uint8_t)(sizeof(config_record_t) - 1U); ++i)
        sum ^= bytes[i];
    return sum;
}

static uint8_t config_record_valid(const config_record_t *record)
{
    if (record->magic != CONFIG_MAGIC || record->version != CONFIG_VERSION)
        return 0U;
    if (record->dst_enabled > 1U || record->es_ist_enabled > 1U ||
        record->uhr_mode >= (uint8_t)UHR_MODE_COUNT || record->night_enabled > 1U)
        return 0U;
    if (record->correction_ppm < CONFIG_CAL_MIN_PPM ||
        record->correction_ppm > CONFIG_CAL_MAX_PPM)
        return 0U;
    if (record->night_off_hour > 23U || record->night_on_hour > 23U ||
        record->night_off_minute > 59U || record->night_on_minute > 59U)
        return 0U;
    return (uint8_t)(record->checksum == config_checksum(record));
}

static void config_record_from_state(config_record_t *record,
                                     const clock_state_t *clock,
                                     const wordclock_settings_t *settings)
{
    record->magic = CONFIG_MAGIC;
    record->version = CONFIG_VERSION;
    record->dst_enabled = clock->dst_enabled ? 1U : 0U;
    record->correction_ppm = clock->correction_ppm;
    record->es_ist_enabled = settings->es_ist_enabled ? 1U : 0U;
    record->uhr_mode = settings->uhr_mode;
    record->night_enabled = settings->night_enabled ? 1U : 0U;
    record->night_off_hour = settings->night_off_hour;
    record->night_off_minute = settings->night_off_minute;
    record->night_on_hour = settings->night_on_hour;
    record->night_on_minute = settings->night_on_minute;
    record->checksum = config_checksum(record);
}

static void config_apply_defaults(clock_state_t *clock, wordclock_settings_t *settings)
{
    clock->dst_enabled = CONFIG_DEFAULT_DST_ENABLED;
    clock->dst_active = 0U;
    clock->correction_ppm = CONFIG_DEFAULT_CAL_PPM;
    clock->correction_accumulator = 0L;

    settings->es_ist_enabled = CONFIG_DEFAULT_ES_IST_ENABLED;
    settings->uhr_mode = CONFIG_DEFAULT_UHR_MODE;
    settings->word_mode = CONFIG_DEFAULT_WORD_MODE;
    settings->night_enabled = CONFIG_DEFAULT_NIGHT_ENABLED;
    settings->night_off_hour = CONFIG_DEFAULT_NIGHT_OFF_HOUR;
    settings->night_off_minute = CONFIG_DEFAULT_NIGHT_OFF_MINUTE;
    settings->night_on_hour = CONFIG_DEFAULT_NIGHT_ON_HOUR;
    settings->night_on_minute = CONFIG_DEFAULT_NIGHT_ON_MINUTE;
    settings->demo_enabled = 0U;
    settings->led_test_mode = LED_TEST_OFF;
}

uint8_t config_eeprom_save(const clock_state_t *clock, const wordclock_settings_t *settings)
{
    config_record_t record;
    config_record_t verify;
    uint8_t verify_word_mode;

    config_record_from_state(&record, clock, settings);
    eeprom_update_block(&record, &eeprom_config, sizeof(record));
    eeprom_update_byte(&eeprom_word_mode, settings->word_mode);
    eeprom_read_block(&verify, &eeprom_config, sizeof(verify));
    verify_word_mode = eeprom_read_byte(&eeprom_word_mode);

    if (!config_record_valid(&verify))
        return 0U;
    if (verify.dst_enabled != record.dst_enabled ||
        verify.correction_ppm != record.correction_ppm ||
        verify.es_ist_enabled != record.es_ist_enabled ||
        verify.uhr_mode != record.uhr_mode ||
        verify.night_enabled != record.night_enabled ||
        verify.night_off_hour != record.night_off_hour ||
        verify.night_off_minute != record.night_off_minute ||
        verify.night_on_hour != record.night_on_hour ||
        verify.night_on_minute != record.night_on_minute ||
        verify_word_mode != settings->word_mode)
        return 0U;
    return 1U;
}

uint8_t config_eeprom_load(clock_state_t *clock, wordclock_settings_t *settings)
{
    config_record_t record;
    uint8_t word_mode;

    eeprom_read_block(&record, &eeprom_config, sizeof(record));

    if (!config_record_valid(&record))
    {
        config_apply_defaults(clock, settings);
        (void)config_eeprom_save(clock, settings);
        return 0U;
    }

    clock->dst_enabled = record.dst_enabled;
    clock->dst_active = 0U;
    clock->correction_ppm = record.correction_ppm;
    clock->correction_accumulator = 0L;

    settings->es_ist_enabled = record.es_ist_enabled;
    settings->uhr_mode = record.uhr_mode;
    word_mode = eeprom_read_byte(&eeprom_word_mode);
    settings->word_mode = (word_mode < (uint8_t)WORD_MODE_COUNT) ? word_mode : (uint8_t)CONFIG_DEFAULT_WORD_MODE;
    settings->night_enabled = record.night_enabled;
    settings->night_off_hour = record.night_off_hour;
    settings->night_off_minute = record.night_off_minute;
    settings->night_on_hour = record.night_on_hour;
    settings->night_on_minute = record.night_on_minute;
    settings->demo_enabled = 0U;
    settings->led_test_mode = LED_TEST_OFF;
    return 1U;
}
