#!/usr/bin/env python3
"""Dynasty in 60 Short renderer (free pipeline).
Usage: python3 make_short.py spec.json out.mp4
spec = {"voice": "am_michael", "speed": 1.1,
        "beats": [{"say": "...", "head": "HEADLINE", "sub": "optional", "big": "optional big text", "color": "red|green|dark"}]}
Needs: kokoro-onnx + model files in MODEL_DIR, ffmpeg, Pillow, numpy, soundfile.
"""
import json, sys, os, subprocess, math
import numpy as np, soundfile as sf
from PIL import Image, ImageDraw, ImageFont, ImageFilter

MODEL_DIR = os.environ.get("KOKORO_DIR", "/home/claude/freetest/models")
FONT_HEAD = "/usr/share/fonts/truetype/google-fonts/Poppins-BoldItalic.ttf"
FONT_BOLD = "/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf"
W, H, FPS, SR = 1080, 1920, 30, 24000
COLORS = {"red": (187, 0, 0), "green": (0, 135, 60), "dark": (25, 25, 28)}
GAP = 0.18  # seconds of silence between beats


def fit_font(draw, text, path, max_w, start):
    size = start
    while size > 30:
        f = ImageFont.truetype(path, size)
        w = max(draw.textbbox((0, 0), line, font=f)[2] for line in text.split("\n"))
        if w <= max_w:
            return f
        size -= 4
    return ImageFont.truetype(path, size)


def background():
    im = Image.new("RGB", (W, H), (8, 8, 10))
    d = ImageDraw.Draw(im)
    # perspective field lines
    for i in range(-6, 7):
        d.line([(W / 2 + i * 60, 1150), (W / 2 + i * 330, H)], fill=(38, 38, 42), width=4)
    for y in range(1150, H, 110):
        d.line([(0, y), (W, y)], fill=(34, 34, 38), width=3)
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    g = ImageDraw.Draw(glow)
    g.ellipse((-300, -350, W + 300, 650), fill=(170, 0, 0))
    g.ellipse((200, 1000, W - 200, 1500), fill=(70, 0, 0))
    glow = glow.filter(ImageFilter.GaussianBlur(170))
    im = Image.blend(im, glow, 0.55)
    # soft stadium light banks
    lights = Image.new("RGB", (W, H), (0, 0, 0))
    d = ImageDraw.Draw(lights)
    for x0 in (60, W - 260):
        d.rounded_rectangle((x0, 90, x0 + 200, 150), 12, fill=(255, 235, 210))
    halo = lights.filter(ImageFilter.GaussianBlur(45))
    lights = lights.filter(ImageFilter.GaussianBlur(6))
    im = Image.fromarray(np.clip(np.asarray(im, np.int32) + np.asarray(halo, np.int32) * 1.4 + np.asarray(lights, np.int32) * 0.6, 0, 255).astype(np.uint8))
    return im


