[English](README.md) · **简体中文**

# 星环蛇

在 FoloToy AI Passport 上，用三个按键带小蛇收集十颗星。休闲模式可以直接吃星，也可以咬住蛇身圈住多颗星，获得更高分。全程离线，无需配网。

| 首页 | 开局 | 首次收星 | 暂停 |
| --- | --- | --- | --- |
| ![首页](assets/screens/0.png) | ![开局](assets/screens/1.png) | ![收星](assets/screens/2.png) | ![暂停](assets/screens/3.png) |

截图由游戏的 LVGL 绘制代码在桌面模拟器上生成。[封面插画](assets/cover.png)由 AI 生成。

## 玩法

- 首页按确定直接进入休闲模式，也可用上下键选择挑战。首页长按确定切换语言。
- 以蛇头朝向为准，上键左转，下键右转。吃苹果能增加长度。圈住一颗星得 100 分，两颗得 400 分。三种模式分别保存最高分。
- **休闲模式**自动慢行，穿过屏幕边缘会从对面出现。直接吃星得 30 分，圈空只会缩短蛇身。开局三条命，只有碰到红叉才扣命。还有余命时按确定继续。
- **逐步挑战**和**自动挑战**都需要圈星，撞墙、直接碰星或圈空会结束本局。逐步挑战每按一次走一格，上下键转弯，确定直走。试试先按一次下键，再按四次确定，圈住第一颗星。
- 休闲模式和自动挑战中，按确定暂停或继续。长按确定回首页，结束后按确定重开。

## 构建

准备 ESP32-C3 的 [ESP-IDF 5.5.3 环境](docs/development/engineering/environment-setup.zh_CN.md)并激活，在仓库根目录选择一条命令执行。构建另一版前请先另存合并固件。

```sh
./tools/validate.sh
STAR_COIL_LANGUAGE=en ./tools/validate.sh
```

第一条命令默认中文，第二条默认英文，均生成 `build/FoloToy-AI-Passport-full.bin`。安装前请阅读[烧录与存储说明](docs/development/engineering/firmware-layout.zh_CN.md)。

[游戏核心](main/coil.c)可独立运行[主机测试](tests/test_coil.c)。固件只编入游戏和底层驱动，平台示例保留用于回归测试。硬件底座来自 [FoloToy AI Passport](https://github.com/FoloToy/ai-passport)，遵循 [MIT 许可证](LICENSE)。16 像素字库使用 lv_font_conv 1.5.3 从 Noto Sans CJK SC Regular 提取可打印 ASCII 和[所需字符](assets/symbols.txt)，遵循 [SIL 开放字体许可证](assets/OFL.txt)。
