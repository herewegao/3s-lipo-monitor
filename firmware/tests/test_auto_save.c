#include <stdio.h>
#include <stdlib.h>
#include "hardware.h"
#include "battery.h"
#include "display.h"

static unsigned short test_ticks;
static unsigned char test_event, test_pressed;
static unsigned short flash_limit;
static unsigned int flash_writes, checks;
static unsigned char flash_success = 1;

void hardware_initialize(void) { }
unsigned short hardware_ticks(void) { return test_ticks; }
void hardware_wait_ticks(unsigned char ticks) { test_ticks += ticks; }
unsigned char hardware_key_event(void)
{
    unsigned char event = test_event;
    test_event = 0;
    return event;
}
unsigned char hardware_key_pressed(void) { return test_pressed; }
void hardware_set_outputs(unsigned char load, unsigned char alarm) { }
unsigned char adc_read_channels(unsigned short *counts) { return 0; }
void serial_write_text(const char *text) { }
void serial_write_number(unsigned short value) { }
unsigned char serial_ready(void) { return 1; }
void serial_start_transmit(void) { }
unsigned short settings_load_limit(void) { return flash_limit; }
unsigned char settings_save_limit(unsigned short limit)
{
    ++flash_writes;
    if (flash_success) flash_limit = limit;
    return flash_success;
}
unsigned char display_initialize(void) { return 1; }
unsigned char display_refresh(const BatteryReading *reading,
                              const BatteryProtection *protection,
                              unsigned char editing, unsigned short limit,
                              unsigned char failed, unsigned char page) { return 1; }

/* Test the actual main.c interaction function and its static state. */
#define main embedded_main
#include "main.c"
#undef main

static void expect(int condition, const char *message)
{
    ++checks;
    if (!condition) { printf("FAIL: %s\n",message); exit(1); }
}

static void reset_test(void)
{
    test_ticks=0; test_event=0; test_pressed=0;
    flash_limit=3300; flash_writes=0; flash_success=1;
    limit_millivolts=3300; saved_limit_millivolts=3300;
    editing_limit=0; save_failed=0; last_key_activity=0;
}

static void click(void)
{
    display_pending_pages=0;
    test_event=KEY_CLICK;
    process_setting_key();
    expect(display_pending_pages==0xC0,"click schedules only fourth-line redraw");
}

int main(void)
{
    unsigned char index;
    reset_test();
    test_ticks=1000;process_setting_key();
    expect(flash_writes==0 && !editing_limit,"idle does not write flash");
    click();
    expect(editing_limit && limit_millivolts==3400,"first click increments immediately");
    expect(flash_writes==0 && flash_limit==3300,"click only changes RAM");
    test_ticks+=199;process_setting_key();
    expect(editing_limit && flash_writes==0,"no early save before 2 seconds");
    ++test_ticks;process_setting_key();
    expect(!editing_limit && flash_limit==3400 && flash_writes==1,"save at 2 seconds and return");
    test_ticks+=2000;process_setting_key();
    expect(flash_writes==1,"no repeated idle erase");

    reset_test();click();test_ticks=150;click();
    expect(limit_millivolts==3500 && flash_writes==0,"subsequent click increments");
    test_ticks=349;process_setting_key();
    expect(flash_writes==0,"later click restarts timeout");
    test_ticks=350;process_setting_key();
    expect(flash_limit==3500 && flash_writes==1,"save 2 seconds after final click");

    reset_test();limit_millivolts=4000;click();
    expect(limit_millivolts==3000,"4.0 wraps to 3.0");
    reset_test();
    for(index=0;index<11;++index)click();
    expect(limit_millivolts==3300,"complete cycle returns to starting value");
    test_ticks=200;process_setting_key();
    expect(!editing_limit && flash_writes==0,"return to saved value avoids flash write");

    reset_test();click();test_pressed=1;
    test_ticks=550;process_setting_key();
    expect(flash_writes==0 && editing_limit,"held key prevents auto save");
    test_ticks=1200;process_setting_key();
    test_pressed=0;click();
    expect(limit_millivolts==3500,"long hold release is only one click");
    test_ticks=1399;process_setting_key();expect(flash_writes==0,"release resets timeout");
    test_ticks=1400;process_setting_key();expect(flash_limit==3500,"save after release idle");

    reset_test();test_ticks=65400;click();
    test_ticks=(unsigned short)(65400UL+199);process_setting_key();
    expect(flash_writes==0,"timer wrap does not save early");
    test_ticks=(unsigned short)(65400UL+200);process_setting_key();
    expect(flash_limit==3400 && flash_writes==1,"timer wrap preserves 2-second timeout");

    reset_test();flash_success=0;click();test_ticks=200;process_setting_key();
    expect(save_failed && editing_limit && flash_writes==1,"save failure remains visible");
    expect(limit_millivolts==3400,"failed save leaves current protection threshold active");
    test_ticks=1500;process_setting_key();
    expect(flash_writes==1,"save failure does not repeatedly erase flash");
    flash_success=1;click();test_ticks+=200;process_setting_key();
    expect(!save_failed && !editing_limit && flash_limit==3500,"next click permits a new save");
    printf("PASS: %u checks; actual main interaction, direct increment, idle save, hold, timer wrap, no-op and failure.\n",checks);
    return 0;
}
