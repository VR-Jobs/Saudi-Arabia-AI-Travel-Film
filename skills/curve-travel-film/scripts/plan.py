"""Print a reusable, frame-accurate travel film outline in JSON."""
import argparse
import json

CUTS = [0, 90, 135, 180, 210, 240, 270, 300, 330, 360, 405, 435, 465, 495,
        525, 555, 585, 630, 675, 705, 735, 765, 795, 825, 855, 885, 915,
        945, 975, 1005, 1050, 1095, 1140, 1170, 1200, 1245, 1290, 1335,
        1365, 1395, 1425, 1470, 1515, 1560, 1605, 1650, 1710, 1800]


def plan(place, motif):
    beats = ['Establish the landscape', 'Isolate a texture', 'Find a human gesture',
             'Change scale', 'Match the outline', 'Reveal the surroundings']
    rows = []
    for i, (start, end) in enumerate(zip(CUTS, CUTS[1:])):
        role = {0: 'Opening, second half of the loop', 45: 'Reveal', 46: 'Return, first half of the loop'}.get(i, beats[(i-1) % 6])
        title = place.upper() if i in (0, 46) else 'THIS IS' if i == 45 else ''
        rows.append(dict(id=i+1, start=start, end=end, asset=f's{i%46:02}.png',
                         role=role, title=title, reference='', image_prompt='', motion_direction='',
                         visual_bridge=motif))
    return dict(destination=place, fps=30, seconds=60, end_exclusive=True, shots=rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('place')
    parser.add_argument('motif')
    args = parser.parse_args()
    print(json.dumps(plan(args.place, args.motif), indent=2, ensure_ascii=False))
