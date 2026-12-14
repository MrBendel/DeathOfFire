"""Tiny helpers for writing GBA-ready indexed BMPs that Butano accepts.

Butano wants uncompressed indexed BMPs. For 16-colour (4bpp) art the first
palette entry is the transparent colour. Pillow can't write 4bpp BMPs, so we
write them by hand here.
"""

from __future__ import annotations

import pathlib
import struct
from typing import Sequence, Tuple

RGB = Tuple[int, int, int]


def snap555(c: RGB) -> RGB:
    """Snap an 8-bit RGB colour to the 5-bit-per-channel values the GBA shows."""
    return tuple((v >> 3) << 3 for v in c)  # type: ignore[return-value]


def write_bmp4(path: pathlib.Path, width: int, height: int, pixels: Sequence[int], palette: Sequence[RGB]) -> None:
    """Write a 4bpp indexed BMP. `pixels` is row-major, top row first, values 0..15."""
    if len(palette) > 16:
        raise ValueError(f"{path.name}: {len(palette)} colours, 4bpp allows 16")
    if width % 8 or height % 8:
        raise ValueError(f"{path.name}: {width}x{height} is not a multiple of 8")
    pal = list(palette) + [(0, 0, 0)] * (16 - len(palette))
    row_bytes = ((width + 1) // 2 + 3) & ~3
    data = bytearray()
    for y in range(height - 1, -1, -1):  # BMP rows are bottom-up
        row = bytearray()
        for x in range(0, width, 2):
            a = pixels[y * width + x]
            b = pixels[y * width + x + 1] if x + 1 < width else 0
            row.append(((a & 15) << 4) | (b & 15))
        row += b"\0" * (row_bytes - len(row))
        data += row
    pal_bytes = b"".join(struct.pack("<BBBB", b, g, r, 0) for (r, g, b) in (snap555(c) for c in pal))
    offset = 14 + 40 + len(pal_bytes)
    header = struct.pack("<2sIHHI", b"BM", offset + len(data), 0, 0, offset)
    info = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 4, 0, len(data), 2835, 2835, 16, 16)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + info + pal_bytes + bytes(data))
