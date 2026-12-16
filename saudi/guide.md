# From the dune to the moon

[Watch the English cut](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/) · [Shot-by-shot prompts](prompts.md) · [Original project with English titles](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-Project.zip)

This is the production recipe for the 60-second Motion Edition V2. The pictures come from ImageGen. The motion comes from a depth mesh, a virtual camera and small pieces of animation written for individual shots. The music is synthesized. You can rebuild the English edition from the saved assets without generating anything again.

## 1. Plan the shape before the itinerary

Draw a line over the crest of the first dune. Shrink the picture until you can barely see the camels. The line still reads. That makes it a useful guide for the next composition.

[<img src="../docs/stills/s00.jpg" width="32%" alt="Sunlit dune">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-1) [<img src="../docs/stills/s01.jpg" width="32%" alt="Grains of sand on a miniature ridge">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-2) [<img src="../docs/stills/s02.jpg" width="32%" alt="Diriyah above a palm grove">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-3)

Use a postcard view for orientation, then change the scale. A full-size dune becomes a ridge of individual grains at 3 seconds. At 4.5 seconds the line becomes a roofline in Diriyah. Compare the pairs at thumbnail size, then check the full-size image for problems the thumbnail hides.

The [regional index](regions.csv) groups the body shots into 13 provinces for the edit. The [source notes](sources.md) separate local research from the imagined pictures. A craft shown in one chapter may be practiced in many places. Treat the rock art, architecture, wildlife and skyline as interpretations. For a new destination, establish names and local context with regional sources before drawing the route.

## 2. Generate a single clean still per composition

