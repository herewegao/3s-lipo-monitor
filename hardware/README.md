# 监测板硬件

[原理图 PDF](docs/schematic.pdf) · [嘉立创 EDA 工程](easyeda/STC51_3S_Compact_Routed.eprj3) · [BOM](bom.csv) · [Gerber](gerber/3s-lipo-monitor-gerber.zip) · [整板 STEP](board-assembly-step.zip) · [返回项目首页](../README.md)

主板尺寸为 46 × 36 mm，双层，厚 1.6 mm，按 1 oz 铜设计。用嘉立创 EDA 专业版打开 [easyeda](easyeda/) 内的 `.eprj3`，在工程树中选择 PCB1 查看板图。复制工程时请带上同一目录下的 `pcb/` 和 `sch/`。

![板卡正反面三维预览](docs/board-3d.png)

[系统结构](docs/system.png) · [第一路采样电路](docs/sampling.png) · [两版 PCB 布局对比](docs/layout-comparison.png)

## 下载与供电

背面朝上，J2 平衡口在上方，绿色 U2 端子在右侧。下排从左至右依次为 J3、JP1 和 J4。

![背面接口及脚序](docs/layout-bottom.png)

| 接口 | 接线 |
| --- | --- |
| J3 串口 | 上排从左到右为板端 RX、TX，下排为 3V3、GND。下载器 TX 接板端 RX，RX 接板端 TX，3.3 V 和地接到对应引脚 |
| J4 供电 | 从左到右为 5V0、GND，接下载器 5 V 和地。J3 的 3V3 用于串口电平转换 |
| JP1 选源 | 从左到右为 BAT、SYS、DAP。使用一只跳帽，1–2 选电池，2–3 选 J4 供电 |
| J2 平衡口 | 从左到右为 B−、B1、B2、B+。接入前按抽头电压从低到高核对顺序，避免插反或错位 |
| U2 负载 | 从上到下为 NO、COM、NC。将 COM 与 NO 串入低压负载回路，继电器释放时该回路断开 |
| J1 OLED | 翻回正面，按丝印依次接 GND、5V、SCL、SDA。选用供电和 I²C 电平均兼容 5 V 的屏幕 |

[JP1 选源电路](docs/power-selector.png) · [固件烧录步骤](../README.md#烧录与验证) · [引脚与采样电路详解](verification/schematic-functional-review.md)

## 制板与焊接

[物料清单](bom.csv) 依据嘉立创原生网表按料号、型号、参数和封装分组。共 45 个料号、79 个板载器件。J1 是 OLED 插座，外接 OLED 模块、跳帽、电池和线束需另备。继电器 RLY1 对应 C35449，工程中调整过上下焊环，替换封装时请核对孔位。

可先焊正面贴片，再装通孔件。焊好后断电检查电源与地之间是否短路。首次上电先用 J4 供电，确认 SYS 对 GND 约为 5 V，再按接线图检查平衡口和负载。

![正面位号与模块](docs/layout-top.png)

[原理图预览](docs/schematic.png) · [双面走线](docs/pcb-routing.png) · [定位孔与外形尺寸](docs/fit-reference.md) · [板框 DXF](docs/board-outline.dxf) · [OLED 支架](../mechanical/README.md)

## 整板装配模型

[整板 STEP 压缩包](board-assembly-step.zip) 解压后得到 `Board_Assembly.step`，单位为 mm。模型包含 46 × 36 × 1.6 mm 的基板和 BOM 中的 79 个板载器件。以板底为 Z = 0，板面在 Z = 1.6 mm。OLED 插座顶部在 Z = 10.1 mm，高出板面约 8.5 mm。背面继电器向板底突出约 15.8 mm。

设计外壳时请为外插 OLED、跳帽、插头和线束预留空间。打印件的尺寸见 [OLED 支架 STEP](../mechanical/oled-stand.step)。铜层、丝印和钻孔以 [Gerber 制板包](gerber/3s-lipo-monitor-gerber.zip) 为准。

## 设计核对

- [原理图排版与校验值](verification/schematic-layout-check.json) 记录了最终原理图、PDF、预览图、PCB 和制板包的 SHA-256。当前原理图文件对应 `hashes.schematicAfter`。
- [嘉立创原生网表](verification/native-schematic-netlist.json) 和 [ERC 记录](verification/native-schematic-erc.json) 保留电气连接及一条 RLY1 物料属性匹配提示。原生 [PCB DRC](verification/native-pcb-drc.json) 未报告违规。
- [制板文件回读](verification/manufacturing-readback.json) 记录了 47 条命名网络、249 个器件焊盘和四个固定孔。记录内保留导出时的原始文件名，制板包 SHA-256 为 `21d485183f82d78fde312f9a4d557c1f0ce564a5e892ad988bbac8788b85a04c`。

对照制板包内的 `FlyingProbeTesting.json` 时，请按位号和脚号比较同一网络上的焊盘。导出表将 `RELAY_COIL_HIGH`、`BATT_NEG_RAW`、`RELAY_LED_K` 依次命名为 `NET_1`、`NET_2`、`NET_3`，另有 32 个未接脚分别独立编号。
