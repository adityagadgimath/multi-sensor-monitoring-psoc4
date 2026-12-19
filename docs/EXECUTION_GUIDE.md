# Multi-Sensor Monitoring System — Quick Execution Guide

- **Project:** `multisensorMonitoring` (`CY8C4147AZI-S475` / `APP_CY8CKIT-149`)
- **Document Version:** 1.0
- **Date:** 2026-12-19

## Table of Contents

1. [Prerequisites Checklist](#1-prerequisites-checklist)
2. [Open Project](#2-open-project)
3. [Build](#3-build)
4. [Program (Flash)](#4-program-flash)
5. [Open Serial Terminal](#5-open-serial-terminal)
6. [Expected Output](#6-expected-output)
7. [Quick Functional Test (~2 min)](#7-quick-functional-test-2-min)
8. [Common Fixes](#8-common-fixes)

---

## 1. Prerequisites Checklist

- [ ] `APP_CY8CKIT-149` board (`CY8C4147AZI-S475`) with **KitProg3** firmware and USB cable.
- [ ] ModusToolbox installed (`tools_3.9` detected; BSP validated with `3.8.0`, min `3.0.0`) with `GCC_ARM` `14.2.1`.
- [ ] Serial terminal installed (e.g., PuTTY or Tera Term — *not specified in project files*).
- [ ] Hardware wired (common GND, `VDDA = 3300 mV`):
  - `P2.0` → Potentiometer wiper (`0–3.3 V`)
  - `P2.1` → `10 kΩ / 10 kΩ` divider midpoint (`Vin ≤ 6.6 V`)
  - `P2.2` → LM35 output (`10 mV/°C`)
  - `P5.0` / `P5.1` / `P5.2` → Indicator LEDs (Pot / Vin / Temp)
  - `P3.4` → On-board User LED (breathing)
  - `P7.1` → KitProg3 USB-UART TX (on-board debug bridge)

---

## 2. Open Project

- **Option A — CLI (`modus-shell` on Windows):**
  ```bash
  cd <path-to-project>
  ```
- **Option B — Eclipse IDE for ModusToolbox:**
  1. Launch Eclipse IDE for ModusToolbox.
  2. Import/open `multisensorMonitoring` (`File → Import → Existing Projects into Workspace`).
  3. Select `multisensorMonitoring` in **Project Explorer**.

---

## 3. Build

- **CLI (`libs/` and `build/` are not in the repository — always run `make getlibs` first on a fresh clone):**
  ```bash
  make getlibs
  make build -j16
  ```
- **Eclipse IDE:** Quick Panel → **Library Manager** (to restore dependencies if missing), then **Build Application**.

*Do not edit `Makefile`. Active config is `TARGET=APP_CY8CKIT-149`, `TOOLCHAIN=GCC_ARM`, `CONFIG=Debug`.*

---

## 4. Program (Flash)

1. Plug the `APP_CY8CKIT-149` board into USB.
2. Flash firmware:
   - **CLI:**
     ```bash
     make -j16 program
     ```
   - **Eclipse IDE:** Quick Panel → **multisensorMonitoring Program**.

*(Optional erase: `make erase` or Quick Panel → **multisensorMonitoring Erase Device**.)*

---

## 5. Open Serial Terminal

1. Find the **KitProg3 USB-UART** COM port in Device Manager (Windows) or `/dev/ttyACM*` (Linux).
2. Configure the terminal:
   - **Baud rate:** `9600`
   - **Data bits:** `8`
   - **Parity:** `None`
   - **Stop bits:** `1` (`8N1`)
   - **Flow control:** `None`
3. Press the board **Reset** button.

---

## 6. Expected Output

- **Immediately:** `P3.4` user LED starts breathing smoothly (~10 s full cycle: ~5 s fade in, ~5 s fade out).
- **After ~1.0 s (and every 1.0 s after):** One line prints per second:

```text
POT=2150 mV  VIN=5012 mV  TEMP=25.4 C
```

*(Typical values shown; two spaces before `VIN=` and `TEMP=`.)*

---

## 7. Quick Functional Test (~2 min)

1. **Breathing LED (`P3.4`):** Confirm smooth fade up and fade down (~9.98 s cycle).
2. **Potentiometer (`P2.0` → `P5.0`):**
   - Turn above **2000 mV** → `P5.0` LED turns **ON**.
   - Turn to ~1900 mV (deadband) → `P5.0` LED stays **ON**.
   - Turn to **1800 mV or lower** → `P5.0` LED turns **OFF**.
3. **Voltage divider (`P2.1` → `P5.1`):** *(keep `Vin ≤ 6.6 V`)*
   - Raise `Vin` to **5000 mV or higher** → `P5.1` LED turns **ON**.
   - Lower `Vin` to **4800 mV or lower** → `P5.1` LED turns **OFF**.
4. **LM35 temperature (`P2.2` → `P5.2`):**
   - Gently warm the LM35 to **40.0 °C or higher** → `P5.2` LED turns **ON**.
   - Let it cool to **38.0 °C or lower** → `P5.2` LED turns **OFF**.

---

## 8. Common Fixes

| Issue | Quick Fix |
|-------|-----------|
| Garbled serial text | Switch terminal to **9600 baud, 8N1, no flow control**. |
| No serial output | Confirm KitProg3 COM port, check `P7.1` connection, press Reset. |
| `CMSIS-DAP` / `KitProg firmware out of date` | Upgrade board firmware from KitProg2 to **KitProg3** using `fw-loader`. |
| `CY_TOOLS_PATHS` error | Run inside **modus-shell**, or pass `CY_TOOLS_PATHS=<path>/tools_3.9`. |
| Channel stuck at `0` or `3300`/`6600` mV | Check sensor power, common GND, pin wiring (`P2.0`/`P2.1`/`P2.2`), and `Vin ≤ 6.6 V`. |
| `P5.0–P5.2` LED not lighting | Verify LED polarity (active-HIGH from pin through resistor to GND). |
| Wrong LM35 reading | Verify LM35 pinout and check `P2.2` for on-board LED loading (`CYBSP_LED_SLD5`). |
