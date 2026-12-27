/* Simulation storage adapter. The physical STC board uses its own IAP Flash. */
#include "hardware.h"
#include "settings.h"
#include "battery.h"

#define DEVICE_WRITE 0xA0u
#define DEVICE_READ  0xA1u
#define RECORD_BASE  0x20u
#define RECORD_BYTES 8u
#define LAST_MARKER  0xA5u

static unsigned char read_record(unsigned char *record)
{
    unsigned char index;
    i2c_start();
    if (!i2c_write(DEVICE_WRITE) || !i2c_write(RECORD_BASE)) {
        i2c_stop();
        return 0;
    }
    i2c_start();
    if (!i2c_write(DEVICE_READ)) {
        i2c_stop();
        return 0;
    }
    for (index = 0; index < RECORD_BYTES; ++index) {
        record[index] = i2c_read(index + 1u < RECORD_BYTES);
    }
    i2c_stop();
    return 1;
}

static unsigned char write_bytes(unsigned char address, const unsigned char *bytes,
                                 unsigned char count)
{
    unsigned char index, acknowledged;
    i2c_start();
    if (!i2c_write(DEVICE_WRITE) || !i2c_write(address)) {
        i2c_stop();
        return 0;
    }
    for (index = 0; index < count; ++index) {
        if (!i2c_write(bytes[index])) {
            i2c_stop();
            return 0;
        }
    }
    i2c_stop();
    for (index = 0; index < 7; ++index) {
        hardware_wait_ticks(1);
        i2c_start();
        acknowledged = i2c_write(DEVICE_WRITE);
        i2c_stop();
        if (acknowledged) return 1;
    }
    return 0;
}

unsigned short settings_load_limit(void)
{
    unsigned char record[RECORD_BYTES];
    unsigned short limit;
    if (!read_record(record)) return LIMIT_DEFAULT_MV;
    limit = (unsigned short)record[2] | ((unsigned short)record[3] << 8);
    if (record[0] != 0x34 || record[1] != 0x4C ||
        record[4] != (unsigned char)~record[2] ||
        record[5] != (unsigned char)~record[3] ||
        record[6] != 1 || record[7] != LAST_MARKER || !limit_is_valid(limit)) {
        return LIMIT_DEFAULT_MV;
    }
    return limit;
}

unsigned char settings_save_limit(unsigned short limit)
{
    unsigned char record[RECORD_BYTES], readback[RECORD_BYTES], index;
    if (!limit_is_valid(limit)) return 0;
    record[0] = 0x34;
    record[1] = 0x4C;
    record[2] = (unsigned char)limit;
    record[3] = (unsigned char)(limit >> 8);
    record[4] = (unsigned char)~record[2];
    record[5] = (unsigned char)~record[3];
    record[6] = 1;
    record[7] = 0;
    if (!write_bytes(RECORD_BASE + 7u, &record[7], 1)) return 0;
    if (!write_bytes(RECORD_BASE, record, 7)) return 0;
    record[7] = LAST_MARKER;
    if (!write_bytes(RECORD_BASE + 7u, &record[7], 1)) return 0;
    if (!read_record(readback)) return 0;
    for (index = 0; index < RECORD_BYTES; ++index) {
        if (readback[index] != record[index]) return 0;
    }
    return 1;
}
