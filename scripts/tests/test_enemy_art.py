import json
from pathlib import Path
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]


class EnemyArtTests(unittest.TestCase):
    def test_original_enemies_have_every_pose_and_shared_gba_palette(self):
        for key,name in [('hound','kiln_hound'),('wisp','censer_wisp'),('glob','ember_glob')]:
            spec=json.loads((ROOT/f'docs/art/{key}.json').read_text())
            self.assertEqual([len(c['cells'])for c in spec['clips']],[6,6,6])
            self.assertEqual([c['name']for c in spec['clips']],['move_se','attack_se','death_se'])
            with Image.open(ROOT/f'graphics/{name}.bmp') as image:
                self.assertEqual(image.size,(32,32*19))
                colors=image.getpalette()[:48]
                self.assertTrue(all(v%8==0 for v in colors))
                poses=[]
                for frame in range(19):
                    pose=image.crop((0,frame*32,32,(frame+1)*32))
                    self.assertTrue(any(pose.tobytes()),f'{name} frame {frame} not empty')
                    poses.append(pose.tobytes())
                self.assertEqual(len(set(poses[:18])),18,'Every movement/attack/death pose remains distinct at GBA size')
                self.assertEqual(tuple(bool(v)for v in poses[0]),tuple(bool(v)for v in poses[-1]),'Hit flash preserves the exact original silhouette')

    def test_attack_events_fall_on_the_designed_poses(self):
        hound=json.loads((ROOT/'docs/art/hound.json').read_text())
        wisp=json.loads((ROOT/'docs/art/wisp.json').read_text())
        self.assertEqual(hound['combat']['active_start'],sum(hound['clips'][1]['ticks_60hz'][:2]))
        self.assertEqual(hound['combat']['active_end'],sum(hound['clips'][1]['ticks_60hz'][:4]))
        self.assertEqual(wisp['combat']['release_tick'],sum(wisp['clips'][1]['ticks_60hz'][:3]))
        glob=json.loads((ROOT/'docs/art/glob.json').read_text())
        self.assertEqual(glob['palette'],wisp['palette'])
        self.assertEqual(glob['combat']['active_start'],sum(glob['clips'][1]['ticks_60hz'][:3]))
        self.assertEqual(glob['combat']['active_end'],sum(glob['clips'][1]['ticks_60hz'][:4]))

    def test_glob_rises_above_its_ground_pivot(self):
        report=json.loads((ROOT/'build/enemy-art/glob/animation.json').read_text())
        bounds=[pose['bbox'] for pose in report['measurements']]
        self.assertLessEqual(bounds[2][3],bounds[0][3]-5,'Movement apex rises above compression')
        self.assertLessEqual(bounds[8][3],bounds[9][3]-7,'Attack leap rises above its landing')
        self.assertEqual(bounds[0][3],bounds[9][3],'Move and attack land at the same ground height')
        self.assertEqual(bounds[0][3],bounds[17][3],'Final puddle stays on the ground')


if __name__=='__main__':unittest.main()
