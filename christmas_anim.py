from __future__ import annotations

import argparse
import math
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
import wave
from typing import Dict, List, Optional, Tuple

WIDTH = 80
HEIGHT = 24
ANSI_RESET = "\033[0m"
HIDE_CURSOR = "\033[?25l"
SHOW_CURSOR = "\033[?25h"
CLEAR_SCREEN = "\033[2J\033[H"
CURSOR_HOME = "\033[H"

COLOR_PRESETS: Dict[str, Tuple[int, int, int]] = {
    "blue": (30, 144, 255),
    "ice": (125, 211, 252),
    "crimson": (239, 68, 68),
    "pine": (34, 197, 94),
    "gold": (250, 204, 21),
    "cyan": (6, 182, 212),
    "magenta": (217, 70, 239),
    "frost": (241, 245, 249),
}

COLOR_ALIASES: Dict[str, str] = {
    "bright-blue": "ice",
    "red": "crimson",
    "green": "pine",
    "yellow": "gold",
    "white": "frost",
}

NOTES = {
    "C5": 523.25,
    "D5": 587.33,
    "E5": 659.25,
    "F5": 698.46,
    "G5": 783.99,
    "REST": 0.0,
}

JINGLE_BELLS_MELODY: List[Tuple[str, float]] = [
    ("E5", 1.0), ("E5", 1.0), ("E5", 2.0),
    ("E5", 1.0), ("E5", 1.0), ("E5", 2.0),
    ("E5", 1.0), ("G5", 1.0), ("C5", 1.5), ("D5", 0.5), ("E5", 4.0),
    ("F5", 1.0), ("F5", 1.0), ("F5", 1.5), ("F5", 0.5),
    ("F5", 1.0), ("E5", 1.0), ("E5", 1.0), ("E5", 0.5), ("E5", 0.5),
    ("E5", 1.0), ("D5", 1.0), ("D5", 1.0), ("E5", 1.0), ("D5", 2.0), ("G5", 2.0),
    ("E5", 1.0), ("E5", 1.0), ("E5", 2.0),
    ("E5", 1.0), ("E5", 1.0), ("E5", 2.0),
    ("E5", 1.0), ("G5", 1.0), ("C5", 1.5), ("D5", 0.5), ("E5", 4.0),
    ("F5", 1.0), ("F5", 1.0), ("F5", 1.5), ("F5", 0.5),
    ("F5", 1.0), ("E5", 1.0), ("E5", 1.0), ("E5", 0.5), ("E5", 0.5),
    ("G5", 1.0), ("G5", 1.0), ("F5", 1.0), ("D5", 1.0), ("C5", 4.0),
]

BELL_FRAMES = [
    [
        r"(((  .--.   ",
        r" (( /    \  ",
        r"  (/______\ ",
        r"       (o)  ",
    ],
    [
        r" ((  .--.   ",
        r"  ( /    \  ",
        r"   /______\ ",
        r"      (o)   ",
    ],
    [
        r"    .--.    ",
        r"   /    \   ",
        r"  /______\  ",
        r"     ()     ",
    ],
    [
        r"   .--.  )) ",
        r"  /    \ )  ",
        r" /______\   ",
        r"   (o)      ",
    ],
    [
        r"   .--.  )))",
        r"  /    \ )) ",
        r" /______\)  ",
        r"  (o)       ",
    ],
]

DIGITS = {
    1: [
        r"     __     ",
        r"   /'_ `\   ",
        r"  /\ \ \ \  ",
        r"  \ \_\ \ \ ",
        r"   `/_/\ \_\ ",
        r"       \/_/ ",
    ],
    2: [
        r"   _____    ",
        r"  / ___ `.  ",
        r" |_/___) |  ",
        r"  .'____.'  ",
        r" / /____    ",
        r" |_______|  ",
    ],
    3: [
        r"   _____    ",
        r"  / ___ `.  ",
        r" |_/___) |  ",
        r"   |___ `.  ",
        r"  _____) |  ",
        r" |______.'  ",
    ],
}

GIFT_CLOSED = [
    r"       _   _       ",
    r"      ( \_/ )      ",
    r"  .-----+-----.    ",
    r"  |     |     |    ",
    r"  +-----+-----+    ",
    r"  |     |     |    ",
    r"  |     |     |    ",
    r"  '-----+-----'    ",
]

GIFT_OPEN_BASE = [
    r"  .           .    ",
    r"  +-----+-----+    ",
    r"  |     |     |    ",
    r"  |     |     |    ",
    r"  |     |     |    ",
    r"  '-----+-----'    ",
]

LID_SPIN = [
    [r".-----+-----."],
    [r"  /---/---/  "],
    [r"    |===|    "],
    [r"  \---\---\  "],
]

