#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "battery.h"
#include "display.h"
#include "display_font.h"

char oled_test_putchar(char character);
static unsigned char pixels[8][128];
static unsigned int transaction_index, checks, write_count;
static unsigned int fail_after = 65535;
static unsigned char control, page, column;

static void expect(int condition, const char *message)
{
    ++checks;
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

void i2c_start(void) { transaction_index = 0; }
void i2c_stop(void) { }

unsigned char i2c_write(unsigned char value)
{
    if (++write_count >= fail_after) return 0;
    if (transaction_index == 1) control = value;
    else if (transaction_index > 1) {
        if (control == 0) {
            if (value >= 0xB0 && value <= 0xB7) page = value & 7;
            else if (value < 0x10) column = (column & 0xF0) | value;
            else if (value >= 0x10 && value < 0x20) column = (column & 15) | ((value & 15) << 4);
        } else if (control == 0x40) {
            expect(page < 8 && column < 128, "OLED RAM address in range");
            pixels[page][column] = value;
            column = (column + 1) & 127;
        }
    }
    ++transaction_index;
    return 1;
}

/* Host printf formats exactly the same integer-only strings, then feeds the
   actual firmware putchar hook. No display/tab/UTF-8 code is reimplemented. */
int oled_test_printf(const char *format, ...)
{
    char output[256];
    unsigned int index;
    int length;
    va_list arguments;
    va_start(arguments, format);
    length = vsnprintf(output, sizeof(output), format, arguments);
    va_end(arguments);
    expect(length >= 0 && length < sizeof(output), "test printf buffer");
    for (index = 0; index < length; ++index) oled_test_putchar(output[index]);
    return length;
}

static unsigned char refresh_screen(const BatteryReading *reading,
                                    const BatteryProtection *protection,
                                    unsigned char editing, unsigned short limit,
                                    unsigned char failed)
{
    unsigned char number;
    for (number=0; number<8; ++number) {
        unsigned int before=write_count;
        if (!display_refresh(reading,protection,editing,limit,failed,number)) return 0;
        expect(write_count-before==135,"each display call sends one 128-byte OLED page");
    }
    return 1;
}

static unsigned char ascii_index(unsigned char character)
{
    unsigned char index;
    for (index = 0; index < ASCII_GLYPH_COUNT; ++index) {
        if (ascii_characters[index] == character) return index;
    }
    expect(0, "expected ASCII glyph exists");
    return 0;
}

static void verify_voltage_alignment(void)
{
    unsigned char row, half, x;
    for (row = 0; row < 4; ++row) {
        for (half = 0; half < 2; ++half) {
            for (x = 32; x < 40; ++x) expect(pixels[row*2+half][x] == 0, "tab gap clear");
            expect(memcmp(pixels[row*2+half]+64,
                          ascii_font[ascii_index('.')]+half*12,12) == 0,
                   "all four decimal points at x=64");
            expect(memcmp(pixels[row*2+half]+112,
                          ascii_font[ascii_index('V')]+half*12,12) == 0,
                   "all four unit symbols at x=112");
            for (x = 124; x < 128; ++x) expect(pixels[row*2+half][x] == 0, "right edge clear");
        }
    }
}

static void dump_screen(const char *name)
{
    FILE *file = fopen(name, "wb");
    expect(file != NULL, "open OLED snapshot");
    expect(fwrite(pixels,1,sizeof(pixels),file) == sizeof(pixels), "write OLED snapshot");
    fclose(file);
}

int main(void)
{
    BatteryReading reading;
    BatteryProtection protection;
    unsigned char row, half, x;
    unsigned char voltage_rows[6][128];
    reading.status = BATTERY_READING_VALID;
    reading.cell_millivolts[0] = 3989;
    reading.cell_millivolts[1] = 4000;
    reading.cell_millivolts[2] = 4003;
    reading.total_millivolts = 11992;
    protection.state = BATTERY_NORMAL;
    expect(display_initialize(), "OLED initialization ACKs");
    memset(pixels,255,sizeof(pixels));
    expect(refresh_screen(&reading,&protection,0,3300,0), "normal screen");
    verify_voltage_alignment();
    for (row = 0; row < 3; ++row) {
        for (half = 0; half < 2; ++half) {
            for (x = 40; x < 52; ++x) expect(pixels[row*2+half][x] == 0, "single-digit integer padded");
        }
    }
    dump_screen("oled_normal.bin");

    protection.state = BATTERY_LOW;
    reading.cell_millivolts[0] = 3280;
    reading.cell_millivolts[1] = 3800;
    reading.cell_millivolts[2] = 3820;
    reading.total_millivolts = 10900;
    expect(refresh_screen(&reading,&protection,0,3300,0), "Chinese undervoltage screen");
    verify_voltage_alignment();
    dump_screen("oled_low.bin");

    protection.state=BATTERY_NORMAL;
    reading.cell_millivolts[0]=3989;reading.cell_millivolts[1]=4000;reading.cell_millivolts[2]=4003;
    reading.total_millivolts=11992;
    expect(refresh_screen(&reading,&protection,0,3300,0),"normal before editing");
    memcpy(voltage_rows,pixels,sizeof(voltage_rows));
    expect(refresh_screen(&reading,&protection,1,3300,0), "fourth-line threshold screen");
    expect(memcmp(voltage_rows,pixels,sizeof(voltage_rows))==0,"threshold view retains all three cell rows");
    expect(memcmp(pixels[6]+64,ascii_font[ascii_index('.')],12)==0,"threshold decimal aligns with voltage rows");
    expect(memcmp(pixels[6]+112,ascii_font[ascii_index('V')],12)==0,"threshold unit aligns with voltage rows");
    dump_screen("oled_setting.bin");
    expect(refresh_screen(&reading,&protection,1,3300,1), "save error screen");
    reading.status = BATTERY_NO_PACK;
    expect(refresh_screen(&reading,&protection,0,3300,0), "missing battery screen");
    dump_screen("oled_missing.bin");
    expect(refresh_screen(&reading,&protection,1,3300,0), "return to setting clears old text");

    /* Public printf redirection also works independently of display_refresh. */
    display_set_line(0);
    oled_test_printf("一节\t%2u.%03uV\n",3u,989u);
    expect(memcmp(pixels[0]+64,ascii_font[ascii_index('.')],12)==0,
           "direct printf uses firmware tab handling");

    fail_after = write_count + 30;
    expect(!refresh_screen(&reading,&protection,1,3300,0), "I2C NACK is reported");
    printf("PASS: %u checks; actual C OLED driver, printf hook, UTF-8, tab stops, decimal/unit alignment, clearing and NACK.\n", checks);
    return 0;
}
