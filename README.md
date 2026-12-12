# 造物主的桌面 · Creator’s Desk

书桌上住着 62 个小人。你一关灯，他们的城市就入夜了。

**[下载 Windows 试玩版](https://github.com/liangZ2six/creators-desk-game/releases/latest/download/CreatorsDesk-Windows-x64.zip)** · [查看版本与校验值](https://github.com/liangZ2six/creators-desk-game/releases/latest)

![台灯、书本和咖啡杯之间的小镇](docs/desktop.png)

## 第一次玩

1. 在 64 位 Windows 电脑上下载 `CreatorsDesk-Windows-x64.zip`，解压后双击 `CreatorsDesk.exe`。不需要安装开发工具。程序未签名，建议核对发行页上的 SHA-256，或从源码构建。
2. 先点一下绿灯罩，按 `3` 吹一阵风，再把鼠标停在街上。等广场动工后，拖动视角看看小镇在观察什么。
3. 想先看完整故事就按 `D`，演示时长 48 秒。按 `R` 从头再玩。

| 操作 | 效果 |
| --- | --- |
| 左键拖动、右键拖动、滚轮 | 旋转、平移、缩放 |
| 双击地面、Home | 靠近、恢复视角 |
| 1、2、3、4 | 开关灯、倒水、吹风、蚂蚁过境 |
| 空格、M、H | 暂停、静音、隐藏界面 |
| F、F1、Esc | 全屏、帮助、退出当前模式 |

在 Windows 11 x64 上测试。界面使用简体中文，需要系统支持中文显示。程序离线运行，不需要相机或麦克风。小镇的活动和建造按预设规则模拟。进度只在内存中保留，关闭后重置，无存档需要备份。

## 从源码运行

使用 Windows、Git for Windows 的 Git Bash 和系统自带的 Direct3D 11 组件。首次构建会下载并校验 LLVM-MinGW 20261202 和 FFmpeg 9.1，共约 296 MiB。压缩包和解压目录仅写入项目内的 `tools/`，构建结果在 `build/`。

```bash
git clone https://github.com/liangZ2six/creators-desk-game.git
cd creators-desk-game
sh scripts/tools.sh
sh scripts/check.sh
```

检查结束时的 `check: OK` 后面是生成目录，在其中打开 `CreatorsDesk.exe`。日后只想重新编译并启动，可以执行：

```bash
bin=$(sh scripts/build.sh) && "$bin/CreatorsDesk.exe"
```

`src/play.h` 控制互动和镜头，`src/life.h` 处理居民行为，`src/city.h` 和 `src/props.h` 构建场景，`src/sound.h` 合成配乐和音效。想换掉小镇的一条规则，可以从 `Play::tick` 开始。内置演示的基础字幕版本可以通过 `bash scripts/record.sh "$bin/CreatorsDesk.exe" "$(mktemp -d build/film-XXXXXXXX)"` 导出。

## License

[MIT](LICENSE) · Copyright 2026 liangZ2six
