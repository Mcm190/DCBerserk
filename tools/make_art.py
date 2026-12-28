#!/usr/bin/env python3
"""Draws the launcher's backdrop (launcher/backdrop.png) and the icons (res/) with rsvg-convert and magick.

    tools/make_art.py

All of it is original vector art made here; nothing comes from the game."""
import math, pathlib, random, subprocess
R = pathlib.Path(__file__).resolve().parent.parent
W, H = 1920, 1080
rnd = random.Random(7)
o = []
defs = '''<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#0b0508"/><stop offset=".55" stop-color="#3a0a10"/><stop offset=".8" stop-color="#7a161a"/></linearGradient>
<radialGradient id="glow"><stop offset="0" stop-color="#ff6a48" stop-opacity=".75"/><stop offset=".45" stop-color="#c62a26" stop-opacity=".35"/><stop offset="1" stop-color="#7a161a" stop-opacity="0"/></radialGradient>
<linearGradient id="steel" x1="0" x2="1"><stop offset="0" stop-color="#4b505b"/><stop offset=".5" stop-color="#7d838f"/><stop offset=".5" stop-color="#2b2f38"/><stop offset="1" stop-color="#1b1e25"/></linearGradient>'''
o.append(f'<rect width="{W}" height="{H}" fill="url(#sky)"/>')

# A black sun low over the hills, to the right of the menu.
X, Y = 1470, 520
o.append(f'<circle cx="{X}" cy="{Y}" r="620" fill="url(#glow)"/><circle cx="{X}" cy="{Y}" r="246" fill="#ffb79c"/><circle cx="{X}" cy="{Y}" r="236" fill="#0d0508"/>')

def hills(base, rough, seed, fill):
    r = random.Random(seed); ph = [(r.uniform(0, 6.3), r.uniform(.6, 1.4) * k, rough / k) for k in (1, 2, 3.7, 7, 13)]
    y = lambda x: base + sum(a * math.sin(p + f * x / W * 6.3) for p, f, a in ph)
    o.append(f'<path d="M0 {H} ' + ' '.join(f'L{x} {y(x):.1f}' for x in range(0, W + 1, 16)) + f' L{W} {H} Z" fill="{fill}"/>')
    return y
hills(760, 46, 3, '#3a0c12'); hills(840, 40, 5, '#22080d')

# The great sword, standing in the ground.
o.append(f'''<g transform="translate({X} 990) rotate(7)"><path d="M-38 0 V-520 H38 V0 Z" fill="url(#steel)"/>
<rect x="-62" y="-544" width="124" height="26" rx="4" fill="#16181d"/><rect x="-11" y="-664" width="22" height="122" rx="5" fill="#2c1713"/><circle cx="0" cy="-672" r="17" fill="#16181d"/></g>''')
near = hills(925, 22, 11, '#0c0406')

# Pale flowers over the near hill, small and thin far off, larger in front.
for _ in range(420):
    x = rnd.uniform(-20, W + 20); d = rnd.random() ** 1.4
    y = near(max(0, min(W, x))) + 8 + d * 175; s = 3.5 + d * 13
    a = rnd.uniform(0, 72); c = rnd.choice(('#f3e6e0', '#e6cfc9', '#d9b4b0', '#f7efe9'))
    o.append(f'<path d="M{x:.0f} {y:.0f} q{s*.3:.1f} {s:.1f} {rnd.uniform(-.4,.4)*s:.1f} {s*2.6:.1f}" stroke="#2c1a1a" stroke-width="{s*.16:.1f}" fill="none"/>')
    o.append(f'<g transform="translate({x:.0f} {y:.0f}) scale(1 .62) rotate({a:.0f})" opacity="{.45+.55*d:.2f}">' + ''.join(
        f'<ellipse cx="0" cy="{-s*.62:.1f}" rx="{s*.36:.1f}" ry="{s*.62:.1f}" transform="rotate({k*72})" fill="{c}"/>' for k in range(5)) + f'<circle r="{s*.24:.1f}" fill="#8f1d20"/></g>')
# Petals in the wind.
for _ in range(60):
    x, y, s = rnd.uniform(0, W), rnd.uniform(120, 880), rnd.uniform(3, 8)
    o.append(f'<ellipse cx="{x:.0f}" cy="{y:.0f}" rx="{s:.1f}" ry="{s*.45:.1f}" transform="rotate({rnd.uniform(0,180):.0f} {x:.0f} {y:.0f})" fill="#f3dcd4" opacity="{rnd.uniform(.25,.8):.2f}"/>')

svg = R / 'local/backdrop.svg'; svg.parent.mkdir(exist_ok=True)
svg.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}"><defs>{defs}</defs>{"".join(o)}</svg>')
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, svg, '-o', R / 'launcher/backdrop.png')
for n in (256, 512): run('rsvg-convert', '-w', n, R / 'res/icon.svg', '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
