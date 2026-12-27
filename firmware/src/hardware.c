#include "hardware.h"

sbit relay_control = P3^3;       /* Both output drivers are active low. */
sbit buzzer_control = P1^6;
sbit setting_key = P2^4;
sbit i2c_data = P3^6;
sbit i2c_clock = P3^7;

static volatile unsigned short elapsed_ticks;
static volatile unsigned char pending_key_event;
static unsigned char key_debounce_count;
static unsigned char last_key_level = 1;
static volatile unsigned char stable_key_level = 1;

#define SERIAL_BUFFER_BYTES 96u
static unsigned char xdata serial_buffer[SERIAL_BUFFER_BYTES];
static volatile unsigned char serial_length;
static volatile unsigned char serial_position;
static volatile bit serial_transmitting;

void timer_tick_interrupt(void) interrupt 5 using 1
{
    unsigned char key_level;
    TF2 = 0;
    ++elapsed_ticks;

    key_level = setting_key ? 1 : 0;
    if (key_level != last_key_level) {
        last_key_level = key_level;
        key_debounce_count = 1;
    } else if (key_debounce_count < KEY_DEBOUNCE_SAMPLES) {
        ++key_debounce_count;
    }
    if (key_debounce_count == KEY_DEBOUNCE_SAMPLES && stable_key_level != key_level) {
        stable_key_level = key_level;
        /* Trigger on stable press, without waiting for release. */
        if (key_level == 0 && pending_key_event < 255u) ++pending_key_event;
    }
}

void serial_transmit_interrupt(void) interrupt 4 using 2
{
    if (RI) RI = 0;
    if (TI) {
        TI = 0;
        if (serial_position < serial_length) {
            SBUF = serial_buffer[serial_position++];
        } else {
            serial_length = 0;
            serial_transmitting = 0;
        }
    }
}

void hardware_initialize(void)
{
    EA = 0;
    relay_control = 1;
    buzzer_control = 1;
    setting_key = 1;
    i2c_data = 1;
    i2c_clock = 1;

    /* 11.0592 MHz, 12T: Timer 1 generates 9600 baud, 8N1. */
    TMOD = 0x20;
    PCON &= 0x7F;
    TH1 = 0xFD;
    TL1 = 0xFD;
    SCON = 0x50;
    TR1 = 1;
    ES = 1;

    /* Timer 2 auto reload: 65536 - 9216 = 0xDC00, exactly 10 ms. */
    T2CON = 0;
    RCAP2H = 0xDC;
    RCAP2L = 0x00;
    TH2 = 0xDC;
    TL2 = 0x00;
    ET2 = 1;
    TR2 = 1;
    EA = 1;
}

unsigned short hardware_ticks(void)
{
    unsigned short ticks;
    bit interrupts_enabled = EA;
    EA = 0;
    ticks = elapsed_ticks;
    EA = interrupts_enabled;
    return ticks;
}

void hardware_wait_ticks(unsigned char ticks)
{
    unsigned short started = hardware_ticks();
    while ((unsigned short)(hardware_ticks() - started) < ticks) { }
}

unsigned char hardware_key_event(void)
{
    unsigned char event;
    bit interrupts_enabled = EA;
    EA = 0;
    event = pending_key_event ? KEY_CLICK : KEY_NONE;
    if (pending_key_event) --pending_key_event;
    EA = interrupts_enabled;
    return event;
}

unsigned char hardware_key_pressed(void)
{
    return stable_key_level == 0;
}

void hardware_set_outputs(unsigned char load_on, unsigned char alarm_on)
{
    relay_control = load_on ? 0 : 1;
    buzzer_control = alarm_on ? 0 : 1;
}

static void i2c_pause(void)
{
    _nop_(); _nop_(); _nop_();
}

void i2c_start(void)
{
    i2c_data = 1; i2c_pause();
    i2c_clock = 1; i2c_pause();
    i2c_data = 0; i2c_pause();
    i2c_clock = 0;
}

