# Dynasty in 60 — Weekly Short Runbook (cloud / phone-only mode)

Source of truth: GitHub repo **Jenks2/dynasty-in-60** (public). No PC needed.

```
RUNBOOK.md            ← this file (the scheduled task follows it)
content_log.md        ← every Short made/posted, so topics don't repeat
engine/make_short.py  ← free renderer (Kokoro voice + ffmpeg + Pillow)
engine/example_spec.json
broll/*.mp4           ← brand B-roll clips (720x1280 24fps or 1080x1920 30fps, no audio, 5–10s each; see B-roll library below)
brand/                ← banner, profile picture (d60_profile_v2.png), intro + outro videos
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
4. **Write the spec** in `shorts/YYYY-MM-DD_slug.json` (see `engine/example_spec.json`): 6–9 beats, 15–35 seconds of voice. Each beat: `say` (spoken; numbers as words), `cap` (caption with numerals), `head` (short ALL-CAPS headline), optional `sub`, `big` (number, short word or one emoji), `color` red|green|dark. Hook in beat 1, a question in the last beat. `broll` = 4–5 clips from the B-roll library below (`../broll/...`), rotated so consecutive Shorts don't open on the same look; a beat can also pin a clip with `"clip"`. Always add `"outro": "../brand/D60_Outro_Vertical.mp4"`.
   **Intro A/B test** (see content_log.md): alternate between `"intro": "../brand/D60_Intro_Vertical.mp4"` and `"badge": "../brand/d60_profile_v2.png"` (no intro). Note which in the log.
5. **Render:** `cd shorts && python3 ../engine/make_short.py SLUG.json SLUG.mp4`. Check 4–5 frames (text fits, nothing cut off). Keep the file under 50 MB (the script already caps it near 3.5 MB). Delete the `*_work` folder.
6. **Push** the MP4 + spec + updated content_log.md to `main`.
7. **Import into vidIQ:** `vidiq_video_upload` with url `https://raw.githubusercontent.com/Jenks2/dynasty-in-60/main/shorts/SLUG.mp4` (free). Then `vidiq_social_post_draft_create` with that uploadId, YouTube account `UCbiQsaMIpVN6SJki3vVoa2Q`, title (< ~50 chars, player name first when there is one), privacyStatus **public**, categoryId 17, the description (opener line + footer below), and 4–6 tags. Do NOT publish yet. Do not buy the optional paid "polish" edits; the video already has captions.
8. **Ask Bobby:** send him the video file, title and description and ask him to reply **"post it"** (or what to change). Only after he approves that exact draft in the chat, call `vidiq_social_post_publish`, then confirm the live link with `vidiq_social_post_status` and add it to content_log.md.

## B-roll library
| Clip | Look | Best for |
|---|---|---|
| D60_Stadium_Red_Fog_6s | red-fog stadium | any beat |
| D60_Player_Tunnel_6s | player walking out of tunnel | hype / buy beats |
| D60_Playbook_Routes_6s | playbook route diagrams | explaining / ranking beats |
| D60_Football_Closeup_6s | football close-up | any beat |
| D60_Stadium_Lights_5s | black turf stadium, sweeping white/red light beams, red fog (loops) | hook or scene-setting beats |
| D60_Spinning_Football_5s | 3D leather football spinning in a red ring (loops) | any beat, moving between players |
| D60_Red_Streaks_Transition_5s | red light streaks on black, white-hot wipe at 2.5s (loops) | topic changes, "breaking" / hot take beats |
| D60_Fantasy_Analytics_5s | floating red/white chart dashboard, no real numbers (loops) | stats, rankings, Buy/Sell beats |
| D60_Touchdown_Celebration_5s | ball flies through the uprights at 1s, then flash + confetti (does not loop; use on beats under 5s) | winners, "buy" calls, last CTA beat |
| D60_Trade_Swap_5s | red and white player cards swapping places inside rotating arrows (loops) | trade talk, "rate my trade", who-would-you-rather |
| D60_Stock_Up_5s | green arrow climbing over rising bars, lands at 1.5s (does not loop; beats under 5s) | BUY beats, risers |
| D60_Stock_Down_5s | red arrow falling over shrinking bars, lands at 1.5s (does not loop; beats under 5s) | SELL beats, fallers |
| D60_Rookie_Spotlight_5s | spinning "ROOKIE" card with a generic player silhouette under a spotlight (loops) | rookies, prospects, draft picks |
| D60_Countdown_5s | 5-4-3-2-1, one number per second (starts at 5) | hook of a top-5 list. Not behind a beat whose `big` is a number |
| D60_Championship_Trophy_5s | silver cup with a red football emblem turning in front of red light rays (loops) | league winners, #1 reveals, "win your league" beats |
| D60_Playoff_Bracket_5s | blank bracket lighting up round by round, the final flashes at 3s (loops) | playoffs, matchups, "who you got?" beats |
| D60_Snow_Game_5s | snow-dusted football on a snowy field under stadium lights, snow falling (loops) | January hooks, scene-setting, cold-weather beats |
| D60_Night_Flyover_5s | push-in over a night stadium to the D60 logo at midfield (does not loop; use on beats under 5s) | beat 1 hook (pin with `"clip"`) or the last CTA beat |

