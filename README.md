# STM32F446RE Bare-Metal Drivers

[![host-tests](https://github.com/LironShteinfer/stm32f446-baremetal/actions/workflows/tests.yml/badge.svg)](https://github.com/LironShteinfer/stm32f446-baremetal/actions/workflows/tests.yml)

Register-level drivers for the **NUCLEO-F446RE** (STM32F446RE, ARM Cortex-M4), written in C without the ST HAL. Every peripheral is configured directly through its registers, using only the CMSIS device headers for register definitions, following the STM32F446 reference manual (RM0390).

> **Status:** work in progress, built in milestones. **v0.2** adds an interrupt-driven UART with a command line on the ST-LINK virtual COM port. See the [roadmap](#roadmap) for what comes next.

## What's inside

| Module | Files | What it does |
|---|---|---|
| **GPIO** | `Inc/gpio.h`, `Src/gpio.c` | Enables the port clock (RCC AHB1ENR), sets pin mode (input / output / alternate function / analog), pull-up / pull-down, push-pull or open-drain, and the alternate-function number (AFRL/AFRH). Read, write and toggle are `static inline`; writes go through **BSRR** so they are atomic. |
| **SysTick** | `Inc/systick.h`, `Src/systick.c` | 1 kHz system tick from the core SysTick timer. Provides `millis()` and a blocking `delay_ms()` that is safe across counter wrap-around, plus an optional callback that runs on every tick. |
| **TIM2** | `Inc/timer.h`, `Src/timer.c` | Periodic **update interrupt** from TIM2. The prescaler makes the counter step once per millisecond and ARR sets the period, which can be changed at run time. The application registers a callback that runs inside `TIM2_IRQHandler`. |
| **Button** | `Inc/button.h`, `Src/button.c` | The blue user button (PC13) on **EXTI line 13**: SYSCFG port selection, falling-edge trigger, NVIC priority. On the first edge the ISR masks the line and starts a **20 ms** countdown, run from the SysTick callback. When it ends, the pin is sampled again: still low means a real press. Then the line is unmasked, so contact bounce never counts as extra presses. |
| **Ring buffer** | `Inc/ringbuf.h`, `Src/ringbuf.c` | Fixed-size circular byte queue with a power-of-two size. Single producer / single consumer: the ISR only moves `head`, the main loop only moves `tail`, so it needs no critical section. |
| **UART** | `Inc/uart.h`, `Src/uart.c` | USART2 at 115200 8N1 on PA2/PA3 (AF7), the ST-LINK virtual COM port. **Interrupt-driven in both directions**: received bytes go into an RX ring buffer, `uart_putc()` queues into a TX ring buffer and the ISR feeds `DR` on `TXE`, disabling `TXEIE` when the queue is empty. Overruns and full-buffer drops are counted. `printf()` is retargeted through `__io_putchar()`. |
| **CLI** | `Inc/cli.h`, `Src/cli.c` | Line-based command interpreter: echo, backspace, splitting into `argc`/`argv`, and a table of commands (name, help text, function pointer). Adding a command is one line in the table. |
| **LED** | `Inc/led.h`, `Src/led.c` | LD2 modes (off, slow blink, fast blink, on), driven by the TIM2 interrupt. |
| **System init** | `Src/system.c` | `SystemInit()`, called from the startup code before `main()`. Enables the Cortex-M4 FPU (CP10/CP11 in `SCB->CPACR`), followed by `DSB`/`ISB`, because the project is built with `-mfloat-abi=hard`. |
| **Board config** | `Inc/board.h`, `Inc/units.h` | Clock frequencies, pin assignments, baud rate and interrupt priorities in one place, so the drivers contain no magic numbers. |

## Try it (v0.2)

Flash the board, open a serial terminal (PuTTY, MobaXterm, Tera Term) on the ST-LINK COM port at **115200 8N1**, and press Enter:

```
stm32f446-baremetal v0.2
> help
  led      show or set the LED mode: led [off|slow|fast|on]
  uptime   time since reset
  stats    driver counters
> led fast
led -> fast
> uptime
up 42.317 s
```

The blue button cycles through the LED modes as well. The main loop only reacts to events (a debounced button press, bytes in the RX queue) and then sleeps with `__WFI()` until the next interrupt.

## Design notes

- **Interrupt priorities are planned, not default.** SysTick and the button share priority 5, so they can never preempt each other; the UART is 6 and the LED blink is 7 (lower number = more urgent).
- **Interrupt service routines stay short.** They clear the flag, store one value or one byte, and return. All processing happens in the main loop.
- **Flags are cleared the way the reference manual specifies.** TIM2 `UIF` is `rc_w0` (`TIM2->SR = ~TIM_SR_UIF`) and EXTI `PR` is `rc_w1` (`EXTI->PR = line`). A read-modify-write would risk clearing other pending flags.
- **Data shared with an ISR** is `volatile`, and each shared variable has a single writer wherever possible.
- **`URS` is set in TIM2**, so writing `UG` to load a new period does not fire a spurious interrupt.
- **The RCC enable register is read back** after enabling a clock, so the peripheral is ready before it is accessed.
- **Clock:** the MCU runs from the internal 16 MHz HSI oscillator (no PLL), so all timing is derived from `SYSCLK_HZ` in `board.h`.

## Hardware

- NUCLEO-F446RE, connected over USB (on-board ST-LINK for flashing, debugging and the virtual COM port).
- LD2 (PA5) and the blue user button B1 (PC13) are on the board. No external parts are needed for v0.2.

## Build

Requirements: **CMake ≥ 3.20**, **Ninja**, and the **GNU Arm Embedded toolchain** (`arm-none-eabi-gcc`), for example the one bundled with STM32CubeIDE or the STM32Cube extension for VS Code.

```bash
cmake --preset Debug          # configure (build/Debug)
cmake --build --preset Debug  # build -> build/Debug/stm32f446-baremetal.elf
```

Use the `Release` preset for an optimized (`-Os`) build. The project compiles without warnings with `-Wall -Wextra -Wpedantic`.

## Unit tests (on the PC)

The hardware-independent modules (ring buffer and command line) are tested on the host with a normal `gcc`, no board needed. The CLI is fed characters one by one and runs fake command handlers that record how they were called, so the tests see exactly what the parser decided. GitHub Actions runs the tests on every push, with AddressSanitizer and UndefinedBehaviorSanitizer, and with `-funsigned-char` so `char` behaves as on ARM.

```bash
# Linux / macOS
gcc -std=c11 -Wall -Wextra -Werror -funsigned-char -I Inc \
    tests/test_main.c tests/test_ringbuf.c tests/test_cli.c Src/ringbuf.c Src/cli.c -o host_tests
./host_tests

# Windows (MinGW gcc)
tests\run_tests.bat
```

## Flash and debug

- **VS Code:** with the STM32Cube extension, use the included launch configuration **"STM32Cube: Launch ST-Link GDB Server"** (`.vscode/launch.json`). It builds, flashes and stops at `main`.
- **STM32CubeProgrammer:** flash `build/Debug/stm32f446-baremetal.elf` over ST-LINK.

## Project structure

```
tests/                   host unit tests (ring buffer, CLI)
.github/workflows/       CI: builds and runs the host tests on every push
Inc/                     driver headers and board configuration
Src/                     driver sources, main.c, system init, startup code, newlib syscalls
Drivers/CMSIS/           ARM CMSIS core and ST STM32F4 device headers (register definitions only)
cmake/                   toolchain file and compiler / linker flags
stm32f446xe_flash.ld     linker script (512 KB flash, 128 KB RAM)
CMakeLists.txt, CMakePresets.json
```

## Milestones and roadmap

Each milestone is a git tag.

- [x] **v0.1**: SysTick, TIM2 interrupt, EXTI button with debounce
- [x] **v0.2**: interrupt-driven UART with ring buffers, `printf`, command line
- [ ] **v0.3**: I2C master driver with timeouts and error codes, HD44780 LCD over a PCF8574 expander
- [ ] **v0.4**: ADC triggered by a timer (light sensor and potentiometer), PWM LED dimming
- [ ] **v0.5**: SPI driver and two nRF24L01+ radios (channel scanner and an acknowledged link)
- [ ] Later: DMA, watchdog, HardFault handler

## Related repositories

- [stm32f446-learning](https://github.com/LironShteinfer/stm32f446-learning): my earlier STM32CubeIDE projects (USART2 driver, EXTI, serial shell)
- [LCD1602-I2C-STM32F446RE](https://github.com/LironShteinfer/LCD1602-I2C-STM32F446RE): my first bare-metal I2C driver for an HD44780 LCD; v0.3 of this repository rewrites it with timeouts and error handling
