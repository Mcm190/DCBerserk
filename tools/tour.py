#!/usr/bin/env python3
"""Walks through every scene of the game in the development build and photographs each one.

    python3 tools/tour.py [--scenes 0-127] [--frames 900] [--seed 1] [--jobs 4] [--out local/tour] [-- extra launcher options]

Each window starts a new game, goes to its first scene and then moves on with the game's own scene change, so
this checks loading, playing and leaving. Seed 0 presses nothing; other seeds mash buttons. A run that stops is
restarted at the scene after the one that stopped it. Writes report.txt and contact sheets."""
import argparse, concurrent.futures, json, os, pathlib, re, shutil, subprocess, sys
R = pathlib.Path(__file__).resolve().parent.parent
a = argparse.ArgumentParser(); a.add_argument('--scenes', default='0-127'); a.add_argument('--frames', type=int, default=900)
a.add_argument('--seed', type=int, default=1); a.add_argument('--jobs', type=int, default=4); a.add_argument('--chunk', type=int, default=8)
a.add_argument('--follow', action='store_true', help='let the game choose the next scene when a scene ends by itself'); a.add_argument('--out', default='local/tour'); a.add_argument('--exe', default='build/game/DCBerserk'); a.add_argument('extra', nargs='*')
o = a.parse_args()
lo, hi = (int(x) for x in (o.scenes.split('-') * 2)[:2])
out = (R / o.out).resolve(); shutil.rmtree(out, ignore_errors=True); out.mkdir(parents=True)
disc = json.loads((R / '.dreamcomp/local.json').read_text())['disc']

def run(first, last):
    d = out / f'run{first:03d}'; d.mkdir()
    env = dict(os.environ, BK_SCENE=str(first), BK_TOUR=f'{first}-{last}:{o.frames}:{o.seed}')
    if o.follow: env['BK_TOUR_FOLLOW'] = '1'
    cmd = [str(R / o.exe), '--config', str(R / 'game/berserk.toml'), '--disc', disc, '--window', '--rtc-seed', '1000000',
           '--settings', str(d / 'settings.ini'), '--vmu', str(d / 'vmu.bin'), '--press', 'start@2000,start@2300,start@2700',
           '--max-frames', str(4000 + (last - first + 1) * (o.frames + 1500)), *o.extra]
    with open(d / 'run.log', 'w') as f:
        try: rc = subprocess.run(cmd, cwd=d, env=env, stdout=f, stderr=subprocess.STDOUT, timeout=120 + 40 * (last - first + 1)).returncode
        except subprocess.TimeoutExpired: rc = 'timeout'
    log = (d / 'run.log').read_text(errors='replace')
    done = [int(x) for x in re.findall(r'tour: scene (\d+) done', log)]
    seen = [int(x) for x in re.findall(r'tour: scene (\d+) at', log)]
    for p in d.glob('scene*.ppm'): p.replace(out / p.name)
    unk = re.findall(r'untranslated (\d+)$', log, re.M)
    res = [f'{first:3}-{last:3} rc {rc} done {len(done)}/{last - first + 1} untranslated {unk[-1] if unk else "?"}']
    res += ['    ' + l for l in re.findall(r'tour: .*by itself.*', log)]
    if 'tour: finished' not in log:
        bad = seen[-1] if seen else first
        res.append(f'    STOPPED in scene {bad}: see {d}/run.log')
        if first <= bad < last: res += run(bad + 1, last)
    return res

jobs = [(i, min(i + o.chunk - 1, hi)) for i in range(lo, hi + 1, o.chunk)]
lines = []
with concurrent.futures.ThreadPoolExecutor(o.jobs) as ex:
    for r in ex.map(lambda j: run(*j), jobs):
        lines += r; print('\n'.join(r), flush=True)
(out / 'report.txt').write_text('\n'.join(lines) + '\n')
shots = sorted(out.glob('scene*.ppm'))
got = {int(p.name[5:8]) for p in shots}
missing = [i for i in range(lo, hi + 1) if i not in got]
print('scenes without a picture:', missing or 'none')
if shutil.which('magick'):
    for n in range(0, len(shots), 48):
        subprocess.run(['magick', 'montage', '-label', '%t', *map(str, shots[n:n + 48]), '-tile', '8x', '-geometry', '240x+3+3', str(out / f'sheet{n // 48:02d}.jpg')])
sys.exit(bool(missing) or any('STOPPED' in l for l in lines))
