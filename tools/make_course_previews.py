"""Disegna data/courses/<pista>/preview.png dai dati della pista, con Tux di spalle.

Da lanciare nella radice del repo:
    python3 tools/make_course_previews.py pista[:punto] ...
"punto" e' la frazione di pista (0-1) in cui mettere Tux. Tux e' ritagliato
dall'anteprima di Bunny Hill, cosi' e' uguale a quello delle altre piste.
"""
import re
import sys
import numpy as np
from PIL import Image, ImageFilter

W, H, SS = 192, 144, 4
FOV = 60.0
SKY = 'data/env/etr/sunny/'
DEFAULT = ['bronze_set', 'comepeces', 'el_reto', 'laberinto', 'touch_the_moon', 'tuxway']


def rgb(path):
    return np.asarray(Image.open(path).convert('RGB'), dtype=float)


def terrain_types():
    text = open('data/terrains/terrains.lst', encoding='latin-1').read()
    text = '\n'.join(l for l in text.splitlines() if not l.startswith('#'))
    out = []
    for item in text.split('*[name]')[1:]:
        tex = re.search(r'\[texture\]\s*(\S+)', item).group(1)
        col = re.search(r'\[col\]\s*(\d+)\s+(\d+)\s+(\d+)', item)
        out.append((tex, [int(v) for v in col.groups()]))
    return out


def course_info(name):
    for line in open('data/courses/courses.lst', encoding='latin-1'):
        if line.startswith('*') and re.search(r'\[dir\]\s*%s\b' % name, line):
            break
    dim = open('data/courses/%s/course.dim' % name, encoding='latin-1').read()

    def get(key, default=None):
        m = re.search(r'\[%s\]\s*([\d.]+)' % key, dim)
        return float(m.group(1)) if m else default
    return (get('width'), get('length'), get('angle', 10), get('scale', 10),
            get('startx'))


def load(name):
    d = 'data/courses/%s/' % name
    width, length, angle, scale, startx = course_info(name)
    img = np.asarray(Image.open(d + 'elev.png').convert('RGB'), dtype=float)[..., 0]
    ny, nx = img.shape
    elev = (img[::-1, ::-1] - 127) / 255 * scale
    elev = elev - np.arange(ny)[:, None] / ny * length * np.tan(np.radians(angle))
    types = terrain_types()
    tmap = rgb(d + 'terrain.png')[::-1, ::-1]
    cols = np.array([c for _, c in types], dtype=float)
    dist = np.abs(tmap[:, :, None, :] - cols[None, None]).max(-1)
    terr = dist.argmin(-1)
    terr[dist.min(-1) > 30] = [t for t, _ in types].index('snow.png')
    return dict(width=width, length=length, elev=elev, terr=terr, types=types,
                nx=nx, ny=ny, startx=startx or width / 2, angle=angle, dir=d)


def sample(a, fx, fy):
    ix = np.clip(fx.astype(int), 0, a.shape[1] - 2)
    iy = np.clip(fy.astype(int), 0, a.shape[0] - 2)
    u = np.clip(fx - ix, 0, 1)
    v = np.clip(fy - iy, 0, 1)
    if a.ndim == 3:
        u, v = u[..., None], v[..., None]
    return ((a[iy, ix] * (1 - u) + a[iy, ix + 1] * u) * (1 - v)
            + (a[iy + 1, ix] * (1 - u) + a[iy + 1, ix + 1] * u) * v)


def height(c, x, z):
    return sample(c['elev'], x / c['width'] * (c['nx'] - 1),
                  -z / c['length'] * (c['ny'] - 1))


def sky(dirs):
    """Cubo del cielo del gioco: davanti, sinistra, destra e sopra."""
    x, y, z = dirs[..., 0], dirs[..., 1], dirs[..., 2]
    ax, ay, az = np.abs(x), np.abs(y), np.abs(z)
    out = np.zeros(dirs.shape)
    front = (az >= ax) & (az >= ay)
    top = (~front) & (ay >= ax) & (y > 0)
    faces = [('frontH', front, x / np.maximum(az, 1e-6), -y / np.maximum(az, 1e-6)),
             ('topH', top, x / np.maximum(ay, 1e-6), z / np.maximum(ay, 1e-6)),
             ('leftH', ~front & ~top & (x < 0), -z / np.maximum(ax, 1e-6),
              -y / np.maximum(ax, 1e-6)),
             ('rightH', ~front & ~top & (x >= 0), z / np.maximum(ax, 1e-6),
              -y / np.maximum(ax, 1e-6))]
    for name, mask, u, v in faces:
        img = rgb(SKY + name + '.png')
        n = img.shape[0] - 1
        out[mask] = sample(img, (np.clip(u[mask], -1, 1) + 1) / 2 * n,
                           (np.clip(v[mask], -1, 1) + 1) / 2 * n)
    return out


