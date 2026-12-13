import numpy as np, struct
from pathlib import Path

d = Path(
    "/System/Library/Components/CoreAudio.component/Contents/Resources/gs_instruments.dls"
).read_bytes()


def chunks(data):
    i = 0
    while i + 8 <= len(data):
        k, c = struct.unpack_from("<4sI", data, i)
        b = data[i + 8 : i + 8 + c]
        if k == b"LIST":
            yield b[:4], b[4:]
        else:
            yield k, b
        i += 8 + c + (c % 2)


root = dict(chunks(d[12:]))
waves = [dict(chunks(v)) for k, v in chunks(root[b"wvpl"])]
sets = {}
for k, v in chunks(root[b"lins"]):
    if b"Choir Aahs" in v or b"Voice Oohs" in v:
        ins = dict(chunks(v))
        name = dict(chunks(ins[b"INFO"]))[b"INAM"][:12].decode().strip()
        sets[name] = {}
        for _, rr in chunks(ins[b"lrgn"]):
            reg = dict(chunks(rr))
            idx = struct.unpack_from("<I", reg[b"wlnk"], 8)[0]
            root_note, tune = struct.unpack_from("<Hh", reg[b"wsmp"], 4)
            start, L = struct.unpack_from("<II", reg[b"wsmp"], 28)
            sample = waves[idx]
            fs = struct.unpack_from("<I", sample[b"fmt "], 4)[0]
            x = (
                np.frombuffer(sample[b"data"], dtype="uint8").astype(float) - 128
            ) / 128.0
            sets[name][root_note] = (x, fs, tune, start, L)
            if __name__ == "__main__":
                print(
                    name,
                    idx,
                    root_note,
                    tune,
                    start,
                    L,
                    fs,
                    len(x),
                    round(
                        69
                        + 12
                        * np.log2(
                            np.abs(
                                np.fft.rfft(
                                    np.tile(x[start : start + L], 20)[:fs], n=fs
                                )
                            ).argmax()
                            / 440
                        ),
                        2,
                    ),
                )
