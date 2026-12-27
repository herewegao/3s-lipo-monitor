# Proteus 仿真

[打开工程](proteus/3s-lipo-monitor.pdsprj) · [原理图 PDF](docs/schematic.pdf) · [串口记录](docs/serial.txt) · [返回项目首页](../README.md)

## 下载后运行

测试环境为 Windows 和 Proteus 8 Professional 8.15 SP1。仿真固件和 ADS1115 模型已随工程提供。

1. 在仓库首页选择 **Code → Download ZIP**，完整解压到可写目录。已克隆仓库可直接进入下一步。
2. 双击 [run.bat](run.bat)，或在 Proteus 中打开 [3s-lipo-monitor.pdsprj](proteus/3s-lipo-monitor.pdsprj)。
3. 按 **F12** 运行。虚拟串口 VT1 使用 9600 bit/s。首次运行且三个电位器均为 88% 时，三节电压约为 **3.695、3.694、3.695 V**，总压 **11.084 V**，阈值 **3.300 V**，输出 `STATE=NORMAL LOAD=1 BUZZER=0`。

### 移动工程时要带哪些文件

请一起复制 [proteus 目录](proteus/) 中的三个文件，保留原文件名。

| 文件 | 用途 |
| --- | --- |
| [3s-lipo-monitor.pdsprj](proteus/3s-lipo-monitor.pdsprj) | Proteus 电路工程 |
| [BatteryMonitor_3S_Control.hex](proteus/BatteryMonitor_3S_Control.hex) | AT89C52 仿真固件 |
| [TEPADS1115.DLL](proteus/TEPADS1115.DLL) | ADS1115 仿真模型，由 Proteus 从工程目录加载 |

若提示找不到模型或程序文件，先检查是否已解压 ZIP，以及这三个文件是否在同一目录。运行时拉宽 VT1 窗口即可查看完整状态行。[模型来源与校验值](../THIRD_PARTY_NOTICES.md#proteus-的-ads1115-模型)

![Proteus 电路图](docs/schematic.png)

## 观察保护动作

1. 从 3.300 V 连按 SET 四次，阈值变成 3.700 V。连续三组确认后，VT1 应显示 `LOAD=0 BUZZER=1`。继续点击使阈值超过 4.000 V 并回到 3.000 V，恢复后显示 `LOAD=1 BUZZER=0`。
2. 也可把阈值设为 3.300 V，将 RV1 调到 72%。此时第一节约为 3.023 V，另两节约为 3.695 V。把 RV1 调回 88% 即可观察恢复过程。
3. 松开 SET 并等待 2 秒，停止并重启仿真，检查阈值是否保留。

## 重新编译

[仿真 Keil 工程](keil/3s-lipo-sim.uvproj) 复用 [实板源码](../firmware/src/)，通过 [settings.c](keil/settings.c) 使用 24C02C 模拟参数存储。实板使用 STC89C52RC 片内 Flash，请为实板选择[实板 HEX](../firmware/3s-lipo-monitor.hex)。

在仓库根目录执行 `.\firmware\build.ps1 -Target Simulation`，编译结果会更新到图纸引用的 `proteus/BatteryMonitor_3S_Control.hex`。
