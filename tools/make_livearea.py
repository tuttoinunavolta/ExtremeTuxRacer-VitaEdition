"""Rigenera bg.png e startup.png della LiveArea (stile a1). Da lanciare nella radice del repo.

startup.png e' il ritaglio esatto di bg.png che gli sta dietro, piu' il logo.
La posizione (280, 139) viene dai layout_hint del firmware (a1: centro del
riquadro 32 px sopra il centro della card) e coincide con quella di Vita3K.
"""
import re
import numpy as np
from PIL import Image

OUT = 'sce_sys/livearea/contents/'
W, H = 840, 500
GATE = (280, 139, 560, 297)
# (personaggio, x del centro, y dei piedi, pixel per unita' del modello)
# le due coppie sono speculari rispetto a x = 420
INNER, OUTER = 170, 62
CHARS = [('boris', OUTER, 470), ('samuel', W - OUTER, 470),
         ('tux', INNER, 488), ('trixi', W - INNER, 488)]
HEIGHT = {470: 150, 488: 215}   # altezza in pixel del corpo di riferimento (Tux)


def vec(line, key, default):
    m = re.search(r'\[%s\]\s*(\S+)\s+(\S+)\s+(\S+)' % key, line)
    return [float(v) for v in m.groups()] if m else default


def word(line, key):
    m = re.search(r'\[%s\]\s*(\S+)' % key, line)
    return m.group(1) if m else ''


def rot(axis, deg):
    a = np.radians(deg)
    c, s = np.cos(a), np.sin(a)
    m = np.eye(4)
    i, j = [(1, 2), (2, 0), (0, 1)][axis]
    m[i, i] = m[j, j] = c
    m[j, i] = s
    m[i, j] = -s
    return m


def load(name):
    """Le sfere visibili del modello, con le stesse regole di src/tux.cpp."""
    lines = []
    for raw in open('data/char/%s/shape.lst' % name, encoding='latin-1'):
        raw = raw.strip()
        if raw.startswith('*'):
            lines.append(raw)
        elif raw and not raw.startswith('#') and lines:
            lines[-1] += ' ' + raw
    mats, nodes, parts = {}, {0: np.eye(4)}, []
    for line in lines:
        if word(line, 'material'):
            mats[word(line, 'mat')] = (np.array(vec(line, 'diff', [.5] * 3)),
                                       np.array(vec(line, 'spec', [0] * 3)),
                                       float(word(line, 'exp') or 50))
            continue
        m = np.eye(4)
        r = vec(line, 'rot', [0, 0, 0])
        order = word(line, 'order')
        for act in order:
            if act == '0':
                t = np.eye(4)
                t[:3, 3] = vec(line, 'trans', [0, 0, 0])
                m = m @ t
            elif act in '123':
                m = m @ rot(int(act) - 1, r[int(act) - 1])
            elif act == '4':
                m = m @ np.diag(vec(line, 'scale', [1, 1, 1]) + [1])
            elif act == '9':
                m = m @ rot(1, r[2])
        w = nodes[int(word(line, 'par'))] @ m
        nodes[int(word(line, 'node'))] = w
        # si disegna solo con l'azione 5 e [vis] > 0 (il fiocco di Trixi ha un
        # nodo padre senza [vis]); le sfere a volume zero di Samuel si saltano
        if ('5' in order and float(word(line, 'vis') or 0) > 0
                and abs(np.linalg.det(w[:3, :3])) > 1e-9):
            mat = mats.get(word(line, 'mat'), (np.full(3, .5), np.zeros(3), 50))
            parts.append((w, mat))
    view = rot(1, -22)
    return [(view @ w, mat) for w, mat in parts]


def bounds(parts):
    lo, hi = np.full(3, 1e9), np.full(3, -1e9)
    for M, _ in parts:
        ext = np.linalg.norm(M[:3, :3], axis=1)
        lo = np.minimum(lo, M[:3, 3] - ext)
        hi = np.maximum(hi, M[:3, 3] + ext)
    return lo, hi


