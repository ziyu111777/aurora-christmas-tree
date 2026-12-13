# Starlit Sound. Concert suite in E-flat and F for choir, piano and orchestra
import numpy as np, scipy.signal as sg, scipy.io.wavfile as wav, pathlib as p, warnings
from functools import lru_cache

import argparse
import synth

parser = argparse.ArgumentParser(
    description="Render the 54-second score to a stereo WAV."
)
parser.add_argument(
    "--apple",
    action="store_true",
    help="Use the original instruments from local Mac installations.",
)
parser.add_argument("--output", default="star.wav")
args = parser.parse_args()
if args.apple:
    import piano
    from choir import sets
warnings.filterwarnings("ignore", category=wav.WavFileWarning)
sr = 48000
N = 54 * sr
pi = np.pi
tau = pi * 2
rng = np.random.default_rng(1021)
r = rng.uniform


def hz(n):
    return 440 * 2 ** ((n - 69) / 12)


def rms(x):
    return np.sqrt(np.mean(x * x))


def db(x):
    return 20 * np.log10(np.maximum(x, 1e-8))


def fade(t):
    x = np.clip(t, 0, 1)
    return x * x * (3 - 2 * x)


def time(L):
    return np.arange(round(L * sr)) / sr


def filt(x, F, kind="low", o=2):
    return sg.sosfilt(sg.butter(o, F, kind, fs=sr, output="sos"), x, axis=0)


def noise(t, l, h):
    w = filt(rng.normal(size=len(t)), [l, h], "band")
    return w / rms(w)


ch = {
    k: np.zeros((N, 2))
    for k in [
        "str",
        "harp",
        "sfx",
        "air",
        "foundation",
        "sing",
        "pno",
        "fl",
        "br",
        "fx",
        "sweet",
        "steam",
        "choir",
    ]
}


def add(k, start, x, pan=0):
    i = int(round(start * sr))
    a = max(i, 0)
    b = min(i + len(x), N)
    if a >= b:
        return
    if x.ndim == 1:
        x = x[:, None]
    mix = (np.array([np.sqrt(1 - pan), np.sqrt(1 + pan)])).T
    ch[k][a:b] += (x * mix)[a - i : b - i]


if args.apple:
    # The local string instrument plays a continuous arrangement.
    folder = p.Path(
        "/Library/Application Support/GarageBand/Instrument Library/Sampler/Sampler Files/String Ensemble"
    )
    notes = {
        29: "06m9",
        32: "09m9",
        40: "05n7",
        43: "08n7",
        45: "10n7",
        48: "13n7",
        51: "16n7",
        54: "19n7",
        57: "22n7",
        60: "25n7",
        63: "28n7",
        66: "31n7",
        70: "35n7",
        73: "19m2",
        79: "25m2",
        82: "28m2",
    }

    @lru_cache(None)
    def sample(n):
        fs, x = wav.read(str(next(folder.glob(notes[n] + "*wav"))))
        x = x * 1.0 / 2 ** (x.dtype.itemsize * 8 - 1)
        if x.ndim == 1:
            x = np.stack([x, x], -1)
        x = 0.68 * x + 0.32 * x[:, ::-1]
        return fs, x


def strings(n, start, L, gain, pan, attack=0.38, rel=0.42, solo=False):
    t = time(L + rel + attack * 0.48)
    if args.apple:
        root = min(notes, key=lambda a: abs(n - a))
        fs, s = sample(root)
        pos = t * fs * 2 ** ((n - root + r(-0.02, 0.035)) / 12)
        pos += min(max(0, len(s) - pos[-1] - 1), fs * r(0.09, 0.85))
        x = np.stack([np.interp(pos, np.arange(len(s)), col) for col in s.T], 1)
    else:
        x = synth.strings(t, hz(n))
    x = filt(x, [55, 4250 if n > 55 else 2500], "band")
    x = x / rms(x)
    env = fade(t / attack) * fade((t[-1] - t) / rel)
    env *= np.interp(
        t / t[-1],
        [0, 0.3, 0.58, 0.85, 1],
        [0.70, 1, 0.92, 0.75, 0.45] if solo else [0.64, 0.79, 1, 0.92, 0.75],
    )
    add("sing" if solo else "str", start - attack * 0.48, x * env[:, None] * gain, pan)


def velvet(n, start, L, gain):
    t = time(L + 0.5)
    f = hz(n)
    x = (
        np.sin(tau * f * t)
        + 0.18 * np.sin(2 * tau * f * t + 0.11)
        + 0.07 * np.sin(3 * tau * f * t + 0.92)
    )
    x *= fade(t / 0.16) * fade((t[-1] - t) / 0.55) * (0.68 + 0.4 * np.exp(-t / 0.6))
    add("foundation", start - 0.06, x * gain)


def harp(n, start, gain, pan=0, dur=1):
    if n > 77:
        gain *= 0.37
    # split wire courses, soundboard and felt contact
    f = hz(n)
    T = dur * np.clip((290 / f) ** 0.3, 0.48, 1.5)
    t = time(min(4, T * 3.2))
    x = 0
    for h, amp in enumerate([1, 0.47, 0.29, 0.165, 0.066, 0.077, 0.045, 0.015], 1):
        w = tau * f * h * (1 + 0.000067 * h * h)
        x += (
            amp
            * np.exp(-t * (1.65 + 0.49 * (h - 1)) / T)
            * (np.sin(t * w + 0.5) + 0.62 * np.sin(t * w * 1.0016 + 0.35))
            / 1.62
        )
    x += 0.034 * noise(t, 350, 2400) * np.exp(-t / 0.014)
    env = fade(t / 0.005) * fade((t[-1] - t) / 0.10)
    add("harp", start, x * env * gain, pan)


# 6/8. Harmonic descent and evolving orchestral texture returning at the cadence.
def hall(sig, duration, pre, spread):
    t = time(duration)

    def ir():
        v = 0
        for lo, hi, tail, amp in [
            (120, 770, 0.89, 0.82),
            (770, 3200, 0.79, 0.50),
            (3200, 10750, 0.52, 0.19),
        ]:
            n = noise(t, lo, hi)
            q = n * np.exp(-6.91 * t / (duration * tail)) * fade((t - pre) / 0.105)
            v = v + amp * q / np.linalg.norm(q)
        for j in range(18):
            i = round((pre + r(0.002, 0.094)) * sr)
            v[i] += rng.choice([-1, 1]) * 0.104
        return v

    wet = []
    for c in range(2):
        inp = sig[:, c] * (1 - spread) + sig[:, 1 - c] * spread
        wet.append(sg.fftconvolve(inp, ir())[:N])
    wet = filt(np.stack(wet, 1), [165, 8300], "band")
    return wet / rms(wet) * rms(sig)