void i2c_stop(void)
{
    i2c_data = 0; i2c_pause();
    i2c_clock = 1; i2c_pause();
    i2c_data = 1; i2c_pause();
}

unsigned char i2c_write(unsigned char value)
{
    unsigned char bit_number;
    unsigned char acknowledged;
    for (bit_number = 0; bit_number < 8; ++bit_number) {
        i2c_data = (value & 0x80) ? 1 : 0;
        value <<= 1;
        i2c_pause(); i2c_clock = 1; i2c_pause(); i2c_clock = 0;
    }
    i2c_data = 1; i2c_pause();
    i2c_clock = 1; i2c_pause();
    acknowledged = i2c_data ? 0 : 1;
    i2c_clock = 0;
    return acknowledged;
}

unsigned char i2c_read(unsigned char send_acknowledge)
{
    unsigned char bit_number;
    unsigned char value = 0;
    i2c_data = 1;
    for (bit_number = 0; bit_number < 8; ++bit_number) {
        i2c_pause(); i2c_clock = 1; i2c_pause();
        value = (value << 1) | (i2c_data ? 1 : 0);
        i2c_clock = 0;
    }
    i2c_data = send_acknowledge ? 0 : 1;
    i2c_pause(); i2c_clock = 1; i2c_pause(); i2c_clock = 0;
    i2c_data = 1;
    return value;
}

static unsigned char adc_write_config(unsigned short config)
{
    unsigned char success;
    i2c_start();
    success = i2c_write(0x90) && i2c_write(0x01) &&
              i2c_write((unsigned char)(config >> 8)) &&
              i2c_write((unsigned char)config);
    i2c_stop();
    return success;
}

static unsigned char adc_read_register(unsigned char address, unsigned short *value)
{
    unsigned char high_byte, low_byte;
    i2c_start();
    if (!i2c_write(0x90) || !i2c_write(address)) {
        i2c_stop();
        return 0;
    }
    i2c_start();
    if (!i2c_write(0x91)) {
        i2c_stop();
        return 0;
    }
    high_byte = i2c_read(1);
    low_byte = i2c_read(0);
    i2c_stop();
    *value = ((unsigned short)high_byte << 8) | low_byte;
    return 1;
}

unsigned char adc_read_channels(unsigned short *counts)
{
    unsigned char channel, attempt;
    unsigned short config, status, converted;
    for (channel = 0; channel < 3; ++channel) {
        /* Single ended AINx-GND, +/-4.096 V, single shot, 128 samples/s.
           Bits 15, 14:12, 11:9, 8, 7:5, 1:0 follow the TI config table. */
        config = 0x8000u | ((unsigned short)(channel + 4u) << 12) |
                 0x0200u | 0x0100u | 0x0080u | 0x0003u;
        if (!adc_write_config(config)) return 0;
        for (attempt = 0; attempt < 3; ++attempt) {
            hardware_wait_ticks(1);
            if (!adc_read_register(0x01, &status)) return 0;
            if ((status & 0x7FFFu) != (config & 0x7FFFu)) return 0;
            if (status & 0x8000u) break;
        }
        if (attempt == 3 || !adc_read_register(0x00, &converted)) return 0;
        if ((signed short)converted < -8 || converted == 0x7FFFu) return 0;
        counts[channel] = ((signed short)converted < 0) ? 0 : converted;
    }
    return 1;
}

static void serial_write_character(char character)
{
    if (!serial_transmitting && serial_length < SERIAL_BUFFER_BYTES) {
        serial_buffer[serial_length++] = character;
    }
}

unsigned char serial_ready(void)
{
    return !serial_transmitting;
}

void serial_start_transmit(void)
{
    if (serial_length && !serial_transmitting) {
        serial_transmitting = 1;
        serial_position = 1;
        TI = 0;
        SBUF = serial_buffer[0];
    }
}

void serial_write_text(const char code *text)
{
    while (*text) serial_write_character(*text++);
}

void serial_write_number(unsigned short value)
{
    char digits[5];
    unsigned char length = 0;
    do {
        digits[length++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    while (length) serial_write_character(digits[--length]);
}
