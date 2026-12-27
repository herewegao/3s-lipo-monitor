# 3S LiPo Monitor

给智能车加上 **3S 锂电池欠压保护**。OLED 显示各节电压和总压，任一节持续欠压时，继电器断载，蜂鸣器报警。

**[下载工程 ZIP](https://github.com/herewegao/3s-lipo-monitor/archive/refs/heads/main.zip)** · [实板 HEX](https://github.com/herewegao/3s-lipo-monitor/raw/refs/heads/main/firmware/3s-lipo-monitor.hex) · [仿真](#运行仿真) · [烧录](#烧录与验证) · [制板与装配](#制板与装配)

![主板手绘图与 OLED 显示预览。左侧箭头指向 SET 按键。仿真中把 RV1 从 88% 调到 72%，第一节由 3.695 V 降至 3.023 V，负载断开并报警。](hardware/docs/quickstart.webp)

## 运行仿真

工程已附仿真固件和 ADS1115 模型，可直接在 **Proteus 8 Professional** 中运行。已在 Windows 版 8.15 SP1 上验证。

1. 完整解压 ZIP，双击 `simulation/run.bat`，在 Proteus 中按 **F12**。
2. 三个电位器默认均为 88%，OLED 总压约 **11.084 V**，虚拟串口 VT1 显示 `LOAD=1 BUZZER=0`。
3. 将电路图左下方的 **RV1 调到 72%**。第一节降至约 **3.023 V**，第四行变为“欠压”，VT1 显示 `LOAD=0 BUZZER=1`。
4. 把 RV1 调回 **88%**，继电器自动吸合，蜂鸣器停止。

[Proteus 工程](simulation/proteus/3s-lipo-monitor.pdsprj) · [仿真电路图](simulation/docs/schematic.png) · [运行说明](simulation/README.md) · [串口记录](simulation/docs/serial.txt)

## 烧录与验证

实板采用 **STC89C52RC + ADS1115**。用 STC-ISP 和带串口的 DAPLink 即可烧录 [firmware/3s-lipo-monitor.hex](firmware/3s-lipo-monitor.hex)。

将主板背面朝上，绿色接线端子朝右。下排中间的 **JP1** 从左到右依次为 BAT、SYS、DAP。

![JP1 跳帽位置手绘示意。下载器供电时短接右侧 2、3 脚 SYS–DAP，电池供电时短接左侧 1、2 脚 BAT–SYS。](hardware/docs/jp1.webp)

1. 断开电池和负载。J3 的 TX、RX 与下载器交叉连接，3V3 和 GND 对应连接。J4 接 5 V 和 GND，JP1 短接 **2–3 脚（SYS–DAP）**。
2. 在 STC-ISP 选择 `STC89C52RC/LE52RC` 和对应串口，载入实板 HEX。主板用 11.0592 MHz 晶振和 12T 模式，启用内部扩展 RAM，保留用户 EEPROM。
3. 点击“下载/编程”，拔下 JP1 跳帽。等 OLED 熄灭约两秒，再插回 SYS–DAP。烧录成功后，仅由下载器供电时，屏幕应显示“未接电池”。
4. 断电并拔下下载器，将跳帽移到左侧 **1–2 脚（BAT–SYS）**。核对 J2 的 B−、B1、B2、B+ 顺序后接入电池，确认三节读数。

[背面接线图](hardware/docs/layout-bottom.png) · [引脚与供电](hardware/README.md#下载与供电) · [实板串口记录](firmware/tests/serial.txt)

> 将 U2 的 **COM 和 NO** 串入外部低压负载的供电回路。电压恢复后负载会自动重新通电。断载后监测板仍会耗电，使用结束请拔下电池。

## 调整阈值

单节阈值默认为 **3.300 V**。每按一次 **SET** 增加 0.100 V，到 4.000 V 后再按一次回到 3.000 V。第四行临时显示阈值，前三行继续更新。新值从下一组采样开始生效，松手后 **2 秒**无操作自动保存。

主板约每 200 ms 采样一次。最低单节电压连续三次低于或等于阈值时断载，三节电压连续三次都高于阈值时恢复。采样失败或抽头电压异常时立即断载并报警。[保护逻辑](firmware/README.md#欠压判断)

<details>
<summary>用 SET 测试报警和恢复</summary>

在仿真中让三个电位器保持 88%，此时最低一节约为 3.694 V。从默认阈值 3.300 V 开始，每组操作后留出两秒观察结果。

| 操作 | 新阈值 | 预期结果 |
| --- | --- | --- |
| 按 4 次 | 3.700 V | 断开负载，蜂鸣器响 |
| 再按 4 次 | 3.000 V | 自动接通，蜂鸣器停 |
| 再按 3 次 | 3.300 V | 回到默认阈值 |

</details>

## 制板与装配

主板为 **46 × 36 mm** 双层板，厚 1.6 mm。另备 0.96 英寸 128 × 64 I²C OLED，确认供电和信号均兼容 5 V。用 Bambu Studio 打开 3MF，支架、托条和四个卡环已排在同一盘。

| 用途 | 文件 |
| --- | --- |
| 打样 | [Gerber 压缩包](hardware/gerber/3s-lipo-monitor-gerber.zip) · [BOM](hardware/bom.csv) · [原理图 PDF](hardware/docs/schematic.pdf) |
| 焊接 | [正面位号](hardware/docs/layout-top.png) · [背面接口](hardware/docs/layout-bottom.png) · [实物照片](hardware/docs/prototype.jpg) |
| 外壳 | [整板 STEP](hardware/board-assembly-step.zip) · [板框 DXF](hardware/docs/board-outline.dxf) · [安装尺寸](hardware/docs/fit-reference.md) |
| 支架 | [整盘 3MF](mechanical/oled-stand.3mf) · [支架 STEP](mechanical/oled-stand.step) · [STL](mechanical/stl/) · [安装步骤](mechanical/README.md) |
| 电路 | [嘉立创 EDA](hardware/easyeda/) · [系统框图](hardware/docs/system.png) · [整板预览](hardware/docs/board-3d.png) |
| 固件 | [Keil C51 工程](firmware/3s-lipo-monitor.uvproj) · [构建说明](firmware/README.md#构建与烧录) · [运行测试](firmware/tests/README.md) |

## 常见问题

<details>
<summary>Proteus 提示找不到模型或程序文件</summary>

完整解压 ZIP，确认 [simulation/proteus](simulation/proteus/) 中的 `3s-lipo-monitor.pdsprj`、`BatteryMonitor_3S_Control.hex` 和 `TEPADS1115.DLL` 在同一目录。移动工程时一起复制这三个文件。

</details>

<details>
<summary>STC-ISP 一直显示“正在检测目标单片机”</summary>

确认 TX、RX 交叉连接。断开电池，仅用下载器供电。黑表笔接 J4 的 GND，红表笔测 JP1 中间的 SYS。拔下跳帽后应接近 0 V，插回 SYS–DAP 后应约为 5 V。若接上跳帽后 J4 从 5 V 降到接近 0 V，立即断电，检查 SYS 对地短路及 C12 周围的焊点。

</details>

<details>
<summary>电池已连接，三节读数都在零附近</summary>

先检查 J2 插针顺序及接触，再以 J4 的 GND 为参考，测量 SYS 和 R227 的 PGOOD 端，两处应约为 5 V。若 U207 的 3 脚有分压信号而 4 脚接近 0 V，断电检查模拟开关的焊点。[采样电路](hardware/docs/sampling.png) · [电压换算](firmware/README.md#电压换算)

</details>

---

© 2026 高双杰 · [MIT 许可证](LICENSE) · [字库与仿真模型说明](THIRD_PARTY_NOTICES.md)
