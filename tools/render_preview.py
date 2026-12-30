"""Rigenera data/char/<nome>/preview.png dal modello 3D, inquadrato come gli altri."""
import re, sys
import numpy as np
from PIL import Image

name = sys.argv[1]
root = 'data/char/'
# il modello ripete alcuni numeri di nodo: ogni riga resta un nodo a se'
mats, nodes, parts_list = {}, {0: np.eye(4)}, []

def vec(line, key, default):
    m = re.search(r'\[%s\]\s*(\S+)\s+(\S+)\s+(\S+)' % key, line)
    return [float(v) for v in m.groups()] if m else default

def word(line, key):
    m = re.search(r'\[%s\]\s*(\S+)' % key, line)
    return m.group(1) if m else ''

def rot(axis, deg):
    a = np.radians(deg); c, s = np.cos(a), np.sin(a); m = np.eye(4)
    i, j = [(1, 2), (2, 0), (0, 1)][axis]
    m[i, i] = m[j, j] = c; m[j, i] = s; m[i, j] = -s
    return m

lines = []
for raw in open(root + name + '/shape.lst', encoding='latin-1'):
    raw = raw.strip()
    if raw.startswith('*'):
        lines.append(raw)
    elif raw and not raw.startswith('#') and lines:
        lines[-1] += ' ' + raw
for line in lines:
    if word(line, 'material'):
        mats[word(line, 'mat')] = (np.array(vec(line, 'diff', [.5]*3)),
                                   np.array(vec(line, 'spec', [0]*3)),
                                   float(word(line, 'exp') or 20))
        continue
    m = np.eye(4); r = vec(line, 'rot', [0, 0, 0])
    for act in word(line, 'order'):
        if act == '0':
            t = np.eye(4); t[:3, 3] = vec(line, 'trans', [0, 0, 0]); m = m @ t
        elif act in '123':
            m = m @ rot(int(act) - 1, r[int(act) - 1])
        elif act == '4':
            m = m @ np.diag(vec(line, 'scale', [1, 1, 1]) + [1])
        elif act == '9':
            m = m @ rot(1, r[2])
    w = nodes[int(word(line, 'par'))] @ m
    nodes[int(word(line, 'node'))] = w
    parts_list.append((w, word(line, 'mat')))

view = rot(1, -22)
parts = [(view @ w, mats[mat]) for w, mat in parts_list if mat in mats]
lo = np.full(3, 1e9); hi = -lo
for M, _ in parts:
    ext = np.linalg.norm(M[:3, :3], axis=1)
    lo = np.minimum(lo, M[:3, 3] - ext); hi = np.maximum(hi, M[:3, 3] + ext)
N = 512
scale = max(hi[1] - lo[1], hi[0] - lo[0]) / (N * 0.93)
cx, cy = (lo[:2] + hi[:2]) / 2
xs = cx + (np.arange(N) - N/2) * scale
ys = cy - (np.arange(N) - N/2) * scale
X, Y = np.meshgrid(xs, ys)
ref = Image.open(root + 'tux/preview.png').convert('RGB')
img = np.empty((N, N, 3)); img[:] = np.array(ref.getpixel((2, 2))) / 255.0
depth = np.full((N, N), -1e18)
light = np.array([0.45, 0.55, 0.7]); light /= np.linalg.norm(light)
half = light + [0, 0, 1]; half /= np.linalg.norm(half)
for M, (diff, spec, exp) in parts:
    I = np.linalg.inv(M)
    o = np.stack([X, Y, np.full_like(X, 100.0)], -1) @ I[:3, :3].T + I[:3, 3]
    d = I[:3, :3] @ np.array([0, 0, -1.0])
    a = d @ d; b = 2 * o @ d; c = (o * o).sum(-1) - 1
    disc = b*b - 4*a*c
    t = (-b - np.sqrt(np.maximum(disc, 0))) / (2*a)
    z = 100.0 - t
    hit = (disc > 0) & (z > depth)
    p = o[hit] + t[hit, None] * d
    nrm = p @ I[:3, :3]
    nrm /= np.linalg.norm(nrm, axis=1)[:, None]
    lam = np.maximum(nrm @ light, 0)[:, None]
    sp = np.maximum(nrm @ half, 0)[:, None] ** exp
    img[hit] = diff * (0.45 + 0.75 * lam) + spec * sp
    depth[hit] = z[hit]
out = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
out.resize((128, 128), Image.LANCZOS).save(root + name + '/preview.png')
