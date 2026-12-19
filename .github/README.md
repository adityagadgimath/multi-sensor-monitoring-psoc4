# Multi-Sensor Monitoring System (PSoC 4)

Bare-metal C firmware for an Infineon PSoC 4100S Plus (`CY8C4147AZI-S475` on `APP_CY8CKIT-149`, ModusToolbox) implementing direct register-level peripheral control with no HAL or PDL API calls in `main.c`.

## Features

- **3-channel SAR ADC scan (16x hardware averaging, 500 ms tick):**
  - `P2.0` potentiometer -> `pot_mv`
  - `P2.1` 10k / 10k voltage divider -> `vin_mv` (`Vpin x 2`)
  - `P2.2` LM35 temperature sensor (10 mV/C) -> `temp_x10` (0.1 C units)
- **Interrupt-driven architecture:** `TCPWM0` (IRQ 17, prio 0), `SAR` (IRQ 25, prio 1), `TCPWM2` (IRQ 19, prio 2) with flag-based handshake to `main()`.
- **Hysteresis indicator LEDs:** `P5.0` (pot: ON >= 2000 mV, OFF <= 1800 mV), `P5.1` (Vin: ON >= 5000 mV, OFF <= 4800 mV), `P5.2` (temp: ON >= 40.0 C, OFF <= 38.0 C).
- **Breathing user LED (`P3.4`):** `TCPWM2` 1 kHz PWM, duty stepped by +/-2 every 10 ms (0 to 998, ~9.98 s cycle).
- **UART telemetry (`SCB3`, `P7.1` TX):** 9600 baud, 8N1, prints every 1.0 s (`POT=xxxx mV  VIN=xxxx mV  TEMP=xx.x C`).

## Quick Build (Fresh Clone)

Because `libs/` and `build/` are not stored in this repository, restore dependencies before building:

```bash
cd <path-to-project>
make getlibs
make build -j16
make -j16 program
```

In ModusToolbox Eclipse IDE, open **Library Manager** (if dependencies are missing), then use **Build Application** and **multisensorMonitoring Program** from the Quick Panel.

## Documentation

- [Comprehensive README](docs/README_COMPREHENSIVE.md) — hardware wiring, software/tool versions, dependencies, headers, build/flash guide, troubleshooting
- [Procedural Document](docs/PROCEDURAL_DOCUMENT.md) — boot sequence, clock math, ADC formulas, interrupt design, timing analysis, globals/functions, code observations
- [Execution Guide](docs/EXECUTION_GUIDE.md) — short 10-minute quick-start checklist
- [HTML Dashboard](docs/index.html) — offline self-contained reference page

## Timing Diagrams

- [One-tick detail (500 ms tick, zoomed)](docs/images/timing_diagram_one_tick.png)
- [Two-second timeline overview](docs/images/timing_diagram_overview.png)

> Note: The root `README.md` and `LICENSE` are preserved unmodified from the upstream Infineon ModusToolbox template (`mtb-example-psoc4-empty-app`).
