# CO3009 Course Project – Submission

**Topic:** Two-Road Traffic Light System on the XNUCLEO-F103RB Board
**Course:** Microprocessors – Microcontrollers (CO3009) – Class CC03 – Group 68
**Lecturer:** PHAN VAN SY

| No. | Full name             | Student ID |
|-----|-----------------------|------------|
| 1   | Đặng Gia Phước Toàn   | 2453256    |
| 2   | Nguyễn Thanh Thế      | 2453191    |
| 3   | Hoàng Trọng Huy Minh  | 2452743    |

## Links

| Item               | Link / value |
|--------------------|--------------|
| GitHub repository  | https://github.com/HminhHminh/VXL_BTL |
| Submission branch  | `report/template-docx` |
| Final commit       | `d7df5d0` (`d7df5d0473c038963b632f32d508e577e2cf3577`) |
| Demo video         | https://drive.google.com/drive/u/1/folders/1RZqaZuvrTOWzkhxxxPyqjil3MBtSc3jN |

## Requirement checklist

| # | Requirement | Deliverable in this package | Status |
|---|-------------|-----------------------------|--------|
| 1 | Demo | Live demo on the board following the script below; recorded video at the Demo video link | Ready |
| 2 | Publish source code (GitHub) – optional | This public repository, commit `d7df5d0` | Done |
| 3 | Submit report (with GitHub link) | `report/CO3009_2453256_2453191_2452743_Report.pdf` (+ `.docx`); the cover page gives the GitHub link, branch and final commit | Done |

## Where things are in this repository

| Deliverable | Path |
|-------------|------|
| Report (submit this) | `report/CO3009_2453256_2453191_2452743_Report.pdf` |
| Report source (Word) | `report/CO3009_2453256_2453191_2452743_Report.docx` |
| Firmware project | `VXL_BTL/` (STM32CubeIDE: `Core/`, `Drivers/`, `VXL_BTL.ioc`) |
| State-machine diagrams | `Diagram/` |
| Host tests | `report/tests/` |

## Building and flashing

1. STM32CubeIDE → File → Open Projects from File System → select `VXL_BTL/VXL_BTL`.
2. Build (Ctrl+B): the build of commit `d7df5d0` gives 0 errors and 0 warnings.
3. Run (Ctrl+F11) to flash over ST-LINK (SWD), or copy `Debug/VXL_BTL.bin` to the ST-LINK USB drive.

## Demo script

Default durations after reset: Red = 5 s, Green = 3 s, Amber = 2 s.

1. **Automatic mode (power-up):** both roads cycle R1/G2 → R1/A2 → G1/R2 → A1/R2. LCD row 1 shows the 1 s countdown (`AUTO 1:R05 2:G03`), row 2 shows temperature and humidity from the DHT20 (`T:25.3C H:60.1%`).
2. **Manual mode:** press `BTN_1` (`MAN  1:R   2:G`). Each `BTN_2` press advances one phase; Green always passes through Amber before the other road turns Green. Switching from Automatic while a road is Amber keeps the Amber phase.
3. **Tuning mode:** press `BTN_1` (`TUN RED:05s`); both roads blink the colour being edited at 2 Hz. `BTN_2` selects Red → Green → Amber (the blink colour follows), `BTN_3` +1 s (hold to repeat), `BTN_4` tap −1 s.
   - Hold `BTN_4` 1 s with Red ≠ Green + Amber → `ERR: R!=G+A`, old durations kept.
   - Make Red = Green + Amber and hold `BTN_4` 1 s → `TUN SAVED!`.
4. **Back to Automatic:** press `BTN_1`; the cycle runs with the saved durations. Edits that were not saved with `BTN_4` are discarded.
5. **(Optional) Sensor fault:** unplug the DHT20 → row 2 shows `T:--.-C H:--.-%` while the lights keep running; plug it back in to resume readings.

## Notes before submitting

- The report changes are on branch `report/template-docx`; they reach `main` once the pull request is merged. If you submit `main` instead, update the branch and commit on the report cover.
- Still to complete in the report: hardware photo (Figure 1.1) and the *Share (%)* column on the cover.
- The host-test logs in report section 4.1.2 were produced before the latest Manual/Tuning changes and have not been re-run.
