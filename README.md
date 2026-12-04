# 温度监测系统（STM32F103C8T6 + NTC 10k B3950）

按《温度检测系统方案设计》实现的可交付版本：固件 + 上位机。

## 快速开始

1. 接线：NTC 模块 VCC→3.3V，GND→GND，**AO→PB0**，DO 不接
2. 烧录：Keil 打开 `firmware/TempMonitor.uvprojx`，或直接用 `hex/TempMonitor.hex`
3. 运行：双击 `pc/TempMonitor.exe`，选 COM 口，点“连接”
4. 超过 40.0℃：板载蜂鸣器间歇报警，上位机弹红色横幅

## 目录

```
TemperatureDevice/
├─ hex/TempMonitor.hex        # 可直接烧录的固件
├─ firmware/                  # Keil5 工程与源码
│  ├─ TempMonitor.uvprojx
│  ├─ src/                    # main.c bsp.c uart.c ntc.c sensor.c app.c ...
│  ├─ Objects/                # 本地构建产物（不入库）
│  └─ Listings/               # 本地构建产物（不入库）
├─ pc/
│  ├─ TempMonitor.exe         # 上位机（Win10/11 双击即用）
│  └─ src/MainForm_v2.cs      # 上位机源码
└─ docs/
   ├─ 使用说明.md
   ├─ 分步开发命令清单.md
   ├─ 软件界面.png
   └─ 方案/                   # 项目方案与设计文档（docx）
```

## 指标

| 项目 | 实现 |
|---|---|
| 测温 | NTC 10k B3950（KY-013 模块），ADC1_IN8 / PB0 |
| 精度 | 未标定约 ±2℃，单点标定后约 ±1℃ |
| 采样 | 1 s |
| 报警 | 40.0℃ 触发 / 39.5℃ 解除，连续 2 s 确认 |
| 本地报警 | 无源蜂鸣器，2 kHz 载波，1 Hz 间歇 |
| 通信 | USART1 115200 8N1，ASCII 帧 |
| 上位机 | 10 分钟滚动曲线，不存盘 |
| 看门狗 | IWDG 2 s |

> 需要 ±0.5℃ 时换回 DS18B20：`sensor.h` 里 `SENSOR_TYPE` 改成
> `SENSOR_DS18B20`，接 VCC/GND/DQ 三根线即可，其余代码不用动。

详细接线、烧录、协议、标定与常见问题见 [docs/使用说明.md](docs/使用说明.md)。

## 方案文档

`docs/方案/` 下是项目全过程文档，按时间顺序：

| 文档 | 说明 |
|---|---|
| 环境温度监测与超温报警系统_项目方案_V0.1.docx | 需求拆解、选型对比、完整实施方案 |
| 环境温度监测与超温报警系统_实施方案_V0.2.docx | 客户确认后的精简版（不做历史库） |
| 温度检测系统方案设计_DS18B20版.docx | 按指定模板重写（7 节，含原理图） |
| 温度检测系统方案设计_完善版.docx | 补充细节与结构（12 章） |

`docs/分步开发命令清单.md` 记录了逐步开发时每个需要人工确认的节点。

## 编译

Keil MDK 5 + ARMCC 5.06 + `Keil.STM32F1xx_DFP` 2.2.0。
打开 `firmware/TempMonitor.uvprojx` 直接 Build，或命令行：

```bat
UV4.exe -b firmware\TempMonitor.uvprojx -j0 -o build.log
```

产物在 `firmware/Objects/`，同时拷一份到 `hex/`。

> 工程默认调试器是 ST-Link（`Flash2` 已配好）。若提示
> `Flash Download failed - "Cortex-M3"`，在 Options → Debug → Settings →
> Flash Download 里 Add `STM32F10x Med-density Flash`（0x08000000，0x10000）。
