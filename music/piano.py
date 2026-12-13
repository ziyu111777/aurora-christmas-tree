from pathlib import Path
import struct, numpy as np

b = Path(
    "/Library/Application Support/Logic/Sampler Instruments/01 Acoustic Pianos/Steinway Grand Piano 2.exs"
).read_bytes()
caf = Path(
    "/Library/Application Support/Logic/EXS Factory Samples/01 Acoustic Pianos/Steinway Piano_consolidated.caf"
)
wave = np.memmap(caf, dtype=">i2", mode="r", offset=4096).reshape(-1, 2)
zones = {}
for i in range(224):
    h = 124 + 212 * i
    a = b[h + 84 : h + 212]
    n = a[1]
    start, end = struct.unpack_from("<II", a, 12)
    if __name__ == "__main__" and i % 6 == 0:
        print(
            i,
            n,
            a[6],
            a[7],
            a[9],
            a[10],
            start,
            end,
            round((end - start) / 44100, 1),
            a[:12].hex(),
            a[40:56].hex(),
        )
        sec = wave[start : start + 44100].mean(axis=1)
        if len(sec):
            print(
                "  amp",
                int(np.sqrt(np.mean(sec**2))),
                "midi peak",
                round(
                    69 + 12 * np.log2(abs(np.fft.rfft(sec, n=44100)).argmax() / 440), 2
                ),
            )
    zones.setdefault(n, []).append((start, end))
