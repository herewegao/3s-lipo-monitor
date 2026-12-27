# 固件验证

[返回固件说明](../README.md) · [烧录版本及 SHA-256](verification.json) · [实板串口样本](serial.txt)

## 在电脑上运行

需要 Python 3.9 或更高版本和 C 编译器。在仓库根目录运行以下任一条命令。第一条自动查找编译器，第二条手动指定可执行文件路径。

```powershell
python firmware/tests/run.py
python firmware/tests/run.py --cc 'D:\tcc\tcc.exe'
```

[运行脚本](run.py) 将源码复制到临时目录，替换 8051 的寄存器、存储区关键字、中断声明和显示输出钩子，再编译运行以下四组测试。测试结束后，临时文件自动清理。

| 用例 | 覆盖内容 | 本版 Tiny C Compiler 断言次数 |
| --- | --- | ---: |
| [test_battery.c](test_battery.c) | 分压换算、阈值边界、三组确认和故障处理 | 84 |
| [test_auto_save.c](test_auto_save.c) | 按下加值、延时保存、计时回绕和保存失败 | 42 |
| [test_click.c](test_click.c) | 消抖、快速点击排队和后台串口发送 | 29 |
| [test_display.c](test_display.c) | 中文显示、像素位置、局部刷新和 I²C 无应答 | 7877 |

显示断言次数包含逐列检查。主机测试使用模拟的外设读写，实际电压误差、负载电流能力和继电器动作仍需在目标板上测量。

## 实板构建记录

Keil C51 编译通过，0 错误、0 警告，程序 6920 字节，内部数据约 153.5 字节，XRAM 96 字节。[校验记录](verification.json) 中的源码文件名以 [src](../src/) 为基准，实板 [HEX](../3s-lipo-monitor.hex) 的 SHA-256 为 `d04ee8001fb97b6ca6c0a7352fe876c679c5e93f58c6b5762af01807ad9b071a`。

[串口样本](serial.txt) 收录原始记录中的五个完整数据帧。阈值调低后，保护状态需连续三组采样确认才会改变，串口中的 `LOAD` 和 `BUZZER` 分别表示程序要求的负载和蜂鸣器状态。
