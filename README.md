# StrobeSync

StrobeSync 是给工业视觉光源控制器开发者和客户使用的离线桌面计算器。输入相机实际帧率、分时通道数和光源脉宽，即可看到相机相邻触发的最小间隔、外部触发频率上限，以及光源频闪的占空比。程序用 C++17、Qt 6 Widgets 和 QPainter 编写。

![StrobeSync 默认参数下的三轨时序图](docs/images/dashboard.png)

## Windows 快速使用

1. 将 `StrobeSync-0.1.0-windows-x64.zip` **完整解压**到本地文件夹。
2. 双击 `StrobeSync.exe`。将同目录的 DLL、`qt.conf` 和 `platforms/` 保留在原位。运行所需的 Qt 和 MinGW 库已经随包提供。
3. 拖动滑块，或在数字框内输入参数。通道按钮控制一次外部触发要连续拍摄几帧。
4. 在右上角切换**理论时序**与**推荐时序**。将鼠标移至脉冲，可读到信号、通道、上升沿、下降沿和真实脉宽。

初始参数为 60 FPS、2 路、1.0 ms。理论时序中，相机触发间隔为 **16.67 ms**，外部触发上限为 **30.0 Hz**。切到推荐时序后，每个相机脉冲都留出 5% 频率余量，两项分别变为 **17.54 ms** 和 **28.5 Hz**。完整算例和告警边界见[时序与单位](docs/timing.md)。

## 从源码构建

需要 CMake 3.21 或更新版本、C++17 编译器及 Qt 6.5 或更新版本的桌面开发套件。默认构建还会使用 Qt Test。Windows 首版使用 Qt 6.11.2 和官方配套的 MinGW 13.1 x64。

```sh
cmake -S . -B build/desktop -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop
ctest --test-dir build/desktop --output-on-failure
```

在对应的 Qt 开发环境中运行上述命令。使用 Qt Online Installer 时，可在配置命令中增加 `-DCMAKE_PREFIX_PATH="<Qt 桌面套件目录>"`。Windows 便携包的构建脚本、平台运行路径和贡献流程见[构建与贡献指南](CONTRIBUTING.md)。

## 仓库结构

```text
src/
  core/       计算公式、输入范围和脉冲时间表，使用标准 C++
  ui/         桌面控件、绘图、坐标换算和悬停交互
  main.cpp    应用入口
resources/    应用图标、界面样式和 Windows 资源
tests/        公式、输入联动、告警和高 DPI 图形测试
scripts/      Windows 打包与已解压程序的独立启动检查
docs/         时序说明和真实界面截图
licenses/     随二进制分发的第三方许可文本
```

## 许可证

StrobeSync 原创代码、图标和项目文档采用 [MIT 许可证](LICENSE)。Windows 包动态链接 Qt，并包含 MinGW 运行库。随附组件的版权、许可证和对应源码见[第三方声明](THIRD_PARTY.md)。