def render(name, ppu, ss=3):
    """RGBA del personaggio; restituisce anche dove cadono asse e piedi."""
    parts = load(name)
    lo, hi = bounds(parts)
    step = 1 / (ppu * ss)
    half_w = max(abs(lo[0]), abs(hi[0])) + 4 * step
    nx = int(np.ceil(half_w / step)) * 2
    ny = int(np.ceil((hi[1] - lo[1]) / step)) + 8
    nx += (-nx) % ss
    ny += (-ny) % ss
    xs = (np.arange(nx) - nx / 2 + .5) * step
    ys = hi[1] + 4 * step - (np.arange(ny) + .5) * step
    X, Y = np.meshgrid(xs, ys)
    img = np.zeros((ny, nx, 4))
    depth = np.full((ny, nx), -1e18)
    light = np.array([0.45, 0.55, 0.7])
    light /= np.linalg.norm(light)
    half = light + [0, 0, 1]
    half /= np.linalg.norm(half)
    for M, (diff, spec, exp) in parts:
        I = np.linalg.inv(M)
        o = np.stack([X, Y, np.full_like(X, 100.0)], -1) @ I[:3, :3].T + I[:3, 3]
        d = I[:3, :3] @ np.array([0, 0, -1.0])
        a = d @ d
        b = 2 * o @ d
        c = (o * o).sum(-1) - 1
        disc = b * b - 4 * a * c
        t = (-b - np.sqrt(np.maximum(disc, 0))) / (2 * a)
        z = 100.0 - t
        hit = (disc > 0) & (z > depth)
        p = o[hit] + t[hit, None] * d
        nrm = p @ I[:3, :3]
        nrm /= np.linalg.norm(nrm, axis=1)[:, None]
        lam = np.maximum(nrm @ light, 0)[:, None]
        sp = np.maximum(nrm @ half, 0)[:, None] ** exp
        rgb = np.clip(diff * (0.45 + 0.75 * lam) + spec * sp, 0, 1)
        img[hit] = np.concatenate([rgb, np.ones((len(rgb), 1))], 1)
        depth[hit] = z[hit]
    out = Image.fromarray((img * 255).round().astype(np.uint8), 'RGBA')
    out = out.convert('RGBa').resize((nx // ss, ny // ss), Image.LANCZOS).convert('RGBA')
    feet = (hi[1] + 4 * step - lo[1]) * ppu
    return out, out.width / 2, feet


def palette(rgb, n):
    q = Image.fromarray(rgb).quantize(n, method=Image.MEDIANCUT, kmeans=3,
                                      dither=Image.NONE)
    return np.array(q.getpalette()[:n * 3], np.uint8).reshape(-1, 3)


def paint(rgb, pal):
    """Indici dei colori di pal piu' vicini, con dithering."""
    p = Image.new('P', (1, 1))
    flat = pal.reshape(-1).tolist()
    p.putpalette(flat + flat[:3] * (256 - len(pal)))
    idx = np.array(Image.fromarray(rgb).quantize(palette=p, dither=Image.FLOYDSTEINBERG))
    idx[idx >= len(pal)] = 0
    return idx


def save(idx, pal, path):
    im = Image.fromarray(idx.astype(np.uint8), 'P')
    im.putpalette(pal.reshape(-1).tolist())
    im.save(path, optimize=True)


def main():
    sky = Image.open('data/env/etr/sunny/frontH.png').convert('RGB')
    bg = sky.resize((W, W), Image.LANCZOS).crop((0, 244, W, 244 + H)).convert('RGBA')
    lo, hi = bounds(load('tux'))
    who = Image.new('L', (W, H))     # dove stanno i personaggi
    for name, cx, feet_y in CHARS:
        im, ax, ay = render(name, HEIGHT[feet_y] / (hi[1] - lo[1]))
        if cx < W / 2:   # a sinistra si specchia, cosi' tutti guardano al centro
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        at = (round(cx - ax), round(feet_y - ay))
        bg.alpha_composite(im, at)
        who.paste(255, at, im.getchannel('A').point(lambda a: 255 if a > 127 else 0))
    who = np.array(who) > 0
    bg = np.array(bg.convert('RGB'))

    # I primi 128 colori sono quelli del riquadro: startup.png li riusa identici,
    # cosi' lo sfondo dentro e fuori combacia pixel per pixel. Il cielo alto e i
    # personaggi hanno colori propri (altrimenti il fiocco rosso diventa arancio).
    x0, y0, x1, y1 = GATE
    pal_gate = palette(bg[y0:y1, x0:x1], 128)
    pal_sky = np.concatenate([pal_gate, palette(bg[:y0], 40)])
    pal_who = palette(bg[who][None], 88)
    pal_bg = np.concatenate([pal_sky, pal_who])
    idx = paint(bg, pal_sky)
    idx[who] = paint(bg, pal_who)[who] + len(pal_sky)
    idx[y0:y1, x0:x1] = paint(bg[y0:y1, x0:x1], pal_gate)
    save(idx, pal_bg, OUT + 'bg.png')

    logo = Image.open('data/textures/menu_title.png').convert('RGBA')
    logo = logo.crop(logo.getchannel('A').point(lambda a: 255 if a > 24 else 0).getbbox())
    lw = 268
    logo = logo.convert('RGBa').resize((lw, round(logo.height * lw / logo.width)),
                                       Image.LANCZOS).convert('RGBA')
    crop = Image.fromarray(pal_bg[idx[y0:y1, x0:x1]]).convert('RGBA')
    at = ((x1 - x0 - lw) // 2, 8)   # in alto: in basso il sistema mette "Avvia"
    crop.alpha_composite(logo, at)
    crop = np.array(crop.convert('RGB'))
    mask = np.zeros(crop.shape[:2], bool)
    mask[at[1]:at[1] + logo.height, at[0]:at[0] + lw] = np.array(logo.getchannel('A')) > 0
    pal_start = np.concatenate([pal_gate, palette(crop[mask][None], 128)])
    start = idx[y0:y1, x0:x1].copy()
    start[mask] = paint(crop, pal_start)[mask]
    save(start, pal_start, OUT + 'startup.png')

    a = np.array(Image.open(OUT + 'bg.png').convert('RGB'))[y0:y1, x0:x1]
    b = np.array(Image.open(OUT + 'startup.png').convert('RGB'))
    assert (a[~mask] == b[~mask]).all(), 'riquadro e sfondo non combaciano'
    print('ok, %d pixel di sfondo identici' % (~mask).sum())


if __name__ == '__main__':
    main()
