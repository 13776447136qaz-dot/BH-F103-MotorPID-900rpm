# BH-F103-MotorPID-900rpm

基于 **STM32F103RBT6** 的 12V 直流电机 **PID 闭环调速系统**，课程设计《电子控制系统综合实践》，目标转速 **900 rpm**（学号分配档）。

- 驱动：HIP4082（SOIC-16）+ 4×30N06 全桥，74LS08 做逻辑缓冲
- 调速：TIM2 双路 PWM，20 kHz（PSC=71, ARR=49）
- 测速：正交编码器 TIM3 四倍频，50 ms 窗口
- 控制：增量式 PID，10 ms 节拍（TIM4），低速死区补偿 150‰
- 上位机：USART2（板载 CH340）115200，VOFA+ FireWater 协议，五通道在线调参

## 目录结构

```
User/
  main.c                 主程序：命令解析 + 10ms 控制任务 + 上报
  stm32f10x_conf.h       外设库头文件开关
  stm32f10x_it.c/h       TIM4 节拍中断、USART2 接收中断
  Motor/bsp_motor.c/h    TIM2 双路 PWM，对角驱动
  Encoder/bsp_encoder.c/h  TIM3 编码器接口模式，四倍频测速
  Pid/bsp_pid.c/h        增量式 PID
  Usart/bsp_usart.c/h    USART2 + FireWater 帧 + 命令缓冲
  Adc/bsp_adc.c/h        ADC1_IN13 母线电压采样
  Timer/bsp_ctrl_timer.c/h  TIM4 10ms 定时
Libraries/
  CMSIS/                 core_cm3.c/h、stm32f10x.h、system_stm32f10x.c/h、startup/*.s（8 个）
  FWlib/inc, FWlib/src    ST 标准外设库 V3.5.0（各 23 个文件）
Project/RVMDK（uv5）/    Keil 工程 BH-F103.uvprojx
Doc/readme.txt           野火风格说明（引脚、程序描述、串口命令）
keilkill.bat             清理 Keil 中间文件
```

## 引脚分配

| 功能 | 引脚 | 说明 |
|---|---|---|
| PWMA | PA0 | TIM2_CH1 → 74LS08 1A → PWM1 |
| PWMB | PA1 | TIM2_CH2 → 74LS08 2A → PWM2 |
| 编码器 A/B | PA6 / PA7 | TIM3_CH1 / TIM3_CH2，内部上拉 |
| 串口 | PA2 / PA3 | USART2_TX / RX，接板载 CH340 |
| 母线电压 | PC3 | ADC1_IN13，100k/27k 分压 |
| 蜂鸣器 | PB6 | 本程序未使用 |

## 硬件必改项（不改电机不会转）

1. **AHI(7)、BHI(2) 现在直接挂在 +12V 上，必须削开后分别接到 PWM1 / PWM2**。否则两个上管常通，电机两端同为 12V 不转；下管一给 PWM 就是同桥直通，烧管。
2. **DIS(8) 接的网络 EN 没有驱动源**，直接飞线到 GND 使能。
3. 建议把 DEL(5) 接 10k 到 GND（死区设定）；串在主回路的 1N4007 是 1A 规格，堵转容易超，可换 SS34。

驱动方式为**对角驱动**：PWMA 出波/PWMB 为低 → 正转（A 上管 + B 下管）；PWMB 出波/PWMA 为低 → 反转；两路都低 → 滑行；两路都高 → 能耗制动。代码已按此写好，改完线不用动代码。

## 串口命令（115200-8-N-1）

| 命令 | 作用 |
|---|---|
| `P=6.0` `I=1.0` `D=0.08` | 在线改 PID 参数，回显 `OK P=.. I=.. D=.. T=..` |
| `T=900` | 改目标转速（0~3000） |
| `S` | 复位 PID |
| `V` | 读母线电压 |
| `M=500` | 开环调试，直接给占空比 -1000~1000 |
| `C` | 回到闭环 |

上报帧（100ms 一帧，FireWater）：`目标,实际,输出,Kp,Ki\r\n`，VOFA+ 选 FireWater 协议、五通道。

## Keil 工程配置

- Device：STM32F103RB，启动文件 `startup_stm32f10x_md.s`
- Define：`STM32F10X_MD, USE_STDPERIPH_DRIVER`
- Include Paths：`Libraries\CMSIS`、`Libraries\FWlib\inc`、`User`、`User` 下六个子目录
- Flash 算法：STM32F10x Med-density Flash 128，IROM 0x08000000/0x20000，IRAM 0x20000000/0x5000
- 下载器：ST-Link（SWD），SWDIO=PA13、SWCLK=PA14、GND、3.3V；Utilities 已选 ST-Link 并锁定 `STM32F10x_128`

## 打开工程

clone 或下载本仓库，直接双击 `Project/RVMDK（uv5）/BH-F103.uvprojx` 即可编译，无需额外拷库；目录层级不能改（工程内用的是 `..\..\` 相对路径）。

`Libraries/` 为 ST 官方 **STM32F10x_StdPeriph_Lib V3.5.0** 的 CMSIS 与 FWlib 部分（共 59 个文件），已按本工程目录整理。

## 实测记录

- Keil MDK ARMCC 编译：0 error / 0 warning，Code=12264 B、RO=268 B、RW=76 B、ZI=1140 B
- ST-Link 下载：`Erase Done / Programming Done / Verify OK / Application running`

## 待办

- [ ] 硬件改线后实测 900rpm，记录阶跃响应曲线、超调量、调节时间
- [ ] 编码器线数 `ENCODER_PPR` 按实际电机校对（当前 11）
