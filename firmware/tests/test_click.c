#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hardware.h"

unsigned char EA, TF2, TMOD, PCON, TH1, TL1, SCON, TR1;
unsigned char T2CON, RCAP2H, RCAP2L, TH2, TL2, ET2, TR2, SBUF, TI, RI, ES;
extern unsigned char setting_key;
void timer_tick_interrupt(void);
void serial_transmit_interrupt(void);
static unsigned int checks;
static void expect(int condition, const char *message)
{
    ++checks;
    if (!condition) { printf("FAIL: %s\n",message); exit(1); }
}
static void tick(unsigned int count) { while(count--) timer_tick_interrupt(); }

int main(void)
{
    unsigned char index;
    char received[100];
    hardware_initialize();tick(10);
    expect(hardware_key_event()==KEY_NONE && !hardware_key_pressed(),"idle");
    setting_key=0;tick(1);
    expect(!hardware_key_pressed() && hardware_key_event()==KEY_NONE,"first press sample still debounces");
    tick(1);
    expect(hardware_key_pressed(),"press stable after two samples");
    expect(hardware_key_event()==KEY_CLICK,"press generates click before release");
    expect(hardware_key_event()==KEY_NONE,"press event consumed once");
    tick(1000);
    expect(hardware_key_pressed() && hardware_key_event()==KEY_NONE,"hold never repeats");
    setting_key=1;tick(2);
    expect(!hardware_key_pressed() && hardware_key_event()==KEY_NONE,"release does not add again");
    for(index=0;index<10;++index){setting_key=0;tick(1);setting_key=1;tick(1);}
    tick(2);expect(hardware_key_event()==KEY_NONE,"one-sample bounce ignored");
    setting_key=0;tick(2);setting_key=1;tick(2);
    setting_key=0;tick(2);setting_key=1;tick(2);
    expect(hardware_key_event()==KEY_CLICK,"queued rapid press one");
    expect(hardware_key_event()==KEY_CLICK,"queued rapid press two");
    expect(hardware_key_event()==KEY_NONE,"no extra queued press");

    expect(ES && serial_ready(),"UART interrupt enabled and idle");
    serial_write_text("LIMIT=");serial_write_number(3700);serial_write_text("\r\n");
    expect(serial_ready(),"formatting the log does not block for UART transfer");
    serial_start_transmit();expect(!serial_ready(),"UART transfer starts in background");
    serial_write_text("IGNORED");
    index=0;
    while(!serial_ready()) {
        expect(index<99,"bounded UART output");
        received[index++]=SBUF;TI=1;serial_transmit_interrupt();
    }
    received[index]=0;
    expect(strcmp(received,"LIMIT=3700\r\n")==0,"UART ISR sends complete ordered data");
    RI=1;serial_transmit_interrupt();expect(!RI,"unneeded UART receive interrupt cleared");
    serial_write_text("NEXT");serial_start_transmit();index=0;
    while(!serial_ready()){received[index++]=SBUF;TI=1;serial_transmit_interrupt();}
    received[index]=0;expect(strcmp(received,"NEXT")==0,"next UART line reuses empty buffer");
    printf("PASS: %u checks; actual key ISR, press response, queued clicks and background UART.\n",checks);
    return 0;
}
