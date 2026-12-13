"""Portable, sample-free instruments for the Christmas score."""

import numpy as np


def ensemble(t, frequency, harmonics, spread, vibrato, decay=0.0):
    """Three detuned voices, with staggered vibrato and stereo seating."""
    stereo = np.zeros((len(t), 2))
    for i, detune in enumerate((-spread, 0.0, spread)):
        phase = 2 * np.pi * frequency * (1 + detune) * t
        phase += vibrato * np.sin((29 + 1.4 * i) * t + i * 2.4)
        voice = np.zeros_like(t)
        for k, weight in enumerate(harmonics, 1):
            if not weight or k * frequency > 15000:
                continue
            angle = phase * k + 0.43 * k * i
            if decay:
                angle += 0.00009 * k**3 * phase
                voice += weight * np.sin(angle) * np.exp(-decay * (0.8 + 0.25 * k) * t)
            else:
                voice += weight * np.sin(angle)
        stereo[:, 0] += (1.21 - 0.21 * i) * voice
        stereo[:, 1] += (0.79 + 0.21 * i) * voice
    return stereo / 3


def strings(t, f):
    return ensemble(
        t, f, [1, 0.49, 0.34, 0.21, 0.19, 0.12, 0.095, 0.07, 0.05, 0.04], 0.003, 0.16
    )


def piano(t, f, bright):
    return ensemble(
        t,
        f,
        [1, 0.47, 0.16 + 0.25 * bright, 0.14, 0.07, 0.056, 0.041],
        0.0013,
        0,
        0.86 + 0.0009 * f,
    )


def winds(t, f, instrument):
    partials = {
        "br": [1, 0.72, 0.48, 0.24, 0.11, 0.06, 0.032],
        "fl": [1, 0.15, 0.04, 0.01],
        "sweet": [1, 0.07, 0.46, 0.03, 0.12, 0.01, 0.04],
    }
    return ensemble(t, f, partials[instrument], 0.00071, 0.089)


def vowel(speed, midi, ah, sample_rate):
    f = 440 * 2 ** ((midi - 69) / 12)
    phase = np.cumsum(speed) * (2 * np.pi * f / sample_rate) + midi
    partials = [1, 0.77, 0.29, 0.11, 0.063] if ah else [1, 0.22, 0.09, 0.045]
    return sum(x * np.sin(phase * k) for k, x in enumerate(partials, 1))
