# Fcitx5 输入计数器

[English](README.md) | 简体中文

为 Fcitx5 添加每日输入计数，记录打字数

一个 Fcitx5 插件，在 Fcitx 状态栏添加一个“输入计数器”按钮。内置 Qt 统计窗口。

- 统计 Fcitx 输入法发出的 `InputContextCommitString` 和 `InputContextCommitStringWithCursor` 事件。
- 统计 Fcitx 直接传递给应用的可打印按键，包括普通英文直输。
- 对每个提交事件的文本，按 UAX #29 定义的 Unicode 扩展字素簇计数，包括空白字符和标点。例如，`👨‍👩‍👧‍👦` 计为一个字素簇。
- 计数先缓存在内存中，每 60 秒、插件关闭时，以及点击统计按钮时写入数据库。

## 游戏输入排除

游戏输入排除默认开启。来自已识别游戏输入上下文的可打印原始按键和输入法提交文本都不会计数。避免游玩游戏时造成错误记录。

- 输入框获得焦点时，插件只查找同名的运行中进程，从它们的环境变量里读取 Steam AppID。不会读取其他进程的环境变量，也没有后台轮询。
- 第一次在某个 Steam 应用里输入时，会弹通知询问它是不是游戏。确认后，这个游戏和它启动的所有程序都不计数；游戏运行期间，其他应用照常计数。
- 如果输入上下文没有程序名，会弹通知询问这是不是你的游戏，选择在该输入上下文关闭前有效。
- 没有回答之前照常计数；关掉的询问在 Fcitx 重启前不会再弹。
- 选择保存在统计数据库里，可以在统计窗口的“游戏”按钮中修改或删除。

可以通过 Fcitx 插件配置界面修改设置，也可以编辑 `~/.config/fcitx5/conf/inputcounter.conf`（遵循 `$XDG_CONFIG_HOME` 设置）：

要识别程序，请让目标应用的输入框获得焦点，然后在以下命令的输出中查找 `focus:1`：

```sh
busctl --user call org.fcitx.Fcitx5 /controller org.fcitx.Fcitx.Controller1 DebugInfo
```
## 构建

```sh
cmake --preset release
cmake --build --preset release
```

构建依赖：CMake（>= 3.21）、Ninja、Fcitx5Core 和 Fcitx5Utils（>= 5.1.13）、ICU、SQLite3、Qt6 DBus 和 Widgets，以及 Gettext。

> [!WARNING]
> 需要 Fcitx5 **5.1.13 或更高版本**。自带旧版 Fcitx5 的发行版（例如 Ubuntu 24.04 LTS、Debian 13）无法编译本项目，请使用提供新版 Fcitx5 的发行版（Ubuntu 26.04+、Arch、Fedora 等）或先升级 Fcitx5。

## 安装

### Arch Linux（AUR）

使用 AUR 助手安装 [`fcitx5-input-counter`](https://aur.archlinux.org/packages/fcitx5-input-counter)，例如：

```sh
paru -S fcitx5-input-counter
```

插件库必须安装到 Fcitx 插件目录。常规系统安装命令如下：

```sh
sudo cmake --install build-release
fcitx5 -r
```

如需在开发时候生成：

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

| 路径 | 内容 |
| --- | --- |
| `src/common` | 插件和查看器共用的类型与 D-Bus 名称 |
| `src/core` | 计数、SQLite 存储和 Steam 游戏检测 |
| `src/addon` | Fcitx 插件：事件、设置、通知和 D-Bus 服务 |
| `src/viewer` | Qt 统计查看器 |
| `tests` | 单元测试 |

请使用仓库里的 `.clang-format` 配合 `clang-format` 格式化。
