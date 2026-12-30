"""Native display font specimens with optional previous-atlas comparison."""
import re
from PIL import Image, ImageDraw
from display_font import ROOT, streak_label

OUT = ROOT/'build/display-font-review'


def atlas_label(phase,value):
    atlas = Image.open(OUT/phase/'kill_streak.bmp')
    header = (OUT/phase/'dof_streak_art.h').read_text()
    widths = [int(n) for n in re.search(r'widths\[\] = \{ (.*?) \}', header)[1].split(', ')]
    result = Image.new('RGBA', (sum(widths['0123456789X!'.index(c)]-2 for c in value)+2, 18))
    x = 0
    for char in value:
        i = '0123456789X!'.index(char)
        tile = atlas.crop((0,i*32,widths[i],i*32+18))
        alpha = Image.frombytes('L',tile.size,bytes(255 if p else 0 for p in tile.tobytes()))
        tile = tile.convert('RGBA')
        tile.putalpha(alpha)
        result.alpha_composite(tile,(x,0))
        x += widths[i]-2
    return result


def main():
    OUT.mkdir(parents=True,exist_ok=True)
    current = (lambda value: atlas_label('after',value)) if (OUT/'after/kill_streak.bmp').exists() else streak_label
    columns = [('LIGHT RETOUCH',current)]
    if (OUT/'before/kill_streak.bmp').exists():
        columns.insert(0,('BEFORE',lambda value: atlas_label('before',value)))
    panel = Image.new('RGB',(240*len(columns),420),'#242633')
    draw = ImageDraw.Draw(panel)
    for col,(title,render) in enumerate(columns):
        draw.text((col*240+12,10),title,fill='#f8f0d0')
        for row,text in enumerate(['2X!','14X!','99X!','100X!','123X!','456X!','789X!']):
            tile = render(text)
            panel.paste(tile,(col*240+12,35+row*23),tile)
        tile = render('14X!')
        tile = tile.resize((tile.width*4,tile.height*4),Image.Resampling.NEAREST)
        panel.paste(tile,(col*240+12,220),tile)
        background = Image.open(ROOT/'graphics/arena_forest_brook.bmp').convert('RGBA').crop((440,176,550,221))
        tile = render('14X!')
        background.alpha_composite(tile,((background.width-tile.width)//2,10))
        panel.paste(background.resize((220,90),Image.Resampling.NEAREST),(col*240+10,320))
    panel.save(OUT/'comparison.png')
    print(OUT/'comparison.png')


if __name__ == '__main__':
    main()
