# CO3009 — Two-Road Traffic Light System (XNUCLEO-F103RB)

Course Project for **Microprocessors – Microcontrollers (CO3009)**, Semester 1, 2026–2027 (HCMUT).

## Overview
A two-road intersection traffic light controller running on the **XNUCLEO-F103RB** (`STM32F103RB`) with a GROVE expansion shield, featuring:
- **Automatic Mode:** Alternating Red – Green – Amber cycle with configurable durations.
- **Manual Mode:** Push-button controlled safe light state transitions.
- **Timing Adjustment Mode:** Adjust Red / Green / Amber durations via push buttons with LCD feedback.
- **Environment Display:** Periodic temperature & humidity readout from **DHT20** on the **I2C LCD**.
- **O(1) Cooperative Scheduler:** Custom delta-queue scheduler supporting periodic and one-shot tasks.

## Hardware Pin Mapping
| Arduino Pin | STM32 Pin | Mode | `.ioc` User Label | Device |
| :---: | :---: | :--- | :--- | :--- |
| `D3` | `PB3` | Output Push-Pull | `TL1_A` | Traffic Light 1 – Signal A |
| `D4` | `PB5` | Output Push-Pull | `TL1_B` | Traffic Light 1 – Signal B |
| `D5` | `PB4` | Output Push-Pull | `TL2_A` | Traffic Light 2 – Signal A |
| `D6` | `PB10` | Output Push-Pull | `TL2_B` | Traffic Light 2 – Signal B |
| `D7` | `PA8` | Input (`Pull-Up`) | `BTN_1` | Button Module 1 – Button 1 |
| `D8` | `PA9` | Input (`Pull-Up`) | `BTN_2` | Button Module 1 – Button 2 |
| `D9` | `PC7` | Input (`Pull-Up`) | `BTN_3` | Button Module 2 – Button 1 |
| `D10` | `PB6` | Input (`Pull-Up`) | `BTN_4` | Button Module 2 – Button 2 |
| `D15 / D14` | `PB8 / PB9` | `I2C1_SCL / I2C1_SDA` | `I2C1` | DHT20 + LCD (Red I2C slots) |
| On-board | `PA5`, `PC9`, `PC13` | Output / Input | `LD2`, `LED_PC9`, `B1` | Debug LEDs & USER button |

## Folder Structure

```text
VXL_BTL/
├── VXL_BTL.ioc
├── Core/
│   ├── Inc/
│   │   ├── main.h
│   │   ├── global.h
│   │   ├── scheduler.h
│   │   ├── software_timer.h
│   │   ├── button.h
│   │   ├── traffic_light.h
│   │   ├── dht20.h
│   │   ├── lcd.h
│   │   ├── fsm_automatic.h
│   │   ├── fsm_manual.h
│   │   └── fsm_tuning.h
│   ├── Src/
│   │   └── (corresponding .c files + main.c)
│   └── Startup/
│       └── startup_stm32f103rbtx.s
└── Drivers/
    ├── CMSIS/
    └── STM32F1xx_HAL_Driver/
```

## Clock & Timer Configuration
- **System Clock (`SYSCLK` / `HCLK`):** `64 MHz` (`HSI/2 × PLL_MUL16`)
- **`APB1` Timer Clock (`f_TIM` for `TIM2`):** `64 MHz`
- **`TIM2` 10 ms Tick:** `PSC = 6399`, `ARR = 99` $\Rightarrow T = \frac{(6399+1)(99+1)}{64\,000\,000} = 10\text{ ms}$ (`TIM2_IRQn` enabled)
- **Debug Interface:** `Serial Wire` (`SWD` on `PA13`/`PA14`, `JTAG` disabled so `PB3` is free for `TL1_A`)
- **I2C1:** Remapped to `PB8` (`SCL`) / `PB9` (`SDA`), `100 kHz` (LCD driver auto-detects PCF8574 backpacks at `0x21`/`0x27`/`0x3F`/`0x20..0x26` and Grove AiP31068L/JHD1313 LCDs at `0x3E`; DHT20 at `0x38`)

## Build & Flash Instructions
1. Open the project in **STM32CubeIDE** (board: `NUCLEO-F103RB`, `SYS → Debug = Serial Wire`).
2. Build with **Project → Build All** (`Ctrl+B`).
3. Connect the XNUCLEO-F103RB via USB and flash via **Run → Run** (`Ctrl+F11`).

## Operation Guide
- **`BTN_1` (`PA8`):** Switch operating mode (`AUTO` → `MANUAL` → `TUNING` → `AUTO`).
  - Switching `AUTO` → `MANUAL` preserves traffic safety (if a road is currently `AMBER`, Manual mode completes the 2 s Amber clearance before turning Red).
  - In `TUNING`, both roads blink the colour being edited at 2 Hz (`250 ms` toggle): `RED` on entry, then `GREEN` / `AMBER` as `BTN_2` selects them.
- **`BTN_2` (`PA9`):**
  - In `MANUAL`: Advance to the next safe traffic phase (passes through 2 s Amber before switching Green to the other road; rapid presses during Amber are ignored).
  - In `TUNING`: Cycle light duration to edit (`RED` → `GRN` → `AMB`).
- **`BTN_3` (`PC7`):** In `TUNING`, increment the selected duration (`+1 s`, wraps `99` → `1`; hold ≥ 1 s for 200 ms fast repeat).
- **`BTN_4` (`PB6`):** In `TUNING`:
  - Short tap (released before 1 s): decrement the selected duration (`-1 s`, wraps `1` → `99`).
  - Hold ≥ 1 s: confirm & validate (`time_red == time_green + time_amber`). Displays `TUN SAVED!` for 1.5 s if valid, or `ERR: R!=G+A` if invalid (keeps previous durations). Saves once per hold.

