#ifndef BATTERY_H
#define BATTERY_H

/* Voltages are stored in millivolts. No floating-point arithmetic is used. */
#define LIMIT_DEFAULT_MV 3300u
#define LIMIT_MINIMUM_MV 3000u
#define LIMIT_MAXIMUM_MV 4000u
#define LIMIT_STEP_MV     100u
#define CONFIRM_SAMPLES     3u

enum BatteryState {
    BATTERY_WAITING,
    BATTERY_NORMAL,
    BATTERY_LOW,
    BATTERY_NO_PACK,
    BATTERY_ADC_ERROR,
    BATTERY_TAP_ERROR,
    BATTERY_READING_VALID
};

typedef struct {
    unsigned short cell_millivolts[3];
    unsigned short total_millivolts;
    unsigned short lowest_millivolts;
    unsigned char status;
} BatteryReading;

typedef struct {
    unsigned char state;
    unsigned char pending_state;
    unsigned char consecutive_samples;
} BatteryProtection;

void battery_convert(const unsigned short *counts, BatteryReading *reading);
void protection_reset(BatteryProtection *protection);
void protection_update(BatteryProtection *protection,
                       const BatteryReading *reading,
                       unsigned short limit_millivolts);
unsigned char protection_load_on(const BatteryProtection *protection);
unsigned char protection_alarm_on(const BatteryProtection *protection);
unsigned char limit_is_valid(unsigned short limit_millivolts);

#endif
