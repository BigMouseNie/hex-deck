# Hex Deck

Windows 桌面上的 32 位无符号整数编辑器。修改十六进制、十进制或二进制中的任意一项，其他两项会立即同步。

![Hex Deck 深色主题](docs/dark.png)

## 使用

- 十六进制接受 1 到 8 位数字，可带 `0x` 前缀。十进制范围为 `0` 到 `4294967295`。
- 单击位格始终翻转该位。位号从右向左为 0 到 31，每 4 位下方显示对应的十六进制数字。
- 在二进制面板内拖动可框选。复制模式在松开时按从高位到低位的顺序复制，保留前导零。置 0、置 1、置反模式会实时预览。
- 拖回起点、让选框离开整排位格或按 `Esc` 可取消选择。空选区不会改写剪贴板。
- 左移和右移每次移动一位，默认补零。开启旋转可循环移位。清零后取反可得到 `0xFFFFFFFF`。
- 在[主题菜单](docs/themes.png)中可选择深色、浅色、深海、冰川、暮紫、樱花、琥珀或抹茶。偏好保存在 `%LOCALAPPDATA%\HexDeck\theme.txt`。

## 构建和测试

目标环境为 64 位 Windows 10 或 11，需 .NET Framework 4.8 或更高版本。在项目根目录打开 PowerShell，运行以下命令。

```powershell
.\build.ps1 -Test
.\bin\HexDeck.exe
```

脚本使用系统自带的 .NET Framework C# 编译器，无需下载 NuGet 包。省略 `-Test` 可只构建程序。分发时只需复制 `bin\HexDeck.exe`。也可以用 Visual Studio 打开 `src\HexDeck.csproj`，需安装 .NET 桌面开发工具和 .NET Framework 4.8 目标包。

启动时可传入一个十进制初始值，例如 `.\bin\HexDeck.exe 255`。

## 项目结构

- `src/BitOperations.cs` 负责输入解析、移位、刷子运算和二进制复制。
- `src/BitSelection.cs` 负责位格坐标、框选和按下时的数值快照。
- `src/ThemePalette.cs` 定义主题配色和持久化标识。
- `src/MainWindow*.cs` 负责 WPF 界面、输入事件和主题。
- `tests/Tests.cs` 覆盖全部刷子和起止位组合、单击、取消、数值边界和界面同步。测试会在 `bin/` 下生成八套主题和设置菜单的预览图。
- `scripts/make-icon.ps1` 可重新生成 `assets/` 中的多尺寸图标。
