[English](README.md) · **简体中文**

# 星环蛇

在 FoloToy AI Passport 上，用三个按键带小蛇绕过星星，再咬住自己的身体闭环。圈满十颗星就能点亮星图，全程离线，无需配网。

| 首页 | 开局 | 首次收星 | 暂停 |
| --- | --- | --- | --- |
| ![首页](assets/screens/0.png) | ![开局](assets/screens/1.png) | ![收星](assets/screens/2.png) | ![暂停](assets/screens/3.png) |

截图由游戏的 LVGL 绘制代码在桌面模拟器上生成。[封面插画](assets/cover.png)由 AI 生成。

## 玩法

- 首页长按确定切换语言。上下键切换逐步或自动模式，按确定开始。
- 以蛇头朝向为准，上键左转，下键右转。逐步模式中，转弯同时前进一格，按确定直走一格。第一颗星可以先按一次下键，再分四次按确定，每走一格再按下一次。
- 自动模式会自行前进，每收一颗星就会加速。按确定暂停或继续，长按确定回首页。通关或失败后按确定重开。
- 一圈收一、二、三颗星分别得 100、400、900 分。闭环部分会成为新的蛇身，吃苹果能增加长度。碰到星星、撞墙或圈空都会结束本局。两种模式分别保存本地最高分。

## 构建

准备 ESP32-C3 的 [ESP-IDF 5.5.3 环境](docs/development/engineering/environment-setup.zh_CN.md)并激活，在仓库根目录选择一条命令执行。构建另一版前请先另存合并固件。

```sh
./tools/validate.sh
STAR_COIL_LANGUAGE=en ./tools/validate.sh
```

第一条命令默认中文，第二条默认英文，均生成 `build/FoloToy-AI-Passport-full.bin`。安装前请阅读[烧录与存储说明](docs/development/engineering/firmware-layout.zh_CN.md)。

[游戏核心](main/coil.c)可独立运行[主机测试](tests/test_coil.c)。固件只编入游戏和底层驱动，平台示例保留用于回归测试。硬件底座来自 [FoloToy AI Passport](https://github.com/FoloToy/ai-passport)，遵循 [MIT 许可证](LICENSE)。16 像素字库使用 lv_font_conv 1.5.3 从 Noto Sans CJK SC Regular 提取可打印 ASCII 和[所需字符](assets/symbols.txt)，遵循 [SIL 开放字体许可证](assets/OFL.txt)。
