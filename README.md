<p align="center"><img src="shared/art/veil_mark.png" width="90" alt="Aether Veil"></p>
<h1 align="center">Aether Veil</h1>
<p align="center">13 款 3D 粒子场景 · 9 款 2D 壁纸 · AetherLang 本地实时渲染</p>

[下载最新版](https://github.com/J-x-Z/AetherVeil/releases/latest)　·　[整点特效演示](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-Chime.mp4)　·　[Plyra Mobile 接口](plyra/README.md)

![整点的两仪、分光、星冕与金汐](docs/hour.png)

「两仪」的双鱼沿曲线追逐，眼部漩涡向外扩散，八组卦爻随波峰抬升。「分光」让冷白光穿过光栅，按波长展开。切到 2D 后，「星枢」用同一组弦线在星轮、双翼、莲瓣和其他轮廓之间连续变形。

## 安装

| 平台 | 下载与启动 |
| --- | --- |
| macOS 13+ · Apple Silicon | [macOS ZIP](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-macOS-arm64.zip) 解压后将应用移入「应用程序」。菜单栏中的 V 图标可以重新打开画廊。 |
| Windows x64 · OpenGL 3.3 | [Windows EXE](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Windows-x64.exe) 将便携程序放到固定位置，打开画廊，选择「应用到桌面」。 |
| Android 10+ · arm64-v8a · OpenGL ES 3 | [Android APK](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Android-arm64.apk) 安装后选择场景，点「应用壁纸」，首次使用由系统确认。 |

macOS 版使用本地临时签名，未经 Apple 公证。Windows 版没有 Authenticode 证书。系统可能提示无法验证发布者。Android 版使用独立的应用签名。各下载文件的 SHA-256 值见 [SHA256SUMS.txt](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/SHA256SUMS.txt)。

## 使用

![Windows 画廊与两仪实时预览](docs/desktop.jpg)

- **调整视角**　拖动 3D 预览旋转，用滚轮或双指缩放，双击复位。
- **整点与半点**　按设备本地时间，整点持续 16 秒，半点持续 10 秒。半点的波前反向移动，强度较低。特效只影响 3D。定格时暂停，恢复时按当前时刻继续。
- **手动预演**　动画开启时点时钟按钮。桌面按住 Shift 再点可看半点效果，手机长按时钟。Windows 也支持 T 和 Shift + T。预演只在画廊内播放。
- **Windows 登录启动**　从齿轮菜单或托盘右键菜单勾选「登录后自动启动」。默认关闭。已应用壁纸时，下次登录恢复场景、视角、亮度和帧率。点「恢复原桌面」后，下次登录只打开画廊。移动或删除 EXE 前请先取消勾选。部分 Windows 桌面布局可能受资源管理器版本影响。
- **Android 分屏设置**　预览和已应用的配置分开保存。Android 14 及以上系统能分别识别两处动态壁纸时，可以单独更新主屏幕或锁屏。两处已经使用 Aether Veil 时，也可选「主屏幕和锁屏同时应用」。旧系统和部分厂商选择器可提供的目标有所不同。

## 运行方式

[AetherLang](https://github.com/J-x-Z/AetherLang) 在本机模拟量子电路。「星枢」及 13 款 3D 场景由 8 比特状态、256 点量子傅立叶变换和横向相干量驱动。其余 8 款 2D 场景使用 4 至 14 比特路径图电路。画廊基于 [AetherGlass](https://github.com/J-x-Z/AetherGlass)，渲染由 Metal、OpenGL 或 OpenGL ES 完成。运行时无需联网。

- 在 [field/chime.aeth](field/chime.aeth) 调整触发时间和脉冲曲线，在 [gpu/chime.glsl](gpu/chime.glsl) 调整各个场景的运动。
- [scenes.json](scenes.json) 保存场景清单、取景、亮度和粒子数量。[tools/join.py](tools/join.py) 将材质和场景路由组装成原生渲染器需要的数据。
- [Plyra 扩展](plyra/README.md) 导出 Godot GDExtension 和 C 接口，可取样 22 款场景的驱动数据。

## 本地构建

各平台使用 AetherLang 0.3.2 和 Python 3。先确保 `aethc` 在 PATH 中。构建脚本只生成本地文件。

**macOS** 需要 Apple Silicon 与 Xcode 命令行工具。

```sh
bash build.sh build/mac
bash tests/gallery.sh build/mac
bash tests/chime.sh build/mac
```

画廊集成测试会短暂显示测试窗口并使用独立偏好设置。时钟测试对比离屏 Metal 帧。

**Windows** 在已配置 Windows SDK 的 x64 Native Tools 命令提示符中运行。

```bat
windows\build.cmd
"build\Aether Veil.exe" --self-check
```

自检使用本次登录的图形会话，在临时目录验证自启开关。结果写入当前目录的 `veil-check.log`。

**Android** 需要 JDK 17、SDK 36、Build Tools 36.0.0、NDK r28 或更新版本。设置 `ANDROID_HOME`、`ANDROID_NDK_HOME` 和 `JAVA_HOME`。默认使用本地 Android 调试签名。自有发布密钥可通过 `VEIL_KEYSTORE`、`VEIL_KEY_ALIAS`、`VEIL_KEY_PASS` 指定。

```sh
bash android/build.sh build/phone
bash android/build.sh build/phone-qa --test
```

第二个命令生成独立的测试包，包名以 `.qa` 结尾。安装测试包后可运行以下检查。

```sh
adb shell am instrument -w studio.fallenstar.aetherveil.qa/studio.fallenstar.aetherveil.Check
```

## 许可

Aether Veil 采用 [MIT 许可](LICENSE)。J-x-Z 在此项目中以 MIT 许可提供源自其 Plyra Mobile 的场、材质和接口适配代码。[AetherLang](AetherLang-LICENSE) 与 [AetherGlass](glass/LICENSE) 组件保留 Apache-2.0 许可，详见 [来源与改动](glass/SOURCE.txt) 和 [NOTICE](glass/NOTICE)。Godot 接口头文件保留 Godot 的 MIT 许可声明。