def grand(n, start, gain, L=1.0, pan=0, bright=0.5):
    if args.apple:
        root = min(piano.zones, key=lambda a: abs(n - a))
        bins = piano.zones[root]
        idx = 0 if bright > 0.75 else min(len(bins) - 1, 3 if bright > 0.37 else 6)
        startf, endf = bins[idx]
        fs = 44100
        t = time(min(L + 0.63, (endf - startf) / fs * 0.91))
        pos = t * fs * 2 ** ((n - root - 0.063) / 12)
        x = piano.wave[startf:endf].astype(float) / 32768
        x = np.stack([np.interp(pos, np.arange(len(x)), col) for col in x.T], 1)
    else:
        t = time(L + 0.63)
        x = synth.piano(t, hz(n), bright)
    x = filt(x, [34, 1200 + 1650 * bright + 14 * (n - 45)], "band")
    x /= rms(x[: int(sr * 0.35)]) + 0.00001
    x = 0.77 * x + 0.23 * x[:, ::-1]
    env = fade(t / 0.0018) * fade((t[-1] - t) / min(0.59, t[-1] * 0.68))
    if n >= 70:
        env *= np.exp(-t * 0.38)
    add("pno", start, x * env[:, None] * gain, pan)


if args.apple:
    winds = {
        "fl": folder.parent / "Flute Solo/Flute_LV_na_sus_mf",
        "br": folder.parent / "French Horns/French Horns_nA_sus_mf",
    }

    def midiname(f):
        name = f.stem.split("_")[-1]
        oct = int(name[-1])
        return (oct + 1) * 12 + [
            "C",
            "C#",
            "D",
            "D#",
            "E",
            "F",
            "F#",
            "G",
            "G#",
            "A",
            "A#",
            "B",
        ].index(name[:-1])

    wfiles = {
        ins: {midiname(f): f for f in d.glob("*.wav")} for ins, d in winds.items()
    }

    @lru_cache(None)
    def wsample(ins, root):
        fs, x = wav.read(wfiles[ins][root])
        x = x * 1.0 / 2 ** (x.dtype.itemsize * 8 - 1)
        if x.ndim == 1:
            x = np.stack([x, x], -1)
        return fs, x


def wind(ins, n, start, L, gain, pan, att=0.15, rel=0.22):
    if args.apple:
        root = min(wfiles[ins], key=lambda a: abs(n - a))
        fs, x = wsample(ins, root)
        t = time(L + rel + att * 0.37)
        pos = t * fs * 2 ** ((n - root + r(-0.022, 0.015)) / 12) + fs * r(0.135, 0.427)
        y = np.stack([np.interp(pos, np.arange(len(x)), col) for col in x.T], 1)
    else:
        t = time(L + rel + att * 0.37)
        y = synth.winds(t, hz(n), ins)
    y = 0.74 * y + 0.26 * y[:, ::-1]
    y = filt(y, [110, 4350 if ins == "fl" else 2250], "band")
    y /= rms(y)
    env = (
        fade(t / att)
        * fade((t[-1] - t) / rel)
        * np.interp(t / t[-1], [0, 0.39, 0.72, 1], [0.68, 1, 0.87, 0.55])
    )
    add(ins, start - att * 0.37, y * env[:, None] * gain, pan)


def orchestrate(s, L, voicing, g=1.0, br=0, att=0.38, rel=0.46):
    for j, n in enumerate(voicing):
        strings(
            n,
            s + r(-0.027, 0.027),
            L,
            g * [0.046, 0.035, 0.031, 0.028, 0.022, 0.019][j],
            [0.10, 0.30, -0.41, -0.24, 0.37, 0.24][j],
            att,
            rel,
        )
    velvet(voicing[0], s, L, 0.074 * g)
    if br:
        for n, amp, pn in zip(br, [0.024, 0.017, 0.016], [0.32, 0.06, -0.42]):
            wind("br", n, s, L, g * amp, pn, att, 0.34)


def roll(s, L, H, g, mode="up", bright=0.42):
    k = len(H)
    parts = np.arange(k) / k
    if mode == "roll":
        parts = np.arange(k) * (0.039 / L)
    if mode == "wide":
        parts = np.arange(k) * (0.128 / L)
    for j, n in enumerate(H):
        st = s + L * parts[j] + r(-0.006, 0.006)
        amp = [0.068, 0.041, 0.035, 0.046, 0.036, 0.034, 0.038, 0.031, 0.026, 0.026][
            j
        ] * g
        grand(n, st, amp, min(L * 1.2, L - L * parts[j] + 0.34), r(-0.13, 0.09), bright)
        if j and j % 2 == 0:
            harp(n, st + 0.018, 0.038 * g, 0.18, 0.86)


def piano_song(lines, pan=-0.04, dbl=0.48, flut=0, string=0):
    for row in lines:
        s, n, d, a = row
        grand(n, s, a * 0.076, d, pan, 0.59 if a >= 1 else 0.38)
        if flut:
            wind("fl", n, s, d - 0.04, a * 0.034 * flut, 0.19, 0.115, 0.124)
        if string:
            strings(n, s, d - 0.025, 0.037 * string * a, -0.30, 0.16, 0.16, True)


def flourish(s, L, ns, g, pa, pb):
    for j, n in enumerate(ns):
        p0 = j / len(ns)
        pn = pa + (pb - pa) * p0
        t = s + L * p0 + r(-0.003, 0.003)
        harp(n, t, g * (1 - 0.31 * p0), pn, 0.54)


def gust(s, L, g, p1, p2, peak=0.5, depth=0.61):
    t = time(L)
    u = t / L
    env = fade(u / peak) * fade((1 - u) / (1 - peak))
    x = (
        depth * noise(t, 95, 340)
        + 0.53 * noise(t, 340, 1180)
        + 0.29 * noise(t, 1280, 4900)
        + 0.17 * noise(t, 6800, 14900)
    )
    pan = p1 + (p2 - p1) * fade(u)
    add("air", s, env * x * g, pan)


def boom(s, n, g, L=1):
    # Tuned low drums and distant rolling tail
    t = time(2.87 * L)
    w = tau * hz(n)
    q = w * (t + 0.021 * (1 - np.exp(-t / 0.027)) + 0.0018 * (1 - np.exp(-t / 0.0019)))
    x = np.sin(q) + 0.26 * np.sin(q * 1.489) + 0.21 * np.sin(q * 2.1) * np.exp(-t / 0.2)
    x *= np.exp(-t / (0.36 * L))
    x += 0.27 * noise(t, 48, 124) * np.exp(-t / (0.29 * L)) + 0.12 * noise(
        t, 105, 520
    ) * np.exp(-t / 0.048)
    add("fx", s, x * g * fade(t / 0.007) * fade((t[-1] - t) / 0.31))


