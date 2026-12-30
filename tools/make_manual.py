"""Rigenera le pagine del manuale della LiveArea in tutte le lingue.

Da lanciare nella radice del repo. La Vita cerca sce_sys/manual/NN/ (NN e' il
numero della lingua di sistema) e, se non c'e', usa sce_sys/manual/ (inglese).
La Vita vuole PNG 960x544 a 8 bit con tavolozza, come le altre immagini della
LiveArea. I testi stanno in tools/manual_text.py.
"""
import os
from PIL import Image, ImageDraw, ImageFont
exec(open('tools/make_livearea.py').read().split('def main')[0])
exec(open('tools/manual_text.py', encoding='utf-8').read())

OUT = 'sce_sys/manual/'
W, H = 960, 544
RIGHT = 668                      # margine destro del testo nel riquadro
WHITE, YELLOW, SOFT = (255, 255, 255), (255, 214, 64), (196, 214, 255)

TITLE = lambda s: ImageFont.truetype('data/fonts/pc_20.ttf', s)
BODY = lambda s: ImageFont.truetype('data/fonts/pc_20.ttf', s)   # il font del gioco

# stesso ordine di pagina in tutte le lingue
WHO = ('tux', 'trixi', 'boris', 'samuel', 'beastie')
# cartella -> lingua (01 e 18 inglese usano quella principale)
FOLDERS = {'': 'en', '02': 'fr', '03': 'es', '04': 'de', '05': 'it',
           '07': 'pt', '08': 'ru', '17': 'pt',
           '06': 'nl', '12': 'fi', '13': 'sv', '14': 'da', '16': 'pl', '19': 'tr'}


def background():
    sky = Image.open('data/env/etr/sunny/frontH.png').convert('RGB')
    bg = sky.resize((W, W), Image.LANCZOS).crop((0, (W - H) // 2, W, (W - H) // 2 + H))
    return bg.convert('RGBA')


def glyphs(d, at, s, font, col):
    """I due punti del font di gioco quasi non si vedono: li compongo con due punti fermi."""
    x, y = at
    for i, part in enumerate(s.split(':')):
        if i:
            d.text((x, y), '.', font=font, fill=col)
            d.text((x, y - round(font.size * 0.38)), '.', font=font, fill=col)
            x += max(d.textlength(':', font=font), d.textlength('.', font=font))
        d.text((x, y), part, font=font, fill=col)
        x += d.textlength(part, font=font)

def text(d, at, s, font, col):
    glyphs(d, (at[0] + 2, at[1] + 2), s, font, (0, 0, 40, 255))
    glyphs(d, at, s, font, col)


def wrap(d, s, font, width):
    lines, cur = [], ''
    for word in s.split(' '):
        trial = cur + ' ' + word if cur else word
        if cur and d.textlength(trial, font=font) > width:
            lines.append(cur)
            cur = word
        else:
            cur = trial
    return lines + [cur]


def layout(d, blocks, size):
    """Lista di (x, y, testo, font, colore) e altezza raggiunta."""
    body, head = BODY(size), TITLE(size + 7)
    step, ops, y = size + 6, [], 110
    for title, rows in blocks:
        ops.append((44, y, title, head, YELLOW))
        y += size + 15
        labels = [r[0] for r in rows if isinstance(r, tuple)]
        col = 52 + max(d.textlength(l, font=body) for l in labels) + 18 if labels else 0
        for row in rows:
            if isinstance(row, tuple):
                ops.append((52, y, row[0], body, SOFT))
                for line in wrap(d, row[1], body, RIGHT - col):
                    ops.append((col, y, line, body, WHITE))
                    y += step
            else:
                for line in wrap(d, row, body, RIGHT - 52):
                    ops.append((52, y, line, body, WHITE))
                    y += step
        y += 8
    return ops, y - 8


def page(lang, n, title, blocks):
    im = background()
    veil = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(veil).rounded_rectangle((24, 100, 684, 520), 16,
                                           fill=(51, 77, 153, 222), outline=WHITE, width=3)
    im.alpha_composite(veil)
    d = ImageDraw.Draw(im)
    size = 52
    while d.textlength(title, font=TITLE(size)) > 660:   # a destra c'e' il pesce
        size -= 2
    f = TITLE(size)
    text(d, ((W - d.textlength(title, font=f)) / 2, 24), title, f, WHITE)

    for size in (24, 23, 22, 21, 20, 19, 18):
        ops, bottom = layout(d, blocks, size)
        if bottom <= 514:
            break
    assert bottom <= 514, (lang, n, title, bottom)
    for x, y, s, font, col in ops:
        assert x + d.textlength(s, font=font) < 680, (lang, n, s)
        text(d, (x, y), s, font, col)

    # tutti i personaggi guardano dalla stessa parte (verso il testo)
    lo, hi = bounds(load('tux'))
    pen, ax, ay = render(WHO[n - 1], 250 / (hi[1] - lo[1]))
    im.alpha_composite(pen, (round(822 - ax), round(480 - ay)))

    fish = Image.open('data/textures/herringicon.png').convert('RGBA')
    fish = fish.crop(fish.getchannel('A').point(lambda a: 255 if a > 40 else 0).getbbox())
    s = 58 / max(fish.size)
    fish = fish.resize((round(fish.width * s), round(fish.height * s)), Image.LANCZOS)
    im.alpha_composite(fish, (904 - fish.width, 52 - fish.height // 2))
    d.text((916, 54), str(n), font=TITLE(36), fill=(0, 0, 40, 255), anchor='lm')
    d.text((914, 52), str(n), font=TITLE(36), fill=WHITE, anchor='lm')
    return indexed(im)


def indexed(im):
    return im.convert('RGB').quantize(256, method=Image.MEDIANCUT, kmeans=2,
                                      dither=Image.FLOYDSTEINBERG)


def cover():
    """Copertina: solo le montagne e il logo grande al centro."""
    im = background()
    logo = Image.open('data/textures/menu_title.png').convert('RGBA')
    logo = logo.crop(logo.getchannel('A').point(lambda a: 255 if a > 24 else 0).getbbox())
    s = 860 / logo.width
    logo = logo.convert('RGBa').resize((860, round(logo.height * s)),
                                       Image.LANCZOS).convert('RGBA')
    im.alpha_composite(logo, ((W - logo.width) // 2, (H - logo.height) // 2))
    return indexed(im)


front = cover()
pages = {lang: [front] + [page(lang, n, t, b) for n, (t, b) in enumerate(p, 1)]
         for lang, p in TEXTS.items()}
for folder, lang in FOLDERS.items():
    os.makedirs(OUT + folder, exist_ok=True)
    for n, q in enumerate(pages[lang], 1):
        q.save(os.path.join(OUT, folder, '%03d.png' % n), optimize=True)
print('ok,', len(FOLDERS), 'cartelle')
