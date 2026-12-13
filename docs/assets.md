# 配乐与素材的生成方法

普通渲染已备齐所需文件。下面的步骤适合想改配器、重画挂饰或研究月球光照的读者，均从仓库根目录开始。

## 重新合成配乐

[star.py](../music/star.py) 用秒和 MIDI 音高编排乐句，引用了传统曲调《O Tannenbaum》。弦乐、钢琴、管乐和人声的合成方法在 [synth.py](../music/synth.py)。程序在内存里混合 54 秒的立体声音轨，并添加混响和动态处理。

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install numpy scipy
python3 music/star.py --output star.wav
python3 render.py --full --audio star.wav
```

默认使用的 `assets/music.m4a` 由合成版 WAV 以 224 kbps AAC 编码得到。

### 原片的 Mac 配器

原片还使用了本机的 GarageBand 弦乐、长笛、圆号和单簧管，Logic 的 Steinway Grand Piano 2，以及 CoreAudio 的合唱音色。仓库没有附带这些乐器采样。安装位置和版本相符时，可以在已激活的同一 Python 环境运行以下命令。

```bash
python3 music/star.py --apple --output original.wav
python3 render.py --full --audio original.wav
```

如果出现乐器文件缺失提示，直接省略 `--apple` 就能生成合成版。钢琴与合唱的读取逻辑分别在 [piano.py](../music/piano.py) 和 [choir.py](../music/choir.py)。

## 重画树上的挂饰

[ornament.py](../tools/ornament.py) 先用三倍尺寸绘制，再降采样成 256 × 256 的 RGBA 贴图。需要本机有 Cairo 开发库，另需在上面的 Python 环境中安装 pycairo。

```bash
python3 -m pip install pycairo
mkdir -p build/orn
(cd build/orn && python3 ../../tools/ornament.py)
```

确认效果后再将 `build/orn/` 下的五个 `.rgba` 文件复制到 `assets/orn/`。片尾文字使用两份已经绘好的灰度图，中文为 `greeting.raw`，英文为 `christmas.pgm`。

## 月面缓存

[glacial.cpp](../tools/glacial.cpp) 读取 [NASA/GSFC Scientific Visualization Studio 的 CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/) 中的 LROC 颜色数据和 LOLA 高程数据，计算球面投影与明暗，生成 1152 × 1152 的双通道缓存。原始数据由 NASA、LROC 和 LOLA 团队提供。仓库附带投影后的缓存。

如需重建，将 `lroc_color_16bit_srgb_4k.tif` 和 `ldem_16_uint.tif` 放入 `build/moon/`，并准备好 ImageMagick。下面是 Apple 芯片 Mac 上的编译方法，其他架构可移除 `-mcpu=native`。

```bash
cd build/moon
magick ldem_16_uint.tif -endian LSB -depth 16 gray:dem.bin
magick lroc_color_16bit_srgb_4k.tif -endian LSB -depth 16 rgb:25.bin
clang++ -std=c++17 -O3 -ffast-math -mcpu=native -fno-math-errno ../../tools/glacial.cpp -o glacial
./glacial
```

生成的 `lunar-surface.dat` 可放到 `assets/` 供渲染器使用。
