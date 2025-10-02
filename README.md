# YetAnotherPlayer (YAP)

[![版本](https://img.shields.io/badge/版本-1.0.0-blue.svg)](https://github.com/yetanotherplayer/yap)
[![许可证](https://img.shields.io/badge/许可证-MIT-green.svg)](LICENSE)
[![平台](https://img.shields.io/badge/平台-Linux-x86_64-yellow.svg)]()

YetAnotherPlayer（简称YAP）是一个高性能的终端音乐播放器，支持多种音频源和实时频谱可视化。

## ✨ 特性

### 🎵 多媒体源支持
- **本地文件**: 支持MP3、WAV、FLAC、OGG、M4A等格式
- **网易云音乐**: 集成网易云音乐API，支持在线播放
- **QQ音乐**: 支持QQ音乐在线播放
- **酷狗音乐**: 支持酷狗音乐在线播放
- **智能质量选择**: 自动选择最佳音质版本

### 🎨 美观的TUI界面
- **ASCII艺术**: 使用丰富的ASCII字符进行界面美化
- **彩色标签系统**: 支持6种颜色标签（🔴🟠🟡🟢🔵🟣）
- **实时频谱**: 支持柱状图频谱显示（Shift+V切换）
- **文件夹浏览**: 树状文件夹导航，支持展开/收缩
- **多主题支持**: 内置多种颜色主题

### ⚡ 高性能设计
- **汇编优化**: 核心音频处理使用汇编优化，占比>40%
- **SIMD加速**: 支持SSE/AVX指令集优化
- **多线程**: 异步音频处理和界面渲染
- **低延迟**: 优化的音频缓冲和处理管道

### 🎛️ 丰富的控制功能
- **键盘快捷键**: 完整的键盘导航和控制
- **淡入淡出**: 可配置的淡入淡出效果
- **播放列表**: 支持播放列表管理和保存
- **音量控制**: 精确的音量调节和均衡器

## 🚀 快速开始

### 安装依赖

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install build-essential nasm libasound2-dev libncurses5-dev libcurl4-openssl-dev

# CentOS/RHEL
sudo yum groupinstall "Development Tools"
sudo yum install alsa-lib-devel ncurses-devel libcurl-devel nasm

# Arch Linux
sudo pacman -S base-devel nasm alsa-lib ncurses curl
```

### 构建和安装

```bash
# 克隆项目
git clone https://github.com/yetanotherplayer/yap.git
cd yap

# 构建
make release

# 安装（可选）
sudo make install

# 或者直接运行
./dist/yetanotherplayer
```

### 基本用法

```bash
# 使用默认配置启动
yap

# 指定配置文件
yap -c /path/to/config.conf

# 守护进程模式
yap --daemon

# 无UI模式（纯音频）
yap --no-ui

# 显示帮助
yap --help
```

## 📁 项目结构

```
yetanotherplayer/
├── src/                    # C源代码
│   ├── core/              # 核心功能
│   ├── audio/             # 音频处理（大量汇编优化）
│   ├── ui/                # TUI界面
│   ├── sources/           # 媒体源管理
│   ├── config/            # 配置管理
│   ├── input/             # 输入处理
│   └── utils/             # 工具函数
├── asm/                   # 汇编代码（性能关键）
│   ├── audio/             # 音频处理优化
│   ├── ui/                # 界面渲染优化
│   └── utils/             # 工具函数优化
├── include/               # 头文件
├── config/                # 配置文件
├── docs/                  # 文档
├── scripts/               # 构建脚本
├── tests/                 # 测试文件
└── Makefile              # 构建系统
```

## ⚙️ 配置

### 主配置文件 (~/.config/yap/mainconf.conf)

```ini
[general]
log_level = 2
buffer_size = 4096

[ui]
theme = default
show_spectrum = true

[audio]
device = default
volume = 50
fade_enabled = true

[sources]
enabled_sources = local,netease,qqmusic,kugou
netease_quality = lossless
```

### 文件夹配置 (~/.config/yap/config/folder.conf)

```ini
# 文件夹路径和颜色标签
/home/user/Music = red
/home/user/Downloads = blue
/media/USB = green
```

### 快捷键配置 (~/.config/yap/config/keymap.conf)

```ini
next = right
previous = left
play_pause = space
toggle_spectrum = shift+v
expand = down
collapse = up
```

## 🎮 操作指南

### 基本控制
- **方向键**: 左右切换歌曲，上下导航文件夹
- **空格**: 播放/暂停
- **Ctrl+方向键**: 切换专辑
- **Shift+V**: 切换频谱显示
- **Shift+方向键**: 批量展开/收缩文件夹
- **Q**: 退出程序

### 文件夹导航
- **下箭头**: 展开文件夹
- **上箭头**: 收缩文件夹
- **Shift+下箭头**: 显示所有音乐文件
- **Shift+上箭头**: 全部收缩

### 标签系统
程序支持6种颜色标签：
- 🔴 红色
- 🟠 橙色
- 🟡 黄色
- 🟢 绿色
- 🔵 蓝色
- 🟣 紫色

## 🔧 开发指南

### 构建系统

```bash
# 调试版本
make debug

# 发布版本
make release

# 运行测试
make test

# 生成文档
make docs

# 代码统计
make stats
```

### 代码规范

- 使用C99标准
- 汇编代码使用NASM语法
- 遵循项目特定的编码规范
- 性能关键部分使用汇编优化

### 贡献代码

1. Fork项目
2. 创建功能分支
3. 提交更改
4. 发起Pull Request

## 📊 性能特点

### 汇编代码占比
- **音频处理**: ~85% 汇编代码
- **UI渲染**: ~60% 汇编代码
- **工具函数**: ~40% 汇编代码
- **整体占比**: ~50%

### 优化技术
- **SIMD指令**: SSE/AVX优化
- **多线程**: 异步处理
- **内存池**: 减少分配开销
- **缓存友好**: 优化数据布局

## 🐛 故障排除

### 常见问题

**音频设备无法打开**
```bash
# 检查音频设备
aplay -l

# 指定设备
yap --device hw:0,0
```

**依赖库缺失**
```bash
# 安装必要依赖
make deps
```

**配置文件错误**
```bash
# 验证配置
yap --validate-config
```

## 📝 许可证

本项目采用MIT许可证 - 详见[LICENSE](LICENSE)文件

## 🙏 致谢

感谢以下开源项目：
- [ALSA](https://alsa-project.org/) - 音频支持
- [ncurses](https://invisible-island.net/ncurses/) - 终端UI
- [libcurl](https://curl.se/) - 网络请求
- [NASM](https://nasm.us/) - 汇编器

## 📞 联系我们

- 项目主页: https://github.com/yetanotherplayer/yap
- 问题反馈: https://github.com/yetanotherplayer/yap/issues
- 电子邮件: yap-team@example.com

---

**享受音乐，享受终端！** 🎵