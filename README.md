# Hex Deck

基于 C++17 和 Win32 的 32 位无符号整数编辑器。修改十六进制、十进制或二进制中的任意一项，其他两项会立即同步。

![Hex Deck 深色主题](docs/dark.png)

## 下载与运行

适用于 Windows 10 / 11 x64。在 [GitHub Actions](https://github.com/BigMouseNie/hex-deck/actions/workflows/windows.yml) 中选择 main 分支最近一次成功的原生构建，下载 `HexDeck-windows-x64`，解压后运行 `HexDeck.exe`。程序可单文件运行。

## 使用

- 点击右上角图钉可切换窗口置顶。高亮表示已置顶，重新启动时默认关闭。
- HEX、DEC、BIN 分别对应十六进制、十进制、二进制。Copy 复制选区，Set 0 和 Set 1 设置选中位，Flip 翻转选中位。Clear 清零，NOT 翻转全部位。

- 十六进制接受 1 到 8 位数字，可带 `0x` 前缀。十进制范围为 `0` 到 `4294967295`。
- 单击位格始终翻转该位。位号从右向左为 0 到 31，每 4 位下方显示对应的十六进制数字。
- 在二进制面板内拖动可框选。复制模式在松开时按从高位到低位的顺序复制，保留前导零。置 0、置 1、置反模式会实时预览。
- 拖回起点、让选框离开整排位格或按 `Esc` 可取消选择。空选区不会改写剪贴板。
- 左移和右移每次移动一位，默认补零。开启旋转可循环移位。清零后取反可得到 `0xFFFFFFFF`。
- 在[主题菜单](docs/themes.png)中可选择深色、浅色、深海、冰川、暮紫、樱花、琥珀或抹茶。偏好保存在 `%LOCALAPPDATA%\HexDeck\theme.txt`。

## 构建和测试

安装 64 位 MinGW-w64，将 `g++` 和 `windres` 加入 PATH。双击项目根目录的 `build.cmd` 即可编译。编译全程使用 CMD，不需要 PowerShell。也可以在 CMD 中运行以下命令来构建并测试。

```bat
.\build.cmd -Test
.\bin\HexDeck.exe
```

省略 `-Test` 可只构建程序。启动时可传入十进制初始值，例如 `.\bin\HexDeck.exe 255`。另见[浅色主题预览](docs/light.png)。

## 项目结构

- `src/editor.hpp` 负责输入解析、位运算、单击与二维框选。
- `src/main.cpp` 负责窗口消息、窗口置顶、输入联动、剪贴板、主题和 GDI 绘制。
- `src/rounded.hpp` 实现圆角抗锯齿。
- `src/hexdeck.rc` 将图标和 DPI 清单嵌入可执行文件。
- `tests/tests.cpp` 验证 4,096 种拖选组合、回拖取消、数值边界、控件联动和反复绘制后的 GDI 对象数。
- `scripts/make-icon.ps1` 可重新生成 `assets/` 中的多尺寸图标。

## 许可证

[MIT](LICENSE)
