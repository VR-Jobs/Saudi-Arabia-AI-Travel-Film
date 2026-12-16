"""Rebuild the English cut from the original PNGs and inverse depth fields."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
os.chdir(ROOT)


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def read(path):
    return json.loads(Path(path).read_text(encoding='utf-8'))


def stamp(frame):
    seconds, ms = divmod(round(frame * 1000 / 30), 1000)
    return f"00:{seconds // 60:02}:{seconds % 60:02},{ms:03}"


def plan():
    shots = read('timeline.json')
    require(len(shots) == 47, 'Expected 47 shots')
    rows, subs = [], []
    frame = 0
    for i, s in enumerate(shots):
        key = f's{i % 46:02}'
        require(s['id'] == i + 1 and s['asset'] == key + '.png', f'Unexpected source at {i+1}')
        require(s['start'] == frame and s['end'] > frame, f'Timing gap at {i+1}')
        frame = s['end']
        require(re.fullmatch(r"[A-Za-z0-9 .&'()-]+", s['title']) and s['title'].strip(), 'Use plain English labels')
        require(all(.08 <= v <= .92 for v in s['caption']), 'Caption outside the safe area')
        fields = [s['start'], key, s['crest'], s['title'], s['fx'], s['dark'],
                  s['kind'], s['framing'], *s['caption'], int(s['ink']), s['accent'], *s['anchor']]
        require(not any(re.search(r"[\t\n\r]", str(f)) for f in fields), 'Invalid tab or newline')
        rows.append('\t'.join(map(str, fields)))
        subs.append(f"{i+1}\n{stamp(s['start'])} --> {stamp(frame)}\n{s['title']}\n")
    require(frame == 1800, 'Expected 1,800 frames')
    Path('frames.txt').write_text(f'{frame}\n')
    Path('shots.tsv').write_text('\n'.join(rows) + '\n')
    Path('en.srt').write_text('\n'.join(subs), encoding='utf-8')
    print(f'{len(shots)} shots, {frame} frames at 30 fps')
    return shots


def verify(shots):
    hashes = read('sha256.json')
    files = {f"{kind}/{s['asset'][:-4]}.{ext}" for s in shots
             for kind, ext in [('assets', 'png'), ('depth', 'bin')]}
    require(files == set(hashes), 'The manifest must list 46 PNGs and 46 depth fields')
    for name in sorted(files):
        p = Path(name)
        require(p.is_file() and not p.is_symlink(), f'Missing {name}. Extract the complete project ZIP first.')
        data = p.read_bytes()
        if p.suffix == '.bin':
            require(len(data) == 784 * 448, f'Wrong map size for {name}')
        require(hashlib.sha256(data).hexdigest() == hashes[name], f'Checksum mismatch for {name}')
    print('Verified 46 images and 46 depth maps')


def render(shots):
    from score import compose
    font = Path(os.environ.get('EN_FONT', '/System/Library/Fonts/Supplemental/DIN Condensed Bold.ttf')).expanduser()
    require(font.is_file(), 'Set EN_FONT to the absolute path of a local Latin TTF file')
    os.environ['EN_FONT'] = str(font.resolve())
    os.environ.pop('KSA_PROOF', None)
    with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
        exe, music, movie = [Path(tmp) / name for name in ['compose', 'score.wav', 'film.mp4']]
        flags = sp.check_output(['pkg-config', '--cflags', '--libs', 'cairo', 'cairo-ft', 'freetype2'], text=True)
        sp.run([os.getenv('CXX', 'c++'), '-std=c++17', '-pthread', '-O3', HERE / 'compose.cpp',
                *shlex.split(flags), '-o', exe], check=True)
        compose(shots, 'SAUDI ARABIA', str(music))
        keys = ','.join(f"{s['start']/30:.6f}" for s in shots)
        with sp.Popen([exe], stdout=sp.PIPE) as proc:
            enc = sp.run(['ffmpeg', '-v', 'error', '-f', 'rawvideo', '-pixel_format', 'bgr0',
                          '-video_size', '1920x1080', '-framerate', '30', '-i', 'pipe:0', '-i', music,
                          '-map', '0:v', '-map', '1:a', '-t', '60',
                          '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p',
                          '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
                          '-c:v', 'libx264', '-threads', '6', '-preset', 'veryfast', '-crf', '15',
                          '-force_key_frames', keys, '-c:a', 'aac', '-ar', '48000', '-b:a', '256k',
                          '-movflags', '+faststart', movie], stdin=proc.stdout)
            proc.stdout.close()
            require(proc.wait() == enc.returncode == 0, 'Render failed')
        info = json.loads(sp.check_output(['ffprobe', '-v', 'error', '-count_frames', '-show_entries',
            'stream=codec_type,codec_name,width,height,avg_frame_rate,duration,nb_read_frames',
            '-of', 'json', movie]))
        v, a = info['streams']
        require((v['width'], v['height'], v['avg_frame_rate'], int(v['nb_read_frames'])) ==
                (1920, 1080, '30/1', 1800) and a['codec_type'] == 'audio' and
                abs(float(a['duration']) - 60) < .05, 'A/V check failed')
        sp.run(['ffmpeg', '-v', 'error', '-xerror', '-i', movie, '-f', 'null', '-'], check=True)
        points = [n for s in shots for n in (s['start'], (s['start']+s['end'])//2, s['end']-1)]
        pick = '+'.join(f'eq(n\\,{n})' for n in points)
        sp.run(['ffmpeg', '-v', 'error', '-y', '-i', movie, '-vf',
                f'select={pick},scale=224:126,tile=9x16:padding=3', '-frames:v', '1', '-q:v', '2',
                'review.jpg'], check=True)
        Path('probe.json').write_text(json.dumps(info, indent=2) + '\n')
        os.replace(movie, 'film.mp4')
    print('Verified film.mp4. Inspect review.jpg, framing.csv and the playback loop.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=('plan', 'verify', 'render'))
    cmd = parser.parse_args().command
    rows = plan()
    if cmd != 'plan':
        verify(rows)
    if cmd == 'render':
        render(rows)