def voices(s, L, voicing, g, att=0.54, rel=0.42):
    # Four rather different desks. The sampled vowels open from 'oo' to 'ah' as the room fills.
    for j, n in enumerate(voicing):
        xlen = L + rel + 0.46 * att
        t = time(xlen)
        u = t / xlen
        for z in range(5):
            ah = z < 3
            root, vow, tune = (
                (68, "Choir Aahs", 68.082) if ah else (70, "Voice Oohs", 69.529)
            )
            sweeps = 0.044 * np.sin(t * r(19, 33) + r(-2, 2)) + 0.035 * np.sin(
                t * r(4, 8)
            )
            sweeps -= r(0.08, 0.24) * np.exp(-t / 0.097)
            delta = r(-0.075, 0.07)
            speed = 2 ** ((n - tune + sweeps + delta) / 12)
            if args.apple:
                x, fs, _, lo, ln = sets[vow][root]
                k = lo + np.mod(np.cumsum(speed * fs / sr) + r(0, ln), ln)
                idx = k.astype(int)
                y = x[idx] + (k - idx) * (x[(idx + 1 - lo) % ln + lo] - x[idx])
            else:
                y = synth.vowel(speed, tune, ah, sr)
            y = filt(y, [107, 2550 if ah else 1650], "band")
            y /= rms(y)
            amp = 0.46 if ah else 0.36
            pan = np.clip(
                [-0.20, 0.14, 0.38, -0.36][j % 4] + r(-0.51, 0.51), -0.87, 0.87
            )
            env = fade(t / (att * r(0.79, 1.12))) * fade(
                (xlen - t) / (rel * r(0.90, 1.16))
            )
            env *= (
                0.86
                + 0.11 * np.sin(t * r(1.15, 2.5) + r(0.21, 1.9))
                + 0.06 * np.sin(t * 8.4)
            )
            if ah:
                env *= 0.56 + 0.44 * fade(u / 0.56)
            add("choir", s + r(-0.043, 0.043) - 0.46 * att, g * amp * y * env, pan)


# O Tannenbaum, first appearance: a quiet eight-foot piano; returning choir;
# final answer in F. The last note connects directly to each following downbeat.
def refrain(s, Q, key, version):
    melody = [
        (-1, -5, 0.96, 0.82),
        (0, 0, 1.41, 1.06),
        (1.5, 0, 0.42, 0.68),
        (2, 0, 0.91, 0.82),
        (3, 2, 0.93, 0.96),
        (4, 4, 1.42, 1.06),
        (5.5, 4, 0.43, 0.64),
        (6, 4, 0.90, 0.80),
        (7, 4, 0.45, 0.89),
        (7.5, 2, 0.46, 0.76),
        (8, 4, 0.92, 0.90),
        (9, 5, 0.91, 1.02),
        (10, -1, 0.93, 0.88),
        (11, 2, 0.94, 0.98),
        (12, 0, 1.36, 1.12),
    ]
    for k, semi, d, acc in melody:
        n = key + semi
        L = Q * d
        at = s + k * Q
        g = acc * (1 if k < 12 or version == 0 else 0.66 if version == 1 else 0.29)
        if version == 0:
            grand(n, at, 0.087 * g, L, -0.09, 0.53)
            if k in (0, 4, 9, 12):
                wind("fl", n, at + 0.011, L, 0.019 * g, 0.19, 0.11, 0.12)
            if k >= 3:
                strings(n - 12, at, L, 0.024 * g, -0.29, 0.13, 0.14, True)
        elif version == 1:
            g *= 1.08 if k < 5.5 or k > 9 else 1.23
            grand(n - 12, at, 0.056 * g, L, -0.05, 0.50)
            grand(n, at, 0.036 * g, L, -0.11, 0.45)
            strings(n, at + 0.004, L, 0.047 * g, -0.29, 0.179, 0.17, True)
            wind("br", n - 12, at, L, 0.027 * g, 0.24, 0.165, 0.16)
            wind("fl", n, at + 0.017, L, 0.019 * g, 0.16, 0.12, 0.105)
        else:
            g *= 1.12 if 5.5 <= k <= 9 else 1.03
            grand(n, at, 0.048 * g, L, -0.07, 0.55)
            strings(n, at, L, 0.047 * g, -0.31, 0.153, 0.16, True)
            strings(n - 12, at + 0.012, L, 0.030 * g, 0.30, 0.161, 0.166, True)
            wind("br", n - 12, at - 0.002, L, 0.028 * g, 0.15, 0.14, 0.13)
            if k >= 3:
                wind("fl", n, at + 0.009, L, 0.017 * g, 0.20, 0.146, 0.155)


# The apex already glows in frame one. A short reverse breath illuminates the first ray.
orchestrate(-0.11, 0.705, [36, 48, 55, 62, 63], 0.71, [48, 55], 0.43, 0.27)
roll(0.009, 0.61, [48, 55, 63, 70], 0.88, "roll", 0.52)
gust(-0.214, 1.52, 0.035, -0.56, 0.55, 0.523, 0.57)
gust(-0.059, 1.45, 0.024, 0.62, -0.61, 0.45, 0.50)
flourish(0.033, 0.543, [48, 55, 60, 63, 67, 70, 74], 0.063, -0.40, 0.41)
boom(0.60, 32, 0.256, 1.12)
orchestrate(0.60, 0.77, [32, 44, 51, 60, 63, 67], 0.91, [51, 60, 63], 0.245, 0.33)
orchestrate(1.37, 0.98, [34, 46, 53, 58, 62, 65], 0.76, [53, 58], 0.25, 0.24)
voices(0.581, 0.826, [56, 60, 63, 67], 0.017, 0.35, 0.43)
voices(1.39, 0.93, [53, 58, 62], 0.012, 0.43, 0.38)
roll(0.611, 0.74, [32, 44, 51, 60, 63, 67], 1.01, "roll", 0.68)
roll(1.37, 0.88, [46, 53, 58, 62], 0.79, "roll", 0.41)
grand(75, 0.60, 0.068, 0.74, -0.06, 0.38)
grand(74, 1.37, 0.051, 0.34, 0.08, 0.32)
flourish(0.88, 0.93, [79, 75, 72, 67, 65, 62, 58, 53, 46], 0.061, 0.35, -0.25)
gust(1.27, 0.94, 0.021, -0.49, 0.21, 0.46, 0.54)
boom(1.801, 34, 0.130, 0.77)
refrain(2.36, 0.5, 75, 0)
for j, (s, L, V, H, g) in enumerate(
    [
        (2.36, 1.5, [39, 46, 55, 58, 63], [39, 46, 51, 55, 58, 63], 0.61),
        (3.86, 1.5, [43, 51, 55, 58, 63], [43, 51, 55, 58, 63, 67], 0.65),
        (5.36, 1.5, [36, 43, 51, 58, 63, 67], [36, 48, 55, 58, 63, 67], 0.72),
        (6.86, 0.5, [41, 48, 56, 60, 63], [41, 48, 56], 0.74),
        (7.36, 1.0, [34, 46, 53, 56, 62], [46, 53, 58, 62], 0.82),
    ]
):
    orchestrate(s, L, V, g, 0, 0.31, 0.28)
    roll(s, L, H, g * 1.03, bright=0.32)
    for k, n in enumerate(H):
        st = s + (k + 0.5) * L / len(H)
        harp(n + 12, st, g * 0.049, 0.59 * np.sin(st * 4.8), 0.72)
    if j < 3:
        gust(s, 0.82, 0.013, -0.60, 0.47, 0.43, 0.32)
        gust(s + 0.75, 0.81, 0.014, 0.55, -0.52, 0.46, 0.35)
        grand(V[1], s + 1, 0.026, 0.47, 0.18, 0.30)