def render(name, where):
    c = load(name)
    w, h = W * SS, H * SS
    z0 = -where * c['length']
    x0 = c['startx']
    eye = np.array([x0, height(c, np.array(x0), np.array(z0 + 0.0)) + 2.3, z0])
    ahead = height(c, np.array(x0), np.array(z0 - 25.0))
    pitch = np.arctan2(ahead - (eye[1] - 2.3), 25.0) - np.radians(4)
    pitch = np.clip(pitch, np.radians(-35), np.radians(-8))
    t = np.tan(np.radians(FOV / 2))
    px = (np.arange(w) + .5) / w * 2 - 1
    py = 1 - (np.arange(h) + .5) / h * 2
    cx, cy = np.meshgrid(px * t * w / h, py * t)
    cp, sp = np.cos(pitch), np.sin(pitch)
    dirs = np.stack([cx, cy * cp + sp, cy * sp - cp], -1)

    # raggio contro il terreno, con passi sempre piu' lunghi
    depth = np.full((h, w), np.inf)
    active = np.ones((h, w), bool)
    last, s = 0.3, 0.3
    while s < 140 and active.any():
        d = dirs[active]
        p = eye + d * s
        inside = (p[:, 0] >= 0) & (p[:, 0] <= c['width']) & (-p[:, 2] <= c['length'])
        hit = inside & (p[:, 1] <= height(c, p[:, 0], p[:, 2]))
        if hit.any():
            lo, hi = np.full(hit.sum(), last), np.full(hit.sum(), s)
            for _ in range(8):
                mid = (lo + hi) / 2
                q = eye + d[hit] * mid[:, None]
                under = q[:, 1] <= height(c, q[:, 0], q[:, 2])
                hi = np.where(under, mid, hi)
                lo = np.where(under, lo, mid)
            iy, ix = np.nonzero(active)
            depth[iy[hit], ix[hit]] = hi
            active[iy[hit], ix[hit]] = False
        last, s = s, s + max(0.12, s * 0.012)

    img = sky(dirs)
    horizon = sky(np.array([[[0.0, 0.03, -1.0]]]))[0, 0] * .4 + np.array([215, 225, 245]) * .6
    ground = np.isfinite(depth)
    p = eye + dirs[ground] * depth[ground][:, None]
    x, z = p[:, 0], p[:, 2]
    e = 0.6
    nrm = np.stack([height(c, x - e, z) - height(c, x + e, z), np.full_like(x, 2 * e),
                    height(c, x, z - e) - height(c, x, z + e)], -1)
    nrm /= np.linalg.norm(nrm, axis=1)[:, None]
    light = np.array([0.55, 0.7, 0.45])
    light /= np.linalg.norm(light)
    lam = np.clip(nrm @ light, 0, 1)[:, None]
    shade = np.array([0.55, 0.62, 0.82]) + lam * np.array([0.55, 0.50, 0.36])

    # colori dei terreni, sfumati tra un tipo e l'altro come nel gioco
    fx = x / c['width'] * (c['nx'] - 1)
    fy = -z / c['length'] * (c['ny'] - 1)
    col = np.zeros((x.size, 3))
    total = np.zeros((x.size, 1))
    for k, (tex, _) in enumerate(c['types']):
        here = (c['terr'] == k)
        if not here.any():
            continue
        weight = sample(here.astype(float), fx, fy)[:, None]
        t_img = rgb('data/terrains/' + tex)
        t_img = np.asarray(Image.fromarray(t_img.astype(np.uint8)).resize(
            (128, 128), Image.LANCZOS), dtype=float)
        col += weight * t_img[(np.floor(z / 6 * 128) % 128).astype(int),
                              (np.floor(x / 6 * 128) % 128).astype(int)]
        total += weight
    col = col / np.maximum(total, 1e-6) * shade
    fog = np.clip((depth[ground] - 30) / 100, 0, .9)[:, None]
    img[ground] = col * (1 - fog) + horizon * fog

    draw_objects(c, img, depth, eye, pitch, t, horizon)
    out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
    add_tux(out)
    out.save(c['dir'] + 'preview.png', optimize=True)


