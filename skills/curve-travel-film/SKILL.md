---
name: curve-travel-film
description: Plan an English-language, 60-second AI travel film with graphic match cuts, a locally researched shot list, separate still and motion prompts, and a frame-accurate loop. Use for destination films, place portraits and storyboards inspired by the Saudi Arabia case study.
---

# Plan a destination film

Use the destination, visual motif and local details the user supplied. If only a destination is given, identify three plausible local shapes and choose one with a strong silhouette at both landscape and object scale. Clarify the place only if different interpretations would change the work.

## Establish the scope

Use first-party local sources for place names, crafts, wildlife and geography. Record each URL next to the claim it supports. Mark unverified references and fictional imagery. A shared tradition can appear in several regions. Do not assign exclusive origin without evidence. Call a selection a selection.

## Prove one transition first

Pick a wide shot, a tactile close-up and a surprising change of setting. For each, describe the outline, camera, light, local action, title position and direction of travel. Describe the frame before the cut and the first frame after it. Ask for separate landscape stills without type. Reserve space for a short English title. Check faces, hands, architecture and frame edges. Regenerate a bad composition before adding camera movement.

Example from the [Saudi Arabia film](https://vr-jobs.github.io/Saudi-Arabia-AI-Travel-Film/#shot-21) — place the crown of a striped balloon in the lower half at dawn. Hard-cut to an overhead shoreline whose pale sand rises to the same height. Copy the structure and invent a new pairing for this place.

## Time the full edit

Run the included Python 3 planner from this skill directory. Quote multiword names. It writes a JSON outline to standard output. Save to a new file for each edit.

```sh
python3 scripts/plan.py "Lisbon" "an arch" > lisbon-plan.json
```

Fill each row with one factual reference or an explicit artistic note, a short English title, a still prompt, and a motion direction. Use 46 independent sources. The last shot shares the first image. Preserve the frame boundaries for a 60-second cut. Keep the last three seconds and first three seconds on the same six-second camera path. Put the first half of that path at the end. Shorten or expand the structure if the user requests a different length and recalculate the frame counts.

For each still specify one subject, setting, scale, lens, natural silhouette, light and room for type. For each move specify frame count, near and far movement, one local action, what must stay fixed and what the next cut inherits. Record actual submitted prompts separately from planned ones.

## Deliver

Give the user the three-shot test, shot list, research references, title timing and playback checks. Mark which stages have run. The planner generates timing and writing scaffolds. It requires no model, credentials or footage. For production, use authorized assets and available media tools, keep copies of approved source images and credit the score. Inspect entry, middle and exit frames, lettering, rhythm and the final loop. The [worked English project](https://github.com/VR-Jobs/Saudi-Arabia-AI-Travel-Film) contains a renderer with motion specific to its Saudi images. Adapt those movements for each new destination.
