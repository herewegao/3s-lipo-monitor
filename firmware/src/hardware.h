#ifndef HARDWARE_H
#define HARDWARE_H

#include <REG52.H>
#include <INTRINS.H>

#define KEY_NONE        0u
#define KEY_CLICK      1u
#define KEY_DEBOUNCE_SAMPLES 2u
#define SAMPLE_INTERVAL_TICKS 20u   /* 200 ms; one timer tick is 10 ms. */

void hardware_initialize(void);
unsigned short hardware_ticks(void);
void hardware_wait_ticks(unsigned char ticks);
unsigned char hardware_key_event(void);
unsigned char hardware_key_pressed(void);
void hardware_set_outputs(unsigned char load_on, unsigned char alarm_on);

void i2c_start(void);
void i2c_stop(void);
unsigned char i2c_write(unsigned char value);
unsigned char i2c_read(unsigned char send_acknowledge);
unsigned char adc_read_channels(unsigned short *counts);

void serial_write_text(const char code *text);
void serial_write_number(unsigned short value);
unsigned char serial_ready(void);
void serial_start_transmit(void);

#endif
