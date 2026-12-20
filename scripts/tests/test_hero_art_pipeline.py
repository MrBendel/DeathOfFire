"""Regression checks for data loss at the high-resolution -> GBA boundary."""
import copy
import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from hero_art_pipeline import build, palette_colors


class HeroArtTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.spec = json.loads((ROOT / "docs/art/hero-se.json").read_text())
        self.spec.update(source="source.png", grid=[2,1], frame_size=[32,32],
                         source_anchor=[.5,.5], target_anchor=[16,16])
        self.spec["clips"] = [{"name":"run", "cells":[0,1], "ticks_60hz":[3,3], "loop":True}]
        image = Image.new("RGBA", (128,64))
        draw = ImageDraw.Draw(image)
        # Pose 2 is four source pixels higher. Do not bbox-align it away.
        draw.rectangle((20,20,39,43), fill=(207,170,65,255))
        draw.rectangle((84,16,103,39), fill=(207,170,65,255))
        image.save(self.folder / "source.png")

    def run_build(self, spec=None, strict=True):
        path = self.folder / "manifest.json"
        path.write_text(json.dumps(spec or self.spec))
        with contextlib.redirect_stdout(io.StringIO()):
            return build(path, self.folder / "out", strict)

    def test_preserves_animation_bob_and_shared_palette(self):
        result = self.run_build()
        self.assertEqual(result["measurements"][0]["bbox"][1] - result["measurements"][1]["bbox"][1], 2)
        with Image.open(self.folder / "out/hero_ash_se_candidate.bmp") as bmp:
            self.assertEqual(bmp.size, (32,64))
            pal = list(bmp.getpalette())
            self.assertEqual(pal[:48], [c for rgb in palette_colors(self.spec) for c in rgb])
            self.assertEqual(bmp.getpixel((0,0)), 0)
        self.assertEqual(result["warnings"], [])

    def test_reports_clipping_before_strict_writes(self):
        spec = copy.deepcopy(self.spec)
        spec["target_anchor"] = [0,0]
        with self.assertRaisesRegex(ValueError, "clipped"):
            self.run_build(spec)
        self.assertFalse((self.folder / "out").exists())

    def test_real_row_gutters_preserve_nominal_pose_registration(self):
        image=Image.new("RGBA",(64,128));draw=ImageDraw.Draw(image)
        draw.rectangle((20,20,39,43),fill=(207,170,65,255))
        draw.rectangle((20,80,39,103),fill=(207,170,65,255))
        image.save(self.folder/"source.png")
        self.spec["grid"]=[1,2]
        self.run_build()
        with Image.open(self.folder/"out/hero_ash_se_candidate.bmp")as source:reference=source.tobytes()
        self.spec["source_row_edges"]=[0,56,128]
        self.run_build()
        with Image.open(self.folder/"out/hero_ash_se_candidate.bmp")as source:self.assertEqual(source.tobytes(),reference)

    def test_rejects_invalid_row_partitions(self):
        for edges in [[0,0],[0,63],[0,32,64],[0,64.0]]:
            spec=copy.deepcopy(self.spec);spec["source_row_edges"]=edges
            with self.assertRaisesRegex(ValueError,"source_row_edges"):self.run_build(spec)

    def test_rejects_empty_pose(self):
        Image.new("RGBA", (128,64)).save(self.folder / "source.png")
        with self.assertRaisesRegex(ValueError, "empty frame"):
            self.run_build()

    def test_rejects_cross_cell_edge_contact(self):
        with Image.open(self.folder / "source.png") as source:
            image = source.convert("RGBA")
        ImageDraw.Draw(image).rectangle((63,28,64,32), fill=(250,240,230,255))
        image.save(self.folder / "source.png")
        with self.assertRaisesRegex(ValueError, "cross-cell bleed"):
            self.run_build()

    def test_rejects_reference_archive_as_production_source(self):
        spec = copy.deepcopy(self.spec)
        spec["source"] = str(ROOT / "assets/field/00_ryu/anims/anim_000.png")
        with self.assertRaisesRegex(ValueError, "Reference archive"):
            self.run_build(spec)

    def test_rejects_opaque_source(self):
        Image.new("RGBA", (128,64), (20,30,40,255)).save(self.folder / "source.png")
        with self.assertRaisesRegex(ValueError, "no transparent pixels"):
            self.run_build()

    def test_rejects_missing_timing_and_invalid_cells(self):
        for change in ({"ticks_60hz":[3]}, {"cells":[0,2]}):
            spec = copy.deepcopy(self.spec)
            spec["clips"][0].update(change)
            with self.assertRaises(ValueError):
                self.run_build(spec)

    def test_odd_atlas_dimensions_have_no_cumulative_grid_drift(self):
        with Image.open(self.folder / "source.png") as image:
            image.resize((129,65), Image.Resampling.NEAREST).save(self.folder / "source.png")
        self.assertEqual(self.run_build()["frames"], 2)

    def test_generated_sheet_is_reproducible(self):
        self.run_build()
        before = (self.folder / "out/hero_ash_se_candidate.bmp").read_bytes()
        self.run_build()
        self.assertEqual(before, (self.folder / "out/hero_ash_se_candidate.bmp").read_bytes())

    def test_portable_gif_preview_contains_visible_motion(self):
        self.run_build()
        with Image.open(self.folder / "out/motion.gif") as image:
            decoded = set()
            duration = 0
            for frame in range(image.n_frames):
                image.seek(frame)
                decoded.add(image.convert('RGB').tobytes())
                duration += image.info['duration']
            self.assertGreater(len(decoded), 1)
            self.assertEqual(duration, 3000)

    def test_palette_provenance_matches_extracted_swatches(self):
        spec = json.loads((ROOT / "docs/art/hero-se.json").read_text())
        if not (ROOT / "assets/field/00_ryu/palette.png").exists():
            self.skipTest("Private reference archive not installed")
        palette = palette_colors(spec)
        for index, source in enumerate(spec["palette_sources"]):
            if source is None:
                continue
            character, slot = source
            with Image.open(ROOT / "assets" / character / "palette.png") as image:
                color = image.convert("RGB").getpixel((int((slot+.5)*image.width/16),image.height//2))
            self.assertEqual(palette[index], tuple(v & 248 for v in color))


if __name__ == "__main__":
    unittest.main()