BOW_SPRITES = [
    [r" _   _ ", r"( \_/ )"],
    [r"  _ _  ", r" (\_/) "],
]

REINDEER_LEGS = [
    r"   /  \  /  \    /  \  /  \ ",
    r"   \  /  \  /    \  /  \  / ",
    r"   /|  \ /|  \   /|  \ /|  \\",
    r"   \  |\ \  |\   \  |\ \  |\\",
]

SANTA_WAVE = [
    r"       \o/ ",
    r"       _o/ ",
    r"       \o_ ",
]

SCARF_FRAMES = [
    r"~~~",
    r"~^~",
    r"^~^",
]


def validate_channel(value: int, name: str) -> int:
    if not 0 <= value <= 255:
        raise ValueError(f"{name} must be between 0 and 255 (got {value}).")
    return value


def parse_color_rgb(
    color_spec: str,
    r_override: Optional[int] = None,
    g_override: Optional[int] = None,
    b_override: Optional[int] = None,
) -> Tuple[int, int, int]:
    key = color_spec.strip().lower()
    if key in COLOR_ALIASES:
        key = COLOR_ALIASES[key]

    if key in COLOR_PRESETS:
        r, g, b = COLOR_PRESETS[key]
    elif key.startswith("#") and len(key) == 7:
        try:
            r = int(key[1:3], 16)
            g = int(key[3:5], 16)
            b = int(key[5:7], 16)
        except ValueError as exc:
            raise ValueError(f"Invalid hex color: {color_spec}") from exc
    elif "," in key:
        parts = [p.strip() for p in key.split(",")]
        if len(parts) != 3:
            raise ValueError(f"Invalid RGB triplet: {color_spec}")
        try:
            r = validate_channel(int(parts[0]), "R")
            g = validate_channel(int(parts[1]), "G")
            b = validate_channel(int(parts[2]), "B")
        except ValueError as exc:
            raise ValueError(f"Invalid RGB values: {color_spec}") from exc
    else:
        valid = ", ".join(COLOR_PRESETS.keys())
        raise ValueError(f"Unsupported color '{color_spec}'. Use preset ({valid}), #RRGGBB, or R,G,B.")

    if r_override is not None:
        r = validate_channel(r_override, "R")
    if g_override is not None:
        g = validate_channel(g_override, "G")
    if b_override is not None:
        b = validate_channel(b_override, "B")

    return (r, g, b)


def rgb_to_ansi(rgb: Tuple[int, int, int]) -> str:
    return f"\033[38;2;{rgb[0]};{rgb[1]};{rgb[2]}m"


def rgb_to_hex(rgb: Tuple[int, int, int]) -> str:
    return f"#{rgb[0]:02X}{rgb[1]:02X}{rgb[2]:02X}"


def compute_note_onsets(bpm: float) -> Tuple[List[float], float]:
    sec_per_beat = 60.0 / bpm
    onsets: List[float] = []
    cursor = 0.0
    for note, beats in JINGLE_BELLS_MELODY:
        if note != "REST":
            onsets.append(cursor)
        cursor += beats * sec_per_beat
    return onsets, cursor


