# 圣诞树与万家灯火 🎄

愿万家灯火里，总有一盏为你而亮。

![极光照亮雪山，湖心的圣诞树在水面投下金色光带](docs/tree.jpg)

这是《我用代码在湖心种了一棵圣诞树》的祝福版源码。树冠由 33 万多个粒子组成，湖面的倒影、从小镇驶过的火车和最后的烟花都由代码逐帧绘制。你可以把结尾那句话换成想对某个人说的话。

[下载全部源码 ZIP](https://github.com/ziyu111777/aurora-christmas-tree/archive/refs/heads/main.zip) · [改祝福语](#换一句祝福) · [看绘制过程](#从哪里读起)

## 先看一眼

这是一个离线渲染项目。准备好 Python 3.9 或更高版本、支持 C++17 的 clang++ 或 g++，以及带 libx264 的 FFmpeg。默认渲染使用 CPU，无需显卡、外部音色库或 Python 第三方包。

解压 ZIP，在有 `render.py` 的文件夹打开终端。第一次建议先跑下面这条命令，看看第 53 秒的画面。

```bash
python3 render.py --still 53
```

打开 `out/frame-3180.png` 就能看到上图的效果。想直接做成视频，可以选下面任意一条命令。

| 命令 | 输出 |
| --- | --- |
| `python3 render.py` | `out/preview.mp4`，最后 6 秒，包含祝福浮现的过程 |
| `python3 render.py --full` | `out/christmas.mp4`，完整 54 秒，1920 × 1080，60 帧/秒 |
| `python3 render.py --full --threads 2` | 同一部完整视频，减少 CPU 和内存占用 |

同名结果在成功导出后会被替换。想保留不同版本，请先给旧文件改名。已在 Apple 芯片的 Mac 上实测，其他系统尚未实测。

<details>
<summary>还没装好环境？展开查看</summary>

- macOS 可通过 `xcode-select --install` 安装命令行开发工具。已安装 Homebrew 时可用 `brew install python ffmpeg` 补齐依赖。
- Ubuntu 或 Debian 可使用 `sudo apt install python3 g++ ffmpeg`。
- Windows 推荐在 WSL 的 Ubuntu 终端中按上一条准备环境。
- 使用 `python3 --version`、`clang++ --version`（或 `g++ --version`）、`ffmpeg -version` 分别检查。如果同时装有多个编译器，可设置环境变量 `CXX` 选择其中一个。
- 运行时请保留完整的 `assets/` 目录。渲染器直接把像素流传给 FFmpeg，无需把 3,240 张图片全部写到硬盘。

</details>

## 换一句祝福

如果只换中文祝福，不需要修改 C++。在项目目录里装好 Pillow，先预览自己的文字。

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install "Pillow>=10"
python3 render.py --still 53 --text "愿每个心愿，都能等到回音。"
```

文字位置满意后，再生成完整视频。

```bash
python3 render.py --full --text "愿每个心愿，都能等到回音。"
```

支持单行，最多 32 个字，建议控制在 18 个字以内。文字会自动居中并按宽度缩小。看到方框时，用 `--font "字体文件的路径"` 指定包含这些字的 TTF、TTC 或 OTF 字体。默认祝福已经制成灰度图，项目不包含字体文件。

## 从哪里读起

从 [main.cpp](src/main.cpp) 的 `paintFrame` 开始。这里的 `t` 表示秒。改效果时可以先用 `--still 12`、`--still 32` 或 `--still 50` 查看一个时间点。

| 想改的画面 | 去哪里找 |
| --- | --- |
| 树形和枝叶密度 | [midnight.h](src/midnight.h) 的 `pine::build`，以及 [base.h](src/base.h) 的树顶、树底和半径 |
| 绕树的光带和树顶星 | [magic.h](src/magic.h) 里的 `turns`、`ribbon`、`mainstar` |
| 彩球、铃铛和雪花挂饰 | [holiday.h](src/holiday.h) 的 `charms` 列表 |
| 极光、月亮、小镇、火车 | [north.h](src/north.h) · [luna.h](src/luna.h) · [village.h](src/village.h) · [train.h](src/train.h) |
| 湖面波纹、倒影和烟花 | [water.h](src/water.h) · [pyro.h](src/pyro.h) |
| 片尾文字浮现与扫光 | [greeting.h](src/greeting.h) 的 `endCard`，从第 48 秒开始 |

## 配乐与素材

默认附带一份用代码合成音色的配乐，沿用原片编曲，音色和视频里听到的略有不同。加 `--silent` 可以导出无声视频，加 `--audio "my-song.wav"` 可以换成自己的音乐。预览模式从音频第 48 秒开始读取。

[配乐与素材的生成方法](docs/assets.md) 记录了乐谱、挂饰和月面数据的来源，也介绍了如何在有对应本地音色的 Mac 上重建原版配乐。

月面地形与颜色数据来自 [NASA Scientific Visualization Studio · CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/)，感谢 NASA/GSFC、LROC 和 LOLA 团队。
