# STM32CodeDemo 开发指南

这是一个基于 **STM32F103C8T6** 的最小 HAL 工程，由 STM32CubeMX 生成，并使用 CMake、Ninja 和 GNU Arm Embedded Toolchain 构建。

> 芯片型号是 `STM32F103C8T6`。该信息来自 `STM32CodeDemo.ioc`、启动文件和链接脚本。

## 1. 当前工程配置

| 项目 | 配置 |
| --- | --- |
| MCU | STM32F103C8T6，LQFP48，Cortex-M3 |
| Flash / RAM | 64 KB / 20 KB |
| HAL 固件包 | STM32Cube FW_F1 V1.8.7 |
| 系统时钟 | 内部 HSI 8 MHz，未启用 PLL |
| 调试接口 | Serial Wire（SWD） |
| 构建系统 | CMake + Ninja |
| 编译器 | GNU Arm Embedded GCC |
| C 标准 | GNU C11 |

目前工程只初始化了系统时钟和 GPIOA 时钟，没有配置 LED、串口等业务外设，主循环也是空的。这是适合继续开发的基础工程。

## 2. 工程目录

```text
STM32CodeDemo/
├─ Core/
│  ├─ Inc/                 # 应用头文件
│  └─ Src/                 # main.c、中断和底层初始化代码
├─ Drivers/                # CMSIS 和 STM32F1 HAL 驱动
├─ cmake/stm32cubemx/      # CubeMX 生成的 CMake 源文件列表
├─ STM32CodeDemo.ioc       # STM32CubeMX 配置文件
├─ startup_stm32f103xb.s   # 启动文件和中断向量表
├─ STM32F103XX_FLASH.ld    # Flash 链接脚本
├─ CMakeLists.txt          # 顶层构建配置
└─ CMakePresets.json       # Debug/Release 构建预设
```

`build/` 是构建输出目录，可以随时重新生成，不要在其中编写源代码。

## 3. 准备硬件

推荐使用 ST-LINK/V2 或开发板自带的 ST-LINK，通过 SWD 连接：

| ST-LINK | STM32F103C8T6 |
| --- | --- |
| 3.3V | 3.3V |
| GND | GND |
| SWDIO | PA13 |
| SWCLK | PA14 |
| NRST（推荐） | NRST |

注意：

- MCU 工作电压是 3.3 V，不要把 5 V 接到 3.3 V 电源脚。
- ST-LINK 和目标板必须共地。
- 若目标板单独供电，通常只需连接 ST-LINK 的 GND、SWDIO、SWCLK、NRST 和电压检测脚，避免两路电源互相倒灌。
- 使用常见“蓝色药丸”开发板时，板载 LED 通常接在 PC13 且低电平点亮，但不同板卡可能不同，请先看原理图。

## 4. 使用 STM32CubeMX 配置外设

1. 安装并打开 STM32CubeMX。
2. 打开工程根目录的 `STM32CodeDemo.ioc`。
3. 在 Pinout & Configuration 中配置 GPIO、USART、I2C、SPI、ADC、定时器等外设。
4. 在 Clock Configuration 中设置时钟。当前工程使用 HSI 8 MHz；如果板上有 8 MHz 外部晶振，可启用 HSE 和 PLL，将系统时钟配置为常见的 72 MHz。
5. 在 Project Manager 中保持 Toolchain/IDE 为 `CMake`，然后单击 Generate Code。

重新生成代码时，CubeMX 可能覆盖自动生成区域。因此手写代码应放在以下标记之间：

```c
/* USER CODE BEGIN ... */
/* 在这里编写代码 */
/* USER CODE END ... */
```

较大的功能建议拆分为独立的 `.c/.h` 文件，而不是全部放进 `main.c`。新增源文件后，将其加入顶层 `CMakeLists.txt`：

```cmake
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Src/my_module.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Inc
)
```

## 5. 编写第一个程序

典型开发顺序如下：

1. 在 CubeMX 中把目标引脚配置为 `GPIO_Output` 并生成代码。
2. 在 `main.c` 的 `USER CODE BEGIN 2` 区域完成一次性初始化。
3. 在 `USER CODE BEGIN 3` 区域编写循环业务逻辑。
4. 使用 HAL API 操作外设，例如：

```c
HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
HAL_Delay(500);
```

