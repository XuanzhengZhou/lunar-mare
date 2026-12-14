# 越过月海 · Lunar Mare

为 Frums 的 *the end of this world, and the girl who crossed the moon's oceans.* 制作的 V19 音乐影像工程。C++17 和 OpenMP 在 CPU 上逐帧绘制月面，FFmpeg 负责视频编码与音轨合成。

成片为 3840 × 2160、60 fps、19,923 帧、332.05 秒，视频采用 HEVC Main 10，BT.709 SDR。仓库中不含原曲、影片或渲染缓存。

## 在 Linux 上重建

需要 GCC、GNU Make、Bash、Python 3、NumPy、curl、sha256sum，以及支持 10 位 libx265 的 FFmpeg 和 ffprobe。重新分析音频时还需要 SciPy。使用小端架构。建议至少预留 85 GB 磁盘空间，原渲染机有 64 GiB 内存。

在项目根目录执行以下命令。

```bash
make -j4
make terrain
make check
make stills
make sample
make film
make mux AUDIO="/path/to/song.mp3"
make verify
```

- `make terrain` 自动下载并校验所需的 SLDEM2015 区域，生成主地形、岩块、远景遮挡和约 64 GB 的近景网格。已备有对应的 `mare.raw` 时可直接放在项目根目录。请在渲染器停止时重建地形。
- `make check` 核查机位净空、地出和太阳遮挡。首光位于第 13999 帧，尾奏重现位于第 19431 至 19482 帧。帧号从 0 开始。
- `make stills` 生成 12 张静帧。`make sample` 先渲染五个关键片段。`make film` 接续已有分段并输出无声的 `review/mare.mp4`。脚本默认五路并行，每路使用 26 个渲染线程，较小机器可下调 `scripts/film.sh` 的并行数和线程数。变更渲染参数或代码后请将旧 `parts/` 移到别处，避免复用过期分段。
- `make mux` 校验分段并合入用户自备的原曲，生成 `review/越过月海-V19-全曲4K60.mp4`。`make verify` 逐段检查亮度、重复帧和节拍变化。原始交付文件可用 `sha256sum -c docs/v19.sha256` 核验。编译环境与编码器版本可能影响重建文件的哈希。

## 源码导航

| 位置 | 内容 |
| --- | --- |
| `src/land.cpp`、`channel.hpp`、`ledge.hpp`、`floor.hpp` | 月海、月溪、露岩与谷底 |
| `src/detail.cpp`、`basalt.hpp`、`dust.hpp` | 近景网格、岩体和月壤着色 |
| `src/longshadow.cpp`、`horizon.hpp` | 远景高程和投影 |
| `src/lens.cpp`、`path.hpp`、`optics.hpp` | 画面合成、相机路径和日出光学 |
| `data/`、`scripts/` | 音乐时间表、生成工具和质量检查 |

节奏表已经包含在工程中。如需按原录音重建，可执行 `python3 scripts/measure.py song.mp3` 和 `python3 scripts/rhythm.py`。音乐检测与镜头时间线针对本曲设计。星表已预生成，可用 `python3 scripts/stars.py catalog.json` 重建。

## 许可与资料

原创代码按 [MIT](LICENSE) 授权。音乐、参考照片和第三方数据各自的权利不随代码许可转移。

- 星表衍生自 [D3-Celestial stars.6.json](https://cdn.jsdelivr.net/npm/d3-celestial@0.7.35/data/stars.6.json)，保留[原许可](LICENSE-celestial)。
- 远景取自 [SLDEM2015](https://imbrium.mit.edu/BROWSE/SLDEM2015/TILES/)，使用 LOLA 与 Kaguya 高程，近景参考[阿波罗 15 号任务报告](https://an.rsl.wustl.edu/apollo/data/A15/resources/A15_MissionReport.pdf#page=105)。
- 飞行路线与近景地形为创作场景，日出时间经过压缩。星空取向和曝光按构图设定。
