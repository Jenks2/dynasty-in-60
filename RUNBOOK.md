# Dynasty in 60 — Weekly Short Runbook

Folder on Bobby's PC: `C:\Users\bobby.j\Videos\Dynasty in 60\`

```
Dynasty in 60\
  RUNBOOK.md            ← this file (the scheduled task follows it)
  content_log.md        ← every Short made/posted, so topics don't repeat
  engine\make_short.py  ← free renderer (Kokoro voice + ffmpeg + Pillow)
  engine\example_spec.json
  broll\*.mp4           ← brand B-roll clips (720x1280, 6s each)
  brand\                ← banner, profile picture, intro + outro videos
  shorts\               ← finished MP4 + spec JSON for each Short
```

## Channel facts
- Channel: **Dynasty in 60** (@dynastyin60), channel ID `UCbiQsaMIpVN6SJki3vVoa2Q`. Faceless dynasty fantasy football Shorts, Ohio/Buckeye angle.
- Voice: Kokoro **am_michael**, speed 1.1 (Bobby picked it).
- Style: red/black, headline card per line, big number/emoji, captions with numerals, @dynastyin60 watermark.
- Playlists: Rookie Watch: 2027 Dynasty Rookies · Buy / Sell / Hold: Dynasty Trade Advice · Dynasty Rankings in 60 Seconds · Buckeyes to the League.
- Upload defaults already set in Studio (Sports, English US, footer description with disclaimer + hashtags, not made for kids).

## Posting schedule (runs the evening before)
| Run (7 PM ET) | Posts | Format |
|---|---|---|
| Sunday | Monday | Ohio angle / rookie prediction |
| Tuesday | Wednesday | Buy / Sell / Hold |
| Thursday | Friday | Ranked list (fast, 15–25s) |
| Friday | Saturday | Relatable humor or community ("rate my trade", "who did I miss") |

## Steps for each run
1. **Stage** `engine\`, `broll\` and `content_log.md` from the folder into the workspace (device_stage_files).
2. **Set up the free toolchain:**
   `pip install --break-system-packages kokoro-onnx soundfile`, then download
   `https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/kokoro-v1.0.onnx` → `models/kokoro.onnx` and
   `.../voices-v1.0.bin` → `models/voices.bin`; set `KOKORO_DIR` to that models folder. ffmpeg is in the workspace.
3. **Pick the topic:** read `content_log.md` (no repeats), web-search current dynasty/NFL/Ohio State news. Every name, team, ranking claim or date must come from a source opened this run; list sources in the log. Mid-January: re-check which underclassmen declared.
4. **Write the spec** (see `example_spec.json`): 6–9 beats, 15–35 seconds. Each beat: `say` (spoken; numbers as words), `cap` (caption with numerals), `head` (short ALL-CAPS headline), optional `sub`, `big` (number, short word or one emoji), `color` red|green|dark. Hook in beat 1 (≤ 2s), question/CTA in last beat. `broll` lists the 4 clips (relative paths `../broll/...`); use the playbook clip for strategy beats, tunnel/stadium for player/rookie beats.
   Intro style: see the A/B test note in content_log.md (alternate full intro vs. hook-first with `"badge"`). Always include the outro. Full-intro option:
   Include `"intro": "../brand/D60_Intro_Vertical.mp4"` and `"outro": "../brand/D60_Outro_Vertical.mp4"` (Bobby's request: intro 3s + outro 5s on every Short; the script adds them).
5. **Render:** `python3 make_short.py spec.json out.mp4`. Check 4–5 frames (text fits, nothing cut off). File must be < 3.8 MB (the script caps bitrate).
6. **Upload** with Claude in Chrome: studio.youtube.com → channel UCbiQsaMIpVN6SJki3vVoa2Q → Create → Upload (use file_upload on the hidden file input; never press Escape in the upload dialog — it closes it). Title (< ~50 chars, player name first when there is one, 1–2 hashtags), description opener line + the default footer, hashtags: #dynastyfantasyfootball + one broad + one topical (max 4). Add to the right playlist(s). Visibility **Private** → Save.
7. **Save** the MP4 and spec into `shorts\YYYY-MM-DD_slug.*` and append a row to `content_log.md`.
8. **Ask Bobby:** send a notification with the title, the Studio link and the video file, and ask "Reply **post it** to make it public." Only make it Public after he says so in that run's chat. Then pin the comment question.

If Chrome or the PC is off: still render, save to the folder if reachable, and tell Bobby the upload is waiting.