The first part of the [balloon prompt](prompts.md#shot-21) sets the shared composition. This excerpt is verbatim.

```text
GRAPHIC MATCH: a single real broad convex crest rises across lower half, its highest point center x50% at y44% from top, tapering to y70% near both sides.
```

The rest asks for one large red and ivory balloon in the foreground, two distant balloons, an oasis and rose-colored cliffs. The [next prompt](prompts.md#shot-22) changes the material to white sand and turquoise water. The positions in the prompts are targets. Judge the resulting images by eye.

For a new destination try this **adaptation template**. Replace the bracketed parts.

```text
One cinematic 16:9 photograph of [place] at [time]. Frame [local subject] from [specific viewpoint]. A real [object] makes the foreground curve. Its highest point is near [x, y]. Keep [important detail] fully visible. Let [background] extend to the upper edge. Leave quiet space for type near [position]. No lettering, borders, logos or contact sheet.
```

Save the exact submitted text with the selected file. A second call with the same prompt can produce a different composition. Use the saved originals when matching the published film.

### Two retakes worth studying

| Shot | Problem | Change at generation time |
| --- | --- | --- |
| [10 · Pottery](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-10) | A partly cropped head competed with the hands. | Ask for a side view of hands and a wheel only. Keep the upper 40% as a defocused workshop. |
| [18 · Hegra](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-18) | The carved rock needed more air around it. | Move back. Request the top around 39% of frame height, the base around 83%, and visible sky. |

[<img src="../docs/stills/s09.jpg" width="49%" alt="Hands shaping wet clay">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-10) [<img src="../docs/stills/s17.jpg" width="49%" alt="A complete rock face and open sky">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-18)

These are the final takes. The unused takes are absent. In [generation-log.json](generation-log.json), generation IDs 46 and 47 supply files `s09.png` and `s17.png`. Join on the filename. The generation ID is independent of the shot number.

## 3. Turn the still into a moving shot

[<img src="../docs/stills/s23.jpg" width="49%" alt="Sea turtle">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-24) [<img src="../docs/depth/s23.jpg" width="49%" alt="Estimated inverse depth of the turtle">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-24)

**Start with shot 24.** Light areas of the map are closer. The turtle should shift more than the reef behind it. The map only describes the visible surface. Large sideways moves expose missing information behind the flippers.

1. The original production estimated relative inverse depth locally with [Depth Anything V2 Small](https://huggingface.co/onnx-community/depth-anything-v2-small) and ONNX Runtime. Each stored map has **784 × 448** unsigned bytes in row-major order. Zero is far and 255 is near. The small JPEGs on the website are display copies.
2. [space.hpp](scripts/space.hpp) samples a grid of 240 × 135 cells. It smooths the depth values while retaining the color detail of the original image. For a normalized depth value `d`, the renderer uses `Z = 1 / (0.32 + 1.05 d)`. This gives relative camera space rather than measured distance.
3. The camera moves, the mesh projects back onto the screen and a depth test handles overlapping triangles. Displacement tapers at the outer edges. Watch for stretched silhouettes and newly exposed gaps inside the image.
4. The `moves` table in that same file has one entry per **source**. Read the four values as horizontal travel, vertical travel, dolly factor and height of the camera arc. For the balloon, row `s20` is `{82,89,-.095,0}`. For the beach, row `s21` is `{54,-83,.16,5}`. These are renderer controls, not real distances.

**Try one controlled change.** In a working copy, halve the balloon's first two values to `41,44.5`. Render again, compare the first and last frames of shot 21 and inspect the seams on the balloon. The compiled table drives the render. The timeline's camera field documents those settings for the website. Update both if you publish a different move.

## 4. Add motion where it belongs

| Shot | What moves | Code to study |
| --- | --- | --- |
| 01 | A flock crosses the dune as the camera travels. | [life.hpp](scripts/life.hpp), source 0 |
| 18 | A short contour drawing gives way to the image. | [compose.cpp](scripts/compose.cpp), the ink pass |
| 24 | A weighted region near the flipper bends in a swimming stroke. | [space.hpp](scripts/space.hpp), `id==23` |
| 38 | A moving highlight follows the pour. Elliptical rings expand around the cup. | [compose.cpp](scripts/compose.cpp), the pour accent |
| 44 | The nearer train surface travels farther along the screen. | [space.hpp](scripts/space.hpp), `id==43` |

For the coffee, look at [shot 38](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-38) and locate the stream's impact. The anchor is `[0.717, 0.65]` measured from the upper left. Move that anchor with the cup if the picture changes. Watch one pass with the sound down. If the rings float off the liquid, correct the anchor or reduce the movement.

The motion text in the [prompt book](prompts.md) is direction for recreating an action. Changing that prose alone has no effect on the render. The original film used no image-to-video calls.

## 5. Edit on a 30 fps timeline

| Frames, end excluded | Time | Purpose |
| --- | --- | --- |
| 0–90 | 0–3 s | Open on the caravan |
| 90–1650 | 3–55 s | 44 shots lasting 30 or 45 frames each |
| 1650–1710 | 55–57 s | Let the moon rise under “THIS IS” |
| 1710–1800 | 57–60 s | Return to the dune and “SAUDI ARABIA” |

At **120 BPM**, one beat is 15 frames. The body alternates two- and three-beat durations. In [score.py](scripts/score.py), “Dune / Tide” combines plucked strings, a reed-like lead, percussion, filtered noise and stereo delays. One video frame corresponds to 1,600 samples per channel at 48 kHz.

The opening and closing shots both use `s00.png`. The last three seconds evaluate the motion from time −3 up to the instant before zero. The opening picks up at zero. To test the seam, play the last three seconds followed by the first three. Follow the ridge and the birds through the boundary. The music fades at the ends.

English titles are drawn in a separate pass. In [timeline.json](timeline.json), `caption` gives the center as a fraction of the image width and height. Change `dark` to 1 over a bright sky. Check text against both the first and final background. [en.srt](en.srt) is a timing reference. The exported MP4 already contains its titles.

<a id="render"></a>

## 6. Rebuild from the release

Use the [complete project](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-Project.zip). GitHub's automatically generated source archive omits the full-resolution plates and depth fields. Run commands in the extracted directory containing `saudi/`.

- Install Python 3.10+, a C++17 compiler, pkg-config, Cairo with FreeType, and FFmpeg with ffprobe and libx264.
- On macOS, install the command line developer tools if needed, then run `brew install ffmpeg pkg-config cairo freetype`. The default font is the local DIN Condensed Bold.
- On Debian or Ubuntu, typical packages include `g++ pkg-config libcairo2-dev libfreetype6-dev ffmpeg python3-venv fonts-dejavu-core`. Set `export EN_FONT=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf` or supply your own local Latin TTF. Font metrics and encoder versions can change the appearance or file hash. The English edition was tested on macOS.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install numpy scipy
python3 saudi/scripts/film.py plan
python3 saudi/scripts/film.py verify
python3 saudi/scripts/film.py render
```

`plan` regenerates the TSV and title timings from the timeline. `verify` also checks all 92 source hashes. `render` runs both steps, compiles the renderer, synthesizes the music, encodes the film and checks the result. It writes to the project directory. Make a separate copy before experimenting.

| Output in saudi/ | Check |
| --- | --- |
| film.mp4 | Play the entire film with audio. Inspect the cut at 25.5 seconds. |
| probe.json | Expect 1,800 decoded video frames, 1920 × 1080, 30 fps and 60 seconds of audio. |
| review.jpg | Inspect first, middle and last frames of each shot in reading order. |
| framing.csv | The base camera margins should all be zero. Check internal stretching and occlusion by eye. |

### Replace a picture in your own copy

1. Preserve the clean release. Replace the matching PNG with a single opaque 16:9 image, for example 1920 × 1080. Keep the filename. Save its prompt and provenance separately.
2. Estimate inverse depth from the new image. Export an aligned grayscale map with bright near objects. The following conversion is for an already estimated, normalized map with the correct polarity. It needs Pillow. Do not feed a color photo to this step.
3. Use the matching filename for the map. Update only the two checksums you changed. The example replaces the balloon in a working copy.

```python
from pathlib import Path
import hashlib, json
from PIL import Image

root = Path("saudi")
depth = Image.open("new-inverse-depth.png").convert("L")
depth = depth.resize((784, 448), Image.Resampling.BILINEAR)
(root / "depth/s20.bin").write_bytes(depth.tobytes())
manifest = root / "sha256.json"
hashes = json.loads(manifest.read_text())
for key in ["assets/s20.png", "depth/s20.bin"]:
    hashes[key] = hashlib.sha256((root / key).read_bytes()).hexdigest()
manifest.write_text(json.dumps(hashes, indent=2) + "\n")
```

4. Update the title, prompt, source log, matching camera row and effects. Check every source-specific branch in the renderer. Render and inspect the transition on both sides. Keep the clean reference log with the original release.

### Common failures

- **Missing assets/s00.png** — extract the complete project ZIP. Check that assets and depth sit beside timeline.json.
- **Missing typeface** — point EN_FONT at an actual font file and check that the font covers every character.
- **A double edge around an object** — check depth polarity and alignment first. Then reduce lateral travel and inspect the silhouette again.
- **A title overlaps a landmark** — adjust its caption coordinates. If there is no open space in the frame, revise the composition.

[Return to the film](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/) · [Try a new destination](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#create)