def draw_objects(c, img, depth, eye, pitch, t, horizon):
    h, w = depth.shape
    marks = rgb(c['dir'] + 'trees.png')
    r, g, b = marks[..., 0], marks[..., 1], marks[..., 2]
    kinds = [((r < 150) & (b > 200), 'herring.png', 1, 1),
             ((abs(r - 194) < 10) & (abs(g - 40) < 10) & (abs(b - 40) < 10), 'flag.png', 1.2, 1.2),
             ((abs(r - 128) < 10) & (abs(g - 128) < 10) & (b < 10), 'start.png', 6, 9),
             ((r > 220) & (g > 220) & (b < 20), 'finish.png', 6, 9),
             ((r > 220) & (g > 220) & (b > 220), 'snowy_tree1.png', 4, 2.6),
             ((r > 220) & (abs(g - 96) < 10) & (b < 40), 'tree_barren2.png', 4, 3),
             ((r < 40) & (g > 220) & (b < 80), 'shrub.png', 1.2, 1.2)]
    ny, nx = r.shape
    found = []
    for mask, tex, ht, diam in kinds:
        for y, x in zip(*np.nonzero(mask)):
            pos = np.array([(nx - x) / (nx - 1) * c['width'], 0,
                            -(ny - y) / (ny - 1) * c['length']])
            pos[1] = height(c, np.array(pos[0]), np.array(pos[2]))
            found.append((pos, tex, ht, diam))
    cp, sp = np.cos(pitch), np.sin(pitch)
    fwd, up = np.array([0, sp, -cp]), np.array([0, cp, sp])
    textures = {}
    found.sort(key=lambda o: -((o[0] - eye) @ fwd))
    for pos, tex, ht, diam in found:
        rel = pos - eye
        dist = rel @ fwd
        if dist < 3 or dist > 110:
            continue
        if tex not in textures:
            textures[tex] = Image.open('data/objects/' + tex).convert('RGBA')
        ppu = h / 2 / (t * dist)
        sw, sh = max(1, int(diam * ppu)), max(1, int(ht * ppu))
        if sw > w * 2:
            continue
        sprite = np.asarray(textures[tex].resize((sw, sh), Image.LANCZOS), dtype=float)
        left = int(w / 2 + rel[0] * ppu - sw / 2)
        bottom = int(h / 2 - (rel @ up) * ppu)
        x1, x2 = max(left, 0), min(left + sw, w)
        y1, y2 = max(bottom - sh, 0), min(bottom, h)
        if x1 >= x2 or y1 >= y2:
            continue
        part = sprite[y1 - (bottom - sh):y2 - (bottom - sh), x1 - left:x2 - left]
        alpha = part[..., 3:] / 255 * (depth[y1:y2, x1:x2] > dist - 1.5)[..., None]
        fog = min(max((dist - 30) / 100, 0), .9)
        col = part[..., :3] * (1 - fog) + horizon * fog
        img[y1:y2, x1:x2] = img[y1:y2, x1:x2] * (1 - alpha) + col * alpha


def add_tux(out):
    ref = Image.open('data/courses/bunny_hill/preview.png').convert('RGB')
    box = (74, 96, 119, 136)
    crop = np.asarray(ref.crop(box), dtype=float)
    r, g, b = crop[..., 0], crop[..., 1], crop[..., 2]
    body = (crop.mean(-1) < 90) | ((r > 120) & (r - b > 60))
    mask = Image.fromarray((body * 255).astype(np.uint8))
    mask = mask.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.MinFilter(3))
    mask = mask.filter(ImageFilter.GaussianBlur(0.5))
    shadow = Image.new('L', out.size, 0)
    shadow.paste(mask.point(lambda v: v // 3), (box[0] - 2, box[1] + 3))
    out.paste(Image.new('RGB', out.size, (70, 90, 140)), (0, 0),
              shadow.filter(ImageFilter.GaussianBlur(2)))
    out.paste(ref.crop(box), box[:2], mask)


if __name__ == '__main__':
    for arg in sys.argv[1:] or DEFAULT:
        name, _, where = arg.partition(':')
        render(name, float(where or 0.04))
