"""Our own pictures, added when the pack is exported: PSP buttons as extra font characters.
usage (preview only): psp_art.py <gmx project> <out.png>"""

try:
    import os
    import numpy as np
    from PIL import Image, ImageDraw
except ImportError:
    pass  # the translator only needs the character codes
CROSS, CIRCLE, SQUARE, TRIANGLE, L, R, UP, DOWN, LEFT, RIGHT, NUB, PAD, NUP, NDOWN, NLEFT = (
    "\1\2\3\4\5\6\7\x08\x0e\x14\x0f\x10\x11\x12\x13"  # character codes the game's text never uses
)
FONTS = {
    "fntScore": (13, 11, 15, 1),
    "fntScoreUpdate": (13, 11, 15, 1),
    "fntMenu": (17, 15, 20, 1),
}  # round button size, shoulder button height, bottom row, gap


def disc(n, kind):
    a = np.zeros((n, n), bool)
    c = (n - 1) / 2
    y, x = np.mgrid[:n, :n]
    a[(x - c) ** 2 + (y - c) ** 2 <= (n / 2) ** 2 - 0.3] = 1
    r = n // 4
    X, Y = np.abs(x - c), np.abs(y - c)
    thick = 1 if n < 16 else 1.5  # the sign is cut out of the button
    if kind == CROSS:
        a &= ~((np.abs(X - Y) < thick * 0.8) & (X <= r) & (Y <= r))
    if kind == CIRCLE:
        d = np.hypot(x - c, y - c)
        a &= ~((d <= r + 0.6) & (d > r + 0.6 - thick * 1.1))
    if kind == SQUARE:
        a &= ~((np.maximum(X, Y) <= r) & (np.maximum(X, Y) > r - thick))
    if kind == TRIANGLE:
        for i in range(2 * r):
            half = int(round(i * (r + 0.5) / (2 * r - 1)))
            yy = int(c) - r + i
            for q in range(int(np.ceil(thick))):
                a[yy, min(int(c) - half + q, int(c))] = a[yy, max(int(c) + half - q, int(c))] = 0
            if i >= 2 * r - thick:
                a[yy, int(c) - half : int(c) + half + 1] = 0
    return a


LET = {L: ["#....", "#....", "#....", "#....", "#####"], R: ["####.", "#...#", "####.", "#..#.", "#...#"]}


def shoulder(h, k):
    g = np.array([[c == "#" for c in r] for r in LET[k]])
    m = h - 5
    ys = (np.arange(m) * 5 / m).astype(int)
    g = g[ys][:, np.repeat(np.arange(5), 1)] if h < 13 else np.repeat(g[ys], 2, 1)
    w = g.shape[1] + 8
    a = np.ones((h, w), bool)
    o = (h - m) // 2
    a[o : o + m, 4 : 4 + g.shape[1]] &= ~g
    cut = 3 if h < 13 else 4  # outer top corner is round, like on the console
    for i in range(cut):
        n = cut - i
        if k == L:
            a[i, :n] = 0
        else:
            a[i, w - n :] = 0
    a[0, -1 if k == L else 0] = a[-1, 0] = a[-1, -1] = 0
    return a


