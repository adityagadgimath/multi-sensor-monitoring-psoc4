# Multi-Sensor Monitoring System — Procedural Document

- **Project:** `multisensorMonitoring` (template base: `mtb-example-psoc4-empty-app`)
- **Target Device / Kit:** Infineon PSoC 4100S Plus — `CY8C4147AZI-S475` on `APP_CY8CKIT-149` (BSP v3.6.0.50737)
- **Firmware Source:** [`main.c`](../main.c) (bare-metal, direct register-level C; no HAL or PDL calls)
- **Document Version:** 1.0
- **Date:** 2026-12-19

---

## Table of Contents

1. [Purpose and Scope](#1-purpose-and-scope)
2. [System Architecture Block Diagram](#2-system-architecture-block-diagram)
3. [Evidence Files Used](#3-evidence-files-used)
4. [Boot Sequence and Initialization Order](#4-boot-sequence-and-initialization-order)
5. [Clock Tree and Divider Calculations](#5-clock-tree-and-divider-calculations)
6. [SAR ADC Configuration and Conversion Formulas](#6-sar-adc-configuration-and-conversion-formulas)
7. [Interrupt-Driven Design and Priorities](#7-interrupt-driven-design-and-priorities)
8. [Hysteresis LED Control Algorithm](#8-hysteresis-led-control-algorithm)
9. [Breathing PWM LED Algorithm](#9-breathing-pwm-led-algorithm)
10. [UART Formatting and Blocking Behavior](#10-uart-formatting-and-blocking-behavior)
11. [Timing Analysis (One Tick and 1 s Cycle)](#11-timing-analysis-one-tick-and-1-s-cycle)
12. [Global Variable Reference](#12-global-variable-reference)
13. [Function Reference](#13-function-reference)
14. [Observations (code not modified)](#14-observations-code-not-modified)

---

## 1. Purpose and Scope

This document explains how the **Multi-Sensor Monitoring System** firmware executes step by step on the Infineon PSoC 4100S Plus (`CY8C4147AZI-S475`, Arm Cortex-M0+) and documents **why** each register setting and algorithmic decision is structured the way it is.

The firmware performs four concurrent tasks using bare-metal direct register access (`#include <stdint.h>` only; no HAL or PDL API calls in `main.c`):

1. **Periodic sensor acquisition:** Every 500 ms **tick**, TCPWM Counter 0 triggers a 3-channel, 16-sample hardware-averaged SAR ADC **scan** across a potentiometer (`P2.0`), a 10 kΩ / 10 kΩ voltage divider (`P2.1`), and an LM35 temperature sensor (`P2.2`).
2. **Threshold indication with hysteresis:** After every scan, the main loop converts raw counts to millivolts or tenths of degrees Celsius and drives three indicator LEDs (`P5.0`, `P5.1`, `P5.2`) using hysteresis bands to prevent flicker near trip points.
3. **Serial telemetry:** Every 2nd scan (1.0 s cycle), the main loop transmits one formatted ASCII summary line over UART (`SCB3` TX on `P7.1`, 9600 baud, 8N1).
4. **Heartbeat indicator:** Independently of sensor processing, TCPWM Counter 2 generates a 1 kHz PWM signal on the user LED (`P3.4`) and steps the duty cycle in a triangle wave every 10 ms to produce a smooth breathing effect.

Out of scope for this firmware: UART RX commands, DMA, low-power sleep entry, watchdog feeding (WDT is disabled during startup in `system_cat2.c`), and PDL/HAL initialization (`cybsp_init()` is not called).

---

## 2. System Architecture Block Diagram

```mermaid
flowchart LR
    subgraph SENSORS["Analog Inputs (Port 2, High-Z Analog)"]
        POT["Potentiometer\nP2.0 (CH0)"]
        DIV["10k / 10k Divider\nP2.1 (CH1)\nVin = Vpin x 2"]
        LM35["LM35 Temp Sensor\nP2.2 (CH2)\n10 mV / C"]
    end

    subgraph MCU["CY8C4147AZI-S475 (Cortex-M0+, HFCLK = 24 MHz IMO)"]
        CLK["Peripheral Clock Dividers\nSAR: 8 MHz | UART: 96 kHz\nTCPWM0: 32 kHz | TCPWM2: 1 MHz"]
        T0["TCPWM0 Counter\n500 ms tick\n(IRQ 17, Prio 0)"]
        SAR["SAR ADC\n12-bit (0-2047)\n16x Avg, VDDA=3.3V\n(IRQ 25, Prio 1)"]
        T2["TCPWM2 PWM\n1 kHz / 10 ms step\n(IRQ 19, Prio 2)"]
        MAIN["main() Superloop\nCalculate() + LED_Update()\nscan_count++ -> send_flag"]
        UART["SCB3 UART TX\n9600 8N1, OVS=10\n8-entry TX FIFO"]
    end

    subgraph OUTPUTS["Outputs"]
        LED0["Pot LED (P5.0)\nON >=2000 mV / OFF <=1800 mV"]
        LED1["Vin LED (P5.1)\nON >=5000 mV / OFF <=4800 mV"]
        LED2["Temp LED (P5.2)\nON >=40.0 C / OFF <=38.0 C"]
        BREATH["User LED (P3.4)\nBreathing PWM\n~9.98 s cycle"]
        HOST["Host Serial Terminal\nKitProg3 USB-UART\nP7.1 TX only"]
    end

    CLK --> T0
    CLK --> SAR
    CLK --> T2
    CLK --> UART

    POT --> SAR
    DIV --> SAR
    LM35 --> SAR

    T0 -- "Start 1 scan\n(SAR_START_CTRL)" --> SAR
    SAR -- "pot_raw, vin_raw,\ntemp_raw + adc_flag=1" --> MAIN
    MAIN --> LED0
    MAIN --> LED1
    MAIN --> LED2
    MAIN -- "Every 2nd scan\n(1.0 s)" --> UART
    UART --> HOST
    T2 --> BREATH
```

---

## 3. Evidence Files Used

All hardware, toolchain, dependency, and code facts in this documentation set are derived exclusively from the following repository files:

| File | Key Facts Extracted |
|------|---------------------|
| `main.c` | Register addresses, clock dividers, pin mappings, ADC/UART/TCPWM/NVIC setup, ISRs, hysteresis thresholds, breathing algorithm, UART format, license header |
| `Makefile` | `MTB_TYPE=COMBINED`, `TARGET=APP_CY8CKIT-149`, `APPNAME=mtb-example-psoc4-empty-app`, `TOOLCHAIN=GCC_ARM`, `CONFIG=Debug` |
| `project_info.json` | Project GUID `{99588b54-8e06-4e6c-90dd-450ccbc7def5}` |
| `deps/assetlocks.json` & `libs/*.mtb` | Exact locked versions of `cmsis`, `core-lib`, `core-make`, `device-db`, `mtb-pdl-cat2`, `recipe-make-cat2` |
| `libs/mtb.mk` | Search paths, SVD path (`psoc4100sp.svd`), configurator tool version hints |
| `bsps/TARGET_APP_CY8CKIT-149/bsp.mk` | Device `CY8C4147AZI-S475`, die `PSoC4AS3`, 128 KB Flash, 16 KB SRAM, IP blocks |
| `bsps/TARGET_APP_CY8CKIT-149/props.json` | BSP version `3.6.0.50737`, minimum tools `3.0.0`, capabilities |
| `bsps/TARGET_APP_CY8CKIT-149/RELEASE.md` | BSP compatibility table (ModusToolbox 3.8.0, GCC 14.2.1, IAR 9.50.2, ARM 6.22) |
| `bsps/TARGET_APP_CY8CKIT-149/config/design.modus` | Pin aliases, `VDDA`/`VDDD` = 3300 mV, 48 MHz IMO design setting (unused at runtime) |
| `bsps/TARGET_APP_CY8CKIT-149/config/GeneratedSource/cycfg_system.c` | Configurator Backend 3.90.0, `device-db 4.43.0.11698`, `mtb-pdl-cat2 2.24.0.18675` |
| `bsps/TARGET_APP_CY8CKIT-149/startup_psoc4100sp.c` | Reset handler, vector table IRQ numbers (17, 19, 25), handler symbol names, v2.1.0 |
| `bsps/TARGET_APP_CY8CKIT-149/system_cat2.c` | `CY_CLK_SYSTEM_FREQ_HZ_DEFAULT = 24000000UL`, WDT disabled in `SystemInit()`, v2.1 |
| `bsps/TARGET_APP_CY8CKIT-149/TOOLCHAIN_GCC_ARM/linker.ld` | Memory map (`FLASH` 128 KB @ `0x00000000`, `RAM` 16 KB @ `0x20000000`, stack 1 KB) |
| `build/mtbquery-info.mk` | Installed tool versions: ModusToolbox `tools_3.9`, GCC `14.2.1`, Progtools `2.0` / `1.9` |
| `build/.cflags`, `build/.ldflags`, `build/.defines`, `build/.asflags` | Exact compiler, assembler, linker flags and preprocessor defines |
| `build/compile_commands.json` | Compiled translation units and include paths |
| `.mtbLaunchConfigs/*.launch` | KitProg3/MiniProg4 SWD OpenOCD configuration, GDB port 3333, Telnet port 4444 |
| `README.md` & `LICENSE` | Upstream template documentation (CE230705 v3.11.0) and Infineon EULA |

---

## 4. Boot Sequence and Initialization Order

### 4.1 Pre-`main()` Startup

Before `main()` runs, `Reset_Handler()` in `bsps/TARGET_APP_CY8CKIT-149/startup_psoc4100sp.c` performs:

1. Calls weak `Cy_OnResetUser()` (empty default).
2. Calls `SystemInit()` in `system_cat2.c`, which disables the Watchdog Timer (`Cy_WDT_Disable()`), disables global interrupts (`__disable_irq()`), and calls empty weak `Cy_SystemInit()`.
3. Copies the interrupt vector table from Flash into SRAM (`__RAM_VECTOR_TABLE`) and sets the vector table offset (`CPUSS->CONFIG |= CPUSS_CONFIG_VECT_IN_RAM_Msk` or `SCB->VTOR`).
4. Calls `__PROGRAM_START()` (GCC C runtime startup: initializes `.data`, zeroes `.bss`, calls `main()`).

Because neither `cybsp_init()` nor `init_cycfg_system()` is invoked, **HFCLK remains at the reset default IMO frequency of 24 MHz** (`CY_CLK_SYSTEM_FREQ_HZ_DEFAULT`), not the 48 MHz defined in `design.modus`.

### 4.2 Exact `main()` Initialization Sequence

`main()` configures hardware in a strict dependency order: **pins → clocks → peripherals → NVIC → global IRQ enable**. Enabling interrupts last guarantees no ISR can fire while a peripheral or clock is half-configured.

| Step | Function Called | Purpose & Key Registers / Bit Fields Configured |
|------|-----------------|---------------------------------------------------|
| 1 | `GPIO_Init()` | **UART TX (`P7.1`):** `HSIOM_PRT7_PORT_SEL \|= (0x9UL << 4)` (SCB3 UART TX), `GPIO_PRT7_PC[5:3] = 0x6` (Strong Drive).<br>**ADC inputs (`P2.0`, `P2.1`, `P2.2`):** `GPIO_PRT2_PC` drive-mode fields `[2:0]`, `[5:3]`, `[8:6]` cleared to `0` (High-Z Analog).<br>**Indicator LEDs (`P5.0`, `P5.1`, `P5.2`):** `GPIO_PRT5_DR` bits `0–2` cleared (LEDs OFF), `GPIO_PRT5_PC` fields `[2:0]`, `[5:3]`, `[8:6]` set to `0x6` (Strong Drive).<br>**Breathing LED (`P3.4`):** `HSIOM_PORT_SEL3 \|= (0x8UL << 16)` (TCPWM2 line 0), `GPIO_PRT3_PC \|= (6UL << 12)` (Strong Drive). |
| 2 | `SARADC_Clock_Init()` | Disables 16-bit integer divider 3 via `PERI_DIV_CMD = (1UL<<30)\|(1UL<<6)\|3UL`. Sets `PERI_DIV_16_CTL3 = (2UL<<8)` (÷3 → **8 MHz**). Enables & syncs divider 3 to HFCLK via `PERI_DIV_CMD = (1UL<<31)\|(3UL<<14)\|(63UL<<8)\|(1UL<<6)\|3UL`. Routes divider 3 to SAR via `PERI_PCLK_CTL18 = (1UL<<6)\|3UL`. |
| 3 | `Clock_Init()` | Disables divider 2 (`PERI_DIV_CMD`). Sets `PERI_DIV_16_CTL2 = (249UL<<8)\|(1UL<<0)` (÷250 → **96 kHz**). Enables & syncs divider 2 to HFCLK. Routes divider 2 to SCB3 via `PERI_PCLK_CTL3 = (1UL<<6)\|2UL`. |
| 4 | `TCPWM_Clock_Init()` | Disables divider 1 (`PERI_DIV_CMD`). Sets `PERI_DIV_16_CTL1 = (749UL<<8)\|(1UL<<0)` (÷750 → **32 kHz**). Enables & syncs divider 1 to HFCLK. Routes divider 1 to TCPWM0 via `PERI_PCLK_CTL6 = (1UL<<6)\|1UL`. |
| 5 | `TCPWM2_Clock_Init()` | Disables divider 4 (`PERI_DIV_CMD`). Sets `PERI_DIV_16_CTL4 = (23UL<<8)` (÷24 → **1 MHz**). Enables & syncs divider 4 to HFCLK. Routes divider 4 to TCPWM2 via `PERI_PCLK_CTL8 = (1UL<<6)\|4UL`. |
| 6 | `SCB3_Init()` | Configures `SCB3` in UART TX-only mode, 9600 baud, 8N1:<br>`SCB3_CTRL`: `OVS[3:0] = 9` (oversample 10), `MODE[25:24] = 2` (UART).<br>`SCB3_UART_CTRL[25:24] = 0` (standard UART).<br>`SCB3_TX_CTRL`: bit 8 cleared (LSB first), `DATA_WIDTH[3:0] = 7` (8 bits).<br>`SCB3_TX_FIFO_CTRL`: bit 17 cleared (standard FIFO), bit 16 pulsed `1 → 0` (clear TX FIFO).<br>`SCB3_UART_TX_CTRL`: `STOP_BITS[2:0] = 2` (1 stop bit), bit 5 cleared (no parity).<br>Finally enables block: `SCB3_CTRL \|= (1UL << 31)`. |
| 7 | `ADC_Init()` | Disables SAR (`SAR_CTRL = 0`). Selects `VREF = VDDA` (`7UL << 4` in `SAR_CTRL`). Connects `VSSA` (bit 16) and `P2.0–P2.2` (bits `0–2`) in `SAR_MUX_SWITCH0` and hands switch control to sequencer in `SAR_MUX_SWITCH_HW_CTRL`. Configures `SAR_CHAN0–2_CONFIG` with averaging enabled (`1UL << 10`), SARMUX port 0, pins `0, 1, 2`. Sets `SAR_SAMPLE_CTRL = (1UL<<7)\|(3UL<<4)` (16-sample averaging, right-shifted to 12-bit scale). Sets `SAR_SAMPLE_TIME01 = 16UL`. Clears & unmasks EOS interrupt (bit 0 in `SAR_INTR`, `SAR_INTR_MASK`). Enables channels `0–2` (`SAR_CHAN_EN = 0x7UL`). Enables SAR (`SAR_CTRL \|= (1UL << 31)`). |
| 8 | `TCPWM0_Init()` | Disables Counter 0 (`TCPWM_CTRL` bit 0). Clears `TCPWM_CNT0_COUNTER = 0`, `TCPWM_CNT0_CTRL = 0` (timer mode, up-count, continuous). Sets `TCPWM_CNT0_PERIOD = 15999UL` (16,000 counts = **500 ms**). Clears & unmasks TC interrupt (bit 0 in `TCPWM_CNT0_INTR`, `TCPWM_CNT0_INTR_MASK`). Enables Counter 0 (`TCPWM_CTRL \|= (1UL<<0)`) and triggers software start (`TCPWM_CMD = (1UL<<24)`). |
| 9 | `TCPWM2_Init()` | Disables Counter 2 (`TCPWM_CTRL` bit 2). Clears `TCPWM_CNT2_COUNTER = 0`. Sets `TCPWM_CNT2_CTRL = (4UL<<24)\|(1UL<<0)` (PWM mode + `AUTO_RELOAD_CC`). Sets `TCPWM_CNT2_PERIOD = 999UL` (1,000 counts = **1 ms / 1 kHz**). Initializes `CC = 0`, `CC_BUFF = 0`. Sets `TCPWM_CNT2_TR_CTRL2 = (1UL<<0)` (output HIGH on overflow, LOW on compare match). Clears & unmasks TC interrupt (bit 0). Enables Counter 2 (`TCPWM_CTRL \|= (1UL<<2)`) and triggers start (`TCPWM_CMD = (1UL<<26)`). |
| 10 | `NVIC_TCPWM0_Init()` | Sets IRQ 17 (TCPWM0) priority = `0` (`CM0P_IPR4 &= ~(3UL<<14)`), IRQ 25 (SAR) priority = `1` (`CM0P_IPR6 \|= (1UL<<14)`). Clears pending bits 17 & 25 in `CM0P_ICPR` and enables IRQs 25 & 17 in `CM0P_ISER`. |
| 11 | `NVIC_TCPWM2_Init()` | Sets IRQ 19 (TCPWM2) priority = `2` (`CM0P_IPR4 \|= (2UL<<30)`). Clears pending bit 19 in `CM0P_ICPR` and enables IRQ 19 in `CM0P_ISER`. |
| 12 | `enable_global_irq()` | Executes `__asm volatile ("cpsie i")` to clear `PRIMASK` and permit interrupts to run. |

**Why this order matters:**
- Clocks are configured before peripherals so registers and baud/PWM timebases settle cleanly when peripherals are enabled.
- All `INTR` flags are cleared before `INTR_MASK` and `CM0P_ISER` are set so no stale power-on flags trigger spurious first interrupts.
- `TCPWM0` and `TCPWM2` are started while global IRQs are still masked, and `cpsie i` is called last so every ISR sees a fully initialized system.

---

## 5. Clock Tree and Divider Calculations

All four peripheral clocks derive from **HFCLK = 24 MHz** (the reset default IMO frequency). Every PSoC 4 16-bit integer divider divides by `(INT16_DIV + 1)`, where `INT16_DIV` resides in bits `[23:8]` of `PERI_DIV_16_CTLx`. Each divider is first disabled, updated, then enabled and phase-synchronized to HFCLK (`SEL_TYPE=1` for 16-bit integer divider, `PA_DIV=63`, `PA_TYPE=3` referencing HFCLK in `PERI_DIV_CMD`), and finally assigned to its peripheral via `PERI_PCLK_CTLx`.

| Peripheral | Divider Register (Index) | `PCLK` Register | `INT16_DIV` | Divisor `(N+1)` | Formula & Result (24 MHz) | Value for 48 MHz (from comments) |
|------------|--------------------------|-----------------|-------------|-----------------|---------------------------|----------------------------------|
| SAR ADC | `PERI_DIV_16_CTL3` (3) | `PERI_PCLK_CTL18` | `2` | `3` | `24,000,000 / 3 = 8,000,000 Hz` (**8 MHz**) | Not stated in `main.c` (`5` would give 8 MHz) |
| SCB3 (UART) | `PERI_DIV_16_CTL2` (2) | `PERI_PCLK_CTL3` | `249` | `250` | `24,000,000 / 250 = 96,000 Hz` (**96 kHz**) | `499` (`48 MHz / 500 = 96 kHz`) |
| TCPWM0 (Tick) | `PERI_DIV_16_CTL1` (1) | `PERI_PCLK_CTL6` | `749` | `750` | `24,000,000 / 750 = 32,000 Hz` (**32 kHz**) | `1499` (`48 MHz / 1500 = 32 kHz`) |
| TCPWM2 (PWM) | `PERI_DIV_16_CTL4` (4) | `PERI_PCLK_CTL8` | `23` | `24` | `24,000,000 / 24 = 1,000,000 Hz` (**1 MHz**) | `47` (`48 MHz / 48 = 1 MHz`) |

**Derived Timebases:**
- **UART baud rate:** `96,000 Hz / OVS = 96,000 / 10 = 9,600 baud` (exact, 0.0% divider error).
- **TCPWM0 tick period:** `16,000 counts / 32,000 Hz = 0.500 s = 500 ms` (`TCPWM_CNT0_PERIOD = 15999`, since period = `PERIOD + 1`).
- **TCPWM2 PWM frequency:** `1,000,000 Hz / 1,000 counts = 1,000 Hz` (**1 kHz**, period = `1 ms`, `TCPWM_CNT2_PERIOD = 999`).

> **Note:** `PERI_DIV_16_CTL1` and `PERI_DIV_16_CTL2` also OR in `(1UL << 0)`. See [Observations (code not modified)](#14-observations-code-not-modified).

---

## 6. SAR ADC Configuration and Conversion Formulas

### 6.1 Configuration Summary

- **Mode:** Single-ended, 12-bit positive range (`0` to `2047` for `0 V` to `VDDA = 3300 mV`).
- **Reference:** `VREF = VDDA` (`3300 mV`), negative input `VSSA` (`SAR_CTRL[6:4] = 7`).
- **Analog Switch Control:** Software connects `VSSA` (bit 16) and `P2.0–P2.2` (bits `0–2`) in `SAR_MUX_SWITCH0`, and enables sequencer-managed switching via `SAR_MUX_SWITCH_HW_CTRL` so the hardware automatically connects only the active channel during each scan.
- **Averaging:** `SAR_SAMPLE_CTRL = (1UL << 7) | (3UL << 4)` enables 16-sample hardware averaging (`2^(3+1) = 16` samples) with right-shift enabled (bit 7 = `AVG_SHIFT`), keeping the output scaled to 12 bits without software division.
- **Why hardware averaging?** It reduces random analog and power-rail noise by roughly `√16 = 4×` (theoretical white-noise reduction) with zero CPU overhead.
- **Sample Time:** `SAR_SAMPLE_TIME01 = 16UL` sets the acquisition window in ADC clock cycles (at 8 MHz, 1 cycle = `125 ns`; 16 cycles = `2.0 µs`, estimated).
- **Triggering:** One-shot scan triggered in software every 500 ms inside `tcpwm_interrupts_0_IRQHandler()` by writing `SAR_START_CTRL |= (1UL << 0)`. All three enabled channels (`SAR_CHAN_EN = 0x7UL`) are scanned sequentially, and an End-of-Scan (`EOS`) interrupt fires once all three averaged results are ready.

### 6.2 Channel Map and Conversion Math

In `Calculate()`, raw 12-bit readings are converted using **unsigned 32-bit integer arithmetic** (avoiding floating-point libraries and keeping code compact on Cortex-M0+):

| Channel | Pin | Connected Input | Raw Variable | Formula in `main.c` | Units & Theoretical Range |
|---------|-----|-----------------|--------------|---------------------|---------------------------|
| `CH0` | `P2.0` | Potentiometer | `pot_raw` | `pot_mv = (pot_raw * 3300UL) / 2047UL` | `mV`, `0` to `3300 mV` |
| `CH1` | `P2.1` | 10 kΩ / 10 kΩ divider | `vin_raw` | `pin_mv = (vin_raw * 3300UL) / 2047UL`<br>`vin_mv = (pin_mv * 20000UL) / 10000UL` | `mV`, `0` to `6600 mV` (pin ≤ `3300 mV`) |
| `CH2` | `P2.2` | LM35 sensor (10 mV/°C) | `temp_raw` | `temp_x10 = (temp_raw * 3300UL) / 2047UL` | `0.1 °C` (since `1 mV = 0.1 °C`), `0.0` to `330.0 °C` theoretical |

**Why `temp_x10` uses integer tenths of a degree:**  
The LM35 outputs `10 mV/°C`, which equals `1 mV per 0.1 °C`. Storing temperature in `0.1 °C` units (`temp_x10`) means the raw millivolt value **is** the scaled temperature directly—no extra division or floating point needed. When printing over UART, integer and fractional digits are simply `temp_x10 / 10UL` and `temp_x10 % 10UL`.

**Overflow check:** Maximum numerator is `2047 × 3300 = 6,755,100`, which easily fits in `uint32_t` (max `4,294,967,295`). For the divider, max `pin_mv × 20000 = 3300 × 20000 = 66,000,000`, also well within `uint32_t`.

---

## 7. Interrupt-Driven Design and Priorities

### 7.1 Flag-Based ISR-to-`main()` Handshake

The firmware keeps all ISRs short and non-blocking by deferring calculation, LED updates, and UART transmission to `main()`:

1. `tcpwm_interrupts_0_IRQHandler()` clears `TCPWM_CNT0_INTR` and triggers one SAR ADC scan (`SAR_START_CTRL |= 1`). It exits immediately without waiting for conversions.
2. When the hardware finishes scanning all 3 averaged channels, `pass_0_interrupt_sar_IRQHandler()` clears `SAR_INTR`, copies `SAR_CHAN0–2_RESULT` into `pot_raw`, `vin_raw`, `temp_raw`, and sets `adc_flag = 1`.
3. `main()` polls `adc_flag`, clears it to `0`, calls `Calculate()` and `LED_Update()`, increments `scan_count`, and every 2nd scan sets `send_flag = 1` to transmit the UART line.

**Why keep ISRs short?**  
Short ISRs prevent blocking higher- or equal-priority interrupts, preserve deterministic timing for the 500 ms tick and 1 ms breathing PWM, and isolate slow operations (like the ~32.3 ms polled UART wait) inside `main()` where any ISR can preempt freely.

### 7.2 Interrupt Vector Table & NVIC Priorities

On Arm Cortex-M0+, each NVIC priority field uses the top **2 bits** (`[7:6]`) of its 8-bit IPR byte (`0` = highest priority, `3` = lowest priority).

| IRQ # | Vector Handler Name (`startup_psoc4100sp.c`) | Source | IPR Register / Bits | Priority | Why Chosen |
|-------|----------------------------------------------|--------|---------------------|----------|------------|
| **17** | `tcpwm_interrupts_0_IRQHandler` | TCPWM0 (500 ms tick) | `CM0P_IPR4[15:14]` | **0** (Highest) | Master system sampling timebase; must fire with minimal jitter to keep 500 ms / 1 s cadence accurate. |
| **25** | `pass_0_interrupt_sar_IRQHandler` | SAR ADC EOS | `CM0P_IPR6[15:14]` | **1** (Middle) | Latches fresh scan results promptly before they can be overwritten, without preempting the master tick timer. |
| **19** | `tcpwm_interrupts_2_IRQHandler` | TCPWM2 (1 ms PWM TC) | `CM0P_IPR4[31:30]` | **2** (Lowest) | Cosmetic LED breathing; tolerant of a few microseconds of jitter, yet still preempts `main()` during blocking UART transmit so breathing stays smooth. |

---

## 8. Hysteresis LED Control Algorithm

`LED_Update()` runs after every scan (every **500 ms**) and compares the latest converted readings against separate **ON** and **OFF** thresholds:

| LED Pin | `design.modus` Alias | Monitored Signal | Turn ON Condition | Turn OFF Condition | Deadband (Hysteresis) |
|---------|----------------------|------------------|-------------------|--------------------|-----------------------|
| `P5.0` | `CYBSP_SPI_MOSI` | `pot_mv` | `>= 2000 mV` | `<= 1800 mV` | `200 mV` |
| `P5.1` | `CYBSP_SPI_MISO` | `vin_mv` | `>= 5000 mV` | `<= 4800 mV` | `200 mV` |
| `P5.2` | `CYBSP_LED_BTN0` / `LED11` / `SPI_CLK` | `temp_x10` | `>= 400` (`40.0 °C`) | `<= 380` (`38.0 °C`) | `20` (`2.0 °C`) |

**Inside the deadband** (e.g., `1801–1999 mV` for the pot LED), neither branch executes, so the corresponding bit in `GPIO_PRT5_DR` **retains its previous state**.

**Why hysteresis is used:**  
With a single threshold (for example, `>= 2000 mV`), small analog noise, quantization (±1 LSB), or tiny thermal fluctuations near the boundary cause the LED to chatter rapidly ON and OFF. Separating the ON and OFF thresholds creates a quiet deadband that holds the output stable until the signal moves decisively past the opposite boundary.

---

## 9. Breathing PWM LED Algorithm

The user LED on `P3.4` (`CYBSP_USER_LED`) produces a continuous fade-in / fade-out ("breathing") pattern driven by TCPWM Counter 2:

- **PWM timebase:** 1 MHz clock, `TCPWM_CNT2_PERIOD = 999` → **1 kHz** PWM (1 ms period). This is well above human flicker perception (~60–100 Hz).
- **Output polarity:** `TCPWM_CNT2_TR_CTRL2 = (1UL << 0)` sets the output **HIGH** on overflow and **LOW** on compare match. Higher `pwm_cc` values produce a longer HIGH pulse (assuming an active-HIGH LED; inverted visual brightness if active-LOW on the board — not verified in project files).
- **Step timing:** `tcpwm_interrupts_2_IRQHandler()` fires every 1 ms and increments `breath_tick`. Every 10th interrupt (`10 × 1 ms = 10 ms`), it resets `breath_tick = 0` and calls `Breathing_Update()`.
- **Triangle wave state machine (`Breathing_Update()`):**
  - When `fade_direction == 1` (ramping up): `pwm_cc += 2`. Once `pwm_cc >= 998`, clamp to `998` and flip `fade_direction = 0`.
  - When `fade_direction == 0` (ramping down): `pwm_cc -= 2`. Once `pwm_cc == 0`, flip `fade_direction = 1`.
  - Writes `TCPWM_CNT2_CC = pwm_cc`.

**Cycle duration calculation:**
- Ramp up (`0 → 998` by `+2`): `998 / 2 = 499 steps × 10 ms = 4.99 s`
- Ramp down (`998 → 0` by `−2`): `998 / 2 = 499 steps × 10 ms = 4.99 s`
- **Full breathing cycle:** `998 steps × 10 ms = 9.98 s` (≈ 10 seconds)
- Maximum duty cycle: `998 / 1000 = 99.8%` (minimum `0 / 1000 = 0.0%`).

---

## 10. UART Formatting and Blocking Behavior

Every 2nd scan (`scan_count >= 2`, i.e., every **1.0 s**), `main()` formats and sends one CRLF-terminated line over `SCB3` TX (`P7.1`, 9600 baud, 8N1):

```text
POT=2150 mV  VIN=5012 mV  TEMP=25.4 C\r\n
```

*(Note the two ASCII spaces between `mV` and `VIN=`, and between `mV` and `TEMP=`.)*

**No `printf()` / `sprintf()` overhead:**  
The firmware builds the stream directly using three tiny helper functions (`UART_Write_String`, `UART_Write_Number`, `UART_Write_Char`), avoiding `stdio` heap/code bloat on a 128 KB Flash / 16 KB SRAM device.

**Character count and wire time (9600 baud, 8N1 = 10 bits/character = 1.0417 ms/char):**
- **Typical line** (4-digit pot, 4-digit vin, 2-digit integer temp, e.g., `POT=2150 mV  VIN=5012 mV  TEMP=25.4 C\r\n`): **39 bytes** → `39 × 1.0417 ms = 40.6 ms` wire time.
- **Minimum line** (`POT=0 mV  VIN=0 mV  TEMP=0.0 C\r\n`): **32 bytes** → `33.3 ms`.
- **Maximum theoretical line** (`POT=3300 mV  VIN=6600 mV  TEMP=330.0 C\r\n`): **40 bytes** → `41.7 ms` (≈ **42 ms** worst-case).

**Blocking TX FIFO behavior and main-loop impact:**  
`UART_Write_Char()` checks `SCB3_TX_FIFO_STATUS & 0x1FUL`. While `>= 8UL` (the 8-entry TX FIFO is full), it busy-waits in a polling loop.
- The **first 8 bytes** enter the empty TX FIFO immediately with zero wait.
- For a typical 39-byte line, the CPU blocks polling for the remaining `39 − 8 = 31 bytes`: `31 × 1.0417 ms ≈ 32.3 ms` (**estimated**).
- The final 8 bytes finish shifting out on the wire over the next `8 × 1.0417 ms ≈ 8.3 ms` after `main()` returns to the `while (1)` loop.
- **Effect on real-time behavior:** During the ~32.3 ms wait, `main()` cannot process `adc_flag` or update `P5.0–P5.2`. Because the tick period is **500 ms**, over **459 ms** (**estimated**) remains idle on a reporting tick, so no scan is missed. Moreover, all three ISRs (including `TCPWM2` breathing PWM) preempt `main()` normally, keeping the breathing LED smooth.

---

## 11. Timing Analysis (One Tick and 1 s Cycle)

### 11.1 One-Tick Execution Detail (500 ms Tick)

![One-Tick Execution Timing Diagram](images/timing_diagram_one_tick.png)

*Exact periods are computed from clock dividers and baud rate. Durations labeled **estimated** are calculated from typical Cortex-M0+ / SAR timing and have not been measured on an oscilloscope.*

| Phase | Start (relative to tick) | Duration | Type | Notes |
|-------|--------------------------|----------|------|-------|
| `TCPWM0` ISR (IRQ 17, Prio 0) | `t = 0 ms` | ~1–2 µs | estimated | Clears `TCPWM_CNT0_INTR`, writes `SAR_START_CTRL` |
| SAR ADC 3-ch × 16-avg scan | `~2 µs` | ~204 µs (~0.2 ms) | estimated | 48 conversions @ 8 MHz (~34 cycles/conv assumed; PSoC 4 TRM formula not in repo) |
| `SAR` ISR (IRQ 25, Prio 1) | `~206 µs` | ~2–4 µs | estimated | Clears `SAR_INTR`, reads 3 result regs, sets `adc_flag = 1` |
| `main()`: `Calculate()` + `LED_Update()` | `~210 µs` | ~20 µs | estimated | Integer math + `GPIO_PRT5_DR` update |
| `main()`: UART enqueue (first 8 B) | `~0.25 ms` (2nd scan only) | ~5–10 µs | estimated | Non-blocking writes into empty 8-entry TX FIFO |
| `main()`: UART blocking poll (next 31 B) | `~0.25 ms` (2nd scan only) | ~32.3 ms | estimated | CPU waits on `SCB3_TX_FIFO_STATUS >= 8` (31 × 1.0417 ms) |
| UART wire completion (last 8 B) | `~32.6 ms` | ~8.3 ms | calculated | Total wire time = 39 × 1.0417 ms = **40.6 ms** (40 B max = **41.7 ms**, ≈42 ms) |
| `main()` idle loop | `~32.6 ms` (or `~0.25 ms` on 1st scan) | ~459 ms (2nd scan) / ~499.7 ms (1st scan) | estimated | Waits for next `adc_flag` |
| `TCPWM2` ISR (IRQ 19, Prio 2) | Every `1.000 ms` | ~1–3 µs per ISR | estimated | 500 ISRs per tick (50 call `Breathing_Update()`); preempts `main()` |

### 11.2 Two-Second System Overview (Two 1 s Reporting Cycles)

![2-Second System Timeline Overview](images/timing_diagram_overview.png)

Over one **1.0 s reporting cycle** (two 500 ms ticks):
- **Tick 1 (500 ms):** Triggers Scan 1 → `Calculate()` + `LED_Update()` → `scan_count` becomes `1` (no UART TX).
- **Tick 2 (1000 ms):** Triggers Scan 2 → `Calculate()` + `LED_Update()` → `scan_count` reaches `2` → resets to `0`, sets `send_flag = 1` → transmits 1 UART line (~40.6 ms wire time, ~32.3 ms CPU blocking wait, estimated).
- **TCPWM2 Breathing:** Fires 1,000 ISRs per second (100 duty updates of `+2` or `−2`, changing duty by 200 counts = 20% per second).
- **Estimated CPU utilization per 1 s:** `~32.3 ms` (UART poll) + `~1.0 ms` (1000 × `TCPWM2` ISR, est.) + `~0.05 ms` (ticks/ADC/calc, est.) ≈ **~3.3% (estimated)**, leaving >96% headroom in `main()`.

---

## 12. Global Variable Reference

| Variable | Type | `volatile`? | Initial Value | Written By | Read By |
|----------|------|-------------|---------------|------------|---------|
| `send_flag` | `uint8_t` | Yes *(see §14)* | `0` | `main()` | `main()` |
| `adc_flag` | `uint8_t` | Yes | `0` | `pass_0_interrupt_sar_IRQHandler()`, `main()` | `main()` |
| `pot_raw` | `uint16_t` | Yes | `0` | `pass_0_interrupt_sar_IRQHandler()` | `Calculate()` |
| `vin_raw` | `uint16_t` | Yes | `0` | `pass_0_interrupt_sar_IRQHandler()` | `Calculate()` |
| `temp_raw` | `uint16_t` | Yes | `0` | `pass_0_interrupt_sar_IRQHandler()` | `Calculate()` |
| `pot_mv` | `uint32_t` | No | `0` | `Calculate()` | `LED_Update()`, `main()` |
| `vin_mv` | `uint32_t` | No | `0` | `Calculate()` | `LED_Update()`, `main()` |
| `temp_x10` | `uint32_t` | No | `0` | `Calculate()` | `LED_Update()`, `main()` |
| `scan_count` | `uint8_t` | No | `0` | `main()` | `main()` |
| `pwm_cc` | `uint16_t` | Yes | `0` | `Breathing_Update()` | `Breathing_Update()` |
| `fade_direction` | `uint8_t` | Yes | `1` | `Breathing_Update()` | `Breathing_Update()` |
| `breath_tick` | `uint8_t` | Yes | `0` | `tcpwm_interrupts_2_IRQHandler()` | `tcpwm_interrupts_2_IRQHandler()` |

---

## 13. Function Reference

| Function | Purpose | Called From |
|----------|---------|-------------|
| `SARADC_Clock_Init()` | Configures divider 3 for 8 MHz and routes it to SAR ADC (`PERI_PCLK_CTL18`). | `main()` |
| `Clock_Init()` | Configures divider 2 for 96 kHz and routes it to SCB3 (`PERI_PCLK_CTL3`). | `main()` |
| `TCPWM_Clock_Init()` | Configures divider 1 for 32 kHz and routes it to TCPWM0 (`PERI_PCLK_CTL6`). | `main()` |
| `TCPWM2_Clock_Init()` | Configures divider 4 for 1 MHz and routes it to TCPWM2 (`PERI_PCLK_CTL8`). | `main()` |
| `GPIO_Init()` | Configures HSIOM and drive modes for `P7.1`, `P2.0–P2.2`, `P5.0–P5.2`, and `P3.4`. | `main()` |
| `SCB3_Init()` | Configures SCB3 as UART TX-only, 9600 baud, 8N1, OVS 10, clears FIFO, enables block. | `main()` |
| `UART_Write_Char(char c)` | Blocking write of one byte into `SCB3_TX_FIFO_WR` when FIFO count < 8. | `UART_Write_String()`, `UART_Write_Number()`, `main()` |
| `UART_Write_String(const char *s)` | Sends a NUL-terminated ASCII string via `UART_Write_Char()`. | `main()` |
| `UART_Write_Number(uint32_t n)` | Converts unsigned integer to decimal ASCII digits (no `printf`) and transmits. | `main()` |
| `ADC_Init()` | Configures SAR ADC: VDDA ref, 3 channels (`P2.0–P2.2`), 16× averaging, EOS IRQ. | `main()` |
| `pass_0_interrupt_sar_IRQHandler()` | ISR (IRQ 25, Prio 1): clears EOS flag, latches 3 raw results, sets `adc_flag = 1`. | Hardware NVIC |
| `TCPWM0_Init()` | Configures TCPWM Counter 0 for 500 ms continuous timer tick and starts it. | `main()` |
| `tcpwm_interrupts_0_IRQHandler()` | ISR (IRQ 17, Prio 0): clears TC flag and triggers one SAR ADC scan. | Hardware NVIC |
| `TCPWM2_Init()` | Configures TCPWM Counter 2 for 1 kHz PWM on `P3.4` with 1 ms TC IRQ and starts it. | `main()` |
| `Breathing_Update()` | Triangle-wave state machine stepping `pwm_cc` by `±2` between `0` and `998`. | `tcpwm_interrupts_2_IRQHandler()` |
| `tcpwm_interrupts_2_IRQHandler()` | ISR (IRQ 19, Prio 2): counts 10 × 1 ms periods, then calls `Breathing_Update()`. | Hardware NVIC |
| `NVIC_TCPWM2_Init()` | Sets IRQ 19 priority to 2, clears pending flag, enables IRQ 19. | `main()` |
| `NVIC_TCPWM0_Init()` | Sets IRQ 17 priority to 0 and IRQ 25 priority to 1, clears pending, enables both. | `main()` |
| `enable_global_irq()` | Executes `cpsie i` to enable interrupts globally. | `main()` |
| `Calculate()` | Converts `pot_raw`, `vin_raw`, `temp_raw` to `pot_mv`, `vin_mv`, `temp_x10`. | `main()` |
| `LED_Update()` | Applies hysteresis thresholds and updates `GPIO_PRT5_DR` bits 0, 1, 2. | `main()` |
| `main()` | Runs initialization sequence and infinite `while (1)` flag-dispatch loop. | Startup runtime |

---

## 14. Observations (code not modified)

Per project rules, **no source files were modified**. The following observations document potential risks, subtle inconsistencies, or maintainability improvements discovered during inspection:

1. **Clock mismatch between `main.c` (24 MHz) and `design.modus` / `cycfg_system.c` (48 MHz):** Because `cybsp_init()` is never called, the device remains at the 24 MHz IMO reset default. If `cybsp_init()` is added later, all four peripheral clocks will double (16 MHz ADC, 19200 baud UART, 250 ms tick, 2 kHz PWM) unless the `PERI_DIV_16_CTLx` values are updated to the 48 MHz values noted in comments (and SAR divider updated to `5`).
2. **On-board pin sharing on `APP_CY8CKIT-149` (`design.modus`):**
   - `P2.0` is aliased to `CYBSP_LED_SLD4` / `CYBSP_LED9` / `CYBSP_USER_LED6`.
   - `P2.2` is aliased to `CYBSP_LED_SLD5` / `CYBSP_LED10` / `CYBSP_USER_LED7`.
   - `P5.2` is aliased to `CYBSP_LED_BTN0` / `CYBSP_LED11` / `CYBSP_USER_LED8` / `CYBSP_SPI_CLK`.
   Connecting analog sensors to pins wired to on-board LEDs or resistors can cause voltage loading or inaccurate ADC readings if the kit has those LEDs connected. Confirm hardware wiring/jumpers on your board.
3. **Read-modify-write (`|=`) without clearing bitfields first:**
   - `NVIC_TCPWM2_Init()` (`CM0P_IPR4 |= (2UL << 30)`) and `NVIC_TCPWM0_Init()` (`CM0P_IPR6 |= (1UL << 14)`) assume reset values of `0`. Clearing `~(3UL << shift)` first prevents accidental priority corruption if re-initialized.
   - `GPIO_Init()` uses `|=` without clearing fields on `HSIOM_PRT7_PORT_SEL`, `HSIOM_PORT_SEL3`, and `GPIO_PRT3_PC`.
4. **Direct write to `TCPWM_CNT2_CC` instead of `TCPWM_CNT2_CC_BUFF`:** `TCPWM2_Init()` enables `AUTO_RELOAD_CC` and clears `TCPWM_CNT2_CC_BUFF`, but `Breathing_Update()` writes `TCPWM_CNT2_CC` directly. Writing `CC` mid-cycle can produce a single-cycle PWM glitch; using `CC_BUFF` provides glitch-free buffered reload at terminal count.
5. **Exact equality check on unsigned decrement in `Breathing_Update()`:** `pwm_cc -= 2; if (pwm_cc == 0)` works only because `pwm_cc` starts at `0`, upper bound is `998` (even), and step is `2` (even). Changing to an odd step size would cause `uint16_t` underflow (`65535`).
6. **`SAR_CHANx_RESULT` cast without explicit 12-bit mask:** Casting directly to `uint16_t` drops bits `[31:16]` (status flags) but does not explicitly mask `[11:0]` (`& 0x0FFFUL`) or guard against negative two's-complement noise values if signed mode were ever enabled.
7. **Inconsistent bit 0 write in clock divider registers:** `PERI_DIV_16_CTL1` and `PERI_DIV_16_CTL2` write `(1UL << 0)` while `CTL3` and `CTL4` do not. Enabling is performed via `PERI_DIV_CMD`, so bit 0 should be handled consistently.
8. **Misleading function/comment metadata:**
   - `NVIC_TCPWM0_Init()` actually configures **both** TCPWM0 (IRQ 17) and SAR (IRQ 25).
   - `main.c` header still says `"Empty PSOC4 Application"`.
   - `send_flag` is declared `volatile` even though only `main()` accesses it.
   - `LED_Update()` comments say `"above"` / `"below"`, while the code uses inclusive `>=` / `<=`.
9. **Blocking polled UART wait:** `UART_Write_Char()` busy-waits ~32.3 ms (estimated) per line. Safe at a 500 ms tick, but would risk delaying or missing scans if tick period were reduced below ~45 ms.
10. **No overrun detection on `adc_flag`:** If `main()` were ever stalled longer than 500 ms, the next SAR ISR would overwrite `pot_raw`/`vin_raw`/`temp_raw` silently.
11. **Unused BSP/PDL files compiled and garbage-collected:** `build/compile_commands.json` compiles `cybsp.c`, `cycfg*.c`, and PDL drivers even though `main.c` references none of them; `-Wl,--gc-sections` removes unused code at link time.
12. **Hard-coded register addresses:** Only `<stdint.h>` is included in `main.c`. Using CMSIS/PDL device headers (`cy_device_headers.h`) would eliminate manual hex address maintenance and reduce typo risk when porting between PSoC 4 variants.
13. **LM35 negative/over-range & integer truncation:** Division by `2047UL` truncates downward (no rounding). `vin_mv` clamps implicitly at `6600 mV` when `pin_mv` hits `VDDA = 3300 mV`; applying > `3.3 V` at `P2.1` (i.e., > `6.6 V` at the 10k/10k divider input) risks exceeding pin absolute maximum ratings.
14. **Startup delay before first output:** Indicator LEDs remain OFF until the first scan finishes (~500 ms after boot), and the first UART line appears only after the 2nd scan (~1.0 s after boot).
15. **No UART RX, error handling, or active watchdog:** Acceptable for a bare-metal monitoring demo; `SystemInit()` disables WDT.
