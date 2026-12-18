# 潮汐线 / TIDELINE · 1.2.0

一款原生 macOS 平台的离线反重力竞速游戏，含四条赛道、四款艇、七种单人和本地双人玩法。玩法、解锁和键位见 [驾驶手册](驾驶手册.md)。

## 在 Mac 上编译

已在 Apple 芯片 Mac 上验证。部署目标为 macOS 13，使用 Xcode 或命令行工具随附的 clang++、系统 SDK 和 make。资源均在源码包里，无需联网、包管理器或外部引擎。先在终端进入本文件所在的 Tideline 目录。

```sh
make -j6 app
codesign --verify --deep --strict --verbose=2 Build/Tideline.app
```

在访达中双击 `Build/Tideline.app`。构建脚本会把资源复制到应用包中，并做本地 ad hoc 签名。应用没有经过 Apple 公证。构建目录与玩家存档分开。正式运行和随包应用使用相同的本机存档。

## 验证

| 命令 | 覆盖内容 |
| --- | --- |
| `make -j6 test` | 操作、赛程、存档、幽灵、12 场生涯、淘汰、双人赛、录像库、立体声与赛道几何净空 |
| `make -j6 test-media` | 预混音编码、60/30 帧输出、禁止覆盖、取消清理、音画时长检查，输出在 Build/encoder-*/ |
| `make -j6 test-ui` | 使用缓存背景或天空贴图检查主要界面，写入 Build/screenshots/ |
| `make -j6 helpers` | 编译其他图形检查工具与贴图生成器 |

从命令行启用独立临时存档，模拟比赛并渲染一张真实游戏画面。离屏环境可能调用较慢的软件渲染器。

```sh
Build/Tideline.app/Contents/MacOS/Tideline --snapshot Build/night.png 1280 720 2 race 3 4 545 1 0 1
```

文件名后依次为宽、高、赛道、页面、艇型、涂装、距离、画质、视角、模式。赛道、艇型、涂装从 0 编号，具体顺序见 `src/Catalog.hpp`。页面可用 home、event、hangar、career、tour、race、paused、photo、replay、results 等。距离在 0 与 1 之间按圈长比例取值，在回放页按秒取值。环境变量 `TIDE_CLEAN=1` 可隐藏界面。

## 代码地图

- `src/Mac.mm` 管理窗口、手柄、触觉反馈、音频与渲染循环，`src/Game.cpp` 处理页面与比赛状态。
- `src/Track.cpp` 构建三维样条曲线、弯道倾角、能量带与赛道投影。`src/Race.cpp` 以 120 Hz 模拟竞速艇、对手、漂移、尾流和赛事规则。
- `src/Missions.cpp` 定义生涯目标。`src/Profile.cpp` 负责本地进度、计时轨迹和比赛录像。每秒保存 20 份轨迹样本，播放时插值。
- `src/Ship.cpp` 和 `src/Cockpit.cpp` 生成竞速艇与驾驶舱几何。`Road.cpp`、`Urban.cpp`、`Nature.cpp` 和 `Structures.cpp` 构建赛道与周围景观。
- `src/Direction.cpp` 组织镜头和动态物体。`src/Renderer.cpp` 与 `Resources/Shaders/` 完成 OpenGL 4.1 着色、阴影、反射与后期。`src/Canvas.cpp` 和 `src/Interface.cpp` 绘制中文界面。
- `src/Mixer.cpp` 混合游戏声音。`src/ClipCapture.cpp` 用独立的游戏混音器和渲染目标生成无界面片段。`src/Movie.mm` 通过系统 AVFoundation 写入 MOV，优先 H.264，编码器不可用时尝试 JPEG 视频。音轨为 48 kHz 双声道 PCM。
- `QA/` 包含可单独运行的测试与离屏渲染程序。`Tools/` 包含图标、环境和材质的生成器。成品贴图已随附。只有修改生成逻辑后才需要执行 `make maps boards leaves sky` 重新生成，运行会更新本地资源。

## 音乐来源

游戏使用巴赫《平均律键盘曲集》第一卷《C 大调前奏曲》BWV 846 的分解和弦段落，按 Franz Kroll 编订的 [1866 年巴赫协会全集第十四卷](https://imslp.org/wiki/Prelude_and_Fugue_in_C_major%2C_BWV_846_%28Bach%2C_Johann_Sebastian%29) 改编为实时合成的电子音色。详见 [声音说明](Resources/Audio/Credits.txt)。