for s, n, d, g in [
    (2.39, 67, 0.74, 0.63),
    (3.11, 65, 0.23, 0.48),
    (3.36, 63, 0.41, 0.55),
    (3.86, 58, 0.47, 0.67),
    (4.36, 63, 0.69, 0.64),
    (5.36, 63, 0.91, 0.75),
    (6.35, 60, 0.46, 0.64),
    (6.86, 63, 0.47, 0.69),
    (7.36, 58, 0.94, 0.73),
]:
    wind("br", n, s, d, 0.022 * g, 0.11, 0.13, 0.16)
flourish(7.53, 0.79, [46, 53, 58, 62, 65, 68, 70, 74, 77], 0.054, -0.49, 0.38)
gust(7.52, 1.43, 0.022, 0.04, -0.12, 0.56, 0.45)
boom(8.36, 39, 0.203, 1.03)
orchestrate(8.36, 0.84, [39, 46, 55, 58, 63, 67], 0.88, [55, 63], 0.237, 0.43)
roll(8.365, 0.84, [39, 51, 58, 63, 67], 0.91, "roll", 0.64)
voices(8.36, 0.80, [55, 58, 63, 67], 0.019, 0.34, 0.41)
# Twin spiral: first the accompaniment in contrary motion, then a violin cantilena.
for j, (s, V, H, br, g) in enumerate(
    [
        (9.2, [39, 46, 55, 58, 63, 70], [39, 46, 51, 55, 58, 63], [55], 0.76),
        (10.75, [38, 50, 55, 58, 62, 65], [38, 50, 55, 58, 62, 65], [55, 58], 0.82),
        (12.3, [36, 43, 51, 58, 63, 67], [36, 48, 55, 58, 63, 67], [51, 60], 0.95),
        (13.85, [32, 44, 51, 60, 63], [44, 51, 56], [56, 60], 0.91),
        (14.625, [34, 46, 53, 56, 62], [46, 53, 58], [53, 62], 1.04),
    ]
):
    L = 1.55 if j < 3 else 0.775
    orchestrate(s, L, V, g, br, 0.35 if j < 3 else 0.25, 0.34)
    roll(s, L, H, g, bright=0.55)
    for z, n in enumerate(H):
        st = s + L * (z + 0.5) / len(H)
        harp(n + 12, st, 0.062 * g, 0.48 * np.sin(st * 4), 0.69)
        harp(
            H[-z - 1] + (12 if j < 3 else 0),
            st - 0.08,
            0.042 * g,
            -0.53 * np.sin(st * 4),
            0.49,
        )
    grand(V[0] + 12, s, 0.049 * g, 0.88, -0.08, 0.54)
    if j < 3:
        grand(V[1], s + 0.775, 0.055 * g, 0.59, 0.08, 0.53)
