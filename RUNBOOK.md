# Dynasty in 60 — Weekly Short Runbook (cloud / phone-only mode)

Source of truth: GitHub repo **Jenks2/dynasty-in-60** (public). No PC needed.

```
RUNBOOK.md            ← this file (the scheduled task follows it)
content_log.md        ← every Short made/posted, so topics don't repeat
engine/make_short.py  ← free renderer (Kokoro voice + ffmpeg + Pillow)
engine/example_spec.json
broll/*.mp4           ← brand B-roll clips (720x1280, 6s each)
brand/                ← banner, profile picture (d60_profile_v2.png), hi-res logo (d60_logo_3000.jpg / d60_logo_3000_transparent.png), intro + outro videos
shorts/               ← finished MP4 + spec JSON for each Short
```

## Channel facts
- Channel: **Dynasty in 60** (@dynastyin60), channel ID `UCbiQsaMIpVN6SJki3vVoa2Q`. Faceless dynasty fantasy football Shorts, Ohio/Buckeye angle.
- Voice: Kokoro **am_michael**, speed 1.1 (Bobby picked it).
- Style: red/black, headline card per line, big number/emoji, captions with numerals (`cap` field), @dynastyin60 watermark.
- Playlists (can't be set through vidIQ; Bobby adds them in the YouTube app if he wants): Rookie Watch · Buy / Sell / Hold · Dynasty Rankings in 60 Seconds · Buckeyes to the League.

## Posting schedule (runs the evening before)
| Run (6:33 PM ET) | Posts | Format |
|---|---|---|
| Sunday | Monday | Ohio angle / rookie prediction |
| Tuesday | Wednesday | Buy / Sell / Hold |
| Thursday | Friday | Ranked list (fast, 15–25s of voice) |
| Friday | Saturday | Relatable humor or community ("rate my trade", "who did I miss") |

## Steps for each run
1. **Get the repo:** call `add_repo` for owner `Jenks2`, repo `dynasty-in-60` with push access, then clone it as that tool says.
2. **Free toolchain:** `pip install --break-system-packages kokoro-onnx soundfile`, then download
   `https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/kokoro-v1.0.onnx` → `models/kokoro.onnx` and
   `https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/voices-v1.0.bin` → `models/voices.bin`; set env `KOKORO_DIR` to that models folder. ffmpeg is already installed.
3. **Pick the topic:** read `content_log.md` (no repeats), web-search current dynasty/NFL/Ohio State news. Every name, team, ranking claim or date must come from a source opened this run; list the sources in the log. Mid-January onward: re-check which underclassmen declared for the 2027 draft.
4. **Write the spec** in `shorts/YYYY-MM-DD_slug.json` (see `engine/example_spec.json`): 6–9 beats, 15–35 seconds of voice. Each beat: `say` (spoken; numbers as words), `cap` (caption with numerals), `head` (short ALL-CAPS headline), optional `sub`, `big` (number, short word or one emoji), `color` red|green|dark. Hook in beat 1, a question in the last beat. `broll` = the 4 clips (`../broll/...`). Always add `"outro": "../brand/D60_Outro_Vertical.mp4"`.
   **Intro A/B test** (see content_log.md): alternate between `"intro": "../brand/D60_Intro_Vertical.mp4"` and `"badge": "../brand/d60_profile_v2.png"` (no intro). Note which in the log.
5. **Render:** `cd shorts && python3 ../engine/make_short.py SLUG.json SLUG.mp4`. Check 4–5 frames (text fits, nothing cut off). Keep the file under 50 MB (the script already caps it near 3.5 MB). Delete the `*_work` folder.
6. **Push** the MP4 + spec + updated content_log.md to `main`.
7. **Import into vidIQ:** `vidiq_video_upload` with url `https://raw.githubusercontent.com/Jenks2/dynasty-in-60/main/shorts/SLUG.mp4` (free). Then `vidiq_social_post_draft_create` with that uploadId, YouTube account `UCbiQsaMIpVN6SJki3vVoa2Q`, title (< ~50 chars, player name first when there is one), privacyStatus **public**, categoryId 17, the description (opener line + footer below), and 4–6 tags. Do NOT publish yet. Do not buy the optional paid "polish" edits; the video already has captions.
8. **Ask Bobby:** send him the video file, title and description and ask him to reply **"post it"** (or what to change). Only after he approves that exact draft in the chat, call `vidiq_social_post_publish`, then confirm the live link with `vidiq_social_post_status` and add it to content_log.md.

Description footer:
```
🔔 Subscribe for dynasty fantasy advice in under 60 seconds: new Shorts every Mon · Wed · Fri · Sat.
💬 Drop your trade in the comments and I might break it down.

Not affiliated with the NFL or any team. For entertainment purposes.

#dynastyfantasyfootball #fantasyfootball #TOPICAL
```
Limits: vidIQ free plan allows 3 YouTube uploads a day through vidIQ; posting itself costs 0 credits.
