#!/usr/bin/env python3
"""Build the renderer and pipe RGB frames directly into FFmpeg."""

import argparse
import os
from pathlib import Path
import platform
import shutil
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
ASSETS = ROOT / "assets"
BUILD = ROOT / "build"
OUT = ROOT / "out"
FPS = 60
SECONDS = 54


def make_mask(text, font_file, output):
    try:
        from PIL import Image, ImageDraw, ImageFont
    except ImportError:
        raise SystemExit("自定义文字需要 Pillow，请用当前 Python 安装 pillow。")
    candidates = [
        Path("/System/Library/Fonts/Supplemental/Songti.ttc"),
        Path("/System/Library/Fonts/STHeiti Light.ttc"),
        Path("C:/Windows/Fonts/msyh.ttc"),
        Path("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"),
    ]
    font_file = font_file or next((f for f in candidates if f.is_file()), None)
    if not font_file or not font_file.is_file():
        raise SystemExit("请用 --font 指定支持祝福文字的字体文件。")
    if not 1 <= len(text.strip()) <= 32 or "\n" in text:
        raise SystemExit("请填写一行祝福，最多 32 个字。")
    size = (1152, 98)
    s = 4
    mask = Image.new("L", (size[0] * s, size[1] * s))
    draw = ImageDraw.Draw(mask)
    for pt in range(60, 15, -1):
        font = ImageFont.truetype(str(font_file), pt * s)
        x0, y0, x1, y1 = draw.textbbox((0, 0), text, font=font)
        if x1 - x0 <= mask.width - 40 * s and y1 - y0 <= mask.height - 12 * s:
            break
    else:
        raise SystemExit("文字太宽，请缩短后重试。")
    draw.text(
        ((mask.width - x0 - x1) // 2, (mask.height - y0 - y1) // 2),
        text,
        font=font,
        fill=255,
    )
    output.write_bytes(mask.resize(size, Image.Resampling.LANCZOS).tobytes())


def compile_renderer():
    cxx = os.getenv("CXX") or shutil.which("clang++") or shutil.which("g++")
    if not cxx:
        raise SystemExit("请安装支持 C++17 的 clang++ 或 g++，也可以设置 CXX。")
    binary = BUILD / ("tree.exe" if os.name == "nt" else "tree")
    flags = ["-O3", "-std=c++17", "-pthread", "-ffast-math", "-fno-math-errno"]
    if platform.system() == "Darwin" and platform.machine() == "arm64":
        flags.append("-mcpu=native")
    print("正在编译圣诞树…", flush=True)
    sp.run([cxx, *flags, str(ROOT / "src/main.cpp"), "-o", str(binary)], check=True)
    return binary


def main():
    p = argparse.ArgumentParser(description="圣诞树与万家灯火 · 默认渲染最后 6 秒")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--full", action="store_true", help="渲染完整的 54 秒")
    mode.add_argument(
        "--still", type=float, metavar="秒", help="指定时间，导出单帧 PNG"
    )
    p.add_argument(
        "--threads",
        type=int,
        default=min(6, os.cpu_count() or 2),
        help="并行绘制的帧数，内存有限时可设为 2",
    )
    p.add_argument("--text", help="自定义片尾的一行祝福")
    p.add_argument("--font", type=Path, help="自定义字体文件，配合 --text 使用")
    sound = p.add_mutually_exclusive_group()
    sound.add_argument(
        "--audio", type=Path, help="替换为从第 0 秒开始的配乐，建议 54 秒"
    )
    sound.add_argument("--silent", action="store_true", help="仅输出画面")
    a = p.parse_args()
    if not 1 <= a.threads <= 32:
        p.error("--threads 需要在 1 到 32 之间")
    if a.font and not a.text:
        p.error("--font 需同时指定 --text")
    if not shutil.which("ffmpeg"):
        p.error("找不到 ffmpeg，请安装含 libx264 编码器的 FFmpeg。")
    still = a.still is not None
    if still:
        if not 0 <= a.still < SECONDS:
            p.error("请选择 0 到 54 秒之间的画面，不含第 54 秒")
        start = int(a.still * FPS)
        end = start + 1
        name = f"frame-{start:04d}.png"
    else:
        start = 0 if a.full else 48 * FPS
        end = SECONDS * FPS
        name = "christmas.mp4" if a.full else "preview.mp4"
    audio = a.audio or ASSETS / "music.m4a"
    if not still and not a.silent and not audio.is_file():
        p.error(f"未找到音频 {audio}")
    for folder in (BUILD, OUT):
        folder.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        mask = ASSETS / "greeting.raw"
        if a.text is not None:
            mask = Path(tmp) / "custom.raw"
            make_mask(a.text, a.font, mask)
        binary = compile_renderer()
        # Use a relative mask path even if the project is in a non-ASCII directory.
        cmd = [
            str(binary),
            str(start),
            str(end),
            str(min(end - start, a.threads)),
            os.path.relpath(mask, ASSETS),
        ]
        dest = Path(tmp) / name
        ff = [
            "ffmpeg",
            "-nostdin",
            "-v",
            "error",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-s:v",
            "1920x1080",
            "-framerate",
            str(FPS),
            "-i",
            "pipe:0",
        ]
        if still:
            ff += ["-frames:v", "1", "-update", "1"]
        else:
            if not a.silent:
                ff += [
                    "-ss",
                    str(start / FPS),
                    "-i",
                    str(audio),
                    "-map",
                    "0:v:0",
                    "-map",
                    "1:a:0",
                    "-c:a",
                    "aac",
                    "-b:a",
                    "256k",
                    "-ar",
                    "48000",
                    "-t",
                    str((end - start) / FPS),
                ]
            ff += [
                "-vf",
                "scale=in_range=pc:out_range=tv:out_color_matrix=bt709:flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p",
                "-colorspace",
                "bt709",
                "-color_primaries",
                "bt709",
                "-color_trc",
                "bt709",
                "-color_range",
                "tv",
                "-c:v",
                "libx264",
                "-threads:v",
                str(min(8, a.threads)),
                "-preset",
                "slow" if a.full else "fast",
                "-crf",
                "18.4",
                "-maxrate",
                "17200k",
                "-bufsize",
                "26000k",
                "-profile:v",
                "high",
                "-level:v",
                "4.2",
                "-g",
                "120",
                "-keyint_min",
                "60",
                "-movflags",
                "+faststart",
            ]
        ff += ["-map_metadata", "-1", str(dest)]
        with sp.Popen(cmd, cwd=ASSETS, stdout=sp.PIPE) as tree:
            try:
                sp.run(ff, stdin=tree.stdout, check=True)
            finally:
                tree.stdout.close()
                if tree.wait():
                    raise SystemExit("画面渲染中断，请检查上面的报错。")
        dest.replace(OUT / name)
    print(f"已导出 {OUT / name}")


if __name__ == "__main__":
    try:
        main()
    except sp.CalledProcessError as e:
        sys.exit(f"{e.cmd[0]} 运行失败，退出码 {e.returncode}")
