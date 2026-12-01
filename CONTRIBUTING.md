# 构建与贡献

## 开发环境

源码共用 C++17、CMake 和 Qt 6 Widgets。推荐使用 Qt 自带的桌面套件和匹配的编译器。公式位于 `src/core/`，该目标不链接 Qt。窗口通过计算模块取得同一份时序结果，`src/ui/waveform.cpp` 用逻辑像素处理绘制和鼠标位置。

修改计算行为时，同步更新 `docs/timing.md` 和对应的边界测试。修改绘图时，检查窄脉冲、右侧裁剪、四通道标注，以及窗口跨 DPI 缩放后的悬停读数。

## Windows 免安装包

在仓库根目录打开 PowerShell。以下路径为一套 Qt Online Installer 安装示例，可替换成自己的套件目录。脚本使用 CMake、CTest、Ninja 和 MinGW 版 Qt。

```powershell
.\scripts\package-windows.ps1 -QtRoot 'D:\Qt\6.11.2\mingw_64' -MingwRoot 'D:\Qt\Tools\mingw1310_64' -Ninja 'D:\Qt\Tools\Ninja\ninja.exe'
```

脚本构建 Release，执行四档缩放测试，调用 `windeployqt`，将运行库和许可声明打进 ZIP，再从临时目录解压启动。通过检查的产物写入 `dist/StrobeSync-<版本>-windows-x64.zip`。构建中间文件位于 `build/windows-release/`。

可在另一台 Windows x64 机器上使用以下命令复验。运行检查只需要 PowerShell 和 ZIP。脚本用只含系统目录的 PATH 启动原生窗口，并核对实际加载的 Qt、平台插件和 MinGW DLL 路径。

```powershell
.\scripts\test-portable.ps1 -Archive '.\dist\StrobeSync-0.1.0-windows-x64.zip'
```

进行现场验收时，把 ZIP 复制到未装 Qt 的离线 Windows 电脑，完整解压，双击 EXE。在显示设置的 100%、125%、150%、200% 下检查 4 路通道标签、刻度、尺寸箭头和 50 µs 脉冲提示。双显示器可把已经打开的窗口直接移到另一块屏幕复验。

## macOS 与 Linux

安装 Qt 桌面开发包、Qt Test、CMake、Ninja 和系统 C++ 编译器。Linux 桌面需要图形会话和中文字体，可使用 Noto Sans CJK SC。在本机运行 README 的 CMake 命令。macOS 的构建产物为 `build/desktop/StrobeSync.app`，Linux 的为 `build/desktop/StrobeSync`。首版发行包面向 Windows x64。

## 测试与截图

`ctest --test-dir build/desktop --output-on-failure` 会在 1、1.25、1.5、2 倍渲染比例下运行同一组 Qt Test。测试覆盖跨组脉冲间隔、通道顺序、5% 余量、阈值相等、重叠、表单联动、小窗换行和从实际渲染像素触发的悬停读取。

设置环境变量 `STROBESYNC_SCREENSHOTS` 为输出目录后再运行测试，可保存默认、告警和窄窗预览。Windows 原生字体的截图可在已将 Qt 与 MinGW 的 `bin` 加入 PATH 的开发终端中运行 `build/windows-release/strobesync_tests.exe` 生成。

## 提交变更

请在变更说明里写清可复现的参数组合、理论或推荐基准、预期结果及测试平台。提交源码和需要更新的界面截图，构建目录与发行 ZIP 由脚本重新生成。应用原创部分采用 [MIT 许可证](LICENSE)，随包运行库另见[第三方声明](THIRD_PARTY.md)。
