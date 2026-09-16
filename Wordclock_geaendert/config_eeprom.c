#include "config_eeprom.h"

#include <avr/eeprom.h>

#define CONFIG_MAGIC 0x5743U
#define CONFIG_VERSION 1U
#define CONFIG_CAL_MIN_PPM (-999)
#define CONFIG_CAL_MAX_PPM 999

typedef struct
{
    uint16_t magic;
    uint8_t version;
    uint8_t dst_enabled;
    int16_t correction_ppm;
    uint8_t checksum;
} config_record_t;

static config_record_t EEMEM eeprom_config;

static uint8_t config_checksum(const config_record_t *record)
{
    uint8_t sum = 0U;
    sum ^= (uint8_t)(record->magic & 0xFFU);
    sum ^= (uint8_t)(record->magic >> 8);
    sum ^= record->version;
    sum ^= record->dst_enabled;
    sum ^= (uint8_t)((uint16_t)record->correction_ppm & 0xFFU);
    sum ^= (uint8_t)(((uint16_t)record->correction_ppm >> 8) & 0xFFU);
    return sum;
}

static uint8_t config_record_valid(const config_record_t *record)
{
    if (record->magic != CONFIG_MAGIC)
        return 0U;
    if (record->version != CONFIG_VERSION)
        return 0U;
    if (record->dst_enabled > 1U)
        return 0U;
    if (record->correction_ppm < CONFIG_CAL_MIN_PPM ||
        record->correction_ppm > CONFIG_CAL_MAX_PPM)
        return 0U;
    if (record->checksum != config_checksum(record))
        return 0U;
    return 1U;
}

static void config_record_from_clock(config_record_t *record, const clock_state_t *clock)
{
    record->magic = CONFIG_MAGIC;
    record->version = CONFIG_VERSION;
    record->dst_enabled = clock->dst_enabled ? 1U : 0U;
    record->correction_ppm = clock->correction_ppm;
    record->checksum = config_checksum(record);
}

static void config_apply_defaults(clock_state_t *clock)
{
    clock->dst_enabled = CONFIG_DEFAULT_DST_ENABLED;
    clock->dst_active = 0U;
    clock->correction_ppm = CONFIG_DEFAULT_CAL_PPM;
    clock->correction_accumulator = 0L;
}

uint8_t config_eeprom_save(const clock_state_t *clock)
{
    config_record_t record;
    config_record_t verify;

    config_record_from_clock(&record, clock);
    eeprom_update_block(&record, &eeprom_config, sizeof(record));
    eeprom_read_block(&verify, &eeprom_config, sizeof(verify));

    if (!config_record_valid(&verify))
        return 0U;
    if (verify.dst_enabled != record.dst_enabled)
        return 0U;
    if (verify.correction_ppm != record.correction_ppm)
        return 0U;
    return 1U;
}

uint8_t config_eeprom_load(clock_state_t *clock)
{
    config_record_t record;

    eeprom_read_block(&record, &eeprom_config, sizeof(record));

    if (!config_record_valid(&record))
    {
        config_apply_defaults(clock);
        (void)config_eeprom_save(clock);
        return 0U;
    }

    clock->dst_enabled = record.dst_enabled;
    clock->dst_active = 0U;
    clock->correction_ppm = record.correction_ppm;
    clock->correction_accumulator = 0L;
    return 1U;
}
