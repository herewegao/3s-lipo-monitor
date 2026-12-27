#include <stdio.h>
#include "hardware.h"
#include "display.h"
#include "display_font.h"

#define DISPLAY_WIDTH 128u
#define TAB_STOP_PIXELS 40u
#define LINE_BUFFER_BYTES 32u

static unsigned char display_address;
static unsigned char current_line;
static unsigned char line_length;
static unsigned char idata line_buffer[LINE_BUFFER_BYTES];
static unsigned char display_success;
static unsigned char render_half = 2;   /* 2 keeps direct printf full-line output. */

static unsigned char display_begin(unsigned char control)
{
    i2c_start();
    if (i2c_write(display_address) && i2c_write(control)) return 1;
    i2c_stop();
    return 0;
}

static unsigned char display_position(unsigned char page)
{
    unsigned char success;
    if (!display_begin(0x00)) return 0;
    success = i2c_write(0xB0u | page) && i2c_write(0x00) && i2c_write(0x10);
    i2c_stop();
    return success;
}

unsigned char display_initialize(void)
{
    static const unsigned char code commands[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x7F, 0xD9, 0xF1,
        0xDB, 0x20, 0x8D, 0x14, 0x20, 0x02, 0xA4, 0xA6, 0xAF
    };
    unsigned char index;
    display_address = 0x78;
    if (!display_begin(0x00)) {
        display_address = 0x7A;
        if (!display_begin(0x00)) return 0;
    }
    for (index = 0; index < sizeof(commands); ++index) {
        if (!i2c_write(commands[index])) { i2c_stop(); return 0; }
    }
    i2c_stop();
    current_line = 0;
    line_length = 0;
    display_success = 1;
    return 1;
}

static const unsigned char code *find_glyph(unsigned short character,
                                           unsigned char *width)
{
    unsigned char index;
    if (character >= 128u) {
        for (index = 0; index < CHINESE_GLYPH_COUNT; ++index) {
            if (chinese_font[index].unicode == character) {
                *width = 16;
                return chinese_font[index].bitmap;
            }
        }
    } else {
        for (index = 0; index < ASCII_GLYPH_COUNT; ++index) {
            if (ascii_characters[index] == character) {
                *width = 12;
                return ascii_font[index];
            }
        }
    }
    *width = 12;
    return ascii_font[ASCII_QUESTION_INDEX];
}

static void send_column(unsigned char value, unsigned char *column)
{
    if (*column < DISPLAY_WIDTH) {
        if (display_success && !i2c_write(value)) display_success = 0;
        ++*column;
    }
}

static void draw_buffer_half(unsigned char half)
{
    unsigned char index = 0, column = 0, byte, width, offset, target;
    unsigned short character;
    const unsigned char code *bitmap;

    if (!display_position(current_line * 2u + half) || !display_begin(0x40)) {
        display_success = 0;
        return;
    }
    while (index < line_length && column < DISPLAY_WIDTH) {
        byte = line_buffer[index++];
        if (byte == '\t') {
            /* Tabs go to fixed pixel columns even when Chinese glyphs are wider. */
            target = (column / TAB_STOP_PIXELS + 1u) * TAB_STOP_PIXELS;
            if (target > DISPLAY_WIDTH) target = DISPLAY_WIDTH;
            while (column < target) send_column(0, &column);
            continue;
        }
        character = byte;
        if ((byte & 0xF0u) == 0xE0u && index + 1u < line_length) {
            /* The Chinese strings below are UTF-8, three bytes per BMP glyph. */
            character = ((unsigned short)(byte & 0x0Fu) << 12) |
                        ((unsigned short)(line_buffer[index] & 0x3Fu) << 6) |
                        (line_buffer[index + 1u] & 0x3Fu);
            index += 2;
        }
        bitmap = find_glyph(character, &width);
        for (offset = 0; offset < width; ++offset) {
            send_column(bitmap[half * width + offset], &column);
        }
    }
    while (column < DISPLAY_WIDTH) send_column(0, &column);
    i2c_stop();
}

void display_flush(void)
{
    if (current_line < 4 && display_success) {
        if (render_half < 2) draw_buffer_half(render_half);
        else {
            draw_buffer_half(0);
            if (display_success) draw_buffer_half(1);
        }
    }
    line_length = 0;
}

void display_set_line(unsigned char row)
{
    current_line = row;
    line_length = 0;
    display_success = 1;
}

/* Keil C51 printf() calls this character output hook. */
char putchar(char character)
{
    if (character == '\r') return character;
    if (character == '\n') {
        display_flush();
        ++current_line;
    } else if (line_length < LINE_BUFFER_BYTES) {
        line_buffer[line_length++] = (unsigned char)character;
    }
    return character;
}

static void print_voltage(const char code *label, unsigned short millivolts)
{
    /* Two integer digits, three fractional digits: decimal points and V align.
       The cast supplies the generic pointer required by C51's variadic %s. */
    printf("%s\t%2u.%03uV\n", (const char *)label,
           millivolts / 1000u, millivolts % 1000u);
}

unsigned char display_refresh(const BatteryReading *reading,
                              const BatteryProtection *protection,
                              unsigned char editing,
                              unsigned short limit_millivolts,
                              unsigned char save_failed,
                              unsigned char page)
{
    static const char code cell_labels[3][7] = {"一节", "二节", "三节"};
    unsigned char row = page / 2u;
    display_set_line(row);
    render_half = page & 1u;
    if (row < 3) {
        if (reading->status == BATTERY_READING_VALID) {
            print_voltage(cell_labels[row], reading->cell_millivolts[row]);
        } else {
            printf("%s\t--.---V\n", (const char *)cell_labels[row]);
        }
    } else if (save_failed) {
        printf("保存失败\n");
    } else if (editing) {
        print_voltage("阈值", limit_millivolts);
    } else if (reading->status == BATTERY_READING_VALID) {
        if (protection->state == BATTERY_NORMAL) print_voltage("总压", reading->total_millivolts);
        else if (protection->state == BATTERY_LOW) print_voltage("欠压", reading->total_millivolts);
        else print_voltage("等待", reading->total_millivolts);
    } else if (reading->status == BATTERY_NO_PACK) {
        printf("未接电池\n");
    } else if (reading->status == BATTERY_ADC_ERROR) {
        printf("采样故障\n");
    } else {
        printf("检查接线\n");
    }
    render_half = 2;
    return display_success;
}
