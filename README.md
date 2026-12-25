# STM32 微型四轴无人机飞控与遥控系统

STM32F405RGT6 飞控读取 MPU6050 六轴数据，计算姿态并控制四路有刷电机。STM32F103C8T6 遥控器采集双摇杆和按键，通过 nRF24L01 发送控制指令，在 OLED 上显示通道值和飞控回传的电池电压。

```text
双摇杆与按键 → F103 遥控器 ── 17 字节遥控帧 ──→ F405 飞控 → 串级 PID → 四路 PWM
                 OLED  ←── 电池电压回传 ────────┘   ↑
                                     MPU6050 姿态 · VL53L1X 离地距离
```

[飞控接线与故障码](docs/flight.md) · [遥控器接线与通信协议](docs/remote.md) · [逻辑测试](tests/check.c)

> **验证状态**　两套固件已通过 ARMCC 编译和链接，主机端逻辑测试通过。尚未在目标机架上完成上板和飞行验证。首次联调请拆下螺旋桨，核对传感器轴向、混控方向、电机输出和失联响应。

## 代码入口

| 模块 | 核心实现 |
| --- | --- |
| [飞控工程](P01_flight_F405/MDK-ARM/P01_flight_F405.uvprojx) | [外设与引脚](P01_flight_F405/Core/Src/board.c) · [任务调度](P01_flight_F405/MDK-ARM/Application/App_freeRTOS_Task.c) |
| [姿态与控制](P01_flight_F405/MDK-ARM/Application/App_flight.c) | [六轴采样](P01_flight_F405/MDK-ARM/interface/Int_mpu6050.c) · [滤波](P01_flight_F405/MDK-ARM/common/Com_filter.c) · [四元数解算](P01_flight_F405/MDK-ARM/common/Com_imu.c) · [PID](P01_flight_F405/MDK-ARM/common/Com_pid.c) |
| [飞行保护](P01_flight_F405/MDK-ARM/Application/App_guard.c) | [故障位和阈值](P01_flight_F405/MDK-ARM/Application/App_guard.h) · [遥控帧校验](P01_flight_F405/MDK-ARM/Application/App_receive_data.c) |
| [遥控器工程](P02_remote_hal/MDK-ARM/P02_remote_hal.uvprojx) | [输入处理](P02_remote_hal/MDK-ARM/Application/App_process_data.c) · [打包与回传](P02_remote_hal/MDK-ARM/Application/App_transmit_data.c) · [OLED](P02_remote_hal/MDK-ARM/Application/App_display.c) |

## 功能

- **姿态控制**　飞控任务目标周期 6 ms。陀螺仪采用一阶低通，加速度计采用三轴独立卡尔曼滤波。四元数融合用于横滚和俯仰，偏航由 Z 轴角速度积分得到，长时间运行会漂移。
- **四电机混控**　角度外环给出目标角速度，角速度内环输出电机修正量。F405 使用单精度硬件浮点运算，四路 PWM 为 18 kHz，适配有刷电机功率级。
- **激光定高**　独立任务读取 VL53L1X。进入定高时记录离地距离，收到新测量后按实际采样间隔更新高度 PID。测距失效时退出定高，保留手动油门控制。
- **双向通信**　遥控器使用 ADC + DMA 采集四路摇杆，支持零偏校准和微调。两端通过 SPI 驱动 nRF24L01，启用硬件应答、自动重传和 CRC16，应用层另行检查帧头、累加和与数值范围。
- **异常处理**　飞控任务独立检查指令时效。连续 150 ms 无有效指令或持续严重低压时，四路 PWM 在 2 秒内降至零并上锁。IMU 连续失效、姿态越界等严重故障会立即停机并锁存。降功率为开环控制，无法保证平稳着陆。

## 编译

1. 使用 Keil µVision 5 和 Arm Compiler 5，安装对应器件包。仓库包含 HAL、CMSIS、FreeRTOS 和测距驱动源码。
2. 打开上表中的两个工程，分别执行 **Rebuild**。飞控使用 Cortex-M4 单精度 FPU，遥控器使用 Cortex-M3。两个工程均采用 C99 和 MicroLIB。
3. 在各自的 `MDK-ARM/工程名/` 下获取同名 HEX 文件。两端均从 `0x08000000` 启动。请按目标芯片分别烧录。

| 目标 | 器件包配置 | 时钟 | 配置入口 |
| --- | --- | --- | --- |
| F405 飞控 | STM32F4xx_DFP 2.3.0 | 内部 HSI + PLL，144 MHz | [main.c](P01_flight_F405/Core/Src/main.c) 和 board.c，手写初始化 |
| F103 遥控器 | STM32F1xx_DFP 2.4.1 | 外部 8 MHz + PLL，72 MHz | [CubeMX 配置](P02_remote_hal/P02_remote_hal.ioc) |

## 主机测试

在仓库根目录使用 GCC 运行，测试不依赖开发板。覆盖帧解析、时钟回绕、解锁、定高切换、失联保护、低压、IMU 故障和 PID 采样间隔。

```sh
gcc -std=c11 -Wall -Werror -IP01_flight_F405/MDK-ARM/Application -IP01_flight_F405/MDK-ARM/common tests/check.c P01_flight_F405/MDK-ARM/Application/App_guard.c P01_flight_F405/MDK-ARM/Application/App_receive_data.c P01_flight_F405/MDK-ARM/common/Com_pid.c -o check.exe
./check.exe
```

## 第三方组件

STM32 HAL 与 CMSIS 的许可文件随两个工程的 `Drivers` 目录提供。FreeRTOS 内核和 VL53L1X 驱动沿用各自源码中的版权与许可声明。
