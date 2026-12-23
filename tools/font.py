"""Generate a minimal LVGL font from Google Fonts ofl/notosanssc/NotoSansSC[wght].ttf."""
from PIL import ImageFont,Image,ImageDraw
from pathlib import Path
import re
font=ImageFont.truetype("NotoSansSC.ttf",16)
font.set_variation_by_axes([500])
chars=sorted(set(re.findall('[一-鿿]',''.join(p.read_text(encoding='utf8') for p in Path('main').glob('*.inc')))))
def bitmap(c):
    im=Image.new('L',(16,20))
    ImageDraw.Draw(im).text((0,16),c,font=font,fill=255,anchor='ls')
    p=im.tobytes()
    return bytes((a&240)|(b>>4) for a,b in zip(p[::2],p[1::2]))
with open('main/zh.c','w',encoding='utf8') as out:
    def emit(s):print(s,file=out)
    emit('// FM Sync subset of Noto Sans SC. See OFL.txt\n#include "lvgl.h"')
    emit('static const uint8_t pixels[]={')
    for c in chars:
        buf=bitmap(c)
        assert any(buf) and buf!=bitmap(chr(0x378)),c
        emit(','.join(map(str,buf))+',')
    emit('};\nstatic const lv_font_fmt_txt_glyph_dsc_t glyphs[]={{0},')
    for i in range(len(chars)):
        emit('{.bitmap_index=%d,.adv_w=256,.box_w=16,.box_h=20,.ofs_y=-4},'%(i*160))
    emit('};\nstatic const uint16_t codes[]={'+','.join(str(ord(c)-19968) for c in chars)+'};')
    emit('static const lv_font_fmt_txt_cmap_t map[]={ {.range_start=19968,.range_length=20992,.glyph_id_start=1,.unicode_list=codes,.list_length=%d,.type=LV_FONT_FMT_TXT_CMAP_SPARSE_TINY} };'%len(chars))
    emit('static const lv_font_fmt_txt_dsc_t data={.glyph_bitmap=pixels,.glyph_dsc=glyphs,.cmaps=map,.cmap_num=1,.bpp=4};')
    emit('const lv_font_t fm_font={.get_glyph_dsc=lv_font_get_glyph_dsc_fmt_txt,.get_glyph_bitmap=lv_font_get_bitmap_fmt_txt,.line_height=20,.base_line=4,.dsc=&data,.fallback=&lv_font_montserrat_14};')
print(len(chars),'glyphs checked')
