# Aether Veil · Plyra Mobile 接口

[下载 ARM64 扩展包](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Plyra-arm64.zip)。扩展提供实时量子场取样、定时信号和材质参数。画面由调用方的着色器绘制。

## Godot 4.7 及以上

将发布包里的 `aether_veil` 目录放到 Godot 工程根目录。扩展注册独立的 `AetherVeilField` 类，可与现有 `PlyraVeilField` 共存。

```gdscript
const Veil = preload("res://aether_veil/veil.gd")

func _ready() -> void:
    if Veil.available():
        var t := Time.get_ticks_msec() * 0.001
        var band := Veil.sample_band("taiji", t, 0)
        var frame := Veil.sample_frame("taiji", t)
        print(band, frame.size())  # 20
```

| 调用 | 返回值 |
| --- | --- |
| `Veil.KEYS` | 按稳定场景索引排列的 22 个名称，包含 `taiji`、`prism` 和 `sigil` |
| `sample_band(key, seconds, band)` | 一个有符号 Vector4。无效输入返回零向量。 |
| `sample_frame(key, seconds)` | 3D 与星枢返回 20 组 Vector4，其他 2D 返回 4 组。无效输入返回空数组。 |
| `time_effect(seconds_in_hour)` | 本地小时内的秒数。整点返回正进度，半点返回负进度，静息时返回零。 |
| `apply_to(material, key, seconds, seconds_in_hour)` | 设置 `int veil_scene`、`vec4 veil_field[20]`、`float veil_event`。2D 的事件值始终为零。 |

前 4 组为横向相干方向，接着 4 组为 Z 期望与对比度、8 组为 32 桶 QFT 概率、4 组为复数傅立叶系数。经典 2D 返回 14 比特路径图的观测量。相同线程、场景和时刻的连续取样复用一次电路计算。

## Plyra 的外置资源包

把已构建的 `veil.gd` 随程序打入资源包。将 `aether_veil.gdextension` 和对应平台的动态库放在 `plyra-mobile.pck` 同级的 `native/` 下。在调用取样接口前，调用 `Veil.load_for_plyra(pack_path)`，传入启动器已验证的资源包绝对路径。加载器校验描述文件和库的 SHA-256，保留原有扩展的名称和文件。

## C 与本地构建

[av_field.h](av_field.h) 提供 `av_sample_frame`、`av_sample_band` 和 `av_time_effect`。完整帧由调用方提供 80 个 float，经典 2D 尾部补零。两个取样函数成功返回 0。

在 Apple Silicon Mac 上安装 Godot 4.7+、AetherLang 0.3.2、Xcode 命令行工具、LLD 与 Android NDK，可从源码根目录运行 `bash plyra/build.sh build/plyra`。仅构建 macOS 版可用 `VEIL_MAC_ONLY=1 bash plyra/build.sh build/plyra`。脚本生成头文件、编译、写入校验值并运行 Godot 无窗口测试。

发布包包含 macOS、Linux 和 Android 的 ARM64 动态库。macOS 已验证 Godot 4.7.2 调用，Android 已验证原生接口。Linux 版面向加载了 libc 和 libm 的 Godot 进程，尚未在 Linux 真机中验证。Android 导出时需将对应的共享库随应用一起打包。

Aether Veil 使用 MIT 许可。AetherLang 保留 Apache-2.0 许可，Godot 的接口头文件保留其 MIT 许可声明。