只有在 CubeMX 已将 PC13 配置为输出、且硬件 LED 确实连接到 PC13 时，上面的示例才会闪烁 LED。

中断回调函数也应写在用户代码区域。例如 GPIO 外部中断可使用：

```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0)
    {
        /* 处理中断事件；回调中不要执行长时间阻塞操作。 */
    }
}
```

## 6. 编译工程

仓库上一级的 `.tools` 目录已经提供 CMake、Ninja 和 Arm GNU 工具链，因此一般不需要配置全局 `PATH`。在本目录打开命令提示符或 PowerShell，然后执行：

### Debug 构建

```powershell
..\.tools\cmake\bin\cmake.exe --preset Debug
..\.tools\cmake\bin\cmake.exe --build --preset Debug
```

### Release 构建

```powershell
..\.tools\cmake\bin\cmake.exe --preset Release
..\.tools\cmake\bin\cmake.exe --build --preset Release
```

生成结果位于 `build/Debug/` 或 `build/Release/`：

- `STM32CodeDemo.elf`：包含调试信息，用于烧录和源码调试；
- `STM32CodeDemo.hex`：常用十六进制固件；
- `STM32CodeDemo.bin`：纯二进制固件；
- `STM32CodeDemo.map`：链接映射文件，可用于分析内存占用。

修改 `.ioc` 并重新生成代码后，建议重新执行配置命令，再执行构建命令。

## 7. 使用 ST-LINK 烧录

连接并给目标板供电后，在工程根目录执行：

```powershell
..\.tools\openocd\bin\openocd.exe -s ..\.tools\openocd\openocd\scripts -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/Debug/STM32CodeDemo.elf verify reset exit"
```

命令会依次执行烧录、校验、复位和退出。如果烧录 Release 版本，将路径改为 `build/Release/STM32CodeDemo.elf`。

也可以安装 STM32CubeProgrammer，在图形界面中选择 ST-LINK/SWD，然后烧录 `.elf`、`.hex` 或 `.bin` 文件。烧录裸 `.bin` 时，起始地址应设为 `0x08000000`。

## 8. 调试建议

- 推荐使用 VS Code + Cortex-Debug，或 STM32CubeIDE，通过 ST-LINK 调试 `.elf` 文件。
- Debug 配置使用 `-O0 -g3`，适合单步、断点和查看变量。
- 程序进入 `Error_Handler()` 时，通常说明时钟或 HAL 外设初始化失败，可在其中设置断点并查看调用栈。
- 使用串口日志时，先在 CubeMX 配置 USART 和波特率，再实现 `printf` 重定向；避免直接在中断中调用阻塞式串口发送。
- 定期查看编译输出中的 Flash/RAM 使用量，防止超出 STM32F103C8T6 的容量。

## 9. 常见问题

### CMake 找不到编译器或 Ninja

确认工程上一级存在以下文件：

```text
.tools/arm-gnu/bin/arm-none-eabi-gcc.exe
.tools/ninja/ninja.exe
.tools/cmake/bin/cmake.exe
```

同时确认项目目录与 `.tools` 的相对位置没有改变；工具链文件使用该相对目录定位编译器。

### OpenOCD 找不到 ST-LINK

- 检查 USB 数据线、驱动和设备管理器；
- 检查 SWDIO、SWCLK、GND 和供电；
- 尝试连接 NRST；
- 关闭正在占用 ST-LINK 的 CubeProgrammer、CubeIDE 或其他 OpenOCD 实例。

### 修改代码后功能没有变化

确认编译成功、烧录的是刚生成的同一构建类型固件，并在烧录后复位 MCU。也要确认代码写在实际会执行的位置，而不是被 CubeMX 覆盖的区域。

### 配置 72 MHz 后程序异常

确认板上确实有可用的外部晶振，CubeMX 中 HSE、PLL、APB1 分频和 Flash Latency 配置正确。STM32F103 的 APB1 最高为 36 MHz。

## 10. 推荐开发流程

```text
修改 .ioc 并生成代码
        ↓
在 USER CODE 区域或独立模块中实现功能
        ↓
CMake 配置并编译 Debug 固件
        ↓
通过 ST-LINK 烧录、断点调试
        ↓
验证外设和异常路径
        ↓
构建并烧录 Release 固件
```

建议先完成 LED 闪烁和串口输出，再逐个加入传感器、通信协议或控制逻辑；每增加一个外设就单独验证，排错会更容易。
