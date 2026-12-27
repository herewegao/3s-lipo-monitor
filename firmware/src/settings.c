#include "hardware.h"
#include "battery.h"
#include "settings.h"

sfr ISP_DATA = 0xE2;
sfr ISP_ADDRH = 0xE3;
sfr ISP_ADDRL = 0xE4;
sfr ISP_CMD = 0xE5;
sfr ISP_TRIG = 0xE6;
sfr ISP_CONTR = 0xE7;

/* New format uses a separate 512-byte data-flash sector on this STC89C52RC.
   The generated HEX is checked to stay inside program space 0x0000..0x1FFF. */
#define SETTINGS_ADDRESS 0x2400u
#define RECORD_LENGTH 8u

static unsigned char flash_access(unsigned char command,
                                  unsigned short address,
                                  unsigned char value)
{
    unsigned char result;
    bit interrupts_enabled = EA;
    EA = 0;
    ISP_CONTR = 0x81;       /* Enable IAP; waiting time for clocks below 20 MHz. */
    ISP_CMD = command;
    ISP_ADDRH = (unsigned char)(address >> 8);
    ISP_ADDRL = (unsigned char)address;
    ISP_DATA = value;
    ISP_TRIG = 0x46;
    ISP_TRIG = 0xB9;
    _nop_();
    result = ISP_DATA;
    ISP_CONTR = 0;
    ISP_CMD = 0;
    ISP_TRIG = 0;
    ISP_ADDRH = 0xFF;
    ISP_ADDRL = 0xFF;
    EA = interrupts_enabled;
    return result;
}

unsigned short settings_load_limit(void)
{
    unsigned char index;
    unsigned char record[RECORD_LENGTH];
    unsigned short limit;
    for (index = 0; index < RECORD_LENGTH; ++index) {
        record[index] = flash_access(1, SETTINGS_ADDRESS + index, 0xFF);
    }
    limit = ((unsigned short)record[3] << 8) | record[2];
    if (record[0] != 0x34 || record[1] != 0x4C ||
        record[4] != (unsigned char)~record[2] ||
        record[5] != (unsigned char)~record[3] ||
        record[6] != 1 || record[7] != 0xA5 || !limit_is_valid(limit)) {
        return LIMIT_DEFAULT_MV;
    }
    return limit;
}

unsigned char settings_save_limit(unsigned short limit_millivolts)
{
    unsigned char index;
    unsigned char record[RECORD_LENGTH];
    bit interrupts_enabled;
    if (!limit_is_valid(limit_millivolts)) return 0;
    record[0] = 0x34;
    record[1] = 0x4C;
    record[2] = (unsigned char)limit_millivolts;
    record[3] = (unsigned char)(limit_millivolts >> 8);
    record[4] = (unsigned char)~record[2];
    record[5] = (unsigned char)~record[3];
    record[6] = 1;
    record[7] = 0xA5;       /* Written last: incomplete saves are rejected. */

    interrupts_enabled = EA;
    EA = 0;
    flash_access(3, SETTINGS_ADDRESS, 0xFF);
    for (index = 0; index < RECORD_LENGTH; ++index) {
        flash_access(2, SETTINGS_ADDRESS + index, record[index]);
    }
    EA = interrupts_enabled;
    for (index = 0; index < RECORD_LENGTH; ++index) {
        if (flash_access(1, SETTINGS_ADDRESS + index, 0xFF) != record[index]) return 0;
    }
    return 1;
}