def cross(n, k):
    t = n // 3 | 1
    s = (n - t) // 2
    y, x = np.mgrid[:n, :n]
    v = (x >= s) & (x < s + t)
    h = (y >= s) & (y < s + t)
    a = np.where(v | h, 95, 0).astype(np.uint8)  # the whole pad is dim, the pressed direction is a bright arrow
    if k == PAD:
        return np.where(a > 0, 255, 0).astype(np.uint8)
    c = n // 2
    b = np.zeros((n, n), bool)  # the arrow: a head a little wider than the arm, and a short shaft
    for i in range(s + 1):
        b[i, c - i : c + i + 1] = 1
    b[s + 1 : c + 2, c - t // 4 : c + t // 4 + 1] = 1
    a[{UP: b, DOWN: b[::-1], LEFT: b.T, RIGHT: b.T[::-1]}[k]] = 255
    return a


def nub(n, k):
    c = (n - 1) / 2
    y, x = np.mgrid[:n, :n]
    d = (x - c) ** 2 + (y - c) ** 2
    a = np.where(d <= (n / 2) ** 2 - 0.3, 95, 0).astype(
        np.uint8
    )  # the stick: a dim round with a bright cap; pushed: with the arrow of the D-pad
    if k == NUB:
        a[d <= (n / 2 - 2.6) ** 2] = 255
        return a
    return np.maximum(a, np.where(cross(n, {NUP: UP, NDOWN: DOWN, NLEFT: LEFT}[k]) == 255, 255, 0).astype(np.uint8))


def icons(font):
    n, h, bottom, gap = FONTS[font]
    for k in (CROSS, CIRCLE, SQUARE, TRIANGLE):
        yield k, disc(n, k), bottom - n
    for k in (L, R):
        yield k, shoulder(h, k), bottom - h - (n - h) // 2
    for k in (UP, DOWN, LEFT, RIGHT, PAD):
        yield k, cross(n, k), bottom - n
    for k in (NUB, NUP, NDOWN, NLEFT):
        yield k, nub(n, k), bottom - n


def font(name, a, glyphs):
    """a: RGBA atlas, glyphs: list of (character,x,y,w,h,shift,offset). Adds rows of buttons below the atlas; glyphs stay as high as the font, so no text moves."""
    if name not in FONTS:
        return a, glyphs
    H = max(g[4] for g in glyphs)
    W = a.shape[1]
    bg = np.zeros((H + 2, W, 4), np.uint8)
    bg[..., :3] = a[0, 0, :3]
    out = list(glyphs)
    rows = []
    x = W
    for k, m, top in icons(name):
        h, w = m.shape
        assert top >= 0 and top + h <= H and w + 4 < W, (name, ord(k), top, h, H)
        if x + w >= W:
            rows.append(bg.copy())
            x = 2  # the next row
        row = rows[-1]
        row[1 + top : 1 + top + h, x : x + w, 3] = m if m.dtype == np.uint8 else m * 255
        row[1 + top : 1 + top + h, x : x + w, :3] = 255
        out.append((ord(k), x, a.shape[0] + (len(rows) - 1) * (H + 2) + 1, w, H, w + 2, 1))
        x += w + 2
    return np.concatenate([a] + rows), out


# ---- the title is the game's own four frames of the original logo in every language
def sprite(name, frames):
    return frames


if __name__ == "__main__":
    import sys, xml.etree.ElementTree as E

    G, out = sys.argv[1:3]
    im = Image.new("RGB", (1200, 640), (60, 60, 90))
    y = 10
    for n in FONTS:
        r = E.parse(f"{G}/fonts/{n}.font.gmx").getroot()
        a = np.array(Image.open(f"{G}/fonts/" + r.findtext("image")).convert("RGBA"))
        g = [
            tuple(int(x.get(k)) for k in ("character", "x", "y", "w", "h", "shift", "offset")) for x in r.iter("glyph")
        ]
        a, g = font(n, a, g)
        m = {x[0]: x for x in g}
        t = (
            "PRESS "
            + CROSS
            + CIRCLE
            + SQUARE
            + TRIANGLE
            + " "
            + L
            + " "
            + R
            + " "
            + UP
            + DOWN
            + LEFT
            + RIGHT
            + " "
            + NUB
            + PAD
            + NUP
            + NDOWN
            + NLEFT
            + " TO"
        )
        x = 4
        for c in t:
            _, gx, gy, gw, gh, sh, of = m[ord(c)]
            b = Image.fromarray(a[gy : gy + gh, gx : gx + gw])
            b = b.resize((gw * 4, gh * 4), 0)
            im.paste(b, (x + of * 4, y), b)
            x += sh * 4
        y += 100
    im.save(out)
