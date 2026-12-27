# 第三方组件说明

本仓库的原创固件、硬件设计和文档以根目录 [LICENSE](LICENSE) 中的 MIT License 发布。以下内容另有许可或来源说明。

## GNU Unifont 字体子集

[字体源目录](firmware/tools/font_source/) 保存了 GNU Unifont 的字符子集、来源和许可证文本。[点阵表](firmware/src/display_font.h) 由该子集生成，仅包含 [OLED 驱动](firmware/src/display.c) 所需的字符。

原字体版权与许可信息见 [COPYRIGHT.txt](firmware/tools/font_source/COPYRIGHT.txt) 和 [OFL-1.1.txt](firmware/tools/font_source/OFL-1.1.txt)。该字体软件按 SIL Open Font License 1.1 分发。

## 器件资料与商标

文档中的 STC、TI、Solomon Systech、ST、AO 等名称及链接指向的器件数据手册仅用于说明硬件兼容性和寄存器依据，相关名称和资料的权利归各自权利人所有。

## Proteus 的 ADS1115 模型

[TEPADS1115.DLL](simulation/proteus/TEPADS1115.DLL) 是 The Engineering Projects 的 ADS1115 16-Bit ADC Module V1.0 模型。仿真工程使用其中的 `ADS1115ADVTEP`。文件按原样随示例工程提供，第三方模型的权利归原作者，项目的 MIT 许可仅适用于原创部分。

- [模型作者页面](https://www.theengineeringprojects.com/2026/10/ads1115-adc-library-for-proteus-v1-0.html)
- [仿真操作说明](simulation/README.md)
- 文件大小为 333,824 字节，SHA-256 为 `a4a770826922e1ed258f1cd523d7600f3dfc238c9152fa412fd76a26dd2b2d63`。

运行仿真需要本机安装支持该电路的 Proteus Professional。
