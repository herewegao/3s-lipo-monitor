"""Build the OLED font from an existing GNU Unifont bitmap subset.
Chinese glyphs stay 16x16. ASCII digits are scaled to the 12x16 display cell.
The complete upstream font is not linked into the firmware.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT/'tools/font_source/unifont_subset.hex'
source = {}
for line in SOURCE.read_text(encoding='ascii').splitlines():
    value, bitmap = line.split(':')
    width = len(bitmap)//4
    assert width in (8,16)
    row_digits = width//4
    tile = Image.new('L',(width,16))
    for y in range(16):
        row = int(bitmap[y*row_digits:(y+1)*row_digits],16)
        for x in range(width):
            if row & (1 << (width-1-x)):
                tile.putpixel((x,y),255)
    source[int(value,16)] = tile

ascii_codes = sorted(k for k in source if k<128)
chinese_codes = sorted(k for k in source if k>=128)
bitmaps = {}
for value in ascii_codes:
    original=source[value]
    tile=Image.new('L',(12,16))
    bounds=original.getbbox()
    if bounds:
        glyph=original.crop(bounds)
        character=chr(value)
        if character=='.':height,top=2,13
        elif character==':':height,top=10,3
        elif character=='-':height,top=1,8
        elif character=='+':height,top=9,4
        else:height,top=14,1
        width=min(11,max(2,round(glyph.width*height/glyph.height)))
        glyph=glyph.resize((width,height),Image.Resampling.NEAREST)
        tile.paste(glyph,((12-width)//2,top))
    bitmaps[value]=tile
for value in chinese_codes:bitmaps[value]=source[value]

def packed(tile):
    return [sum(1<<bit for bit in range(8) if tile.getpixel((x,half*8+bit)))
            for half in range(2) for x in range(tile.width)]

def c_array(data):return ', '.join('0x%02X'%value for value in data)

lines=['/* FourLine OLED subset of existing GNU Unifont bitmaps.',
       '   Chinese bitmaps are unaltered; ASCII is resized for the UI.',
       '   Copyright and OFL 1.1: tools/font_source/COPYRIGHT.txt, OFL-1.1.txt. */',
       '#ifndef DISPLAY_FONT_H','#define DISPLAY_FONT_H',
       '#define ASCII_GLYPH_COUNT %du'%len(ascii_codes),
       '#define CHINESE_GLYPH_COUNT %du'%len(chinese_codes),
       '#define ASCII_QUESTION_INDEX %du'%ascii_codes.index(ord('?')),
       'static const unsigned char code ascii_characters[ASCII_GLYPH_COUNT] = {'+c_array(ascii_codes)+'};',
       'static const unsigned char code ascii_font[ASCII_GLYPH_COUNT][24] = {']
for value in ascii_codes:lines.append('    {'+c_array(packed(bitmaps[value]))+'}, /* U+%04X */'%value)
lines.extend(['};','typedef struct {','    unsigned short unicode;','    unsigned char bitmap[32];','} ChineseGlyph;',
              'static const ChineseGlyph code chinese_font[CHINESE_GLYPH_COUNT] = {'])
for value in chinese_codes:lines.append('    {0x%04X, {'%value+c_array(packed(bitmaps[value]))+'}},')
lines.extend(['};','#endif',''])
(ROOT/'build').mkdir(exist_ok=True)
(ROOT/'src/display_font.h').write_bytes('\r\n'.join(lines).encode('ascii'))

examples=[('正常',['一节\t 3.989V','二节\t 4.000V','三节\t 4.003V','总压\t11.992V']),
          ('点击调节：只换第四行',['一节\t 3.989V','二节\t 4.000V','三节\t 4.003V','阈值\t 3.400V']),
          ('欠压保护',['一节\t 3.280V','二节\t 3.800V','三节\t 3.820V','欠压\t10.900V'])]
preview=Image.new('RGB',(1700,440),'#F1F4F2');draw=ImageDraw.Draw(preview)
label_font=ImageFont.truetype('C:/Windows/Fonts/msyh.ttc',26)
for panel,(label,text_lines) in enumerate(examples):
    screen=Image.new('RGB',(128,64),'#070C0E')
    for row,text in enumerate(text_lines):
        x=0
        for character in text:
            if character=='\t':x=(x//40+1)*40;continue
            tile=bitmaps[ord(character)]
            assert x+tile.width<=128,(text,x)
            colored=Image.new('RGB',tile.size,(215,241,255));screen.paste(colored,(x,row*16),tile)
            x+=tile.width
    draw.text((32+panel*555,22),label,font=label_font,fill='#234044')
    preview.paste(screen.resize((512,256),Image.Resampling.NEAREST),(32+panel*555,80))
draw.text((32,367),'中文 16×16 / 数字 12×16 / 制表符定位电压列，小数点与 V 对齐',font=label_font,fill='#456267')
preview.save(ROOT/'build/font-preview.png',optimize=True)
print('Generated %d existing Chinese glyphs and %d ASCII glyphs.'%(len(chinese_codes),len(ascii_codes)))
