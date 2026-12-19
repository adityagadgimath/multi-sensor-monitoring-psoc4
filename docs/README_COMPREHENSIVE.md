# Multi-Sensor Monitoring System — Comprehensive README

- **Project:** `multisensorMonitoring` (template base: `mtb-example-psoc4-empty-app`, CE230705)
- **Target Device / Kit:** Infineon PSoC 4100S Plus — `CY8C4147AZI-S475` on `APP_CY8CKIT-149` (BSP v3.6.0.50737)
- **Document Version:** 1.0
- **Date:** 2026-12-19

> **Note:** An existing upstream template `README.md` is located at the project root and was left unmodified. This file is the comprehensive project-specific README under `docs/`.

---

## Table of Contents

1. [Project Overview and Features](#1-project-overview-and-features)
2. [Repository and Folder Structure](#2-repository-and-folder-structure)
3. [Hardware Setup and Wiring](#3-hardware-setup-and-wiring)
4. [Software Requirements](#4-software-requirements)
5. [Dependencies, Libraries, and Included Headers](#5-dependencies-libraries-and-included-headers)
6. [Build Configuration and Compiler Flags](#6-build-configuration-and-compiler-flags)
7. [Build and Flash Instructions](#7-build-and-flash-instructions)
8. [Expected Output and Verification Checklist](#8-expected-output-and-verification-checklist)
9. [Troubleshooting](#9-troubleshooting)
10. [Known Limitations](#10-known-limitations)
11. [License](#11-license)

---

## 1. Project Overview and Features

This project implements a bare-metal **Multi-Sensor Monitoring System** in C on an Infineon PSoC 4100S Plus microcontroller (`CY8C4147AZI-S475`). All peripheral drivers in [`main.c`](../main.c) use direct register writes without HAL or PDL API calls.

**Key Features:**
- **3-Channel SAR ADC Scan (16× Hardware Averaging):** Samples a potentiometer (`P2.0`), a 10 kΩ / 10 kΩ resistor divider (`P2.1`), and an LM35 temperature sensor (`P2.2`) every **500 ms tick**.
- **Hysteresis Indicator LEDs:** Drives LEDs on `P5.0`, `P5.1`, and `P5.2` with 200 mV / 2.0 °C hysteresis deadbands to suppress noise chatter near thresholds.
- **Breathing User LED (Hardware PWM):** Drives `P3.4` (`CYBSP_USER_LED`) with a 1 kHz PWM signal from TCPWM Counter 2, stepping duty cycle by `±2` every 10 ms (`0` to `998`, ~9.98 s full cycle).
- **UART Telemetry Output:** Sends one formatted status line every **1.0 s** (every 2nd scan) via `SCB3` TX on `P7.1` at **9600 baud, 8N1**.
- **Deterministic Interrupt Architecture:** Three prioritized NVIC interrupts (`TCPWM0` Prio 0, `SAR` Prio 1, `TCPWM2` Prio 2) with a flag-based handshake to `main()`.
- **Compact Integer Math:** No floating-point or `printf`/`sprintf` calls in `main.c`.

For deep architectural details, clock derivations, and timing diagrams, see [`PROCEDURAL_DOCUMENT.md`](PROCEDURAL_DOCUMENT.md). For a quick 10-minute setup sheet, see [`EXECUTION_GUIDE.md`](EXECUTION_GUIDE.md).

---

## 2. Repository and Folder Structure

```text
multisensorMonitoring/
├── .mtbLaunchConfigs/              # Eclipse/ModusToolbox launch configs (KitProg3/MiniProg4 SWD)
│   ├── Advanced Programming.launch
│   ├── multisensorMonitoring Attach (KitProg3_MiniProg4).launch
│   ├── multisensorMonitoring Debug (KitProg3_MiniProg4).launch
│   ├── multisensorMonitoring Erase Device.launch
│   └── multisensorMonitoring Program.launch
├── .settings/                      # Eclipse project preferences (modustoolbox.prefs, CDT)
├── bsps/
│   └── TARGET_APP_CY8CKIT-149/     # Board Support Package v3.6.0.50737 (CY8C4147AZI-S475)
│       ├── config/                 # design.modus, design.cycapsense, GeneratedSource/
│       ├── docs/                   # Generated Doxygen BSP API docs
│       ├── TOOLCHAIN_ARM/          # Arm Compiler linker script (linker.sct)
│       ├── TOOLCHAIN_GCC_ARM/      # GCC linker script (linker.ld)
│       ├── TOOLCHAIN_IAR/          # IAR linker script (linker.icf)
│       ├── .cyignore               # Ignores docs/
│       ├── bsp.mk                  # Device MPN, Flash/SRAM size, IP blocks
│       ├── cybsp.c / cybsp.h       # Board init (not called by main.c)
│       ├── props.json              # BSP metadata & version (3.6.0.50737)
│       ├── README.md / RELEASE.md  # BSP documentation & compatibility table
│       ├── startup_psoc4100sp.c    # Reset handler & vector table (v2.1.0)
│       └── system_cat2.c / .h      # SystemInit(), 24 MHz default clock (v2.1)
├── build/                          # Generated build metadata (compile_commands.json, flags, etc.)
├── deps/
│   └── assetlocks.json             # Locked dependency release tags
├── docs/                           # This documentation set (added without modifying project files)
│   ├── images/
│   │   ├── timing_diagram_one_tick.png
│   │   └── timing_diagram_overview.png
│   ├── EXECUTION_GUIDE.md
│   ├── index.html
│   ├── PROCEDURAL_DOCUMENT.md
│   └── README_COMPREHENSIVE.md
├── libs/                           # .mtb dependency descriptors & generated mtb.mk / app.mk
├── .clang-format / .clangd         # Editor formatting/LSP config
├── .cproject / .project            # Eclipse CDT project metadata
├── .gitignore / .mtb-prefs.json / .mtbqueryapi
├── LICENSE                         # Infineon EULA
├── main.c                          # Application firmware (bare-metal register-level C)
├── Makefile                        # ModusToolbox top-level Makefile (TARGET=APP_CY8CKIT-149)
├── project_info.json               # Project GUID
└── README.md                       # Upstream template README (CE230705 v3.11.0, unmodified)
```

---

## 3. Hardware Setup and Wiring

### 3.1 Board and Target Device

| Parameter | Value | Source |
|-----------|-------|--------|
| Development Kit | `APP_CY8CKIT-149` (PSoC 4100S Plus Prototyping Kit) | `Makefile`, `bsps/TARGET_APP_CY8CKIT-149/README.md` |
| MCU Part Number (MPN) | `CY8C4147AZI-S475` (die `PSoC4AS3`) | `bsps/TARGET_APP_CY8CKIT-149/bsp.mk` |
| CPU Core | Arm Cortex-M0+ (`CORE_NAME_CM0P_0`) | `bsps/TARGET_APP_CY8CKIT-149/bsp.mk` |
| Flash / SRAM / Stack | 128 KB Flash / 16 KB SRAM / 1 KB Stack | `bsp.mk`, `TOOLCHAIN_GCC_ARM/linker.ld` |
| Supply Voltage | `VDDA = 3300 mV`, `VDDD = 3300 mV` | `config/design.modus`, BSP `README.md` |
| Programmer / Debugger | On-board **KitProg3** (or MiniProg4) via SWD | `.mtbLaunchConfigs/*.launch`, root `README.md` |
| USB-UART Bridge | KitProg3 virtual COM port connected to `P7.1` (TX) | `config/design.modus` (`CYBSP_DEBUG_UART_TX`) |
| SWD Pins | `P3.2` (`CYBSP_SWDIO`), `P3.3` (`CYBSP_SWDCK`) | `config/design.modus` |

> **KitProg2 note (from root `README.md`):** Some PSoC 4 kits ship with KitProg2 firmware. ModusToolbox requires **KitProg3**. Upgrade using Infineon Firmware Loader (`fw-loader`) if you see `"unable to find CMSIS-DAP device"` or `"KitProg firmware is out of date"`.

### 3.2 Complete Pin Map and Wiring Table

| Pin | Signal / Peripheral | Direction / Mode | Connected Part / Circuit | Threshold / Behavior | `design.modus` Alias |
|-----|---------------------|------------------|--------------------------|----------------------|----------------------|
| `P2.0` | SAR ADC `CH0` | Analog Input (High-Z) | Potentiometer wiper (0 to VDDA = 3.3 V) | `pot_mv` (0–3300 mV) | `CYBSP_LED_SLD4`, `CYBSP_LED9`, `CYBSP_USER_LED6` *(see note below)* |
| `P2.1` | SAR ADC `CH1` | Analog Input (High-Z) | 10 kΩ / 10 kΩ voltage divider midpoint | `vin_mv = pin_mv × 2` (max 6600 mV input) | None |
| `P2.2` | SAR ADC `CH2` | Analog Input (High-Z) | LM35 temperature sensor output (10 mV/°C) | `temp_x10` (0.1 °C units) | `CYBSP_LED_SLD5`, `CYBSP_LED10`, `CYBSP_USER_LED7` *(see note below)* |
| `P3.4` | TCPWM2 line 0 | Digital Output (Strong Drive) | On-board User LED | 1 kHz PWM breathing, duty 0–998 (~9.98 s cycle) | `CYBSP_LED1`, `CYBSP_USER_LED`, `CYBSP_USER_LED1` |
| `P5.0` | GPIO `PRT5[0]` | Digital Output (Strong Drive) | Pot indicator LED (active-HIGH in firmware) | ON `>= 2000 mV`, OFF `<= 1800 mV` | `CYBSP_SPI_MOSI` |
| `P5.1` | GPIO `PRT5[1]` | Digital Output (Strong Drive) | Vin indicator LED (active-HIGH in firmware) | ON `>= 5000 mV`, OFF `<= 4800 mV` | `CYBSP_SPI_MISO` |
| `P5.2` | GPIO `PRT5[2]` | Digital Output (Strong Drive) | Temperature indicator LED (active-HIGH in firmware) | ON `>= 40.0 °C`, OFF `<= 38.0 °C` | `CYBSP_LED_BTN0`, `CYBSP_LED11`, `CYBSP_USER_LED8`, `CYBSP_SPI_CLK` |
| `P7.1` | SCB3 UART TX | Digital Output (Strong Drive) | KitProg3 USB-UART RX (TX-only from MCU) | 9600 baud, 8N1, every 1.0 s | `CYBSP_DEBUG_UART_TX` |

### 3.3 External Component Notes

- **Voltage divider (`P2.1`):** 10 kΩ top resistor (to input voltage `Vin`) and 10 kΩ bottom resistor (to GND). Midpoint feeds `P2.1` so `Vpin = Vin / 2`. Keep `Vin ≤ 6.6 V` so `P2.1` never exceeds `VDDA = 3.3 V`.
- **Resistor tolerance, potentiometer resistance value, LM35 exact package/supply, external LED part numbers & series resistor values:** *Not found in project files - please confirm.*
- **Pin-sharing caution:** `P2.0`, `P2.2`, and `P5.2` carry on-board LED / SPI aliases in `design.modus`. Ensure external sensor/LED wiring accounts for any populated on-board circuitry on `APP_CY8CKIT-149`.

---

## 4. Software Requirements

| Component | Version / Detail | Source |
|-----------|------------------|--------|
| ModusToolbox Software | `tools_3.9` (installed build environment; Configurator Backend `3.90.0`) | `build/mtbquery-info.mk`, `cycfg_system.c` |
| ModusToolbox (BSP validated / min) | `3.8.0` validated; minimum `3.0.0` (template README notes v3.8+) | `bsps/TARGET_APP_CY8CKIT-149/RELEASE.md`, `props.json`, `README.md` |
| C Toolchain (`GCC_ARM`, active) | GNU Arm Embedded `14.2.1` (`arm-none-eabi-gcc`) | `Makefile`, `build/mtbquery-info.mk` |
| Alternate Supported Toolchains | Arm Compiler `6.22` (`ARM`), IAR `9.50.2` (`IAR`) | `RELEASE.md`, `README.md` |
| Programming / Debug Tools | `ModusToolboxProgtools-2.0` (`openocd`, `mtb-programmer`, `fw-loader`) | `build/mtbquery-info.mk` |
| Legacy Progtools Detected | `ModusToolboxProgtools-1.9` (`ChipLoad`, `DetAndId`, `MbtP`) | `build/mtbquery-info.mk` |
| Operating System | Build metadata shows Windows paths (`.exe`, `modus-shell`); exact OS version: *Not found in project files - please confirm.* ModusToolbox also supports Linux and macOS per `README.md`. | `Makefile`, `build/mtbquery-info.mk`, `README.md` |
| Serial Terminal Program | *Not found in project files - please confirm.* (e.g., PuTTY, Tera Term, or VS Code Serial Monitor configured to **9600 baud, 8 data bits, No parity, 1 stop bit (8N1), no flow control**.) | Derived from `main.c` (`SCB3_Init`, `Clock_Init`) |
| USB / KitProg3 Driver | KitProg3 USB-UART (virtual COM port) & CMSIS-DAP interface | `.mtbLaunchConfigs/*.launch`, root `README.md` |

---

## 5. Dependencies, Libraries, and Included Headers

### 5.1 Locked Library Dependencies (`libs/*.mtb` & `deps/assetlocks.json`)

| Asset Name | Locked Version / Tag | Repository URL | Shared Path Macro |
|------------|----------------------|----------------|-------------------|
| `cmsis` | `release-v6.1.1` | https://github.com/Infineon/cmsis | `$$ASSET_REPO$$/cmsis/release-v6.1.1` |
| `core-lib` | `release-v1.8.0` | https://github.com/cypresssemiconductorco/core-lib | `$$ASSET_REPO$$/core-lib/release-v1.8.0` |
| `core-make` | `release-v3.10.0` | https://github.com/cypresssemiconductorco/core-make | `$$ASSET_REPO$$/core-make/release-v3.10.0` |
| `device-db` | `release-v4.43.0` (`4.43.0.11698` in `cycfg_system.c`) | https://github.com/Infineon/device-db | `$$GLOBAL$$/device-db/release-v4.43.0` |
| `mtb-pdl-cat2` | `release-v2.24.0` (`2.24.0.18675` in `cycfg_system.c`) | https://github.com/cypresssemiconductorco/mtb-pdl-cat2 | `$$ASSET_REPO$$/mtb-pdl-cat2/release-v2.24.0` |
| `recipe-make-cat2` | `release-v2.7.0` | https://github.com/cypresssemiconductorco/recipe-make-cat2 | `$$ASSET_REPO$$/recipe-make-cat2/release-v2.7.0` |

### 5.2 Header Files Included

**Directly included by `main.c`:**

| Header | Included By | What It Provides |
|--------|-------------|------------------|
| `<stdint.h>` | `main.c` | Fixed-width integer types (`uint8_t`, `uint16_t`, `uint32_t`). *Only header included by `main.c`.* |

**Included across BSP and generated project files (compiled into build, mostly unused/garbage-collected at link time):**

| Header | Included By | What It Provides |
|--------|-------------|------------------|
| `<stdbool.h>`, `<stddef.h>`, `<stdlib.h>`, `<string.h>` | `startup_psoc4100sp.c`, `system_cat2.c`, `cybsp.c`, `cycfg_capsense*.h` | Standard C boolean, size/NULL, utility, and `memcpy` definitions |
| `system_cat2.h` | `startup_psoc4100sp.c`, `system_cat2.c` | `SystemInit()`, `SystemCoreClock`, `SystemCoreClockUpdate()` declarations |
| `cy_device.h`, `cy_device_headers.h` | `startup_psoc4100sp.c`, `system_cat2.c`, `cycfg_capsense.h`, `cycfg_routing.c` | Device-specific register structs, IRQs, and macros for `CY8C4147AZI-S475` |
| `cy_syslib.h`, `cy_utils.h` | `startup_psoc4100sp.c`, `system_cat2.c` | Fault handler (`Cy_SysLib_ProcessingFault`), section/attribute macros |
| `cy_sysclk.h`, `cy_syspm.h`, `cy_wdt.h` | `system_cat2.c`, `cycfg_clocks.h`, `cycfg_peripherals.h`, `cycfg_system.h` | Clock, power management, and watchdog PDL driver declarations |
| `cy_gpio.h`, `cy_csd.h`, `cy_trigmux.h` | `cycfg_pins.h`, `cycfg_peripherals.h`, `cycfg_routing.c` | GPIO, CSD/CapSense, and trigger multiplexer PDL headers |
| `cy_capsense.h`, `cy_capsense_common.h` | `cycfg_capsense.h`, `cycfg_capsense_tuner_regmap.h` | CapSense middleware declarations (unused by `main.c`) |
| `cy_result.h`, `cyhal_hwmgr.h`, `cyhal_pin_package.h` | `cybsp*.h`, `cycfg_clocks.h`, `cycfg_pins.h` | Result codes and optional HAL declarations (`CY_USING_HAL` is not defined) |
| `cybsp.h`, `cybsp_types.h`, `cybsp_hw_config.h`, `cybsp_doc.h`, `cybsp_pins.h` | `cybsp.c`, `cybsp*.h` | Board support APIs and pin macros |
| `cycfg.h`, `cycfg_clocks.h`, `cycfg_notices.h`, `cycfg_peripherals.h`, `cycfg_pins.h`, `cycfg_routing.h`, `cycfg_system.h` | `cycfg*.c`, `cybsp_doc.h` | Device Configurator generated declarations |
| `cycfg_capsense.h`, `cycfg_capsense_defines.h` | `cycfg_capsense.c`, `cycfg_capsense.h` | Generated CapSense configuration declarations |

---

## 6. Build Configuration and Compiler Flags

Taken from `Makefile`, `build/.cflags`, `build/.ldflags`, and `build/.defines`:

- **Target:** `TARGET=APP_CY8CKIT-149`, **Config:** `CONFIG=Debug`, **Toolchain:** `TOOLCHAIN=GCC_ARM`
- **Output base name:** `mtb-example-psoc4-empty-app` (`.elf` / `.hex` under `build/APP_CY8CKIT-149/Debug/` or `build/last_config/`)
- **Linker script:** `bsps/TARGET_APP_CY8CKIT-149/TOOLCHAIN_GCC_ARM/linker.ld` (`cy8c4xx7.ld` v2.0.1)
- **Compiler flags (`.cflags`):**
  ```text
  -c -mcpu=cortex-m0plus --specs=nano.specs -Og -mthumb -ffunction-sections -fdata-sections -ffat-lto-objects -g -Wall -pipe -MMD -MP -MF $out.d -MT $out
  ```
- **Linker flags (`.ldflags`):**
  ```text
  -mcpu=cortex-m0plus --specs=nano.specs -mthumb -ffunction-sections -fdata-sections -ffat-lto-objects -g -Wall -pipe -Wl,--gc-sections -T"bsps/TARGET_APP_CY8CKIT-149/TOOLCHAIN_GCC_ARM/linker.ld" -Wl,-Map,@mapfile -Wl,--start-group @objs -Wl,--end-group -o @elffile
  ```
- **Key Defines (`.defines`):** `TARGET_APP_CY8CKIT-149`, `CY_TARGET_BOARD=APP_CY8CKIT-149`, `CY8C4147AZI_S475`, `CORE_NAME_CM0P_0=1`, `COMPONENT_PSOC4100SP`, `COMPONENT_CAT2`, `COMPONENT_CM0P`, `COMPONENT_GCC_ARM`, `COMPONENT_Debug`, `DEBUG`.

---

## 7. Build and Flash Instructions

No edits to `Makefile` or any project file are required.

### 7.1 Command Line (`modus-shell` on Windows, or shell on Linux/macOS)

1. Open **modus-shell** (Start menu on Windows) and change to the project root:
   ```bash
   cd <path-to-project>
   ```
2. **Required on a fresh clone** (`libs/` and `build/` are not committed to the repository) — fetch locked dependencies:
   ```bash
   make getlibs
   ```
   *(In Eclipse IDE, open **Library Manager** from the Quick Panel to fetch dependencies.)*
3. Build the firmware:
   ```bash
   make build -j16
   ```
4. Connect the `CY8CKIT-149` board over USB and flash via KitProg3:
   ```bash
   make -j16 program
   ```
5. *(Optional)* To erase the device or perform a clean rebuild:
   ```bash
   make erase
   make clean
   ```

### 7.2 ModusToolbox Eclipse IDE

1. Open Eclipse IDE for ModusToolbox and select the workspace containing `multisensorMonitoring` (or import via **File → Import → Existing Projects into Workspace**).
2. In the **Project Explorer**, select `multisensorMonitoring`.
3. In the **Quick Panel**, click:
   - **Build Application** to compile (`CONFIG=Debug`).
   - **multisensorMonitoring Program** (maps to `make -j16 program`) to flash via KitProg3.
   - **multisensorMonitoring Debug (KitProg3_MiniProg4)** to start an OpenOCD GDB session (stops at `main()`, SVD: `psoc4100sp.svd`, GDB port `3333`, Telnet port `4444`).
   - **multisensorMonitoring Attach (KitProg3_MiniProg4)** or **Erase Device** as needed.

---

## 8. Expected Output and Verification Checklist

### 8.1 Serial Terminal Output (9600 baud, 8N1)

Approximately **1.0 second** after reset (and every 1.0 s thereafter), one CRLF-terminated ASCII line is printed:

```text
POT=2150 mV  VIN=5012 mV  TEMP=25.4 C
```

*(Exact values depend on your potentiometer position, divider input voltage, and ambient temperature. Format uses two spaces before `VIN=` and two spaces before `TEMP=`.)*

### 8.2 Expected LED Behavior

| LED Pin | Expected Behavior |
|---------|-------------------|
| `P3.4` (User LED) | Smoothly fades brighter and dimmer continuously in a ~9.98 s triangle cycle (~4.99 s up, ~4.99 s down) immediately after reset. |
| `P5.0` (Pot LED) | Turns **ON** when `POT >= 2000 mV`; turns **OFF** when `POT <= 1800 mV`; holds previous state between `1801` and `1999 mV`. |
| `P5.1` (Vin LED) | Turns **ON** when `VIN >= 5000 mV`; turns **OFF** when `VIN <= 4800 mV`; holds previous state between `4801` and `4999 mV`. |
| `P5.2` (Temp LED) | Turns **ON** when `TEMP >= 40.0 C`; turns **OFF** when `TEMP <= 38.0 C`; holds previous state between `38.1` and `39.9 C`. |

### 8.3 Verification Checklist

- [ ] Project builds cleanly with `TOOLCHAIN=GCC_ARM`, `TARGET=APP_CY8CKIT-149`, `CONFIG=Debug`.
- [ ] Board flashes via KitProg3 without CMSIS-DAP errors.
- [ ] User LED (`P3.4`) breathes smoothly (full cycle ≈ 10 s).
- [ ] Serial terminal at **9600 8N1** prints one line every **1.0 s** matching `POT=xxxx mV  VIN=xxxx mV  TEMP=xx.x C`.
- [ ] Turning the potentiometer sweeps `POT` from `~0` to `~3300 mV`; `P5.0` switches ON ≥ 2000 mV and OFF ≤ 1800 mV.
- [ ] Varying `Vin` across 4.8 V–5.0 V (keeping `Vin ≤ 6.6 V`) toggles `P5.1` with hysteresis.
- [ ] Warming the LM35 above 40.0 °C turns `P5.2` ON; letting it cool to ≤ 38.0 °C turns `P5.2` OFF.

---

## 9. Troubleshooting

| Symptom | Likely Cause | Fix / What to Check |
|---------|--------------|---------------------|
| No serial output | Wrong COM port, cable disconnected, or wrong KitProg3 mode | Check Device Manager for KitProg3 USB-UART COM port; confirm `P7.1` TX connection; press board Reset. |
| Garbled characters in terminal | Wrong baud rate or clock mismatch | Set terminal to **9600 baud, 8N1, no flow control**. Verify `cybsp_init()` is **not** called (at 48 MHz, UART would transmit at 19200 baud instead of 9600). |
| `unable to find CMSIS-DAP device` / `KitProg firmware is out of date` | Board running KitProg2 | Upgrade board firmware to **KitProg3** using Infineon Firmware Loader (`fw-loader`). |
| ADC reads `0` on a channel | Sensor disconnected, unpowered, shorted to GND, or wrong pin | Check power/GND, verify wiring to `P2.0` (pot), `P2.1` (divider), `P2.2` (LM35), and measure pin voltage with a multimeter. |
| ADC reads full-scale (`3300 mV` / `6600 mV` / `330.0 C`) | Pin shorted to 3.3 V, divider input > 6.6 V, or floating/open input | Check divider resistors (both 10 kΩ), verify LM35/pot ground return, ensure `P2.x` pin voltage ≤ 3.3 V. |
| User LED (`P3.4`) not breathing | Firmware not running, wrong target board, or PWM pin conflict | Confirm build/program succeeded for `APP_CY8CKIT-149`, press Reset, confirm `P3.4` (`CYBSP_USER_LED`) is connected/unmodified. |
| Temperature reading is wildly wrong or jumps | LM35 wired backwards, ungrounded, noisy supply, or `P2.2` pin sharing | Verify LM35 pinout (Vcc, Vout, GND), keep GND shared with board, check whether on-board LED on `P2.2` (`CYBSP_LED_SLD5`) loads the LM35 output. |
| Indicator LED (`P5.0–P5.2`) chatters or stays wrong | Wiring polarity (active-HIGH vs active-LOW) or signal stuck in deadband | Confirm LED anode connects to `P5.x` via series resistor to GND (active-HIGH). Move input clearly above ON or below OFF threshold. |
| `Unable to find any of the available CY_TOOLS_PATHS` | ModusToolbox installed in a non-default directory | Run `make` from **modus-shell**, or pass `CY_TOOLS_PATHS=<path>/tools_3.9` on the command line (without editing `Makefile`). |

---

## 10. Known Limitations

- **No calibration or rounding:** Assumes exact `VDDA = 3300 mV`, exact `10k / 10k` divider ratio, and exact `10 mV/°C` LM35 slope; integer division truncates downward.
- **Input voltage ceiling:** Maximum measurable `Vin` on `P2.1` is `6600 mV` (`VDDA × 2`). Exceeding `6.6 V` risks damaging the MCU pin.
- **Clock assumption:** Assumes reset default **24 MHz** HFCLK (`cybsp_init()` is intentionally omitted). Calling `cybsp_init()` without updating divider values will double all peripheral speeds.
- **TX-only blocking UART:** No RX command interface; CPU busy-waits ~32.3 ms (estimated) per 39-byte line in the TX FIFO polling loop.
- **No watchdog or fault recovery:** Watchdog timer is disabled in `SystemInit()`.
- **Template metadata:** `APPNAME` in `Makefile` remains `mtb-example-psoc4-empty-app`; `main.c` header comment still references the empty template.

---

## 11. License

- **`main.c` (lines 11–38):** Copyright `(c) 2020-2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.` Provided under the license agreement accompanying the software package from which it was obtained; provided **AS-IS** with no warranty.
- **Root `LICENSE` file:** Infineon End User License Agreement (EULA).
- **Supporting build/BSP files (`Makefile`, `bsp.mk`, `linker.ld`, `startup_psoc4100sp.c`, `system_cat2.c`, `cybsp.c`):** `SPDX-License-Identifier: Apache-2.0`.