def card(beat):
    """Transparent overlay layer for one beat."""
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    col = COLORS.get(beat.get("color", "red"), COLORS["red"])
    head = beat["head"]
    fh = fit_font(d, head, FONT_HEAD, 880, 104)
    bb = d.multiline_textbbox((0, 0), head, font=fh, align="center", spacing=10)
    th = bb[3] - bb[1]
    top, pad = 330, 50
    d.rounded_rectangle((60, top, W - 60, top + th + pad * 2), 34, fill=col + (240,))
    d.multiline_text((W / 2, top + pad + th / 2), head, font=fh, anchor="mm", align="center", fill="white", spacing=10)
    y = top + th + pad * 2 + 40
    if beat.get("sub"):
        fs = fit_font(d, beat["sub"], FONT_BOLD, 900, 58)
        d.multiline_text((W / 2, y + 40), beat["sub"], font=fs, anchor="mm", align="center", fill=(235, 235, 235))
        y += 120
    if beat.get("big") and not beat["big"].isascii():
        ef = ImageFont.truetype("/usr/share/fonts/truetype/noto/NotoColorEmoji.ttf", 109)
        e = Image.new("RGBA", (160, 160), (0, 0, 0, 0))
        ImageDraw.Draw(e).text((80, 80), beat["big"], font=ef, anchor="mm", embedded_color=True)
        e = e.resize((420, 420), Image.LANCZOS)
        lay.alpha_composite(e, (W // 2 - 210, 1060 - 210))
    elif beat.get("big"):
        fb = fit_font(d, beat["big"], FONT_HEAD, 950, 300)
        d.multiline_text((W / 2 + 6, 1060 + 6), beat["big"], font=fb, anchor="mm", align="center", fill=(0, 0, 0, 160))
        d.multiline_text((W / 2, 1060), beat["big"], font=fb, anchor="mm", align="center", fill=(255, 255, 255))
    return lay


def caption_layer(text):
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    words, lines, cur = text.split(), [], ""
    f = ImageFont.truetype(FONT_BOLD, 54)
    for w_ in words:
        t = (cur + " " + w_).strip()
        if d.textbbox((0, 0), t, font=f)[2] > 860 and cur:
            lines.append(cur); cur = w_
        else:
            cur = t
    lines.append(cur)
    txt = "\n".join(lines)
    d.multiline_text((W / 2, 1420), txt, font=f, anchor="mm", align="center", fill="white",
                     stroke_width=6, stroke_fill="black", spacing=8)
    return lay


def whoosh(n):
    t = np.linspace(0, 1, n)
    noise = np.random.default_rng(1).standard_normal(n)
    # crude band-sweep via moving average of varying width
    env = np.sin(np.pi * t) ** 2
    out = np.convolve(noise, np.ones(8) / 8, mode="same") * env
    return (out / np.abs(out).max() * 0.12).astype(np.float32)


def main(spec_path, out_path):
    spec = json.load(open(spec_path))
    from kokoro_onnx import Kokoro
    k = Kokoro(os.path.join(MODEL_DIR, "kokoro.onnx"), os.path.join(MODEL_DIR, "voices.bin"))
    beats, audio, t = spec["beats"], [], 0.0
    for b in beats:
        s, sr = k.create(b["say"], voice=spec.get("voice", "am_michael"), speed=spec.get("speed", 1.1), lang="en-us")
        assert sr == SR
        b["start"] = t
        b["dur"] = len(s) / SR + GAP
        audio.append(np.concatenate([s, np.zeros(int(GAP * SR), np.float32)]))
        t += b["dur"]
    tail = 0.5
    voice = np.concatenate(audio + [np.zeros(int(tail * SR), np.float32)])
    total = len(voice) / SR
    # whooshes on cuts
    wl = int(0.35 * SR)
    for b in beats[1:]:
        i0 = max(0, int((b["start"] - 0.15) * SR))
        seg = whoosh(wl)[: len(voice) - i0]
        voice[i0:i0 + len(seg)] += seg
    voice = np.clip(voice / max(1e-6, np.abs(voice).max()) * 0.9, -1, 1)
    work = os.path.splitext(out_path)[0] + "_work"
    os.makedirs(work, exist_ok=True)
    sf.write(os.path.join(work, "audio.wav"), voice, SR)

    bg = background()
    wm = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(wm).text((W / 2, 225), "@dynastyin60", font=ImageFont.truetype(FONT_BOLD, 40), anchor="mm", fill=(230, 230, 230, 220))
    if spec.get("badge"):
        bp = spec["badge"] if os.path.isabs(spec["badge"]) else os.path.join(os.path.dirname(os.path.abspath(spec_path)), spec["badge"])
        bimg = Image.open(bp).convert("RGBA").resize((170, 170), Image.LANCZOS)
        m = Image.new("L", (170, 170), 0); ImageDraw.Draw(m).ellipse((0, 0, 169, 169), fill=255)
        bimg.putalpha(m)
        wm.alpha_composite(bimg, (60, 120))
    cards = [card(b) for b in beats]
    caps = [caption_layer(b.get("cap", b["say"])) for b in beats]
    nframes = int(math.ceil(total * FPS))
    intro = spec.get("intro"); outro = spec.get("outro")
    intro = intro and (intro if os.path.isabs(intro) else os.path.join(os.path.dirname(os.path.abspath(spec_path)), intro))
    outro = outro and (outro if os.path.isabs(outro) else os.path.join(os.path.dirname(os.path.abspath(spec_path)), outro))
    main_path = os.path.join(work, "main.mp4") if (intro or outro) else out_path
    ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS),
                           "-i", "-", "-i", os.path.join(work, "audio.wav"), "-c:v", "libx264", "-preset", "veryfast", "-crf", "24", "-maxrate", f"{max(400, int(3.3e6*8/total/1000) - 100)}k", "-bufsize", "2000k",
                           "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "96k", "-shortest", "-movflags", "+faststart", main_path],
                          stdin=subprocess.PIPE)
    base = os.path.dirname(os.path.abspath(spec_path))
    broll = [p if os.path.isabs(p) else os.path.join(base, p) for p in (spec.get("broll") or [])]
    for b in beats:
        if b.get("clip") and not os.path.isabs(b["clip"]):
            b["clip"] = os.path.join(base, b["clip"])
    shade = None
    if broll:
        # darken top/middle for legible text, keep the clip visible
        g = np.zeros((H, 1), np.float32)
        for y in range(H):
            g[y] = 0.42 if y < 1250 else 0.42 - 0.27 * (y - 1250) / (H - 1250)
        shade = Image.fromarray(np.dstack([np.zeros((H, W, 3), np.uint8), np.repeat((g * 255).astype(np.uint8), W, 1)]), "RGBA")
    reader, reader_bi = None, -1

    def open_reader(b, i):
        clip = b.get("clip") or broll[i % len(broll)]
        return subprocess.Popen(["ffmpeg", "-loglevel", "error", "-stream_loop", "-1", "-i", clip, "-t", f"{b['dur'] + 0.5:.3f}",
                                 "-vf", f"scale={W}:{H}:force_original_aspect_ratio=increase,crop={W}:{H},fps={FPS}",
                                 "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], stdout=subprocess.PIPE)

    last = None
    bi = 0
    for fi in range(nframes):
        ts = fi / FPS
        while bi + 1 < len(beats) and ts >= beats[bi + 1]["start"]:
            bi += 1
        b = beats[bi]
        lt = ts - b["start"]
        if broll:
            if reader_bi != bi:
                if reader: reader.kill()
                reader, reader_bi = open_reader(b, bi), bi
            raw = reader.stdout.read(W * H * 3)
            if len(raw) == W * H * 3:
                last = Image.frombytes("RGB", (W, H), raw)
            frame = Image.alpha_composite(last.convert("RGBA"), shade)
        else:
            # slow background push-in
            z = 1.0 + 0.06 * (ts / total)
            bw, bh = int(W * z), int(H * z)
            frame = bg.resize((bw, bh)).crop(((bw - W) // 2, (bh - H) // 2, (bw - W) // 2 + W, (bh - H) // 2 + H)).convert("RGBA")
        # card pop-in: scale 0.85->1.0 over 0.2s
        p = min(1.0, lt / 0.2)
        sc = 0.85 + 0.15 * (1 - (1 - p) ** 3)
        c = cards[bi]
        if sc < 0.999:
            cw, ch = int(W * sc), int(H * sc)
            cs = c.resize((cw, ch))
            c = Image.new("RGBA", (W, H), (0, 0, 0, 0)); c.paste(cs, ((W - cw) // 2, int((H - ch) * 0.3)))
        frame = Image.alpha_composite(frame, c)
        frame = Image.alpha_composite(frame, caps[bi])
        frame = Image.alpha_composite(frame, wm)
        ff.stdin.write(frame.convert("RGB").tobytes())
    ff.stdin.close(); ff.wait()
    if intro or outro:
        parts = [x for x in (intro, main_path, outro) if x]
        durs = [float(subprocess.check_output(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", x]).decode()) for x in parts]
        cmd = ["ffmpeg", "-y", "-loglevel", "error"]
        for x in parts: cmd += ["-i", x]
        fc, n = "", len(parts)
        for i, x in enumerate(parts):
            fc += f"[{i}:v]scale={W}:{H}:force_original_aspect_ratio=increase,crop={W}:{H},fps={FPS},setsar=1,format=yuv420p[v{i}];"
            if x == main_path:
                fc += f"[{i}:a]aresample=44100,aformat=channel_layouts=stereo[a{i}];"
            else:
                fc += f"anullsrc=r=44100:cl=stereo,atrim=0:{durs[i]:.3f}[a{i}];"
        fc += "".join(f"[v{i}][a{i}]" for i in range(n)) + f"concat=n={n}:v=1:a=1[v][a]"
        tot = sum(durs)
        cmd += ["-filter_complex", fc, "-map", "[v]", "-map", "[a]", "-c:v", "libx264", "-preset", "veryfast", "-crf", "24",
                "-maxrate", f"{max(400, int(3.3e6*8/tot/1000) - 100)}k", "-bufsize", "2000k", "-c:a", "aac", "-b:a", "96k",
                "-movflags", "+faststart", out_path]
        subprocess.run(cmd, check=True)
        total = tot
    json.dump([{k_: b[k_] for k_ in ("say", "head", "start", "dur")} for b in beats], open(os.path.join(work, "timing.json"), "w"), indent=1)
    print(out_path, round(total, 2), "s", os.path.getsize(out_path), "bytes")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
