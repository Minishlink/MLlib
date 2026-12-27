"""Makes the files of tests/wii/data. Needs fonttools and ffmpeg. Usage: python3 tests/make_data.py"""
import pathlib
import struct
import subprocess
import zlib

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

DATA = pathlib.Path(__file__).parent / "wii/data"


def box(left, bottom, right, top):
    pen = TTGlyphPen(None)
    pen.moveTo((left, bottom))
    for point in ((left, top), (right, top), (right, bottom)):
        pen.lineTo(point)
    pen.closePath()
    return pen.glyph()


# Rectangles for the only characters that it has: a space, A, c, n, 1, an underscore and an apostrophe
def font():
    glyphs = {".notdef": box(100, 0, 900, 700), "space": TTGlyphPen(None).glyph(), "A": box(0, 0, 800, 800),
              "c": box(0, 0, 800, 400), "n": box(0, 0, 800, 400), "one": box(0, 0, 800, 800),
              "underscore": box(0, -200, 1000, -100), "quotesingle": box(100, 600, 200, 800)}
    builder = FontBuilder(1000)
    builder.setupGlyphOrder(list(glyphs))
    builder.setupCharacterMap({32: "space", 65: "A", 99: "c", 110: "n", 49: "one", 95: "underscore", 39: "quotesingle"})
    builder.setupGlyf(glyphs)
    builder.setupHorizontalMetrics({name: (1000, 0) for name in glyphs})
    builder.setupHorizontalHeader(ascent=800, descent=-200)
    builder.setupNameTable({"familyName": "MLlib tests", "styleName": "Regular"})
    builder.setupOS2(sTypoAscender=800, sTypoDescender=-200)
    builder.setupPost()
    builder.font["head"].created = builder.font["head"].modified = 0
    builder.save(DATA / "font.ttf")


def png(name, width, height, depth, color, rows, *chunks):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    header = struct.pack(">2I5B", width, height, depth, color, 0, 0, 0)
    data = zlib.compress(b"".join(b"\0" + row for row in rows), 9)
    (DATA / name).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + b"".join(chunk(*c) for c in chunks)
                              + chunk(b"IDAT", data) + chunk(b"IEND", b""))


# Four quarters: red and green, then blue and white
def quarters(width, height):
    red, green, blue, white = b"\xff\0\0", b"\0\xff\0", b"\0\0\xff", b"\xff\xff\xff"
    half = width // 2
    top, bottom = red * half + green * (width - half), blue * half + white * (width - half)
    return [top if y < height // 2 else bottom for y in range(height)]


def images():
    png("quarters.png", 16, 16, 8, 2, quarters(16, 16))
    png("odd.png", 10, 6, 8, 2, quarters(10, 6))
    # 16 colors: the left half has color 1, green, and the right one color 2, blue
    palette = b"\0\0\0" + b"\0\xff\0" + b"\0\0\xff"
    png("palette4.png", 8, 8, 4, 3, [b"\x11\x11\x22\x22"] * 8, (b"PLTE", palette))
    png("deep16.png", 8, 8, 16, 2, [b"\xff\xff\0\0\0\0" * 8] * 8)


# One pattern with a note on a square wave, for 4 channels
def mod():
    sample = bytes(([64] * 16 + [192] * 16) * 8)
    song = b"MLlib tests".ljust(20, b"\0")
    song += b"square".ljust(22, b"\0") + struct.pack(">HBBHH", len(sample) // 2, 0, 64, 0, len(sample) // 2)
    song += (bytes(22) + struct.pack(">HBBHH", 0, 0, 0, 0, 1)) * 30
    song += bytes([1, 127]) + bytes(128) + b"M.K."
    note = struct.pack(">HBB", 428, 0x10, 0)
    song += (note + bytes(12) + bytes(16 * 15)) * 4
    (DATA / "beep.mod").write_bytes(song + sample)


def mp3():
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "lavfi", "-i", "sine=440:duration=2:sample_rate=48000",
                    "-b:a", "64k", "-fflags", "+bitexact", DATA / "tone.mp3"], check=True)


DATA.mkdir(exist_ok=True)
font()
images()
mod()
mp3()