Retired 2027-01-01 (CapCut AI watermark): Stadium_Flyover_10s, War_Room_Screens_8s, Red_Light_Tunnel_5s. Older specs in `shorts/` still name them; swap in Night_Flyover, Fantasy_Analytics and Red_Streaks_Transition before re-rendering one.

The `D60_*_5s` clips from Stadium_Lights down are 1080x1920, 30fps, drawn by `engine/make_broll.c`, scenes A–N in table order.
Redraw one (1–4 minutes each on 2 cores):
```
cd engine && gcc -O3 -march=native -ffast-math -fopenmp make_broll.c -o /tmp/broll -lm && python3 broll_glyphs.py /tmp/glyphs.bin
/tmp/broll F 0 150 1 /tmp/glyphs.bin | ffmpeg -y -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 30 -i - -an -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -preset medium -crf 20 -maxrate 9M -bufsize 14M -movflags +faststart ../broll/D60_Name_5s.mp4
```
Arguments: scene, first frame, end frame, step. Use a big step (e.g. `0 150 38`) for quick test frames.

### Monthly B-roll refresh (scheduled for the 1st)
- Add 3–4 new clips as new scenes in `make_broll.c`; reuse its helpers (stadium, ball, card, backdrop, embers, glyph).
- Look: near-black background, D60 red, white accents, red fog, embers. Green only for "up/buy", gold only as a small accent. No NFL/college logos, team names, real players or real uniforms.
- Match the season: Jan playoffs/trophy · Feb combine turf, stopwatch · Mar free agency · Apr draft stage/board · May rookie drafts · Jun–Jul training camp · Aug draft-night war room · Sep kickoff · Oct–Nov waivers/weekly matchups · Dec fantasy playoffs, championship.
- Keep subjects in the middle; headlines cover the top and captions the lower third.
- When the library passes about 20–25 clips, suggest which ones to retire. Never delete one without Bobby's OK.
- Bobby approves the preview before anything is pushed.

New clips: convert to match before adding — `ffmpeg -i IN.mp4 -an -vf "scale=720:1280:force_original_aspect_ratio=increase,crop=720:1280,fps=24,setsar=1,format=yuv420p" -c:v libx264 -preset veryfast -crf 21 -movflags +faststart broll/D60_Name_Ns.mp4`, then add a row here.

Description footer:
```
🔔 Subscribe for dynasty fantasy advice in under 60 seconds: new Shorts every Mon · Wed · Fri · Sat.
💬 Drop your trade in the comments and I might break it down.

Not affiliated with the NFL or any team. For entertainment purposes.

#dynastyfantasyfootball #fantasyfootball #TOPICAL
```
Limits: vidIQ free plan allows 3 YouTube uploads a day through vidIQ; posting itself costs 0 credits.
