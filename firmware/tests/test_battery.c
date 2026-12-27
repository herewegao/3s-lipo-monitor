#include <stdio.h>
#include <stdlib.h>
#include "battery.h"

static unsigned int checks;

static void expect(unsigned char condition, const char *message)
{
    ++checks;
    if (!condition) {
        printf("FAIL: %s\n", message);
        exit(1);
    }
}

static void expect_outputs(const BatteryProtection *protection,
                           unsigned char load, unsigned char alarm)
{
    expect(protection_load_on(protection) == load, "relay output");
    expect(protection_alarm_on(protection) == alarm, "buzzer output");
}

static BatteryReading valid_reading(unsigned short lowest)
{
    BatteryReading reading;
    reading.cell_millivolts[0] = lowest;
    reading.cell_millivolts[1] = 4000;
    reading.cell_millivolts[2] = 4000;
    reading.total_millivolts = lowest + 8000;
    reading.lowest_millivolts = lowest;
    reading.status = BATTERY_READING_VALID;
    return reading;
}

static void feed_three(BatteryProtection *protection, BatteryReading *reading,
                       unsigned short limit)
{
    unsigned char count;
    for (count = 0; count < 3; ++count) protection_update(protection, reading, limit);
}

int main(void)
{
    BatteryProtection protection;
    BatteryReading reading;
    unsigned short counts[3];
    unsigned char index;

    expect(sizeof(unsigned short) == 2, "host voltage type must be 16-bit");
    expect(sizeof(unsigned long) == 4, "host arithmetic must match C51");
    protection_reset(&protection);
    expect_outputs(&protection, 0, 0);

    reading = valid_reading(4000);
    protection_update(&protection, &reading, 3300);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 0);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 1, 0);

    /* Equality belongs to undervoltage; both outputs switch on sample 3. */
    reading = valid_reading(3300);
    protection_update(&protection, &reading, 3300);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 1, 0);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 1);

    /* Recovery uses the same threshold, including a margin of only 1 mV. */
    reading = valid_reading(3301);
    protection_update(&protection, &reading, 3300);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 1);
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 1, 0);

    /* Reproduces the old 3.9 V question: 3.989 V must be normal at 3.900 V. */
    reading = valid_reading(3989);
    feed_three(&protection, &reading, 4000);
    expect_outputs(&protection, 0, 1);
    feed_three(&protection, &reading, 3900);
    expect_outputs(&protection, 1, 0);

    /* Alternating samples never count as three consecutive low readings. */
    for (index = 0; index < 20; ++index) {
        reading = valid_reading(index % 2 ? 3400 : 3200);
        protection_update(&protection, &reading, 3300);
        expect_outputs(&protection, 1, 0);
    }

    reading.status = BATTERY_NO_PACK;
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 0);
    reading.status = BATTERY_ADC_ERROR;
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 1);
    reading = valid_reading(3600);
    feed_three(&protection, &reading, 3300);
    expect_outputs(&protection, 1, 0);
    reading.status = BATTERY_TAP_ERROR;
    protection_update(&protection, &reading, 3300);
    expect_outputs(&protection, 0, 1);

    counts[0] = counts[1] = counts[2] = 0;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_NO_PACK, "zero inputs mean no battery");
    counts[0] = 7505; counts[1] = 15011; counts[2] = 22516;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_READING_VALID, "three full cells decoded");
    for (index = 0; index < 3; ++index) {
        expect(reading.cell_millivolts[index] >= 4198 &&
               reading.cell_millivolts[index] <= 4202, "cell subtraction and scaling");
    }
    expect(reading.total_millivolts >= 12598 && reading.total_millivolts <= 12602,
           "full pack total");
    counts[0] = 10000; counts[1] = 9000; counts[2] = 20000;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_TAP_ERROR, "reversed tap order rejected");
    counts[0] = 1000; counts[1] = 1000; counts[2] = 3000;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_TAP_ERROR, "equal taps rejected");
    counts[0] = 7505; counts[1] = 15011; counts[2] = 32767;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_TAP_ERROR, "saturated ADC rejected");
    counts[0] = 8200; counts[1] = 15011; counts[2] = 22516;
    battery_convert(counts, &reading);
    expect(reading.status == BATTERY_TAP_ERROR, "implausible cell rejected");

    expect(limit_is_valid(3000), "minimum limit accepted");
    expect(limit_is_valid(3300), "default limit accepted");
    expect(limit_is_valid(4000), "maximum limit accepted");
    expect(!limit_is_valid(2999), "low invalid limit rejected");
    expect(!limit_is_valid(4001), "high invalid limit rejected");
    expect(!limit_is_valid(3350), "off-step limit rejected");
    printf("PASS: %u checks; shared threshold, delayed transitions, automatic recovery, conversion, faults.\n", checks);
    return 0;
}
