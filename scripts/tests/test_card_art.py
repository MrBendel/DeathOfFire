"""Native card compatibility: palette budget, layer registration and kind order."""
import json
import re
import struct
import unittest
from pathlib import Path
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]


class CardArtTests(unittest.TestCase):
    def test_card_frames_share_one_native_palette(self):
        palette=None
        for name,size in [('card_back',(32,928)),('card_face',(32,928)),('card',(16,80)),('card_icons',(16,160))]:
            path=ROOT/f'graphics/{name}.bmp'
            self.assertEqual(struct.unpack_from('<H',path.read_bytes(),28)[0],4)
            with Image.open(path)as im:
                self.assertEqual(im.size,size)
                self.assertLessEqual(max(im.tobytes()),15)
                if name!='card_icons':
                    if palette is None:palette=im.getpalette()[:48]
                    self.assertEqual(im.getpalette()[:48],palette)
                self.assertEqual(im.getpalette()[:3],[248,0,248])

    def test_artwork_window_is_clear_and_icons_fit(self):
        with Image.open(ROOT/'graphics/card_face.bmp')as faces:
            for tier in range(29):
                frame=faces.crop((0,tier*32,32,(tier+1)*32))
                self.assertEqual(set(frame.crop((8,7,24,23)).tobytes()),{2})
        with Image.open(ROOT/'graphics/card_icons.bmp')as icons:
            frames=[]
            for kind in range(10):
                frame=icons.crop((0,kind*16,16,(kind+1)*16));box=frame.getbbox()
                self.assertIsNotNone(box)
                self.assertGreaterEqual(box[0],1);self.assertGreaterEqual(box[1],1)
                self.assertLessEqual(box[2],15);self.assertLessEqual(box[3],15)
                frames.append(frame.tobytes())
            self.assertEqual(len(set(frames)),10)

    def test_every_rarity_has_the_same_body_height(self):
        for name,size,rows in [('card_back',32,(1,30)),('card_face',32,(1,30)),('card',16,(1,14))]:
            with Image.open(ROOT/f'graphics/{name}.bmp')as im:
                for tier in range(5):
                    frame=im.crop((0,tier*size,size,(tier+1)*size))
                    # Crown points and tips are thin: a body row is wide.
                    body=[y for y in range(size)if sum(p!=0 for p in frame.crop((0,y,size,y+1)).tobytes())>=size*.4]
                    self.assertEqual((body[0],body[-1]),rows,f'{name} tier {tier}')

    def test_tiers_are_distinct_and_kind_order_matches_game(self):
        for name,size in [('card_back',32),('card_face',32),('card',16)]:
            with Image.open(ROOT/f'graphics/{name}.bmp')as im:
                self.assertEqual(len({im.crop((0,t*size,size,(t+1)*size)).tobytes()for t in range(5)}),5)
        spec=json.loads((ROOT/'docs/art/cards.json').read_text())
        # Kinds that drop have an icon in card_icons; fusion-only kinds
        # (the last field true) have their own sheet.
        source=(ROOT/'src/dof_cards.cpp').read_text()
        kinds=re.findall(r'\{ "([^"]+)",\s+(?:card_stat|cs)::.*?\}, (true|false) \},',source,re.S)
        names=[name for name,fusion in kinds if fusion=='false']
        self.assertEqual(spec['cards'],names)

    def test_higher_tiers_have_shine_without_another_palette(self):
        for name in ['card_back','card_face']:
            with Image.open(ROOT/f'graphics/{name}.bmp')as im:
                for tier in range(5):
                    base=im.crop((0,tier*32,32,(tier+1)*32))
                    self.assertTrue((set(base.tobytes())-{0}).issubset({1,2,3,14,15,4+tier*2,5+tier*2}),'Tier frames cannot drift into another rarity color')
                    self.assertGreaterEqual(sum(p in (4+tier*2,5+tier*2)for p in base.tobytes()),90,'Rarity color must cover a readable border, not just a few flecks')
                for tier in range(2,5):
                    start=5+(tier-2)*8
                    frames=[im.crop((0,i*32,32,(i+1)*32)).tobytes()for i in range(start,start+8)]
                    self.assertGreaterEqual(len(set(frames)),5,'Shine moves through the frame')


if __name__=='__main__':unittest.main()