for j in range(8):
    s = 9.2 + j * 0.775
    gust(
        s - 0.16,
        0.89,
        0.013 + j * 0.0009,
        (-1) ** j * 0.57,
        (-1) ** (j + 1) * 0.51,
        0.43,
        0.52,
    )
    if j % 2 == 0:
        boom(s, [39, 38, 36, 32][j // 2], 0.112, 0.75)
piano_song(
    [
        (9.20, 67, 0.46, 0.97),
        (9.716, 70, 0.248, 0.77),
        (9.975, 75, 0.75, 1.05),
        (10.75, 74, 0.45, 0.9),
        (11.266, 72, 0.25, 0.70),
        (11.525, 70, 0.75, 0.88),
        (12.3, 67, 0.48, 0.97),
        (12.816, 70, 0.25, 0.74),
        (13.075, 75, 0.5, 0.94),
        (13.59, 79, 0.255, 0.78),
        (13.85, 80, 0.48, 0.91),
        (14.366, 79, 0.255, 0.69),
        (14.625, 77, 0.46, 0.88),
        (15.141, 74, 0.25, 0.71),
    ],
    -0.05,
    0.26,
    0,
    1.26,
)
gust(14.21, 1.82, 0.033, 0.19, -0.06, 0.58, 0.44)
flourish(14.67, 0.705, [46, 53, 56, 58, 62, 65, 68, 70, 74, 77, 80], 0.068, -0.46, 0.46)
boom(15.399, 39, 0.253, 1.02)
orchestrate(15.4, 1.55, [39, 46, 55, 58, 63, 67], 0.96, [55, 63, 70], 0.24, 0.42)
orchestrate(16.95, 1.52, [38, 46, 53, 58, 62, 65], 0.76, [53, 58], 0.39, 0.34)
roll(15.4, 1.55, [39, 51, 58, 63, 67, 70], 1.09, "roll", 0.69)
roll(16.95, 1.55, [38, 50, 53, 58, 62, 65], 0.80)
piano_song(
    [
        (15.40, 75, 1.03, 1.01),
        (16.432, 70, 0.476, 0.70),
        (16.95, 65, 0.50, 0.81),
        (17.466, 70, 0.49, 0.67),
        (17.983, 74, 0.33, 0.66),
    ],
    -0.09,
    0.12,
    0.68,
    0.81,
)
# Wings unfold: a suspended, ascending string harmony, dimming before the final chord
for s, L, V, br, g in [
    (18.50, 1.36, [32, 44, 51, 60, 63, 67], [51, 60, 63], 0.93),
    (19.86, 1.36, [29, 41, 48, 56, 63, 67], [53, 60, 68], 1.08),
    (21.22, 0.63, [34, 46, 56, 60, 63, 68], [53, 60, 63], 0.98),
    (21.85, 0.42, [34, 46, 53, 56, 62], [53, 58, 62], 0.84),
]:
    orchestrate(s, L, V, g, br, 0.53 if L > 1 else 0.24, 0.42 if L > 1 else 0.21)
    grand(V[1], s, 0.066 * g, L * 0.85, 0.15, 0.41)
    for i, n in enumerate(V[2:]):
        harp(n, s + i * 0.071, 0.056 * g, -0.18, 0.91)
for s, n, d, a in [
    (18.50, 75, 1.32, 0.91),
    (19.86, 79, 0.66, 0.96),
    (20.54, 80, 0.64, 0.91),
    (21.22, 75, 0.61, 1),
    (21.85, 74, 0.42, 0.78),
]:
    strings(n, s, d, 0.044 * a, -0.29, 0.31, 0.23, True)
    strings(n - 12, s, d, 0.032 * a, 0.07, 0.32, 0.22, True)
    wind("fl", n, s, d, 0.018 * a, 0.17, 0.31, 0.22)
for s, n, d, a in [
    (18.5, 67, 0.65, 0.78),
    (19.18, 70, 0.60, 0.71),
    (19.86, 72, 1.27, 0.85),
    (21.22, 68, 0.61, 0.69),
    (21.85, 65, 0.40, 0.61),
]:
    grand(n, s, a * 0.058, d, 0.17, 0.23)
wind("br", 60, 18.50, 2.68, 0.022, -0.16, 0.64, 0.43)
gust(18.06, 1.69, 0.038, -0.05, 0.98, 0.37, 0.74)
gust(18.05, 1.71, 0.038, 0.08, -0.98, 0.36, 0.78)
for pn in [-1, 1]:
    for j in range(8):
        s = 18.52 + 0.067 * j + r(-0.01, 0.01)
        gust(s, 0.26, 0.0098, 0.071 * pn * j, 0.88 * pn, 0.28, 0.42)
flourish(18.50, 0.87, [48, 51, 56, 58, 60, 63, 67, 70, 72, 75, 79], 0.048, 0, 0.86)
flourish(18.61, 0.92, [44, 51, 55, 60, 63, 67, 70, 72, 75, 79, 82], 0.045, 0, -0.86)
for pn in [-1, 1]:
    gust(20.31, 1.98, 0.031, 0.96 * pn, 0.04 * pn, 0.74, 0.54)
    gust(21.49, 0.82, 0.023, 0.92 * pn, 0.12 * pn, 0.62, 0.38)
# The star falls. A descending memory of the two ascending harp flourishes.
flourish(
    21.564,
    0.905,
    [82, 80, 77, 74, 70, 68, 65, 62, 58, 56, 53, 50, 46],
    0.052,
    -0.34,
    0.2,
)
gust(21.94, 0.83, 0.031, -0.06, 0.05, 0.69, 0.56)
boom(22.600, 36, 0.318, 1.28)
grand(36, 22.60, 0.080, 1.33, 0.02, 0.75)
grand(43, 22.603, 0.048, 0.83, 0.02, 0.56)
grand(55, 22.614, 0.035, 1.30, 0.08, 0.41)


# The golden storm is an orchestral lift, with a rocking piano under unison violins.
def canopy(s, g):
    Q = (30.20 - s) / 13
    refrain(s + Q, Q, 75, 1)
    bars = [
        (
            0,
            1,
            [36, 43, 51, 58, 63],
            [48, 55, 58, 63],
            [55, 63, 67],
            [55, 58, 63, 67],
            1.02,
        ),
        (
            1,
            3,
            [32, 44, 51, 60, 63, 67],
            [44, 51, 56, 60, 63, 67],
            [51, 60],
            [56, 60, 63, 67],
            1.01,
        ),
        (
            4,
            3,
            [31, 43, 51, 58, 63],
            [43, 51, 55, 58, 63, 67],
            [51, 58, 63],
            [55, 58, 63, 67],
            0.88,
        ),
        (
            7,
            3,
            [36, 48, 55, 58, 63],
            [48, 55, 58, 63, 67, 72],
            [48, 55, 63],
            [55, 63, 67],
            0.83,
        ),
        (10, 1, [41, 48, 56, 60, 63], [41, 48, 56], [48, 60], [56, 60, 63], 0.82),
        (
            11,
            2,
            [34, 46, 53, 56, 62],
            [46, 53, 56, 62],
            [53, 62],
            [53, 56, 62, 65],
            0.80,
        ),
    ]
    for j, (k, d, V, H, T, C, amp) in enumerate(bars):
        at = s + k * Q
        L = Q * d
        orchestrate(at, L, V, g * amp, T, 0.21 if d == 1 else 0.38, 0.34)
        voices(at, L, C, 0.021 * amp, 0.30 if d == 1 else 0.47, 0.43)
        roll(at, L, H, 0.81 * g * amp, "roll" if j == 0 else "up", 0.42)
        for u, n in enumerate(H):
            harp(
                n + 12,
                at + (u + 0.5) * L / len(H),
                0.055 * amp,
                0.38 * np.sin(at + u),
                0.66,
            )
        if d > 1:
            grand(V[1], at + Q, 0.038, 0.53, 0.12, 0.26)
            grand(V[2], at + Q * 1.5, 0.031, 0.45, -0.17, 0.29)
            boom(at, V[0], 0.093 * amp, 0.79)


canopy(22.60, 0.92)
gust(22.57, 1.59, 0.048, 0, -0.71, 0.135, 0.62)
gust(22.64, 1.61, 0.043, 0.13, 0.79, 0.15, 0.63)
flourish(22.62, 0.58, [48, 55, 60, 63, 67, 70, 75], 0.063, -0.54, 0.45)
flourish(23.39, 1.12, [44, 51, 56, 60, 63, 67, 70, 72, 75], 0.053, 0.41, -0.44)
for a in range(9):
    t0 = 26.20 + a * 0.419
    pn = (-1) ** a * (0.16 + 0.068 * a)
    gust(t0, 0.61, 0.006, pn * 0.45, pn, 0.51, 0.19)
for k, n in enumerate([55, 58, 63, 67, 60, 63, 67, 72, 63, 60, 56, 58, 62, 65]):
    harp(n, 25.95 + 0.292 * k, 0.061, (-1) ** k * (0.23 + 0.029 * k), 0.69)
# The train's wheelbase is the metre of the new phrase.
if args.apple:
    wfiles["sweet"] = {
        midiname(f): f
        for f in (folder.parent / "Clarinet Solo/Clarinet-L_pA_sus_mf").glob("*.wav")
    }


def chuff(s, g, pn, accent):
    t = time(0.33)
    x = (
        noise(t, 117, 590) * 0.34
        + noise(t, 560, 1840) * 0.66
        + noise(t, 1800, 4620) * 0.32
    )
    x *= fade(t / 0.021) * np.exp(-t / 0.079) * fade((t[-1] - t) / 0.08)
    add("steam", s, x * g * (1.0 if accent else 0.60), pn)
    for a in [0, 0.079]:
        t = time(0.17)
        y = (
            0.72 * noise(t, 72, 274)
            + 0.39 * noise(t, 310, 1680)
            + 0.15 * noise(t, 1220, 3840)
        )
        y += 0.36 * np.sin(tau * t * 292) + 0.13 * np.sin(tau * t * 1312)
        y *= fade(t / 0.003) * np.exp(-t / 0.026) * fade((t[-1] - t) / 0.05)
        add("steam", s + a, y * g * (0.91 if a else 1.33), pn)


def steam_whistle(s, L, g, pn, tones):
    t = time(L)
    x = 0
    for n, w in zip(tones, [1, 0.61, 0.37]):
        pitch = (
            n
            - 0.85 * np.exp(-t / 0.047)
            - 0.74 * fade((t / L - 0.78) / 0.22)
            + 0.025 * noise(t, 4, 25)
            + 0.035 * np.sin(22 * t)
            + r(-0.03, 0.03)
        )
        q = tau * np.cumsum(hz(pitch)) / sr
        x += (
            w
            * (np.sin(q) + 0.19 * np.sin(2 * q + 0.18) + 0.073 * np.sin(3 * q + 0.07))
            * (1 + 0.079 * noise(t, 6, 24))
        )
    x += 0.23 * noise(t, 410, 1460) + 0.095 * noise(t, 1900, 8000)
    x *= fade(t / 0.091) * fade((L - t) / 0.18) * (0.90 + 0.09 * np.sin(5.4 * t))
    add("steam", s, x * g, pn)
    add("steam", s + 0.188, x * g * 0.23, -pn * 0.61)
    add("steam", s + 0.381, x * g * 0.12, pn * 0.21)


steam_whistle(30.408, 0.96, 0.030, -0.64, [63, 67, 70])
steam_whistle(31.534, 0.424, 0.032, -0.37, [63, 67, 70])
for j in range(22):
    s = 29.891 + j * 1.84 / 6
    u = (s - 29.78) / 6.70
    pn = np.clip(1.65 * u - 0.84, -0.86, 0.86)
    gain = 0.029 * fade(u / 0.32) * fade((1 - u) / 0.34)
    chuff(s, gain, pn, j % 3 == 1)
t = time(6.4)
rattle = (
    noise(t, 53, 190) * 0.76 + noise(t, 370, 1570) * 0.33 + noise(t, 2300, 5970) * 0.15
)
add(
    "steam",
    29.86,
    0.013 * rattle * fade(t / 1.69) * fade((6.4 - t) / 1.83),
    -0.79 + 1.58 * fade(t / 6.4),
)
# Clarinet echoes the piano in playful 6/8, horn takes over as the sleigh draws near.
for j, (V, H) in enumerate(
    [
        ([39, 46, 55, 58, 63], [39, 51, 55, 58, 63, 67]),
        ([41, 48, 56, 60, 63], [41, 53, 56, 60, 63, 68]),
        ([43, 50, 58, 62, 65], [43, 50, 55, 58, 62, 65]),
        ([32, 44, 51, 60, 63, 67], [44, 51, 56, 60, 63, 67]),
    ]
):
    s = 30.20 + 1.84 * j
    orchestrate(s, 1.84, V, 0.61 + j * 0.072, 0 if j < 2 else [V[2], V[3]], 0.39, 0.37)
    roll(s, 1.84, H, 0.72 + j * 0.052, bright=0.39)
    for k, n in enumerate(H):
        st = s + k * 1.84 / 6
        harp(n, st, 0.075 if k % 3 == 0 else 0.053, 0.24, 0.36)
        if k % 3:
            grand(H[2], st, 0.025, 0.149, -0.16, 0.26)
            harp(H[3], st + 0.015, 0.054, 0.15, 0.39)
        if k % 3 == 0:
            strings(H[1], st, 0.14, 0.032, 0.29, 0.087, 0.12)
            grand(H[0], st, 0.041, 0.35, -0.03, 0.34)
        if j > 1:
            harp(n + 12, st + 0.153, 0.042, -0.27, 0.37)
for j, (seq, acc) in enumerate(
    [
        ([(0, 63, 1.8), (2, 67, 0.78), (3, 70, 1.7), (5, 67, 0.93)], 0.84),
        ([(0, 65, 1.73), (2, 68, 0.82), (3, 72, 1.94), (5, 70, 0.91)], 0.89),
        ([(0, 67, 1.8), (2, 70, 0.80), (3, 74, 1.75), (5, 70, 0.91)], 0.96),
        ([(0, 72, 1.80), (2, 75, 0.86), (3, 79, 1.76), (5, 75, 0.86)], 1.02),
    ]
):
    for k, n, d in seq:
        s = 30.20 + j * 1.84 + k * 1.84 / 6
        L = d * 1.84 / 6
        g = acc * (1.0 if k % 3 == 0 else 0.74)
        wind("sweet", n if n < 75 else n - 12, s, L, 0.036 * g, 0.24, 0.106, 0.15)
        grand(n, s, 0.048 * g, L, -0.16, 0.34)
        if j > 1:
            strings(n, s, L, 0.032 * g, -0.23, 0.175, 0.19, True)
        if j > 1:
            wind("fl", n, s + 0.011, L, 0.015 * g, 0.16, 0.137, 0.149)
gust(32.82, 5.51, 0.012, 0.92, -0.92, 0.56, 0.39)
for j in range(4):
    gust(33.83 + j * 0.92, 0.86, 0.009, 0.64 - j * 0.36, 0.38 - j * 0.36, 0.51, 0.45)
# Gold. The last spiral reaches a full-orchestra cadence.
for j, (s, L, V, H, br, g) in enumerate(
    [
        (
            37.56,
            1.52,
            [29, 41, 48, 56, 60, 63],
            [41, 48, 53, 56, 60, 63],
            [53, 60],
            0.92,
        ),
        (39.08, 0.76, [34, 46, 53, 56, 63], [46, 53, 56], [53, 63], 1.03),
        (39.84, 0.76, [34, 46, 53, 56, 62], [58, 62, 65], [53, 62], 1.10),
    ]
):
    orchestrate(s, L, V, g, br, 0.32, 0.3)
    roll(s, L, H, g, bright=0.67)
    for k, n in enumerate(H):
        u = k / len(H)
        harp(n + 12, s + u * L + 0.124, 0.074, 0.56 * np.sin(2 * pi * u), 0.59)
        harp(H[-k - 1], s + u * L + 0.059, 0.073, -0.56 * np.sin(2 * pi * u), 0.71)
    boom(s, V[0], 0.119, 0.74)
for s, n, d, a in [
    (37.56, 77, 0.49, 0.93),
    (38.067, 75, 0.257, 0.74),
    (38.32, 72, 0.74, 0.96),
    (39.08, 75, 0.49, 0.95),
    (39.59, 72, 0.24, 0.77),
    (39.84, 74, 0.60, 0.92),
]:
    grand(n, s, 0.065 * a, d, 0.06, 0.66)
    strings(n, s, d, 0.049 * a, -0.25, 0.157, 0.175, True)
    wind("fl", n, s, d, 0.023 * a, 0.24, 0.14, 0.16)
    wind("br", n - 12, s, d, 0.020 * a, -0.03, 0.19, 0.19)
for s, pa in [(37.48, 0.61), (38.24, -0.61), (39.0, 0.61)]:
    gust(s, 0.99, 0.017, pa, -pa, 0.54, 0.41)
gust(39.13, 1.83, 0.035, -0.09, 0.06, 0.65, 0.61)
flourish(
    39.79, 0.78, [46, 53, 56, 58, 62, 65, 68, 70, 74, 77, 80, 82], 0.075, -0.59, 0.56
)

# Shared material returns in longer phrases, not a loop. Choir enters only at the major structural turns.
for s, L, V, g in [
    (5.36, 1.42, [55, 63, 67], 0.012),
    (9.2, 1.50, [58, 63, 67], 0.011),
    (10.75, 1.53, [58, 62, 65], 0.012),
    (12.30, 1.52, [55, 63, 67], 0.016),
    (13.85, 0.75, [56, 60, 63], 0.016),
    (14.625, 0.766, [56, 62, 65], 0.016),
    (15.40, 1.52, [55, 58, 63, 67], 0.021),
    (16.95, 1.52, [53, 58, 62, 65], 0.016),
    (18.50, 1.33, [56, 60, 63, 67], 0.024),
    (19.86, 1.36, [56, 60, 63, 68], 0.026),
    (21.22, 0.61, [56, 60, 63, 68], 0.018),
    (21.85, 0.40, [53, 58, 62], 0.011),
    (33.88, 1.82, [55, 62, 70], 0.011),
    (35.72, 1.82, [56, 60, 67, 72], 0.014),
    (37.56, 1.52, [53, 60, 63, 68], 0.016),
    (39.08, 0.76, [53, 56, 63, 70], 0.018),
    (39.84, 0.79, [53, 58, 62, 70], 0.021),
]:
    voices(s, L, V, g, min(0.51, L * 0.47), min(0.48, L * 0.51))
for s, n, d, g in [
    (15.44, 51, 0.53, 0.82),
    (15.98, 55, 0.40, 0.73),
    (16.42, 58, 0.45, 0.78),
    (16.94, 62, 0.46, 0.72),
    (17.46, 58, 0.47, 0.64),
    (17.98, 53, 0.40, 0.54),
]:
    strings(n, s, d, 0.027 * g, 0.24, 0.18, 0.17, True)
    wind("br", n, s, d, 0.017 * g, 0.18, 0.18, 0.17)
# The sleigh follows the string section across the screen.
for i in range(13):
    s = 33.26 + i * 0.342
    pn = 0.75 - 1.51 * i / 12
    gust(s, 0.19, 0.008, pn, pn - 0.09, 0.29, 0.64)
# The golden tree
boom(40.64, 39, 0.273, 1.26)
boom(40.659, 27, 0.145, 1.32)
gust(40.46, 1.37, 0.033, 0.02, 0.15, 0.16, 0.68)
orchestrate(40.64, 1.46, [39, 46, 55, 58, 63, 67], 1.08, [51, 58, 63], 0.24, 0.39)
roll(40.64, 1.46, [39, 51, 58, 63, 67, 70], 1.06, "roll", 0.81)
voices(40.64, 1.44, [55, 58, 63, 70], 0.023, 0.38, 0.47)
piano_song(
    [(40.64, 67, 0.46, 0.99), (41.126, 70, 0.24, 0.78), (41.37, 75, 0.71, 1.00)],
    -0.09,
    0,
    0.53,
    1.06,
)
# F major for the finale: the carol rises a tone. A choir holds the large phrases.
refrain(42.10, 0.50, 77, 2)
for i, (s, L, V, H, T, C, g) in enumerate(
    [
        (
            42.1,
            1,
            [41, 48, 53, 57, 60, 65],
            [41, 48, 53, 57],
            [53, 60],
            [53, 57, 60, 65],
            0.88,
        ),
        (
            43.1,
            1,
            [38, 45, 53, 60, 65, 69],
            [38, 50, 57, 60],
            [50, 57],
            [57, 60, 65, 69],
            0.90,
        ),
        (
            44.1,
            1,
            [33, 45, 52, 57, 60, 65],
            [45, 52, 57, 60],
            [52, 60],
            [57, 60, 65, 69],
            0.94,
        ),
        (
            45.1,
            1,
            [34, 41, 53, 58, 62, 65],
            [41, 53, 58, 62],
            [53, 62],
            [53, 58, 62, 65],
            0.94,
        ),
        (
            46.1,
            0.5,
            [36, 48, 53, 57, 60, 65],
            [36, 48, 53],
            [53, 60],
            [53, 57, 60, 65],
            0.97,
        ),
        (
            46.6,
            0.5,
            [36, 43, 55, 58, 65, 67],
            [43, 55, 58],
            [55, 65],
            [55, 58, 65, 72],
            0.98,
        ),
        (
            47.1,
            1,
            [36, 43, 52, 58, 64, 67],
            [36, 48, 55, 64],
            [52, 58, 64],
            [55, 58, 64, 72],
            1.04,
        ),
    ]
):
    orchestrate(s, L - 0.02, V, g, T, 0.29 if L == 1 else 0.19, 0.32)
    roll(s, L, H, g * 0.92, bright=0.48)
    voices(s, L - 0.008, C, 0.016 + i * 0.0013, 0.35 if L == 1 else 0.21, 0.29)
    if i < 4:
        for j in range(4):
            n = V[1 + (j % 2)]
            strings(n, s + 0.25 * j, 0.139, 0.020 + i * 0.002, 0.31, 0.066, 0.11)
            harp(n + 12, s + 0.25 * j + 0.12, 0.044, -0.24, 0.34)
        boom(s, V[0], 0.146 - i * 0.008, 0.84)
        gust(s - 0.114, 0.88, 0.016, 0.48 * (-1) ** i, 0.04, 0.27, 0.41)
        flourish(
            s + 0.05, 0.8, H + [V[4], V[5]], 0.045, 0.60 * (-1) ** i, -0.3 * (-1) ** i
        )
    if i == 4:
        boom(s, V[0], 0.132, 0.77)
# A rolling crescendo, then the sky opens.
for j in range(11):
    s = 46.27 + 1.62 * (1 - (1 - j / 11) ** 1.3)
    t = time(0.37)
    q = tau * hz(36) * (t + 0.0048 * (1 - np.exp(-t / 0.018)))
    x = 0.28 * noise(t, 66, 178) + np.sin(q) + 0.18 * np.sin(q * 1.48)
    add(
        "fx",
        s,
        x
        * fade(t / 0.014)
        * np.exp(-t / 0.087)
        * fade((0.37 - t) / 0.11)
        * (0.014 + 0.0063 * j),
        (-1) ** j * 0.19,
    )
flourish(46.21, 1.49, [36, 43, 48, 55, 58, 60, 64, 67, 70, 72, 76], 0.059, -0.47, 0.4)
gust(46.8, 1.97, 0.039, 0, -0.16, 0.57, 0.67)
# Open F major, sustained high and low strings, horns in fourths, sopranos in a rising line.
boom(48.1, 29, 0.312, 1.42)
boom(48.122, 41, 0.211, 1.37)
gust(47.96, 2.61, 0.037, -0.13, 0.49, 0.083, 0.46)
gust(47.96, 2.54, 0.036, 0.09, -0.49, 0.087, 0.42)
for s, L, V, H, T, C, g in [
    (
        48.10,
        1.8,
        [29, 41, 48, 57, 60, 65],
        [29, 41, 48, 53, 57, 60],
        [53, 60, 65],
        [53, 60, 65, 69],
        1.17,
    ),
    (
        49.90,
        0.90,
        [34, 46, 53, 58, 62, 65],
        [34, 46, 53],
        [53, 58, 62],
        [53, 58, 62, 70],
        1.02,
    ),
    (
        50.80,
        0.90,
        [36, 48, 55, 58, 64, 67],
        [36, 48, 55],
        [52, 58, 64],
        [55, 58, 64, 72],
        1.04,
    ),
    (
        51.70,
        1.47,
        [29, 41, 48, 57, 60, 65],
        [29, 41, 48, 53, 57, 60],
        [53, 60, 65],
        [53, 60, 65, 69],
        1.10,
    ),
]:
    orchestrate(
        s, L, V, g, T, 0.205 if s in [48.1, 51.7] else 0.26, 0.43 if s < 51 else 0.81
    )
    roll(s, L, H, g * 0.99, "roll" if s in [48.1, 51.7] else "up", bright=0.79)
    voices(s, L, C, 0.027 * g, 0.31, 0.47 if s < 51 else 0.86)
    if s in [48.1, 51.7]:
        for k, n in enumerate([53, 57, 60, 65, 69, 72]):
            harp(n, s + 0.148 * k, 0.065, -0.29 + (0.104 * k), 0.91)
            if k % 2 == 1:
                grand(n, s + 0.148 * k, 0.043, 0.84, -0.14, 0.51)
    if s >= 49.9:
        boom(s, V[0], 0.142 if s < 51 else 0.198, 1.11)
for s, n, L, g in [
    (48.1, 81, 1.12, 0.89),
    (49.3, 79, 0.55, 0.74),
    (49.9, 77, 0.55, 0.86),
    (50.50, 74, 0.296, 0.68),
    (50.8, 76, 0.57, 0.88),
    (51.4, 72, 0.27, 0.72),
    (51.70, 77, 1.48, 1.02),
]:
    strings(n, s, L, 0.042 * g, -0.26, 0.17, 0.26 if s < 51.7 else 0.76, True)
    strings(n - 12, s, L, 0.046 * g, 0.27, 0.17, 0.22 if s < 51.7 else 0.80, True)
    wind("fl", n - 12, s, L, 0.027 * g, -0.09, 0.16, 0.24 if s < 51.7 else 0.83)
    wind("br", n - 12, s, L, 0.029 * g, 0.23, 0.16, 0.26 if s < 51.7 else 0.74)
    grand(n - 12, s, 0.071 * g, L, -0.08, 0.63)
    grand(n, s, 0.046 * g, L, 0.08, 0.42)
# The final rays linger while the first gesture resolves in the piano.
for s, n, g in [
    (48.10, 65, 0.76),
    (48.69, 69, 0.70),
    (49.01, 72, 0.76),
    (49.9, 70, 0.64),
    (50.8, 67, 0.68),
    (51.70, 65, 0.64),
    (52.15, 69, 0.56),
    (52.6, 72, 0.43),
    (53.0, 77, 0.35),
]:
    grand(n, s, 0.062 * g, 0.91, 0.14, 0.4)
# Mixing: extended reverberant space over the water, a tighter piano centre, and focused low register.
for name, x in ch.items():
    print(name, db(rms(x)).round(1), "dB, peak", db(abs(x).max()).round(1))
a = (
    ch["str"]
    + 1.03 * ch["sing"]
    + 0.87 * ch["foundation"]
    + 0.88 * ch["fl"]
    + 1.07 * ch["br"]
    + ch["sweet"]
)
b = 1.06 * ch["pno"] + 0.51 * filt(ch["harp"], 3700)
c = ch["sfx"] + 0.83 * ch["air"] + ch["fx"]
d = 0.47 * ch["steam"]
e = ch["choir"]
t = time(54)
glow = (
    fade((t - 22.36) / 0.74) * fade((30.61 - t) / 1.70)
    + fade((t - 40.58) / 2.0) * fade((50.11 - t) / 2.40)
)[:, None]
wide = (
    hall(a, 3.73, 0.037, 0.26) * 0.38
    + hall(b, 3.74, 0.03, 0.34) * 0.36
    + hall(c, 3.6, 0.028, 0.21) * 0.33
)
v = a + b + c + d + e
v += (
    wide * (1 + 0.26 * glow)
    + hall(d, 4.51, 0.068, 0.39) * (0.40 + 0.33 * glow)
    + hall(e, 4.62, 0.046, 0.27) * 0.66
)
hush = fade((t - 22.114) / 0.116) * fade((22.603 - t) / 0.0055)
v *= (1 - 0.968 * hush)[:, None]
v *= (1 - 0.34 * fade((t - 47.785) / 0.174) * fade((48.11 - t) / 0.037))[:, None]
# Balance the two climaxes and preserve the low, resonant attack on smaller speakers.
v *= np.interp(
    t,
    [
        0,
        2.1,
        3.7,
        5.2,
        8.9,
        15.4,
        18.3,
        22.6,
        26.4,
        31.7,
        35.1,
        39.5,
        40.64,
        41.4,
        42.1,
        44.5,
        46.6,
        47.5,
        48.04,
        48.105,
        48.85,
        49.90,
        50.8,
        51.7,
        52.4,
        54,
    ],
    [
        0.99,
        0.98,
        1,
        1.04,
        1.02,
        1,
        0.98,
        0.99,
        1.0,
        1.02,
        1.01,
        0.96,
        0.96,
        0.97,
        0.97,
        0.95,
        0.97,
        1.0,
        1.0,
        1.21,
        1.18,
        1.08,
        1.05,
        1.08,
        1.05,
        1.0,
    ],
)[:, None]
v *= np.interp(
    t,
    [0, 20, 29, 30.1, 31.4, 32.4, 37.6, 40.1, 46.6, 48.09, 54],
    [0.98, 0.98, 0.98, 1, 1.137, 1.067, 1, 0.98, 0.95, 0.98, 0.98],
)[:, None]
v -= filt(v, [190, 435], "band") * 0.048
v = filt(v, [29, 15300], "band", 2)
level = np.sqrt(
    np.maximum(
        0, sg.fftconvolve(np.mean(v * v, axis=1), np.hanning(17280) / 8640, mode="same")
    )
)
gain = (1 + (level / 0.177) ** 2) ** (-0.191)
v *= gain[:, None]
v *= fade((54 - t) / 1.11)[:, None] * fade(t / 0.002)[:, None]
v = 0.969 * np.tanh(v * 1.375)
out = np.rint(v * 32767).astype(np.int16)
print(
    "total",
    round(db(rms(v)), 2),
    "max",
    round(db(abs(v).max()), 2),
    "corr",
    np.corrcoef(v.T)[0, 1].round(3),
)
for i in range(0, 54, 3):
    sel = v[i * sr : (i + 3) * sr]
    print(
        "%2d-%2d sec rms" % (i, i + 3),
        np.array([db(rms(seg)) for seg in np.array_split(sel, 6)]).round(1),
        round(np.corrcoef(sel.T)[0, 1], 2),
    )
wav.write(args.output, sr, out)
