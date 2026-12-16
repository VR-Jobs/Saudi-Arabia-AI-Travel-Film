"""Export the reference edit to Markdown, Pages and a portable skill archive."""
from pathlib import Path
import json
import zipfile

root = Path(__file__).resolve().parents[1]
folder = root / 'saudi'
web = root / 'docs'
url = 'https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/'
timeline = (folder / 'timeline.json').read_text(encoding='utf-8')
(web / 'shots.json').write_text(timeline, encoding='utf-8')
rows = json.loads(timeline)
with (folder / 'prompts.md').open('w', encoding='utf-8') as f:
    print('# The 47-shot prompt book\n', file=f)
    print('The still prompts are the exact ImageGen submissions for the selected takes. Motion directions describe how to stage a new take. The film animates the images in code. Times are minutes, seconds and frames at 30 fps. The end frame is excluded.\n', file=f)
    print(" · ".join(f"[{s['id']:02} {s['title']}](#shot-{s['id']})" for s in rows),file=f)
    for s in rows:
        n, name, a, b = s['id'], s['title'], s['start'], s['end']
        pic = s['asset'][:-4] + '.jpg'
        time = f'{a//1800:02}:{a//30%60:02}:{a%30:02}'
        refs = ' · '.join(f'[Research {k}](sources.md#{k})' for k in s['research'])
        print(f'\n\n<a id="shot-{n}"></a>\n\n## {n:02} · {name}\n',file=f)
        print(f'[{time} · Play and inspect]({url}#shot-{n}) · Frames [{a}, {b}) · {b-a} frames · {s["province"] or "Title sequence"} · {refs}\n',file=f)
        print(f'<img src="../docs/stills/{pic}" alt="{name}" width="55%"> <img src="../docs/depth/{pic}" alt="Relative inverse depth" width="41%">\n',file=f)
        print(f'**{s["asset"]}** · ' + (s['take'] if n != 47 else 'Reuses the opening plate. The camera approaches time zero from below.')+'\n',file=f)
        for label, key in [('Submitted image prompt', 'image'),('Motion direction for a new take','motion')]:
            print(f'**{label}**\n\n```text\n{s[key]}\n```\n',file=f)
        x, y, push, lift = s['camera']
        print(f'Camera ({x:g}, {y:g}) · Dolly {push:g} · Arc {lift:g} · Effect {s["fx"]} · Accent {s["accent"]} · Title center {s["caption"]}',file=f)
skill = root / 'skills' / 'curve-travel-film'
with zipfile.ZipFile(web / 'curve-travel-film.zip','w') as z:
    for name in ['SKILL.md','scripts/plan.py']:
        z.writestr(zipfile.ZipInfo('curve-travel-film/' + name), (skill / name).read_bytes(), zipfile.ZIP_DEFLATED)
