from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import re
letters=re.search('letters\\[\\]=\\{(.*?)\\}',Path('main/music.inc').read_text(encoding='utf8'))[1]
with open('main/display_fonts.c','w') as out:
 print('#include "lvgl.h"',file=out)
 for size,width,height,chars in [(60,37,58,'#-0123456789ABCDEFGb'),(72,44,66,'#-0123456789ABCDEFGb'),(84,50,72,'0123456789'),(34,20,32,'.0123456789'),(30,32,36,''.join(sorted(set(letters.replace('"','').replace(',','')+'ABCDEFGHIJKLMNOPQRSTUVWXYZ'))))]:
    f=ImageFont.truetype('NotoSansSC.ttf',size)
    f.set_variation_by_axes([750])
    name='muse'+str(size)
    def emit(x):print(x,file=out)
    emit('static const uint8_t p%d[]={'%size)
    for c in chars:
        im=Image.new('L',(width,height))
        b=f.getbbox(c)
        ImageDraw.Draw(im).text(((width-b[2]-b[0])//2,(height-b[3]-b[1])//2+(10 if c=='.' else 0)),c,font=f,fill=255)
        v=im.tobytes()
        emit(','.join(str((a&240)|(b>>4)) for a,b in zip(v[::2],v[1::2]))+',')
    emit('};static const lv_font_fmt_txt_glyph_dsc_t g%d[]={{0},'%size)
    for i in range(len(chars)):
        emit('{.bitmap_index=%d,.adv_w=%d,.box_w=%d,.box_h=%d},'%(i*width*height//2,width*16,width,height))
    emit('};static const uint16_t u%d[]={'%size+','.join(str(ord(c)-32) for c in chars)+'};')
    emit('static const lv_font_fmt_txt_cmap_t m%d[]={{.range_start=32,.range_length=40896,.glyph_id_start=1,.unicode_list=u%d,.list_length=%d,.type=LV_FONT_FMT_TXT_CMAP_SPARSE_TINY}};'%(size,size,len(chars)))
    emit('static const lv_font_fmt_txt_dsc_t d%d={.glyph_bitmap=p%d,.glyph_dsc=g%d,.cmaps=m%d,.cmap_num=1,.bpp=4};'%(size,size,size,size))
    emit('const lv_font_t %s={.get_glyph_dsc=lv_font_get_glyph_dsc_fmt_txt,.get_glyph_bitmap=lv_font_get_bitmap_fmt_txt,.line_height=%d,.dsc=&d%d,.fallback=&lv_font_montserrat_14};'%(name,height,size))
