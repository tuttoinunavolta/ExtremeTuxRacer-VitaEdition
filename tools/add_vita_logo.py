"""Scrive "PS Vita edition!" sotto "RACER" in data/textures/menu_title.png, nello stile
della scritta "Extreme" del logo (bianco, bordo blu, ombra).
Da lanciare UNA volta sul logo originale; poi make_manual.py e make_livearea.py."""
from PIL import Image, ImageDraw, ImageFont, ImageFilter
P = 'data/textures/menu_title.png'
S = 6
logo = Image.open(P).convert('RGBA')
size = (logo.width * S, logo.height * S)
font = ImageFont.truetype('/usr/share/fonts/truetype/google-fonts/ofl/opensans/OpenSans[wdth,wght].ttf', 31 * S)
font.set_variation_by_name('Bold')

def layer(stroke, col, dx=0, dy=0):
    im = Image.new('RGBA', size)
    ImageDraw.Draw(im).text(((364 + dx) * S, (189 + dy) * S), 'PS Vita edition!',
                            anchor='mm', font=font, fill=col,
                            stroke_width=round(stroke * S), stroke_fill=col)
    return im

out = Image.new('RGBA', size)
out.alpha_composite(layer(4.2, (20, 20, 40, 120), 1.2, 2).filter(ImageFilter.GaussianBlur(1.5 * S)))
out.alpha_composite(layer(4.0, (8, 22, 92, 255)))
out.alpha_composite(layer(2.4, (38, 82, 186, 255)))
out.alpha_composite(layer(1.0, (12, 34, 120, 255)))
out.alpha_composite(layer(0.0, (255, 255, 255, 255)))
logo.alpha_composite(out.convert('RGBa').resize(logo.size, Image.LANCZOS).convert('RGBA'))
logo.save(P, optimize=True)
