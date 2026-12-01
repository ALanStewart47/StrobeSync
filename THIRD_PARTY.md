# 第三方声明

StrobeSync 自身采用 [MIT 许可证](LICENSE)。Windows 参考发行包使用以下独立分发的运行库。

## Qt 6.11.2

Qt Core、Qt Gui、Qt Widgets 和 Windows 平台插件由 The Qt Company Ltd. 及其他贡献者提供。本包使用 Qt 的 LGPLv3 许可选项，通过 DLL 动态链接。用户可以替换兼容的 Qt 库，亦可为调试对库的修改而进行逆向工程。随包提供 [GNU LGPL v3](licenses/LGPL-3.0.txt) 和 [GNU GPL v3](licenses/GPL-3.0.txt) 文本。

参考构建使用官方 MinGW x64 桌面套件。对应版本的 Qt Base 源码可从同版子模块归档中取得，文件名为 `qtbase-everywhere-src-6.11.2.tar.xz`。发行 ZIP 的 `licenses/qtbase-6.11.2.spdx` 记录了套件源码提交、构建信息和第三方组件。[Qt 6.11.2 源码归档](https://download.qt.io/archive/qt/6.11/6.11.2/submodules/)

Qt Base 所用第三方代码的版权声明和许可文本见 [Qt 6.11.2 组件声明](licenses/Qt-6.11.2-notices.txt)。该文件保留了官方 Qt Core、Qt Gui 和 Qt Widgets 文档中的归属与许可文本，覆盖的组件包括 PCRE2、FreeType、HarfBuzz、libpng 和 zlib。[Qt 第三方组件文档](https://doc.qt.io/qt-6/licenses-used-in-qt.html)

## MinGW-w64 与 GCC 13.1

Windows 包含 `libstdc++-6.dll`、`libgcc_s_seh-1.dll` 和 `libwinpthread-1.dll`。`licenses/gcc/` 包含 GCC 许可和 GCC Runtime Library Exception，`licenses/winpthreads/` 与 `licenses/mingw-w64/` 包含编译器套件随附的项目声明。打包脚本从实际使用的 MinGW 工具链复制这些文本。[GCC 13.1.0 源码](https://gcc.gnu.org/pub/gcc/releases/gcc-13.1.0/) · [MinGW-w64 源码](https://www.mingw-w64.org/source/)

发布其他 Qt 或编译器版本时，请将相应版本的许可、第三方声明和对应源码位置一起更新。