def synthesize_jingle_bells_wav(
    output_path: str,
    bpm: float = 185.0,
    sample_rate: int = 22050,
) -> Tuple[List[float], float]:
    sec_per_beat = 60.0 / bpm
    onsets, song_duration = compute_note_onsets(bpm)
    total_samples = int((song_duration + 0.6) * sample_rate)
    mix = [0.0] * total_samples

    partials = [
        (1.00, 0.55, 4.2),
        (2.00, 0.25, 6.0),
        (2.76, 0.14, 8.5),
        (4.07, 0.08, 11.5),
        (5.43, 0.04, 15.0),
    ]

    rng = random.Random(2512)
    cursor_sec = 0.0
    two_pi = 2.0 * math.pi

    for note_name, beats in JINGLE_BELLS_MELODY:
        freq = NOTES[note_name]
        note_dur = beats * sec_per_beat
        if freq > 0.0:
            start_idx = int(cursor_sec * sample_rate)
            render_len = int((note_dur + 0.45) * sample_rate)
            end_idx = min(total_samples, start_idx + render_len)
            for i in range(start_idx, end_idx):
                t = (i - start_idx) / sample_rate
                attack = min(1.0, t / 0.004)
                sample = 0.0
                for ratio, amp, decay in partials:
                    sample += amp * math.sin(two_pi * (freq * ratio) * t) * math.exp(-decay * t)
                if t < 0.06:
                    sample += (rng.random() * 2.0 - 1.0) * 0.06 * math.exp(-55.0 * t)
                mix[i] += sample * attack
        cursor_sec += note_dur

    peak = max((abs(s) for s in mix), default=1.0)
    scale = 28000.0 / peak if peak > 0 else 1.0

    pcm = bytearray()
    for s in mix:
        val = max(-32767, min(32767, int(s * scale)))
        pcm.extend(struct.pack("<h", val))

    with wave.open(output_path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        wf.writeframes(bytes(pcm))

    return onsets, song_duration


class AudioPlayer:
    def __init__(self, wav_path: Optional[str], onsets: List[float], enabled: bool) -> None:
        self.wav_path = wav_path
        self.onsets = onsets
        self.enabled = enabled
        self._proc: Optional[subprocess.Popen] = None
        self._stop_event = threading.Event()
        self._fallback_thread: Optional[threading.Thread] = None

    def start(self) -> None:
        if not self.enabled or not self.wav_path:
            return
        self._stop_event.clear()

        if sys.platform == "win32":
            try:
                import winsound
                winsound.PlaySound(self.wav_path, winsound.SND_FILENAME | winsound.SND_ASYNC)
                return
            except Exception:
                pass
        elif sys.platform == "darwin":
            if shutil.which("afplay"):
                self._proc = subprocess.Popen(
                    ["afplay", self.wav_path],
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                )
                return
        else:
            for cmd in (
                ["aplay", "-q", self.wav_path],
                ["paplay", self.wav_path],
                ["ffplay", "-nodisp", "-autoexit", "-loglevel", "quiet", self.wav_path],
            ):
                if shutil.which(cmd[0]):
                    self._proc = subprocess.Popen(
                        cmd,
                        stdout=subprocess.DEVNULL,
                        stderr=subprocess.DEVNULL,
                    )
                    return

        if sys.stdout.isatty():
            self._fallback_thread = threading.Thread(target=self._tty_bell_loop, daemon=True)
            self._fallback_thread.start()

    def _tty_bell_loop(self) -> None:
        start = time.monotonic()
        for onset in self.onsets:
            wait = onset - (time.monotonic() - start)
            if wait > 0 and self._stop_event.wait(wait):
                return
            sys.stdout.write("\a")
            sys.stdout.flush()

    def stop(self) -> None:
        self._stop_event.set()
        if sys.platform == "win32":
            try:
                import winsound
                winsound.PlaySound(None, winsound.SND_PURGE)
            except Exception:
                pass
        if self._proc and self._proc.poll() is None:
            self._proc.terminate()
            try:
                self._proc.wait(timeout=1.0)
            except subprocess.TimeoutExpired:
                self._proc.kill()
        self._proc = None


def blank_canvas() -> List[List[str]]:
    return [[" "] * WIDTH for _ in range(HEIGHT)]


def put_ch(canvas: List[List[str]], x: int, y: int, ch: str) -> None:
    if 0 <= x < WIDTH and 0 <= y < HEIGHT and ch != " ":
        canvas[y][x] = ch


def blit(canvas: List[List[str]], sprite: List[str], top: int, left: int) -> None:
    for r, line in enumerate(sprite):
        y = top + r
        if 0 <= y < HEIGHT:
            for c, ch in enumerate(line):
                x = left + c
                if 0 <= x < WIDTH and ch != " ":
                    canvas[y][x] = ch


def get_bell_dynamics(elapsed: float, onsets: List[float]) -> Tuple[int, float, int]:
    last_idx = -1
    for idx, onset in enumerate(onsets):
        if onset <= elapsed:
            last_idx = idx
        else:
            break
    if last_idx < 0:
        return (2, 0.0, 0)
    dt = elapsed - onsets[last_idx]
    if dt > 0.38:
        return (2, 0.0, last_idx)
    direction = -1.0 if last_idx % 2 == 0 else 1.0
    angle = direction * math.cos(dt * 18.0) * math.exp(-4.5 * dt)
    energy = math.exp(-5.5 * dt)
    if angle < -0.52:
        state = 0
    elif angle < -0.16:
        state = 1
    elif angle <= 0.16:
        state = 2
    elif angle <= 0.52:
        state = 3
    else:
        state = 4
    return (state, energy, last_idx)


def draw_starfield_and_snow(canvas: List[List[str]], elapsed: float, frame_idx: int, dense: bool) -> None:
    star_chars = [".", "+", "*", "'"]
    for i in range(18):
        sx = (i * 29 + 7) % WIDTH
        sy = (i * 5 + 4) % 13
        phase = (frame_idx // 4 + i) % 4
        if canvas[sy][sx] == " " and phase != 3:
            canvas[sy][sx] = star_chars[phase]

    count = 42 if dense else 16
    layers = [
        (1, 0.45, "."),
        (2, 0.85, "+"),
        (3, 1.35, "*"),
    ]
    for i in range(count):
        speed_x, speed_y, glyph = layers[i % 3]
        sway = int(round(math.sin(elapsed * 2.2 + i * 0.7) * 2.0))
        x = (i * 17 + int(frame_idx * speed_x * 0.45) + sway) % WIDTH
        y = (i * 11 + int(frame_idx * speed_y * 0.55)) % (HEIGHT - 1)
        if canvas[y][x] == " ":
            canvas[y][x] = glyph


def draw_bells_and_notes(canvas: List[List[str]], elapsed: float, onsets: List[float]) -> None:
    state, energy, last_idx = get_bell_dynamics(elapsed, onsets)
    sprite = BELL_FRAMES[state]
    blit(canvas, sprite, top=0, left=1)
    blit(canvas, sprite, top=0, left=WIDTH - 13)

    note_glyphs = ["d", "b", "~", "*", "o"]
    for idx, onset in enumerate(onsets):
        age = elapsed - onset
        if 0.0 <= age < 0.85:
            g = note_glyphs[idx % len(note_glyphs)]
            lx = 13 + int(age * 16.0)
            ly = 3 - int(round(math.sin(age * math.pi / 0.85) * 2.4))
            rx = (WIDTH - 14) - int(age * 16.0)
            ry = 3 - int(round(math.sin(age * math.pi / 0.85) * 2.4))
            put_ch(canvas, lx, ly, g)
            put_ch(canvas, rx, ry, g)

    eq_w = 24
    eq_left = (WIDTH - eq_w) // 2
    eq_chars = []
    for i in range(eq_w):
        dist = abs(i - eq_w / 2.0) / (eq_w / 2.0)
        amp = energy * (1.0 - dist * 0.75) * (0.65 + 0.35 * math.sin(elapsed * 22.0 + i * 0.8))
        if amp > 0.55:
            eq_chars.append("#")
        elif amp > 0.32:
            eq_chars.append("=")
        elif amp > 0.14:
            eq_chars.append("-")
        else:
            eq_chars.append(".")
    eq_line = "[" + "".join(eq_chars) + "]"
    blit(canvas, [eq_line], top=0, left=eq_left - 1)

    if energy > 0.25:
        banner = "~ JINGLE! ~" if last_idx % 2 == 0 else "* BELLS! *"
        blit(canvas, [banner], top=1, left=(WIDTH - len(banner)) // 2)


def draw_countdown_phase(canvas: List[List[str]], elapsed: float, p_count_end: float) -> None:
    step = p_count_end / 3.0
    idx = min(2, int(elapsed / max(0.001, step)))
    digit = idx + 1
    local_t = max(0.0, min(1.0, (elapsed - idx * step) / max(0.001, step)))

    cx = WIDTH // 2
    cy = 11

    ring_rx = 4.0 + local_t * 30.0
    ring_ry = 2.0 + local_t * 8.5
    ring_glyph = "*" if local_t < 0.35 else ("+" if local_t < 0.7 else ".")
    for k in range(28):
        ang = (2.0 * math.pi * k) / 28.0
        px = int(round(cx + math.cos(ang) * ring_rx))
        py = int(round(cy + math.sin(ang) * ring_ry))
        if 4 <= py < HEIGHT - 2:
            put_ch(canvas, px, py, ring_glyph)

    for k in range(6):
        ang = elapsed * 5.2 + k * (math.pi / 3.0)
        ox = int(round(cx + math.cos(ang) * 14.0))
        oy = int(round(cy + math.sin(ang) * 4.5))
        put_ch(canvas, ox, oy, "*" if k % 2 == 0 else "+")

    bounce = 0
    if local_t < 0.42:
        u = local_t / 0.42
        bounce = -int(round(abs(math.cos(u * math.pi * 1.5)) * (1.0 - u) * 7.0))

    art = DIGITS[digit]
    blit(canvas, art, top=8 + bounce, left=cx - len(art[0]) // 2)

    bar_len = 26
    filled = int(round(local_t * bar_len))
    bar = "[" + "=" * filled + (">" if filled < bar_len else "") + " " * max(0, bar_len - filled - 1) + "]"
    label = f"GET READY: {digit}  {bar}"
    blit(canvas, [label], top=19, left=(WIDTH - len(label)) // 2)


def draw_gift_phase(canvas: List[List[str]], elapsed: float, p_count_end: float, p_gift_end: float, frame_idx: int) -> None:
    t = max(0.0, min(1.0, (elapsed - p_count_end) / max(0.001, p_gift_end - p_count_end)))
    cx = WIDTH // 2
    ground_y = 21

    ground = ("~^~" * (WIDTH // 3 + 1))[:WIDTH]
    blit(canvas, [ground], top=ground_y, left=0)

    if t < 0.24:
        u = t / 0.24
        if u < 0.50:
            v = u / 0.50
            h = (1.0 - v * v) * 9.0
        elif u < 0.78:
            v = (u - 0.50) / 0.28
            h = math.sin(v * math.pi) * 3.5
        else:
            v = (u - 0.78) / 0.22
            h = math.sin(v * math.pi) * 1.2
        top_y = 13 - int(round(h))
        blit(canvas, GIFT_CLOSED, top=top_y, left=cx - 9)
        if h < 0.6:
            blit(canvas, [r"* .   . *"], top=20, left=cx - 14)
            blit(canvas, [r"* .   . *"], top=20, left=cx + 6)
        caption = "A magical gift drops in!"
    elif t < 0.56:
        u = (t - 0.24) / 0.32
        freq = 18.0 + u * 34.0
        dx = int(round(math.sin(u * freq) * (1.0 + u * 2.8)))
        dy = -1 if (u > 0.55 and abs(math.cos(u * freq)) > 0.65) else 0
        blit(canvas, GIFT_CLOSED, top=13 + dy, left=cx - 9 + dx)
        if frame_idx % 2 == 0:
            blit(canvas, [r"((  !"], top=14 + dy, left=cx - 15 + dx)
            blit(canvas, [r"!  ))"], top=14 + dy, left=cx + 10 + dx)
        else:
            blit(canvas, [r"* (( "], top=16 + dy, left=cx - 15 + dx)
            blit(canvas, [r" )) *"], top=16 + dy, left=cx + 10 + dx)
        caption = "It is shaking wildly!"
    else:
        u = (t - 0.56) / 0.44
        for row in range(6, 15):
            spread = int((15 - row) * (0.4 + u * 0.9))
            put_ch(canvas, cx - spread, row, "\\")
            put_ch(canvas, cx + spread, row, "/")
            if (row + frame_idx) % 2 == 0:
                put_ch(canvas, cx, row, "|")

        blit(canvas, GIFT_OPEN_BASE, top=15, left=cx - 9)

        lid_x = cx - 6 + int(round(u * 18.0))
        lid_y = 13 - int(round(u * 20.0 - 15.0 * u * u))
        blit(canvas, LID_SPIN[(frame_idx // 2) % len(LID_SPIN)], top=lid_y, left=lid_x)

        bow_x = cx - 4 - int(round(u * 22.0))
        bow_y = 11 - int(round(math.sin(u * math.pi) * 6.0 + math.sin(u * 16.0)))
        blit(canvas, BOW_SPRITES[(frame_idx // 3) % len(BOW_SPRITES)], top=bow_y, left=bow_x)

        glyphs = ["*", "+", "o", "^", ".", "~"]
        for k in range(36):
            ang = -math.pi * 0.12 - (k / 35.0) * math.pi * 0.76
            spd = 13.0 + ((k * 13) % 19)
            px = cx + int(round(math.cos(ang) * spd * u * 1.65))
            py = 14 + int(round(math.sin(ang) * spd * u * 0.8 + 15.0 * u * u))
            put_ch(canvas, px, py, glyphs[(k + frame_idx) % len(glyphs)])

        caption = "POP! HERE COMES SANTA!"

    blit(canvas, [caption], top=22, left=(WIDTH - len(caption)) // 2)


def draw_village_parallax(canvas: List[List[str]], frame_idx: int) -> None:
    hill_scroll = frame_idx // 3
    for x in range(WIDTH):
        hx = (x + hill_scroll) % 40
        h = int(round(math.sin(hx / 40.0 * math.pi * 2.0) * 1.4 + 1.6))
        y = 19 - h
        if 0 <= y < HEIGHT and canvas[y][x] == " ":
            canvas[y][x] = "~"

    tile_w = 26
    scroll = frame_idx % tile_w
    smoke_chars = ["o", ".", "~"]
    for start in range(-tile_w, WIDTH + tile_w, tile_w):
        base_x = start - scroll
        blit(canvas, [r"  ^  ", r" / \ ", r"/___\\", r"  |  "], top=19, left=base_x + 1)
        win = "#" if ((frame_idx // 6 + start) % 2 == 0) else "+"
        house = [
            r"   ___   ",
            r"  /   \  ",
            f"  |{win} {win}|  ",
            r"  |___|  ",
        ]
        blit(canvas, house, top=19, left=base_x + 9)
        blit(canvas, [r" ^ ", r"/_\ ", r" | "], top=20, left=base_x + 20)

        for s in range(3):
            sx = base_x + 15 + ((frame_idx // 3 + s) % 4)
            sy = 18 - s - ((frame_idx // 4) % 2)
            put_ch(canvas, sx, sy, smoke_chars[(s + frame_idx // 3) % 3])

    ground = ("=" * WIDTH)
    blit(canvas, [ground], top=23, left=0)


def draw_santa_phase(canvas: List[List[str]], elapsed: float, p_gift_end: float, total_duration: float, frame_idx: int) -> None:
    t = max(0.0, min(1.0, (elapsed - p_gift_end) / max(0.001, total_duration - p_gift_end)))
    draw_village_parallax(canvas, frame_idx)

    sprite_w = 54
    start_x = -sprite_w
    end_x = WIDTH + 4
    sx = int(round(start_x + (end_x - start_x) * t))
    sy = 7 + int(round(math.sin(t * math.pi * 5.0) * 2.0))

    trail_glyphs = ["*", "+", ".", "~"]
    for k in range(24):
        tx = sx - 2 - k * 2
        ty = sy + 4 + int(round(math.sin(elapsed * 9.0 - k * 0.55) * 1.3 + (k % 3 - 1) * 0.5))
        put_ch(canvas, tx, ty, trail_glyphs[(k + frame_idx) % len(trail_glyphs)])

    stride = (frame_idx // 2) % 4
    wave = (frame_idx // 3) % 3
    scarf = SCARF_FRAMES[(frame_idx // 2) % 3]
    antler_bob = "Y" if (frame_idx // 2) % 2 == 0 else "v"
    nose = "@" if (frame_idx // 3) % 2 == 0 else "*"

    sleigh = [
        f"     {SANTA_WAVE[wave]}                {antler_bob}             {antler_bob}     ",
        f"  {scarf}__|_o_|__    ___   /\\    ___   /\\    ",
        f" /   SANTA    \\==/   \\=(  )==/   \\=(  ){nose}  ",
        r" \____________/  \___/       \___/        ",
        r"  `----------' " + REINDEER_LEGS[stride],
    ]
    blit(canvas, sleigh, top=sy, left=sx)

    if (frame_idx // 8) % 2 == 0:
        ho_y = sy - 1 - ((frame_idx // 4) % 2)
        blit(canvas, ["HO! HO! HO!"], top=ho_y, left=sx + 2)

    if t > 0.22:
        msg = "* * *  M E R R Y   C H R I S T M A S !  * * *"
        base_x = (WIDTH - len(msg)) // 2
        for i, ch in enumerate(msg):
            if ch != " ":
                wy = 15 + int(round(math.sin(i * 0.35 + elapsed * 9.0) * 0.9))
                put_ch(canvas, base_x + i, wy, ch)


def build_frame(elapsed: float, total_duration: float, onsets: List[float], frame_idx: int) -> str:
    canvas = blank_canvas()
    p_count_end = total_duration * 0.24
    p_gift_end = total_duration * 0.52

    draw_starfield_and_snow(canvas, elapsed, frame_idx, dense=(elapsed >= p_gift_end))

    if elapsed < p_count_end:
        draw_countdown_phase(canvas, elapsed, p_count_end)
    elif elapsed < p_gift_end:
        draw_gift_phase(canvas, elapsed, p_count_end, p_gift_end, frame_idx)
    else:
        draw_santa_phase(canvas, elapsed, p_gift_end, total_duration, frame_idx)

    draw_bells_and_notes(canvas, elapsed, onsets)
    return "\n".join("".join(row) for row in canvas)


def render_unicolor(frame_text: str, rgb: Tuple[int, int, int]) -> str:
    return f"{rgb_to_ansi(rgb)}{frame_text}{ANSI_RESET}"


def run_gui(
    initial_rgb: Tuple[int, int, int],
    sound: bool,
    bpm: float,
    fps: float,
    export_wav: Optional[str],
) -> int:
    try:
        import tkinter as tk
    except ImportError as exc:
        raise RuntimeError("tkinter is required for --gui mode (install python3-tk).") from exc

    tmp_wav: Optional[str] = None
    wav_path: Optional[str] = export_wav
    if wav_path is None:
        fd, tmp_wav = tempfile.mkstemp(prefix="jingle_bells_", suffix=".wav")
        os.close(fd)
        wav_path = tmp_wav

    onsets, total_duration = synthesize_jingle_bells_wav(wav_path, bpm=bpm)
    player = AudioPlayer(wav_path=wav_path, onsets=onsets, enabled=sound)

    root = tk.Tk()
    root.title("Christmas ASCII Animator (Python)")
    root.configure(bg="#0B1020")
    root.resizable(False, False)

    r_var = tk.IntVar(value=initial_rgb[0])
    g_var = tk.IntVar(value=initial_rgb[1])
    b_var = tk.IntVar(value=initial_rgb[2])
    sound_var = tk.BooleanVar(value=sound)

    ascii_label = tk.Label(
        root,
        text="",
        font=("Courier New", 11, "bold"),
        bg="#0B1020",
        fg=rgb_to_hex(initial_rgb),
        justify="left",
        padx=14,
        pady=10,
    )
    ascii_label.pack()

    controls = tk.Frame(root, bg="#111827", padx=12, pady=10)
    controls.pack(fill="x")

    info_row = tk.Frame(controls, bg="#111827")
    info_row.pack(fill="x", pady=(0, 8))

    swatch = tk.Label(info_row, text="      ", bg=rgb_to_hex(initial_rgb), relief="solid", bd=1)
    swatch.pack(side="left", padx=(0, 10))

    readout = tk.Label(
        info_row,
        text="",
        font=("Courier New", 10, "bold"),
        bg="#111827",
        fg="#E5E7EB",
    )
    readout.pack(side="left")

    state = {"start": time.monotonic(), "frames": 0}

    def current_rgb() -> Tuple[int, int, int]:
        r = max(0, min(255, int(r_var.get())))
        g = max(0, min(255, int(g_var.get())))
        b = max(0, min(255, int(b_var.get())))
        return (r, g, b)

    def apply_color(*_args: object) -> None:
        try:
            rgb = current_rgb()
        except tk.TclError:
            return
        hx = rgb_to_hex(rgb)
        ascii_label.configure(fg=hx)
        swatch.configure(bg=hx)
        readout.configure(text=f"RGB({rgb[0]:3d}, {rgb[1]:3d}, {rgb[2]:3d})  {hx}")

    def apply_preset(rgb: Tuple[int, int, int]) -> None:
        r_var.set(rgb[0])
        g_var.set(rgb[1])
        b_var.set(rgb[2])
        apply_color()

    def restart() -> None:
        state["start"] = time.monotonic()
        state["frames"] = 0
        player.stop()
        player.enabled = sound_var.get()
        player.start()

    def toggle_sound() -> None:
        player.enabled = sound_var.get()
        if not player.enabled:
            player.stop()

    tk.Button(
        info_row,
        text="Restart",
        command=restart,
        bg="#1F2937",
        fg="#F9FAFB",
        relief="flat",
        padx=10,
    ).pack(side="right", padx=(6, 0))

    tk.Checkbutton(
        info_row,
        text="Jingle Bells Audio",
        variable=sound_var,
        command=toggle_sound,
        bg="#111827",
        fg="#E5E7EB",
        selectcolor="#1F2937",
        activebackground="#111827",
        activeforeground="#E5E7EB",
    ).pack(side="right")

    sliders_frame = tk.Frame(controls, bg="#111827")
    sliders_frame.pack(fill="x", pady=(0, 8))

    for label_text, var, accent in (
        ("R", r_var, "#EF4444"),
        ("G", g_var, "#22C55E"),
        ("B", b_var, "#3B82F6"),
    ):
        row = tk.Frame(sliders_frame, bg="#111827")
        row.pack(fill="x", pady=2)
        tk.Label(
            row,
            text=label_text,
            width=2,
            font=("Courier New", 10, "bold"),
            bg="#111827",
            fg=accent,
        ).pack(side="left")
        tk.Scale(
            row,
            from_=0,
            to=255,
            orient="horizontal",
            variable=var,
            showvalue=False,
            length=520,
            bg="#111827",
            fg=accent,
            troughcolor="#1F2937",
            highlightthickness=0,
            command=apply_color,
        ).pack(side="left", fill="x", expand=True, padx=8)
        tk.Spinbox(
            row,
            from_=0,
            to=255,
            width=5,
            textvariable=var,
            bg="#1F2937",
            fg="#F9FAFB",
            insertbackground="#F9FAFB",
            command=apply_color,
        ).pack(side="right")

    r_var.trace_add("write", apply_color)
    g_var.trace_add("write", apply_color)
    b_var.trace_add("write", apply_color)

    presets_row = tk.Frame(controls, bg="#111827")
    presets_row.pack(fill="x")
    for name, rgb in COLOR_PRESETS.items():
        hx = rgb_to_hex(rgb)
        fg_btn = "#0B1020" if (rgb[0] * 0.299 + rgb[1] * 0.587 + rgb[2] * 0.114) > 150 else "#F9FAFB"
        tk.Button(
            presets_row,
            text=name.capitalize(),
            bg=hx,
            fg=fg_btn,
            relief="flat",
            padx=8,
            pady=3,
            command=lambda c=rgb: apply_preset(c),
        ).pack(side="left", expand=True, fill="x", padx=2)

    apply_color()
    player.start()
    interval_ms = max(16, int(1000.0 / fps))

    def tick() -> None:
        elapsed = time.monotonic() - state["start"]
        if elapsed > total_duration:
            state["start"] = time.monotonic()
            state["frames"] = 0
            elapsed = 0.0
            if player.enabled:
                player.stop()
                player.start()
        frame_text = build_frame(elapsed, total_duration, onsets, state["frames"])
        ascii_label.configure(text=frame_text)
        state["frames"] += 1
        root.after(interval_ms, tick)

    def on_close() -> None:
        player.stop()
        root.destroy()

    root.protocol("WM_DELETE_WINDOW", on_close)
    tick()
    try:
        root.mainloop()
    finally:
        player.stop()
        if tmp_wav and os.path.exists(tmp_wav):
            try:
                os.remove(tmp_wav)
            except OSError:
                pass

    return state["frames"]


def run_animation(
    color: str = "blue",
    r: Optional[int] = None,
    g: Optional[int] = None,
    b: Optional[int] = None,
    sound: bool = True,
    bpm: float = 185.0,
    fps: float = 24.0,
    fast: bool = False,
    export_wav: Optional[str] = None,
    gui: bool = False,
) -> int:
    rgb = parse_color_rgb(color, r_override=r, g_override=g, b_override=b)
    if gui:
        return run_gui(rgb, sound=sound, bpm=bpm, fps=fps, export_wav=export_wav)

    effective_bpm = bpm * 4.0 if fast else bpm
    if os.name == "nt":
        os.system("")

    tmp_wav: Optional[str] = None
    wav_path: Optional[str] = export_wav

    if wav_path is None and sound and not fast:
        fd, tmp_wav = tempfile.mkstemp(prefix="jingle_bells_", suffix=".wav")
        os.close(fd)
        wav_path = tmp_wav

    if wav_path:
        onsets, total_duration = synthesize_jingle_bells_wav(wav_path, bpm=effective_bpm)
    else:
        onsets, total_duration = compute_note_onsets(effective_bpm)

    player = AudioPlayer(wav_path=wav_path, onsets=onsets, enabled=sound and not fast)
    frame_interval = 1.0 / fps
    frames_rendered = 0
    is_tty = sys.stdout.isatty()

    try:
        if is_tty:
            sys.stdout.write(HIDE_CURSOR + CLEAR_SCREEN)
            sys.stdout.flush()

        player.start()
        start_time = time.monotonic()

        while True:
            elapsed = time.monotonic() - start_time
            if elapsed > total_duration:
                break

            frame_body = build_frame(elapsed, total_duration, onsets, frames_rendered)
            colored = render_unicolor(frame_body, rgb)

            if is_tty:
                sys.stdout.write(CURSOR_HOME + colored + "\n")
                sys.stdout.flush()
            elif frames_rendered == 0:
                sys.stdout.write(colored + "\n")
                sys.stdout.flush()

            frames_rendered += 1
            next_tick = start_time + frames_rendered * frame_interval
            sleep_for = next_tick - time.monotonic()
            if sleep_for > 0:
                time.sleep(sleep_for)
    except KeyboardInterrupt:
        pass
    finally:
        player.stop()
        if is_tty:
            sys.stdout.write(ANSI_RESET + SHOW_CURSOR + "\n")
            sys.stdout.flush()
        if tmp_wav and os.path.exists(tmp_wav):
            try:
                os.remove(tmp_wav)
            except OSError:
                pass

    return frames_rendered


def parse_args(argv: Optional[List[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Unicolor ASCII Christmas Animation with Full RGB Customization, Presets, GUI, and Jingle Bells Audio.",
    )
    parser.add_argument("--color", default="blue", help="Preset name, #RRGGBB hex, or R,G,B triplet. Default: blue.")
    parser.add_argument("--r", type=int, default=None, help="Custom red channel (0-255).")
    parser.add_argument("--g", type=int, default=None, help="Custom green channel (0-255).")
    parser.add_argument("--b", type=int, default=None, help="Custom blue channel (0-255).")
    parser.add_argument("--list-presets", action="store_true", help="Print built-in color presets and exit.")
    parser.add_argument("--gui", action="store_true", help="Launch minimal Tkinter GUI with live RGB sliders and presets.")
    parser.add_argument("--no-sound", action="store_true", help="Disable Jingle Bells audio playback.")
    parser.add_argument("--bpm", type=float, default=185.0, help="Tempo in BPM (default: 185).")
    parser.add_argument("--fps", type=float, default=24.0, help="Target FPS (default: 24).")
    parser.add_argument("--fast", action="store_true", help="Run 4x faster without audio.")
    parser.add_argument("--export-wav", metavar="PATH", help="Save synthesized Jingle Bells audio to a WAV file.")
    return parser.parse_args(argv)


def main(argv: Optional[List[str]] = None) -> int:
    args = parse_args(argv)
    if args.list_presets:
        for name, rgb in COLOR_PRESETS.items():
            print(f"{name:10s} RGB({rgb[0]:3d}, {rgb[1]:3d}, {rgb[2]:3d})  {rgb_to_hex(rgb)}")
        return 0
    try:
        run_animation(
            color=args.color,
            r=args.r,
            g=args.g,
            b=args.b,
            sound=not args.no_sound,
            bpm=args.bpm,
            fps=args.fps,
            fast=args.fast,
            export_wav=args.export_wav,
            gui=args.gui,
        )
    except (ValueError, RuntimeError) as err:
        sys.stderr.write(f"Error: {err}\n")
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
