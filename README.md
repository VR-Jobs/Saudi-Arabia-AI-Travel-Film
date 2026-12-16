# Saudi Arabia · How I made a 60-second AI travel film

**[Watch the film](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/) · [Explore 47 shots](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shots) · [Read the making-of](saudi/guide.md) · [Download the complete project](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-Project.zip)**

[![A caravan on the crest of a sunlit dune in the Empty Quarter. Watch Saudi Arabia.](docs/stills/s00.jpg)](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/)

Follow the top of the dune. It turns up again in a balloon over AlUla, the rim of a coffee cup and the rising moon.

I built this minute from **46 individually generated images**. A depth map gives each one a camera move. Code adds wind, birds, ripples and light. The opening image appears twice, making **47 shots**. This English edition keeps the pictures, timing, camera paths and instrumental score of Motion Edition V2. I re-rendered the original bilingual titles as a single English line.

## Start with one cut

[<img src="docs/stills/s20.jpg" width="49%" alt="A striped balloon over AlUla">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-21) [<img src="docs/stills/s21.jpg" width="49%" alt="A crescent of white sand on the Red Sea coast">](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-22)

At **00:25.500**, the striped balloon becomes a beach. Both prompts place a rising curve in the same part of the picture. A hard cut does the rest.

1. Open [shot 21](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-21). Switch between **Still**, **Depth map** and **Loop shot**.
2. Advance to [shot 22](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-22). Compare the shoreline to the balloon.
3. Copy the **Image prompt** for either shot. Change just the subject. Keep the scale and silhouette. Check whether the new pair still cuts together.

The [prompt book](saudi/prompts.md) includes the actual still prompts and separate motion directions. The [generation log](saudi/generation-log.json) identifies the selected takes. All animation in this cut runs through the [C++ renderer](saudi/scripts/compose.cpp).

## Find a technique

| Time | Scene | What to look for |
| --- | --- | --- |
| [00:00](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-1) | Empty Quarter | A continuous camera move split across the loop |
| [00:12](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-10) | Al Ahsa pottery | A second composition that gives the hands space |
| [00:21](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-18) | Hegra | A more distant viewpoint and a brief contour reveal |
| [00:27.5](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-24) | Sea turtle | Local flipper movement on top of camera parallax |
| [00:44.5](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-38) | Saudi coffee | A stream of light and a ripple anchored inside the cup |
| [00:52](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-44) | Riyadh Metro | Foreground movement controlled by depth |
| [00:55](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-46) | Moonrise | A two-second pause before the dunes return |

[Browse the 13-province editorial index](saudi/regions.csv) · [Research notebook](saudi/sources.md) · [Frame-accurate shot data](saudi/timeline.json) · [English title timings](saudi/en.srt)

<a id="skill"></a>

## Make a film about your hometown

[Build a prompt online](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#create) · [Download the English Codex skill](docs/curve-travel-film.zip) · [Inspect the skill](skills/curve-travel-film/SKILL.md)

Extract the ZIP into `.agents/skills/` in the project where you want to use it. The file should sit at `.agents/skills/curve-travel-film/SKILL.md`. Open that project in Codex. See the [skill installation guide](https://learn.chatgpt.com/docs/build-skills) for other locations.

```text
$curve-travel-film Plan a 60-second portrait of Lisbon. Carry the arch of a tram window through a tiled doorway, a pastry and a bridge. Verify the places. Give me three adjacent test shots first, with English titles and separate image and motion prompts. Then build the full edit.
```

The included planner also runs without Codex or an API key. From a checkout, run the following command to create an empty shot list with the film's timing.

```sh
python3 skills/curve-travel-film/scripts/plan.py "Lisbon" "an arch" > lisbon-plan.json
```

The planner supplies frame numbers, source names and writing cues. The pictures and motion still need to be made for your location.

## Render the English cut

[Download the complete project ZIP](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-Project.zip) and extract it first. The Git checkout contains the scripts, references and web previews. The release ZIP adds the **original PNGs and 46 matching depth fields**. You can render locally without calling a model.

On macOS with Homebrew, a C++17 compiler and Python 3.10 or newer, run these commands from the extracted folder containing `saudi/`.

```sh
brew install ffmpeg pkg-config cairo freetype
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install numpy scipy
python3 saudi/scripts/film.py verify
python3 saudi/scripts/film.py render
```

Open `saudi/film.mp4`. The script checks **1,800 frames at 30 fps**, decodes the result and writes a review sheet. See [font selection, Linux dependencies, shot replacement and troubleshooting](saudi/guide.md#render).

## Downloads

| File | Contents |
| --- | --- |
| [English film · MP4](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-English-1080p.mp4) | 1920 × 1080, 30 fps, 60 seconds, stereo AAC |
| [Full project · ZIP](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/Saudi-Arabia-Project.zip) | 46 full-resolution PNGs, 46 depth fields, editable timeline, renderer, score, skill and tutorial |
| [Codex skill · ZIP](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/curve-travel-film.zip) | English instructions and standalone planning script |
| [Checksums](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film/releases/download/v1.0.0/SHA256SUMS.txt) | SHA-256 for the three downloads |

## Credits and use

An independent AI concept film by [Saumio](https://x.com/Saumio27159). The scenes are artistic interpretations. The edit connects visual motifs across regions. Check local details before using any scene as a factual reference or in official promotion.

- **Images** · 46 selected ImageGen originals. Each has a matching entry in the log.
- **Depth** · [Depth Anything V2 Small](https://huggingface.co/onnx-community/depth-anything-v2-small) via ONNX Runtime. The release contains derived maps only.
- **Music** · “Dune / Tide”, synthesized in [score.py](saudi/scripts/score.py). No recorded performances or narration.
- **Method** · Adapted from the [Yunnan travel film project](https://github.com/VR-Jobs/GPT6.3Astra-AI-WenLv/blob/main/README.en.md) and the Huizhou edit rhythm.
- **Typography** · DIN Condensed Bold, installed locally. Fonts and model weights are excluded. No third-party endorsement is implied.

## Maintain the site

Serve the static site with `python3 -m http.server 8000 --bind 127.0.0.1 --directory docs`. After editing the reference timeline, run `python3 tools/sync.py` to regenerate the prompt book, web shot list and skill archive. For a new cut, also rebuild the previews and MP4. Run `python3 tools/check.py` to check data consistency.
