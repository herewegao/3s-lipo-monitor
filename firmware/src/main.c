#include "hardware.h"
#include "battery.h"
#include "display.h"
#include "settings.h"

static BatteryReading battery_reading;
static BatteryProtection battery_protection;
static unsigned short idata adc_counts[3];
static unsigned short limit_millivolts;
static unsigned short saved_limit_millivolts;
static unsigned short last_key_activity;
static bit editing_limit;
static bit save_failed;
static bit display_ready;
static unsigned char display_pending_pages = 0xFF;
static unsigned char display_step;

#define AUTO_SAVE_TICKS 200u   /* Two seconds without a click or held key. */

static void update_outputs(void)
{
    /* Both outputs come from this same confirmed protection state. */
    hardware_set_outputs(protection_load_on(&battery_protection),
                         protection_alarm_on(&battery_protection));
}

static void process_setting_key(void)
{
    unsigned char event = hardware_key_event();
    unsigned short now = hardware_ticks();
    if (hardware_key_pressed()) last_key_activity = now;
    if (event == KEY_CLICK) {
        if (limit_millivolts >= LIMIT_MAXIMUM_MV) {
            limit_millivolts = LIMIT_MINIMUM_MV;
        } else {
            limit_millivolts += LIMIT_STEP_MV;
        }
        last_key_activity = now;
        editing_limit = 1;
        save_failed = 0;
        display_step = 0;    /* The fourth line contains the threshold. */
        display_pending_pages |= 0xC0;
    } else if (editing_limit && !save_failed && !hardware_key_pressed() &&
               (unsigned short)(now - last_key_activity) >= AUTO_SAVE_TICKS) {
        if (limit_millivolts == saved_limit_millivolts ||
            settings_save_limit(limit_millivolts)) {
            saved_limit_millivolts = limit_millivolts;
            editing_limit = 0;
        } else {
            save_failed = 1;
        }
        display_step = 0;
        display_pending_pages |= 0xC0;
    }
}

static void sample_battery(void)
{
    if (adc_read_channels(adc_counts)) {
        battery_convert(adc_counts, &battery_reading);
    } else {
        battery_reading.status = BATTERY_ADC_ERROR;
    }
    protection_update(&battery_protection, &battery_reading, limit_millivolts);
    update_outputs();
    display_pending_pages |= editing_limit ? 0x3F : 0xFF;
}

static void write_serial_status(void)
{
    unsigned char channel;
    serial_write_text("CELL_mV=");
    if (battery_reading.status == BATTERY_READING_VALID) {
        for (channel = 0; channel < 3; ++channel) {
            if (channel) serial_write_text(",");
            serial_write_number(battery_reading.cell_millivolts[channel]);
        }
        serial_write_text(" TOTAL_mV=");
        serial_write_number(battery_reading.total_millivolts);
    } else {
        serial_write_text("---");
    }
    serial_write_text(" LIMIT_mV=");
    serial_write_number(limit_millivolts);
    serial_write_text(" STATE=");
    if (battery_protection.state == BATTERY_NORMAL) serial_write_text("NORMAL");
    else if (battery_protection.state == BATTERY_LOW) serial_write_text("UNDERVOLTAGE");
    else if (battery_protection.state == BATTERY_NO_PACK) serial_write_text("NO_BATTERY");
    else if (battery_protection.state == BATTERY_ADC_ERROR) serial_write_text("ADC_ERROR");
    else if (battery_protection.state == BATTERY_TAP_ERROR) serial_write_text("CHECK_TAPS");
    else serial_write_text("WAITING");
    serial_write_text(" LOAD=");
    serial_write_number(protection_load_on(&battery_protection));
    serial_write_text(" BUZZER=");
    serial_write_number(protection_alarm_on(&battery_protection));
    serial_write_text("\r\n");
    serial_start_transmit();
}

void main(void)
{
    unsigned short now, last_sample, last_serial, last_display_retry;
    unsigned char page;
    hardware_initialize();
    limit_millivolts = settings_load_limit();
    saved_limit_millivolts = limit_millivolts;
    battery_reading.status = BATTERY_NO_PACK;
    protection_reset(&battery_protection);
    update_outputs();

    hardware_wait_ticks(50);   /* Allow the board's 5 V monitor and ADC to settle. */
    display_ready = display_initialize();
    serial_write_text("3S FOURLINE CN V1.6\r\n");
    serial_start_transmit();
    now = hardware_ticks();
    last_sample = now - SAMPLE_INTERVAL_TICKS;
    last_serial = now;
    last_display_retry = now;

    for (;;) {
        process_setting_key();
        now = hardware_ticks();
        if ((unsigned short)(now - last_sample) >= SAMPLE_INTERVAL_TICKS) {
            last_sample = now;
            sample_battery();
        }
        now = hardware_ticks();
        if (!display_ready && (unsigned short)(now - last_display_retry) >= 100u) {
            last_display_retry = now;
            display_ready = display_initialize();
            display_pending_pages = 0xFF;
        }
        if (display_ready && display_pending_pages) {
            page = (display_step + 6u) & 7u;
            while (!(display_pending_pages & (1u << page))) {
                display_step = (display_step + 1u) & 7u;
                page = (display_step + 6u) & 7u;
            }
            display_ready = display_refresh(&battery_reading, &battery_protection,
                                            editing_limit, limit_millivolts,
                                            save_failed, page);
            /* One 128-byte OLED page per loop; return to key handling between pages. */
            display_pending_pages &= ~(1u << page);
            display_step = (display_step + 1u) & 7u;
        }
        now = hardware_ticks();
        if ((unsigned short)(now - last_serial) >= 100u && serial_ready()) {
            last_serial = now;
            write_serial_status();
        }
    }
}
