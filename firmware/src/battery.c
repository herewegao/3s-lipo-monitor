#include "battery.h"

void battery_convert(const unsigned short *counts, BatteryReading *reading)
{
    unsigned char channel;
    unsigned short tap_voltage;
    unsigned short previous_tap = 0;
    unsigned short cell_voltage;

    reading->status = BATTERY_TAP_ERROR;
    reading->lowest_millivolts = 65535u;
    reading->total_millivolts = 0;
    for (channel = 0; channel < 3; ++channel) {
        reading->cell_millivolts[channel] = 0;
    }

    /* 0.125 mV/count x divider ratio 4.47675 = 17907/32000 mV/count.
       357 counts correspond to less than 0.20 V at a battery tap. */
    if (counts[0] < 357u && counts[1] < 357u && counts[2] < 357u) {
        reading->status = BATTERY_NO_PACK;
        return;
    }

    for (channel = 0; channel < 3; ++channel) {
        if (counts[channel] >= 32767u) return;
        tap_voltage = (unsigned short)
            (((unsigned long)counts[channel] * 17907UL + 16000UL) / 32000UL);
        if (tap_voltage <= previous_tap) return;
        cell_voltage = tap_voltage - previous_tap;
        if (cell_voltage > 4500u) return;

        reading->cell_millivolts[channel] = cell_voltage;
        if (cell_voltage < reading->lowest_millivolts) {
            reading->lowest_millivolts = cell_voltage;
        }
        previous_tap = tap_voltage;
    }
    reading->total_millivolts = previous_tap;
    reading->status = BATTERY_READING_VALID;
}

void protection_reset(BatteryProtection *protection)
{
    protection->state = BATTERY_WAITING;
    protection->pending_state = BATTERY_WAITING;
    protection->consecutive_samples = 0;
}

void protection_update(BatteryProtection *protection,
                       const BatteryReading *reading,
                       unsigned short limit_millivolts)
{
    unsigned char next_state;

    /* Missing/invalid measurements disconnect the load immediately. */
    if (reading->status != BATTERY_READING_VALID) {
        protection->state = reading->status;
        protection->pending_state = BATTERY_WAITING;
        protection->consecutive_samples = 0;
        return;
    }

    /* This is the only voltage threshold in the protection logic. */
    next_state = (reading->lowest_millivolts <= limit_millivolts)
               ? BATTERY_LOW : BATTERY_NORMAL;
    if (next_state != protection->pending_state) {
        protection->pending_state = next_state;
        protection->consecutive_samples = 1;
    } else if (protection->consecutive_samples < CONFIRM_SAMPLES) {
        ++protection->consecutive_samples;
    }
    if (protection->consecutive_samples >= CONFIRM_SAMPLES) {
        protection->state = next_state;
    }
}

unsigned char protection_load_on(const BatteryProtection *protection)
{
    return protection->state == BATTERY_NORMAL;
}

unsigned char protection_alarm_on(const BatteryProtection *protection)
{
    return protection->state == BATTERY_LOW ||
           protection->state == BATTERY_ADC_ERROR ||
           protection->state == BATTERY_TAP_ERROR;
}

unsigned char limit_is_valid(unsigned short limit_millivolts)
{
    return limit_millivolts >= LIMIT_MINIMUM_MV &&
           limit_millivolts <= LIMIT_MAXIMUM_MV &&
           (limit_millivolts - LIMIT_MINIMUM_MV) % LIMIT_STEP_MV == 0;
}
