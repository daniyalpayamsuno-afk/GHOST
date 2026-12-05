#!/usr/bin/env python3
"""Extend Assets/panelclean.png from the 1536x960 design plane (2304x1440 asset)
to the 1536x1200 design plane (2304x1800 asset).

Adds a third row of four control tiles (design y 914..1133), continues the
brushed-metal background below the old canvas bottom, and extends the left
plate so its bottom edge, screws and rounded corners keep the original
proportions. Pure Python stdlib (struct + zlib), no image libraries.

Run from the repository root:  python3 Design/design/extend_panel_row.py
"""
import hashlib
import json
import struct
import zlib

SRC = "Assets/panelclean.png"
DST = "Assets/panelclean.png"
MANIFEST = "Assets/manifest.json"

OLD_H = 1440
NEW_H = 1800

# Background continuation band: plain background below plate bottom (~1351)
# and below row-2 tiles (~1343), above the old canvas bottom.
BG_BAND = (1356, 1438)

# Left plate asset x range and texture band used to continue the interior.
PLATE_X = (19, 853)
PLATE_BAND = (1170, 1290)          # plain interior between value text and screws
PLATE_CAP = (1250, 1354)           # bottom cap: screws + rounded corners + edge
PLATE_CAP_DST_Y = 1608             # cap pasted here (edge lands at ~1706)
PLATE_FILL_Y = (1290, 1610)        # interior overwritten with continued texture

# Row-3 tiles: copied pixel-perfect from the clean row-2 tiles.
TILE_SRC_Y = (1014, 1343)
TILE_DST_Y = 1371
TILE_COLS = [(882, 348), (1245, 346), (1605, 330), (1956, 330)]


def read_png(path):
    data = open(path, "rb").read()
    pos = 8
    idat = b""
    w = h = 0
    while pos < len(data):
        ln = struct.unpack(">I", data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        if typ == b"IHDR":
            w, h = struct.unpack(">II", data[pos + 8:pos + 16])
        elif typ == b"IDAT":
            idat += data[pos + 8:pos + 8 + ln]
        elif typ == b"IEND":
            break
        pos += 12 + ln
    raw = zlib.decompress(idat)
    stride = w * 4
    rows = []
    prev = bytearray(stride)

    def paeth(a, b, c):
        p = a + b - c
        pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
        return a if pa <= pb and pa <= pc else (b if pb <= pc else c)

    pos = 0
    for _ in range(h):
        f = raw[pos]
        pos += 1
        line = bytearray(raw[pos:pos + stride])
        pos += stride
        if f == 1:
            for i in range(4, stride):
                line[i] = (line[i] + line[i - 4]) & 255
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif f == 3:
            for i in range(stride):
                left = line[i - 4] if i >= 4 else 0
                line[i] = (line[i] + ((left + prev[i]) // 2)) & 255
        elif f == 4:
            for i in range(stride):
                a = line[i - 4] if i >= 4 else 0
                c = prev[i - 4] if i >= 4 else 0
                line[i] = (line[i] + paeth(a, prev[i], c)) & 255
        rows.append(line)
        prev = line
    return w, h, rows


def write_png(path, w, h, rows):
    stride = w * 4
    out = bytearray()
    prev = bytes(stride)
    for y in range(h):
        cur = bytes(rows[y])
        # Up filter (except first row) keeps the vertical texture highly
        # compressible while staying simple and lossless.
        filt = 2 if y else 0
        delta = bytearray(stride)
        for i in range(stride):
            delta[i] = (cur[i] - prev[i]) & 255
        out.append(filt)
        out += delta
        prev = cur
    comp = zlib.compress(bytes(out), 9)

    def chunk(typ, payload):
        c = struct.pack(">I", len(payload)) + typ + payload
        return c + struct.pack(">I", zlib.crc32(typ + payload) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", comp)
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def fill_band(canvas, band, x0, x1, y_start, y_end, anchor_bottom=True):
    """Continue a texture band with reflection tiling, anchored so the first
    fill row continues seamlessly from the row above y_start."""
    lo, hi = band
    segment = [bytes(canvas[y][x0 * 4:x1 * 4]) for y in range(lo, hi)]
    if anchor_bottom:
        order = list(reversed(segment))  # begins with the row just above y_start
    else:
        order = list(segment)
    y = y_start
    flip = False
    while y < y_end:
        for row in order:
            if y >= y_end:
                break
            if canvas[y] is None:
                canvas[y] = bytearray((x1 - x0) * 4)
            canvas[y][x0 * 4:x1 * 4] = row
            y += 1
        flip = not flip
        order = list(reversed(order))


def main():
    w, h, rows = read_png(SRC)
    assert (w, h) == (2304, OLD_H), (w, h)
    canvas = [None] * NEW_H
    for y in range(OLD_H):
        canvas[y] = bytearray(rows[y])

    # 1. Background continuation below the old canvas bottom.
    fill_band(canvas, BG_BAND, 0, w, OLD_H, NEW_H, anchor_bottom=True)

    # 2. Left plate interior continuation (overwrites old screws/bottom edge).
    fill_band(canvas, PLATE_BAND, PLATE_X[0], PLATE_X[1],
              PLATE_FILL_Y[0], PLATE_FILL_Y[1], anchor_bottom=True)

    # 3. Paste the plate bottom cap (screws, rounded corners, edge) lower.
    x0, x1 = PLATE_X
    for i in range(PLATE_CAP[1] - PLATE_CAP[0]):
        canvas[PLATE_CAP_DST_Y + i][x0 * 4:x1 * 4] = \
            rows[PLATE_CAP[0] + i][x0 * 4:x1 * 4]

    # 4. Third tile row copied from the clean second row.
    for x0, tw in TILE_COLS:
        for i in range(TILE_SRC_Y[1] - TILE_SRC_Y[0]):
            dst = canvas[TILE_DST_Y + i]
            src = rows[TILE_SRC_Y[0] + i]
            dst[x0 * 4:(x0 + tw) * 4] = src[x0 * 4:(x0 + tw) * 4]

    write_png(DST, w, NEW_H, canvas)

    digest = hashlib.sha256(open(DST, "rb").read()).hexdigest()
    manifest = json.load(open(MANIFEST))
    for entry in manifest:
        if entry["file"] == "panelclean.png":
            entry["size"] = [w, NEW_H]
            entry["sha256"] = digest
    json.dump(manifest, open(MANIFEST, "w"), indent=2)
    open(MANIFEST, "a").write("\n")
    print("panelclean.png ->", w, "x", NEW_H, "sha256", digest)


if __name__ == "__main__":
    main()
