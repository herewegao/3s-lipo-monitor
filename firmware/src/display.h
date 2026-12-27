#ifndef DISPLAY_H
#define DISPLAY_H

#include "battery.h"

unsigned char display_initialize(void);
void display_set_line(unsigned char row);
void display_flush(void);
unsigned char display_refresh(const BatteryReading *reading,
                              const BatteryProtection *protection,
                              unsigned char editing,
                              unsigned short edited_limit_millivolts,
                              unsigned char save_failed,
                              unsigned char page);

#endif
