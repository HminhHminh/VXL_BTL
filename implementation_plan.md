# CO3009 Course Project — Master Implementation Plan

**Topic:** Two-Road Traffic Light System on the XNUCLEO-F103RB (`STM32F103RB`)  
**Reference:** [announcement.pdf](file:///home/minh/Tài%20liệu/VXL/announcement.pdf)  
**Target Submission:** `04/12/2026` (Report PDF + GitHub repo tag) | **Demo:** Week 15/16

---

## 1. System Architecture (Bottom-Up 4-Layer Design)

To satisfy the **Code Organization (10%)** and **State Machine (30%)** rubrics, the firmware is strictly separated into four layers. **No `HAL_*` calls are permitted outside Layer 2 (`Supporting Modules`) and `main.c`**, and **no `HAL_Delay()` calls are permitted after Phase 0**.

```mermaid
flowchart TD
    L3["Layer 3: Application / FSMs (Zero HAL)<br/>global, fsm_automatic, fsm_manual, fsm_tuning"]
    L2["Layer 2: Supporting Modules (HAL Isolation)<br/>software_timer, button, traffic_light, dht20, lcd"]
    L1["Layer 1: O(1) Cooperative Scheduler<br/>scheduler (10 ms tick via TIM2 ISR)"]
    L0["Layer 0: STM32F103RB Hardware<br/>GPIOs (D3–D10), I2C1 (PB8/PB9), TIM2, PA5/PC9/PC13"]

    L3 --> L2
    L3 --> L1
    L2 --> L1
    L2 --> L0
    L1 --> L0
```

### Target Folder Layout
```text
Core/
├── Inc/
│   ├── global.h
│   ├── scheduler.h
│   ├── software_timer.h
│   ├── button.h
│   ├── traffic_light.h
│   ├── dht20.h
│   ├── lcd.h
│   ├── fsm_automatic.h
│   ├── fsm_manual.h
│   └── fsm_tuning.h
└── Src/
    └── (matching .c files + main.c)
```

---

## 2. Verified Hardware Pin Mapping (from Schematic Fig. 1 & Fig. 2)

| Arduino Pin | STM32 Pin | Mode | Suggested `.ioc` User Label | Connected Device |
| :---: | :---: | :--- | :--- | :--- |
| `D3` | `PB3` | Output Push-Pull | `TL1_A` | Traffic Light 1 – Signal A |
| `D4` | `PB5` | Output Push-Pull | `TL1_B` | Traffic Light 1 – Signal B |
| `D5` | `PB4` | Output Push-Pull | `TL2_A` | Traffic Light 2 – Signal A |
| `D6` | `PB10` | Output Push-Pull | `TL2_B` | Traffic Light 2 – Signal B |
| `D7` | `PA8` | Input | `BTN_1` | Button Module 1 – Button 1 |
| `D8` | `PA9` | Input | `BTN_2` | Button Module 1 – Button 2 |
| `D9` | `PC7` | Input | `BTN_3` | Button Module 2 – Button 1 |
| `D10` | `PB6` | Input | `BTN_4` | Button Module 2 – Button 2 |
| `D15 / D14` | `PB8 / PB9` | `I2C1_SCL / I2C1_SDA` | `I2C1` (remapped) | DHT20 + LCD (Red I2C slots) |
| On-board | `PA5`, `PC9`, `PC13` | Output / Input | `LD2`, `LED_PC9`, `B1` | Debug LEDs & USER button |

> [!CAUTION]
> **Critical CubeIDE Configuration (Prevents Locking SWD):**
> 1. Create the project via **Board Selector → `NUCLEO-F103RB`** (never `STM32F103C6`).
> 2. Immediately set **Pinout & Configuration → System Core → SYS → Debug = Serial Wire**.
> 3. Confirm `f_TIM` in **Clock Configuration** and compute `TIM2` `PSC` and `ARR` for an exact **10 ms** tick:
>    $$T = \frac{(\text{PSC} + 1)(\text{ARR} + 1)}{f_{\text{TIM}}} = 0.01\text{ s}$$
>    Enable `TIM2 global interrupt` in NVIC and call `HAL_TIM_Base_Start_IT(&htim2)` in `main.c`.

---

## 3. Execution Phases

### Phase 0: Repository, CubeIDE Setup & Hardware Bring-Up (Steps 1–3)
- [x] **Git setup:** Create GitHub repo, add members, add `.gitignore` (`Debug/`, `Release/`, `*.o`, `*.d`, `*.elf`, `*.map`, `*.su`, `.metadata/`) and initial `README.md`. Create `dev` branch and feature branches (`feature/<module>`).
- [x] **CubeIDE project:** Configure `NUCLEO-F103RB`, `SYS → Debug = Serial Wire`, GPIOs (`D3–D10` with internal pull-ups on `BTN_1..BTN_4`), `I2C1` (`PB8/PB9`), and `TIM2` (10 ms). Verify clean build and commit base project.
- [ ] **Hardware tests (verify on physical board before demo):**
  1. Blink `PA5` every 500 ms and re-flash at least twice to confirm SWD stability.
  2. Cycle `(0,0)`, `(0,1)`, `(1,0)`, `(1,1)` on `TL1` and `TL2` (2 s each) and record the exact truth table (`RED`, `AMBER`, `GREEN`, `OFF`).
  3. Read `BTN_1..BTN_4` and `PC13` onto `PA5` to record active-low (`GPIO_PIN_RESET`) vs. active-high pressed logic.
  4. Run the I2C bus scan (`1..127`) and record the exact 7-bit addresses of **DHT20** (typically `0x38`) and **LCD** (e.g., `0x27`, `0x3F`, or `0x3E`).

---

### Phase 1: O(1) Cooperative Scheduler (Step 4 — Weight: 10%)
- [x] **Data Structure Choice:** Implement a **sorted static array delta-queue** (`sTask SCH_tasks_G[SCH_MAX_TASKS]`, e.g., `SCH_MAX_TASKS = 16`).
  - *Justification for report:* Deterministic RAM usage, zero dynamic memory fragmentation, cache-friendly, and negligible insertion overhead for small task counts ($N \le 16$).
- [x] **Core API:**
  - `SCH_Init()`: Clear task table, reset `SCH_count` and monotonic `TaskID` generator.
  - `SCH_Update()` (**strictly O(1)**, called in `TIM2` ISR): Only inspects `SCH_tasks_G[0]` — decrements `Delay` if `> 0`, sets `RunMe = 1` when `Delay == 0`.
  - `SCH_Add_Task(pFunc, DELAY, PERIOD)`: Traverse to find insertion index while subtracting preceding relative `Delay` values; shift tail right by 1; insert task with remaining relative `Delay`; subtract new task's `Delay` from the immediately following task.
  - `SCH_Delete_Task(taskID)`: Locate task; if not at tail, add its remaining `Delay` to the next task so downstream timings remain exact; shift tail left by 1.
  - `SCH_Dispatch_Tasks()` (called in `while(1)`): While `SCH_count > 0 && SCH_tasks_G[0].Delay == 0 && SCH_tasks_G[0].RunMe > 0`, pop head, execute `pTask()`, and re-add with `Delay = Period` **only if `Period > 0`** (one-shot tasks with `Period == 0` are not re-added).
  - *Critical section safety:* Briefly disable/re-enable `TIM2` IRQ (or `__disable_irq()`/`__enable_irq()`) when mutating `SCH_tasks_G` in `Add`/`Delete`/`Dispatch` so `SCH_Update()` ISR never races with list shifts.
- [x] **Scheduler Verification:**
  - Concurrent `PA5` (500 ms) and `PC9` (1000 ms) periodic blink tasks.
  - One-shot task (3000 ms) fires once and self-removes.
  - `SCH_Delete_Task()` deletes a running task without drifting remaining tasks.
  - Head, middle, tail, and equal-delay (`Delay == 0` chained) insertions verified.

---

### Phase 2: Hardware-Dependent Supporting Modules (Step 5 — Weight: 10%)
Each module gets its own `.h/.c` pair and a small scheduler-driven smoke test:

1. **`software_timer.h/.c`**:
   - Array of timers (e.g., `TIMER_TRAFFIC`, `TIMER_BLINK`, `TIMER_LCD`, `TIMER_DHT20`).
   - `setTimer(id, duration_ms)` (converts ms to 10 ms ticks), `isTimerExpired(id)`, `timerRun()` scheduled every 10 ms.
2. **`button.h/.c`**:
   - Polled every 10 ms via scheduler.
   - 3-stage shift-register debouncing per button (30 ms stable window) using pressed-level discovered in Phase 0.
   - Events: `isButtonPressed(i)` (rising edge, self-clearing), `isButtonLongPressed(i)` (held ≥ 1 s with optional repeat every 200 ms for tuning).
3. **`traffic_light.h/.c`**:
   - `typedef enum { LIGHT_OFF, LIGHT_RED, LIGHT_AMBER, LIGHT_GREEN } TrafficColor_t;`
   - `traffic_set(uint8_t road, TrafficColor_t color)` using Phase 0 truth table.
   - Optional safety wrapper `traffic_set_pair(c1, c2)` that refuses illegal combinations (`GREEN` + `GREEN`, `GREEN` + `AMBER`) and defaults to `RED` + `RED`.
4. **`dht20.h/.c`** *(Non-blocking!)*:
   - Do **not** use `HAL_Delay(80)` inside the read function.
   - Split into a tiny internal 2-step state machine scheduled periodically (e.g., every 2 s):
     1. Send trigger command `0xAC, 0x33, 0x00` via `HAL_I2C_Master_Transmit`.
     2. Wait ~100 ms (via scheduler one-shot or next tick), then read 7 bytes via `HAL_I2C_Master_Receive`, check busy bit (`buf[0] & 0x80 == 0`), convert raw 20-bit humidity & temperature into `global` variables.
5. **`lcd.h/.c`**:
   - Init, clear, `lcd_set_cursor(row, col)`, `lcd_print_str(...)`, `lcd_print_int(...)`.
   - Remember 7-bit I2C address shifted left by 1 (`addr << 1`) for STM32 HAL.
   - Use a lightweight screen buffer or periodic refresh task (e.g., every 200–500 ms) so LCD I2C traffic stays low and flicker-free.

---

### Phase 3: State Machine Design & Implementation (Step 6 — Weight: 30% + 20%)

> [!IMPORTANT]
> **Design First:** Draw all 4 diagrams (Mode-Switching FSM + `fsm_automatic` + `fsm_manual` + `fsm_tuning`) in draw.io / Mermaid and review every transition before writing code.

#### 3.1 Proposed Button Mapping (4 External Buttons)
| Button | Role |
| :---: | :--- |
| `BTN_1` | **Mode Switch** (`AUTO → MANUAL → TUNING → AUTO`) |
| `BTN_2` | **Select / Cycle** (Manual: cycle safe light state; Tuning: select Red / Green / Amber) |
| `BTN_3` | **Increment (`+1 s`)** in Tuning mode (hold for fast increment) |
| `BTN_4` | **Decrement (`-1 s`) / Confirm** — or `BTN_3` = `+`, `BTN_4` = Confirm/Save (we can finalize whether 4 buttons do Mode / Select / `+` / Confirm with wrap-around or Mode / `+` / `-` / Confirm) |

#### 3.2 Timing Invariants & Validation Rules
- Default durations: `time_red = 5 s`, `time_green = 3 s`, `time_amber = 2 s`.
- Valid bounds: `1 s <= duration <= 99 s` (e.g., `AMBER >= 1 s`, `GREEN >= 1 s`).
- **Intersection Safety Invariant:**
  $$\text{time\_red} = \text{time\_green} + \text{time\_amber}$$
  *(Ensures Road 1's Red equals Road 2's Green + Amber and vice versa, guaranteeing zero overlap.)*
- **Invalid input handling:** In `fsm_tuning`, edit temporary copies (`tmp_red`, `tmp_green`, `tmp_amber`). On Confirm:
  - If `tmp_red == tmp_green + tmp_amber` and all are within `[MIN, MAX]`: commit to active durations and show `SAVED!` on LCD.
  - Otherwise: reject commit, display an error hint on LCD (e.g., `ERR: R!=G+A`), and keep previous valid durations intact (or offer auto-sync of `Red = Green + Amber` — document the exact rule clearly in the report).

#### 3.3 Safe Mode Transitions (Core Assessment Focus)
| Transition | Lights Immediately After | Timers & State Reset | LCD Display |
| :--- | :--- | :--- | :--- |
| **Power-On → `AUTO`** | `RED1 + GREEN2` | Init `TIMER_TRAFFIC = time_green`, reset countdowns | Mode `AUTO`, R1/R2 countdowns + Temp/Hum |
| **`AUTO` → `MANUAL`** | Forward-safe paired state: if `A1` → `MAN_AMBER1_RED2` (2 s); if `A2` → `MAN_RED1_AMBER2` (2 s); if `G1` → `MAN_GREEN1_RED2`; else `MAN_RED1_GREEN2` (**never** both Green, **never** reverts Amber → Green) | Stop `TIMER_TRAFFIC` & `TIMER_COUNTDOWN` (or arm 2 s Amber clearance), `button_clear_events()` | Mode `MAN`, active road colors + Temp/Hum |
| **`MANUAL` → `TUNING`** | Both roads **blinking AMBER** (at 2 Hz) or **all RED** (safe maintenance state) | Start `TIMER_BLINK = 250 ms`; load `tmp_* = time_*`; select `TUNE_RED` | Mode `TUNING`, selected color & `tmp` value |
| **`TUNING` → `AUTO`** | `AUTO_RED1_GREEN2` (`RED1 + GREEN2`) | Reset `TIMER_TRAFFIC = time_green`, reload countdowns from committed `time_*` | Mode `AUTO`, countdowns + Temp/Hum |

#### 3.4 Modular FSM Files
- `global.h/.c`: `SystemMode_t`, `AutoState_t`, `ManualState_t`, `TuningState_t`, durations, countdowns, DHT20 readings, mode-transition helper `system_switch_mode(new_mode)`.
- `fsm_automatic.h/.c`: 4-state cycle (`RED1_GREEN2` → `RED1_AMBER2` → `GREEN1_RED2` → `AMBER1_RED2`) + 1 s countdown update.
- `fsm_manual.h/.c`: Cycles safely through `MAN_RED1_GREEN2` → `MAN_RED1_AMBER2` → `MAN_GREEN1_RED2` → `MAN_AMBER1_RED2` (passing through Amber before switching Green to the other road!).
- `fsm_tuning.h/.c`: `TUNE_RED` / `TUNE_GREEN` / `TUNE_AMBER`, blinking amber indicator, `+`/`-`/Confirm handling, validation feedback.

---

### Phase 4: Integration, Testing, Report & Submission (Step 7 — Weight: 20%)
- [ ] **Edge-Case Test Matrix:**
  - Rapid/repeated button presses (no double-triggers).
  - Switching mode mid-Amber in `AUTO`.
  - Entering invalid durations in `TUNING` (e.g., `Red != Green + Amber`, boundary `0 s` / `99 s`) and cancelling vs. confirming.
  - Unplugging/re-reading DHT20 without hanging the traffic lights.
  - Continuous stability run (≥ 15–30 minutes) checking zero drift, zero task-table overflow, and steady LCD updates.
- [x] **Code Audit:**
  - `grep` all `fsm_*.c` files to confirm **0 `HAL_` calls**.
  - `grep` entire `Core/Src/` (post-init) to confirm **0 `HAL_Delay` calls**.
  - Verify consistent naming (`<module>_<action>()`) and zero warnings under `-Wall -Wextra -Wconversion`.
- [ ] **Documentation & Submission:**
  - Complete `README.md` (overview, folder structure, CubeIDE build/flash steps, button operation guide).
  - Write report using `Template_Report_BTL_CO3009.docx` (remove grey guidance paragraphs, include pin mapping table, scheduler Array vs. Linked List justification, FSM diagrams, test results, and GitHub link + commit hash on cover page).
  - Merge `dev` → `main`, tag `v1.0-final`, push with `--tags`, and submit PDF + GitHub link on LMS.

---

## 4. Suggested Parallel Work Split (For a 3-Person Group)

| Member | Primary Ownership |
| :--- | :--- |
| **Member 1** | CubeIDE setup, `scheduler.h/.c`, `software_timer.h/.c`, `global.h/.c` + integration |
| **Member 2** | `button.h/.c`, `traffic_light.h/.c`, `fsm_automatic.h/.c`, `fsm_manual.h/.c` |
| **Member 3** | `dht20.h/.c`, `lcd.h/.c`, `fsm_tuning.h/.c`, FSM diagrams & report assembly |

*(If working solo or in a pair, follow Phases 0 → 1 → 2 → 3 → 4 sequentially.)*
