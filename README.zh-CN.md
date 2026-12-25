# Fcitx5 输入计数器

[English](README.md) | 简体中文

一个 Fcitx5 插件，用于统计已提交文本中的 Unicode 扩展字素簇，并将每小时的统计总数保存到本地 SQLite 数据库。

插件会在 Fcitx 状态栏添加一个“输入计数器”按钮。点击后打开 Qt 统计窗口，显示总计、今日、最近 24 小时和最近 7 天的输入量，以及最近 24 小时、7 天、30 天、12 个月或所有记录年份的柱状图。最近 7 天的图表按每 6 小时分组。

自定义图表支持指定开始时间、结束时间，以及从小时到月的统计粒度。窗口也支持清空全部统计记录。

- 统计 Fcitx 输入法发出的 `InputContextCommitString` 和 `InputContextCommitStringWithCursor` 事件。
- 统计 Fcitx 直接传递给应用的可打印按键，包括普通英文直输。
- 对每个提交事件的文本，按 UAX #29 定义的 Unicode 扩展字素簇计数，包括空白字符和标点。例如，`👨‍👩‍👧‍👦` 计为一个字素簇。
- 计数先缓存在内存中，每 60 秒、插件关闭时，以及点击统计按钮时写入数据库。

## 游戏输入排除

游戏输入排除默认开启。来自已识别游戏输入上下文的可打印原始按键和输入法提交文本都不会计数.

- 收集带有同一 Steam AppID 的所有进程可执行名称，并与 Fcitx 输入上下文提供的程序名精确匹配，因此支持一个游戏的多个进程和窗口。
- 切换到浏览器、聊天软件或其他能识别程序名的非游戏应用后，即使游戏仍在后台运行，也会恢复正常计数。
- 如果输入上下文的程序名为空，则以匹配的 Steam 游戏是否正在运行为兜底，排除该上下文；此兜底功能可以关闭。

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

## 开发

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

代码使用仓库里的 `.clang-format` 配合 `clang-format` 格式化。
