"""Generates a crisp multi-resolution Code Vein crimson blood-crystal app.ico (PNG-in-ICO, 256/64/48/32/16)."""
import math, struct, zlib
from pathlib import Path

def make_png(size):
    rows = bytearray()
    c = (size - 1) * 0.5
    r_outer = size * 0.46
    for y in range(size):
        rows.append(0) # filter None
        ny = (y - c) / r_outer
        for x in range(size):
            nx = (x - c) / r_outer
            # Rounded obsidian shield/circle + crimson blood crystal diamond inside
            dist_c = math.hypot(nx, ny)
            d_dia = abs(nx) * 1.15 + abs(ny) * 0.92
            r, g, b, a = 0, 0, 0, 0
            if dist_c <= 1.04:
                aa_bg = max(0.0, min(1.0, (1.04 - dist_c) * (size * 0.35)))
                # Obsidian-crimson radial backdrop
                r = int(20 + 26 * max(0.0, 1.0 - dist_c))
                g = int(16 + 10 * max(0.0, 1.0 - dist_c))
                b = int(28 + 16 * max(0.0, 1.0 - dist_c))
                a = int(255 * aa_bg)
                # Subtle outer crimson ring
                if 0.88 <= dist_c <= 1.02:
                    t = 1.0 - abs(dist_c - 0.95) / 0.08
                    t = max(0.0, min(1.0, t))
                    r = int(r * (1 - t) + 215 * t)
                    g = int(g * (1 - t) + 46 * t)
                    b = int(b * (1 - t) + 68 * t)
                # Inner Blood Crystal diamond
                if d_dia <= 0.72:
                    aa_d = max(0.0, min(1.0, (0.72 - d_dia) * (size * 0.35)))
                    shade = 0.65 + 0.35 * max(0.0, 1.0 - (nx * 0.6 + ny * 0.8))
                    dr = min(255, int(225 * shade))
                    dg = min(255, int(44 * shade + (30 if nx < 0 and ny < 0 else 0)))
                    db = min(255, int(72 * shade + (20 if nx < 0 and ny < 0 else 0)))
                    # Specular highlight facet on top-left
                    if nx < 0 and ny < 0.05 and d_dia < 0.56:
                        dr = min(255, dr + 28); dg = min(255, dg + 32); db = min(255, db + 36)
                    r = int(r * (1 - aa_d) + dr * aa_d)
                    g = int(g * (1 - aa_d) + dg * aa_d)
                    b = int(b * (1 - aa_d) + db * aa_d)
            rows.extend((r, g, b, a))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(rows), 9)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")

sizes = [16, 32, 48, 64, 256]
imgs = [make_png(s) for s in sizes]
out = bytearray()
out += struct.pack("<HHH", 0, 1, len(sizes))
off = 6 + 16 * len(sizes)
for s, png in zip(sizes, imgs):
    w = 0 if s == 256 else s
    out += struct.pack("<BBBBHHII", w, w, 0, 0, 1, 32, len(png), off)
    off += len(png)
for png in imgs:
    out += png

p = Path(r"C:\Users\omnissa\.t3\projects\codevein-multiplayerbig\installer\app.ico")
p.write_bytes(out)
print(f"Generated {p.name} ({len(out)} bytes)")
