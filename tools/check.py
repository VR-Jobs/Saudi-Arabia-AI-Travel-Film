"""Check the public edition and the camera index, with no Python packages required."""
import csv
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
film = root / 'saudi'
docs = root / 'docs'
rows = json.loads((film / 'timeline.json').read_text())
log = {r['asset']:r for r in json.loads((film / 'generation-log.json').read_text())}
assert len(rows) == 47 and len(log) == 46
assert rows == json.loads((docs / 'shots.json').read_text())
assert len(list(csv.DictReader((film / 'regions.csv').open()))) == 13
assert len({s['province'] for s in rows if s['province']}) == 13
moves = (film / 'scripts/space.hpp').read_text().split('struct UVZ')[0]
table = [list(map(float, r.split(','))) for r in re.findall(r'\{([.0-9,-]+)\}',moves)]
assert len(table) == 46
hashes = json.loads((film / 'sha256.json').read_text())
book = (film / 'prompts.md').read_text()
sources = (film / 'sources.md').read_text()
for n, shot in enumerate(rows):
    key = shot['asset']
    assert key == f's{n%46:02}.png'
    assert shot['image'] == log[key]['prompt'] and shot['image'] in book and shot['motion'] in book
    assert log[key]['sha256'] == hashes['assets/' + key]
    assert shot['camera'] == table[n%46]
    assert all(f'id="{k}"' in sources for k in shot['research'])
    for sub in ('depth','stills'):
        assert (docs / sub / key.replace('.png','.jpg')).stat().st_size > 500
subprocess.run([sys.executable, '-B',film/'scripts/film.py','plan'],check=True)
planner = root / 'skills/curve-travel-film/scripts/plan.py'
outline = json.loads(subprocess.check_output([sys.executable, '-B', planner, 'Lisbon','arch']))
assert [(s['start'],s['end']) for s in outline['shots']] == [(s['start'],s['end']) for s in rows]
with zipfile.ZipFile(docs / 'curve-travel-film.zip') as z:
    assert z.testzip() is None
    for name in z.namelist():
        assert z.read(name) == (root / 'skills' / name).read_bytes()
for path in [root/'README.md', *film.glob('*.md')]:
    for link in re.findall(r'\]\(([^) ]+)\)|src="([^"]+)"',path.read_text()):
        target = (link[0] or link[1]).split('#')[0]
        if target and '://' not in target:
            assert (path.parent / target).is_file(), target
info = json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',docs/'film.mp4']))
video, audio = info['streams']
assert (video['width'],video['height'],video['nb_frames'],video['avg_frame_rate']) == (1280,720,'1800','30/1')
assert abs(float(audio['duration'])-60) < .05
print('47 shots, 46 selected prompts, 92 previews, camera table, skill, internal links and web film checked.')
