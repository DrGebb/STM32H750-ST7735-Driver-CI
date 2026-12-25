# STM32H750 ST7735 Display Driver, Mini-UI & FVP CI

A lightweight, hardware-independent **ST7735 / ST7735S** TFT display driver, pure-integer 2D graphics engine, and mini-UI widget library built for **STM32H750VBT6** (`SPI4` LL + **Keil RTX5**), engineered from day one around a reusable **CMSIS Layer (`clayer`)** for automated **Unity unit testing on Arm FVP** and gated **GitHub Actions CI/CD**.


[![CI and unity-test](https://github.com/DrGebb/STM32H750-ST7735-Driver-CI/actions/workflows/ci.yml/badge.svg)](https://github.com/DrGebb/STM32H750-ST7735-Driver-CI/actions/workflows/ci.yml)
![Toolchain](https://img.shields.io/badge/Toolchain-AC6%20V6.24-0091BD)
![CMSIS-Toolbox](https://img.shields.io/badge/CMSIS--Toolbox-2.16.0-0091BD)
[![Tests](https://img.shields.io/badge/Unity%20Tests-37%2F37%20PASS%20(FVP%20M7)-2EA44F)](https://github.com/DrGebb/STM32H750-ST7735-Driver-CI/actions/runs/50632892334/attempts/1#summary-156235566150)
![License](https://img.shields.io/badge/Target-STM32H750VBT6-03234B)
[![License](https://img.shields.io/github/license/DrGebb/REPOSITORY?style=flat-square)](LICENSE)
---

### Video Demonstration

[![Watch the demonstration](https://img.youtube.com/vi/Wi_Ed2-ApgM/hqdefault.jpg)](https://www.youtube.com/watch?v=Wi_Ed2-ApgM)

*Click the preview to watch the video.*

---

## Highlights

- **Strict layered architecture** — controller core, fonts, text, 2D primitives, and UI widgets depend **only on standard C headers** (`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`), with zero MCU, LL, CMSIS, or RTOS coupling.
- **Single source of truth via CMSIS Layer** — `st7735_core.clayer.yml` is shared verbatim between the real `STM32H750VBTx` firmware target and the virtual `FVP_MPS2_Cortex-M7` test target. Zero `#ifdef UNIT_TEST` clutter in production code.
- **Near-zero static RAM (direct-to-GRAM)** — no full or partial framebuffer required; total persistent driver state is **~64–68 bytes** instead of 25.6 KB.
- **99.9% SPI4 wire saturation** — measured **164 ms** for 10 full `80×160` RGB565 frames @ 12.5 MHz (**163.84 ms** theoretical physical minimum, ~61 FPS).
- **Zero `malloc`, zero `float`, zero `sprintf`** — pure integer math (including Bresenham lines, midpoint circles, scanline triangles, RGB565 blending, integer Q7 trig, and numeric formatting safe down to `INT32_MIN`).
- **Automated quality gate in GitHub Actions** — every push/PR builds and executes **37 Unity 2.5.0 tests** on headless **Arm FVP Cortex-M7**, publishes interactive **JUnit XML** reports and PR annotations, and **only** builds & archives the Release firmware (`.axf`, `.hex`, `.map`, `build-info.txt`) when every test passes.

---

## Architecture

Everything above the transaction-level `st7735_io_t` vtable is pure, portable C with no global driver state. The exact same `st7735_core.clayer.yml` layer links against the STM32H7 LL port for hardware execution or against a mock bus + virtual GRAM framebuffer for FVP testing.

```text
  ┌──────────────────────────────────────────────────────────┐
  │  h750Display/display_h750/src/display_task.c  (RTX5)     │
  └──────────────────────────┬───────────────────────────────┘
                             │
  ┌──────────────────────────▼───────────────────────────────┐
  │  st7735_core.clayer.yml   (100% Hardware-Independent C)  │
  │   ├─ st7735_ui.{h,c}      widgets & layout helpers       │
  │   ├─ st7735_draw.{h,c}    2D geometry, 1-bpp icons       │
  │   ├─ st7735_gfx.{h,c}     text & integer formatting      │
  │   ├─ st7735_fonts.{h,c}   compile-time gated bitmap fonts│
  │   └─ st7735.{h,c}, _regs  DCS commands, windows, RGB565  │
  └──────────────────────────┬───────────────────────────────┘
                             │  st7735_io_t (transaction vtable)
            ┌────────────────┴────────────────┐
            ▼                                 ▼
  ┌──────────────────────────┐      ┌────────────────────────┐
  │ +STM32H750VBTx           │      │ +FVP_M7                │
  │  st7735_port_h7.{h,c}    │      │  mock_st7735_io.{h,c}  │
  │  LL SPI4 + GPIOE + RTX5  │      │  cmd log + fault inj.  │
  └────────────┬─────────────┘      │  + 160x160 virtual GRAM│
               ▼                    └────────────────────────┘
  PE10(BL) PE11(CS) PE12(SCK) PE13(DC) PE14(MOSI)
               ▼
      [ ST7735S 80×160 IPS ]
```

### Repository Layout

```text
.
├── .github/workflows/ci.yml           # Two-stage CI: FVP unit tests -> Release firmware
├── scripts/unity_to_junit.py          # Stdlib Unity log -> JUnit XML converter
├── vcpkg-configuration.json           # Pinned AC6, CMSIS-Toolbox, CMake, Ninja, AVH FVP
├── h750Display.csolution.yml          # Multi-target solution (+STM32H750VBTx, +FVP_M7)
├── h750Display.cbuild-pack.yml        # Locked pack versions (--frozen-packs in CI)
├── h750Display/
│   ├── h750Display.cproject.yml       # Production STM32H750 firmware project
│   ├── app_main.c                     # MCU init & RTX5 kernel launch
│   ├── display_h750/
│   │   ├── st7735_core.clayer.yml     # Shared hardware-independent CMSIS Layer
│   │   ├── inc/                       # st7735*.h & st7735_port_h7.h
│   │   └── src/                       # st7735*.c, st7735_port_h7.c, display_task.c
│   ├── STM32CubeMX/                   # Committed generated project & LL/CMSIS drivers
│   └── RTE/                           # RTX5 / device configuration
└── DisplayTests/
    ├── DisplayTests.cproject.yml      # Unity test project targeting FVP_MPS2_Cortex-M7
    ├── fvp_config.txt                 # Headless FVP configuration
    └── test/
        ├── mock_st7735_io.{h,c}       # Command logger, fault injector, virtual GRAM
        ├── test_main.c                # Single setUp()/tearDown() & suite runner
        ├── test_st7735.c              # Core driver tests (11)
        ├── test_st7735_gfx.c          # Text & number formatting tests (10)
        ├── test_st7735_draw.c         # 2D primitives & clipping tests (9)
        └── test_st7735_ui.c           # Mini-UI widget tests (7)
```

---

## Display Pinout (`WeAct MiniSTM32H750` — `SPI4`)

| Signal | MCU Pin | Mode / Alternate Function | Notes |
| --- | --- | --- | --- |
| **BL (Backlight)** | `PE10` | GPIO Output (Push-Pull, Low speed) | Active-LOW (`0` = ON, `1` = OFF); `TIM1_CH2N` capable |
| **CS** | `PE11` | GPIO Output (Push-Pull, High speed) | Software NSS, Active-LOW |
| **SCK** | `PE12` | `AF5` (`SPI4_SCK`, Pull-Down) | Matches `CPOL = 0` idle level |
| **DC (RS)** | `PE13` | GPIO Output (Push-Pull, High speed) | Hardware `SPI4_MISO` (`AF5`) unused via `SIMPLEX_TX` |
| **MOSI** | `PE14` | `AF5` (`SPI4_MOSI`) | TX-only serial data line |
| **RST** | — | Hardware / System reset | Optional `set_reset` callback is `NULL`; software `SWRESET` used |

---

## Driver Features

- **Core (`st7735.{h,c}`, `st7735_regs.h`)**
  - Instance-based handle (`st7735_t`) supporting multiple displays simultaneously with zero global state.
  - Built-in panel presets for **0.96″ 80×160** variants: `st7735_cfg_weact_096_hannstar` (IPS, `INVON`, `BGR`, offsets `26,1` / `1,26`) and `st7735_cfg_weact_096_boe` (`INVOFF`, `RGB`, offsets `24,0` / `0,24`).
  - Full 4-way orientation (`PORTRAIT`, `PORTRAIT_180`, `LANDSCAPE`, `LANDSCAPE_180`) with automatic `MADCTL`, dimension, and GRAM offset switching.
  - Overflow-safe bounds validation (guards against `uint16_t` wrap-around) and full error propagation (`st7735_status_t`).
  - Optional fast-path `io.fill_color()` callback with automatic chunked `write_data()` fallback when `NULL`.
  - Clean separation of window setup (`st7735_set_window`) and raw pixel streaming (`st7735_push_rgb565`) to eliminate redundant `CASET`/`RASET`/`RAMWR` commands.
- **STM32H7 LL Port (`st7735_port_h7.{h,c}`)**
  - `SPI4` configured in **Master Simplex TX**, 8-bit, **Mode 0**, `MSB_FIRST`, `NSS_SOFT` (`SSI = 1`), `AFCNTR = 1` (glitch-free pins while `SPE = 0`).
  - Uses **`TSIZE > 0` + `EOT` synchronization** rather than `TSIZE = 0` + `TXC`, eliminating clock-domain synchronization races between fast `spi_pclk` and `spi_ker_ck` — even under RTX5 preemption.
  - Handles transfers larger than the 16-bit `TSIZE` limit (`65,535` bytes) by transparent chunking while keeping `CS` asserted.
  - Polling safety timeouts with clean abort/flag-reset recovery.
  - Backlight stays OFF during initialization so random GRAM contents never flash at boot.
  - RTOS-aware delay: uses `osDelay(ms + 1)` when RTX5 is running (guaranteeing `>= ms` full ticks at 1 kHz), falling back safely to `LL_mDelay(ms)` beforehand.
- **Fonts, Text & Numbers (`st7735_fonts.{h,c}`, `st7735_gfx.{h,c}`)**
  - Row-major MSB-first `uint16_t` bitmap fonts (`6×8`, `7×10`, `11×18`, `16×26`), individually toggleable at compile time via `ST7735_FONT_*_ENABLE=0|1` so unused tables are excluded from Flash.
  - Flicker-free opaque rendering (single GRAM window per glyph, batched chunk writes) and run-length-encoded transparent rendering.
  - `\r\n` handling, optional word/edge wrapping, clipping, and out-of-range glyph fallback.
  - `draw_uint`, `draw_int` (overflow-safe `INT32_MIN`), `draw_hex` (optional `0x` prefix), and `text_width` — **no `sprintf`**.
- **2D Primitives (`st7735_draw.{h,c}`)**
  - Integer RGB565 linear color blending (`st7735_color_lerp`) and vertical gradients (`st7735_fill_gradient_v`).
  - Bresenham lines (with fast axis-aligned paths) and polylines.
  - Thick rectangles, outlined/filled rounded rectangles (automatic radius clamping), circles (midpoint + span fill), triangles (outline + scanline fill), and 1-bpp MSB-first monochrome bitmaps/icons (opaque & transparent).
  - Full screen-edge clipping with signed integer math and zero out-of-bounds GRAM writes.
- **Mini-UI Widgets (`st7735_ui.{h,c}`)**
  - Built-in dark-theme RGB565 palette.
  - Aligned text boxes (`LEFT` / `CENTER` / `RIGHT`), top status headers, rounded cards/panels, pill badges, flicker-free progress bars (`draw_border = false` on updates), horizontal sliders, pill toggle switches, vertical bar charts, and oscilloscope-style sparklines with optional dashed grid.
- **Interactive 4-Page RTX5 Demo (`display_task.c`)**
  1. **Telemetry Dashboard:** header, rounded cards, live load `%` + progress bar, scrolling sparkline, pulsing 1-bpp heart icon, toggle switch.
  2. **Levels & Controls:** animated 10-column bar chart and horizontal slider with numeric readout.
  3. **Sport Speedometer Cluster:** 240° glowing arc, Q7 integer trig, tapered needle, gears `N, 1–6` with sawtooth RPM shift bar, speed-linked spinning 6-blade turbine, blinking turn indicators, shift LED, and rolling odometer.
  4. **Pip-Boy / CRT Terminal:** inverted tab bar, phosphor background grid, battery indicator, `HP`/`AP` bars, pulsing radiation warning triangle, live `RADS` counter, and scrolling ECG waveform.

---

## Performance & Resource Efficiency

### SPI4 Bus Throughput (`80×160` RGB565, `SPI4` @ 12.5 MHz)

Measured on real `STM32H750VBT6` hardware using RTX5 ticks (`1 kHz`):

| Benchmark | Data Transferred | Theoretical Min | Debug (`-O0`) | Release (speed) | Efficiency |
| --- | ---: | ---: | ---: | ---: | ---: |
| `10×` full-screen fill (`80×160`) | 256,000 B | **163.84 ms** | 271 ms | **164 ms** | **99.9% wire saturation (~61 FPS)** |
| `100×` 5-digit `Font11x18` counter | ~203,500 B (incl. cmds) | 130.24 ms | 359 ms | **169 ms** | **1.69 ms / redraw (~590 Hz)** |

### Memory Footprint (No Framebuffer)

| Component | Flash (`RO`) | Static RAM | Transient Stack | Notes |
| --- | ---: | ---: | ---: | --- |
| `st7735_port_h7_t` | — | **8 B** | `0 B` | `fill_color` streams straight to `SPI4->TXDR` |
| `st7735_t` handle | — | **~56–60 B** | `256 B` | `push_rgb565` byte-swap chunk buffer |
| `st7735_gfx_draw_char` | — | `0 B` | `256 B` | `uint16_t buf[128]` batch buffer |
| `st7735_draw_bitmap_1bpp` | — | `0 B` | `64 B` | `uint16_t buf[32]` opaque icon buffer |
| Fonts (`6×8` / `7×10` / `11×18` / `16×26`) | 1.5 / 1.9 / 3.3 / 4.8 KB | `0 B` | — | Individually excluded via `ST7735_FONT_*_ENABLE=0` |
| **Driver baseline + RTX5 + LL** | Code `10,476 B`, RO `1,220 B` | RW `168 B` | — | Before fonts, GFX/UI & demo pages |
| **Full Release Firmware (CI)** | Code **`28,680 B`**, RO **`6,716 B`** (**34.6 KB**) | RW `168 B`, ZI `39,544 B` (**38.8 KB**) | `2,048 B` thread | Includes RTX5, LL, all GFX/UI & 4-page demo (~27% of 128 KB Flash) |
| **FVP Unit Test Binary (`Debug`)** | Code `43,700 B`, RO `3,168 B` | RW `16 B`, ZI `58–65 KB` | — | Includes ~51 KB virtual `160×160` GRAM mock |

> Because the driver writes directly into ST7735S internal GRAM instead of maintaining a local framebuffer, static driver state takes **~64–68 bytes** instead of **25.6 KB** (`80×160` RGB565) or **115.2 KB** (`240×240` RGB565). The chunk buffers exist strictly on the stack for the duration of a single draw call to minimize `SPE`/`CS` toggling and perform little-to-big-endian conversion.

---

## Toolchain & Environment

* **Environment:** VS Code (Keil MDK v6)
* **Toolchain:** Arm Compiler for Embedded 6.24 (`AC6 V6.24.0`, `armclang` / `armlink`)
* **Build System:** CMSIS-Toolbox `2.12.0` (`csolution` / `cbuild`, CMake + Ninja managed via `vcpkg-configuration.json`)
* **Target MCU & Board:** `STM32H750VBT6` (LQFP100, Arm Cortex-M7, 128 KB Internal Flash, WeAct MiniSTM32H750)
  * **Clock Tree:** `SYSCLK = 150 MHz`, `HSE = 25 MHz`
  * **SPI4 Clock:** `LL_RCC_SPI45_CLKSOURCE_HSE` (`25 MHz`) → `LL_SPI_BAUDRATEPRESCALER_DIV2` → **`12.5 MHz`** (`80 ns` clock period, within ST7735S `66 ns` write spec)
  * **SPI4 Bus Config:** `LL_SPI_SIMPLEX_TX`, Master, 8-bit, Mode 0 (`CPOL=0, CPHA=0`), `MSB_FIRST`, `NSS_SOFT`, `AFCNTR=1`, `TSIZE > 0` + `EOT`, 8-byte TxFIFO
* **Display Panel:** 0.96″ IPS TFT **80 × 160** RGB565, controller **ST7735S** (`HannStar` & `BOE` presets)
* **Drivers & Runtime:**
  * **Display Stack:** Custom hardware-independent `st7735`, `st7735_fonts`, `st7735_gfx`, `st7735_draw`, `st7735_ui` (`st7735_core.clayer.yml`)
  * **MCU Port:** ST LL (`stm32h7xx_ll_bus.h`, `rcc`, `gpio`, `spi`, `utils`) + `STM32CubeMX` generated config (`USE_FULL_LL_DRIVER`)
  * **RTOS:** `Keil RTX5` (CMSIS-RTOS2, `OS_TICK_FREQ = 1000 Hz`)
* **Virtual Test Platform:** `FVP_MPS2_Cortex-M7` (`ARM::CMSDK_CM7_DP_VHT`, Arm Virtual Hardware / Fixed Virtual Platform)
* **Unit Test Framework:** `Arm-Packs::Unity@1.0.0` (`Test:Unity&Classic@2.5.0`)
* **CMSIS Packs (locked in `h750Display.cbuild-pack.yml`):**
  * `ARM::CMSIS@6.4.0`
  * `ARM::CMSIS-RTX@5.9.1`
  * `Arm-Packs::Unity@1.0.0`
  * `Keil::STM32H7xx_DFP@4.1.3`
  * `Keil::V2M-MPS2_CMx_BSP@1.8.2`
* **Debugger / Probe:** `CMSIS-DAP@pyOCD` over SWD (`10 MHz`)

---

## Unit Testing (Unity 2.5.0 on Arm FVP)

The `DisplayTests` project compiles the **unmodified** `st7735_core.clayer.yml` layer alongside a custom bus mock (`DisplayTests/test/mock_st7735_io.{h,c}`) featuring:

- **Command & parameter recorder** — captures command opcodes, exact parameter payloads, call counts, and accumulated delays.
- **Fault injection** — triggers `-1` return values on the N-th `write_cmd`, `write_data`, `fill_color`, `set_reset`, or `set_backlight` call to verify `ST7735_ERR_IO` propagation.
- **Independent command decoder & `160×160` virtual GRAM** — decodes `CASET`, `RASET`, `MADCTL`, `COLMOD`, and big-endian `RAMWR` pixel streams even after the command log fills, tracking out-of-bounds writes (`oob_pixel_writes == 0`).

### Test Coverage — **37 / 37 PASS**

| Suite | Tests | What Is Verified |
| --- | ---: | --- |
| `test_st7735.c` | 11 | `NULL`/param/uninit guards, HannStar & BOE init sequences, zero-arg command lengths, 16-byte gamma tables, optional HW reset, all 4 rotations (`MADCTL` + GRAM offsets), `uint16_t` overflow protection, `fill_color` fast path & fallback, big-endian pixel ordering, `blit`/`push`, backlight/power controls, I/O error propagation |
| `test_st7735_gfx.c` | 10 | Font validation, exact opaque & transparent glyph pixels, multi-chunk `12×12` (`144 px > 128 px`) flushing, OOB clipping & non-ASCII fallback, `\r\n` & wrap/no-wrap termination, `uint` zero-padding/`UINT32_MAX`, `int` incl. `INT32_MIN` (`-2147483648`), `hex` formatting, `text_width` (verified via a synthetic 7×2 ASCII barcode font decoded straight out of virtual GRAM) |
| `test_st7735_draw.c` | 9 | `color_lerp` endpoints & midpoint, Bresenham lines (axis-aligned, reversed, diagonal, edge clipping), polylines, thick rectangles, outlined/filled rounded rects (incl. `r = 1` & radius clamp), vertical gradients, circles (incl. `r = 0` & edge clipping), normal & degenerate triangles, 1-bpp bitmaps (opaque, transparent, clipped) |
| `test_st7735_ui.c` | 7 | Text alignment (`LEFT`/`CENTER`/`RIGHT`, `fill_bg`), header layout & validation, panels & badges, progress bar scaling/clamping/`draw_border = false`, horizontal slider knob range, toggle switch ON/OFF, bar chart scaling/gaps/clamping, sparkline scaling/clamping/grid |

---

## CI/CD Pipeline (GitHub Actions)

Every push or pull request to `main`/`master` (or manual `workflow_dispatch`) runs `.github/workflows/ci.yml` on `ubuntu-latest` with `concurrency` cancellation, least-privilege permissions, CMSIS pack caching (`actions/cache@v6`), reproducible `--frozen-packs`, and pinned tools via `ARM-software/cmsis-actions/vcpkg@v1` + `armlm@v1` (MDK-Community).

```text
  [ push / pull_request / workflow_dispatch ]
                     │
                     ▼
  ┌──────────────────────────────────────────────────────────┐
  │ Job 1: Unit Tests (FVP Cortex-M7)              ~2m 19s   │
  │  • Install libtinfo6, libatomic1 & Python 3.11           │
  │  • Restore CMSIS pack cache & vcpkg tools, activate AC6  │
  │  • cbuild DisplayTests.Debug+FVP_M7 --frozen-packs       │
  │  • Run FVP_MPS2_Cortex-M7 (--simlimit 60, auto PYTHONHOME)│
  │  • Verify "0 Failures" + "OK" (and zero "FAIL" lines)    │
  │  • Convert log -> JUnit XML (scripts/unity_to_junit.py)  │
  │  • Publish report (mikepenz/action-junit-report@v6)      │
  │  • Upload fvp_test.log + fvp_test.xml (always)           │
  └──────────────────────────┬───────────────────────────────┘
                             │ needs: unit-tests (quality gate)
                             ▼
  ┌──────────────────────────────────────────────────────────┐
  │ Job 2: Build Firmware (STM32H750VBTx Release)  ~1m 28s   │
  │  • Restore CMSIS pack cache & vcpkg tools, activate AC6  │
  │  • cbuild h750Display.Release+STM32H750VBTx --frozen-packs│
  │  • Generate build-info.txt & GitHub Job Summary          │
  │  • Upload .axf, .hex, .map, build-info.txt (30 days)     │
  └──────────────────────────────────────────────────────────┘
```

### Key CI Engineering Details

- **Strict quality gate:** Job 2 (`build-firmware`) only starts after Job 1 succeeds — broken commits never publish firmware artifacts.
- **Hardened FVP pass/fail check:** runs with `--simlimit 60`, strips CRLF (`tr -d '\r'`), rejects any `FAIL` line, and requires explicit `0 Failures` + `OK` so silent crashes or hangs cannot pass.
- **Headless FVP Python fix:** automatically locates `python3.11/encodings/__init__.py` and scopes `PYTHONHOME` strictly to the FVP step so `avh-fvp`'s embedded `libpython3.11` initializes reliably on Ubuntu runners.
- **Rich GitHub reporting:** `scripts/unity_to_junit.py` uses only the Python standard library (zero `pip` installs), normalizes file paths to repo-relative POSIX paths, and feeds `mikepenz/action-junit-report@v6` for:
  - Full 37-test table in the **Actions Summary**
  - Dedicated **`Unity Unit Tests (FVP)`** check under **Checks**
  - Inline failure annotations on **Pull Request** diffs
  - Downloadable `fvp_test.xml` + `fvp_test.log` artifacts
- **Reproducible headless builds:** `h750Display.cbuild-pack.yml` locks every pack version (`--frozen-packs`), and `STM32CubeMX/` (including generated `Drivers/` and `*.cgen.yml`) is tracked in Git so no CubeMX GUI is required on Linux runners.

---

## Quick Usage

### Driver Initialization (inside an RTX5 thread)

```c
#include "st7735.h"
#include "st7735_port_h7.h"
#include "st7735_gfx.h"
#include "st7735_draw.h"
#include "st7735_ui.h"

static st7735_port_h7_t s_port;
static st7735_t         s_lcd;

void display_init_example(void)
{
    st7735_io_t io = { 0 };

    if (st7735_port_h7_init(&s_port, &io) != 0)
    {
        return;
    }

    if (st7735_init(&s_lcd, &io, &st7735_cfg_weact_096_hannstar) != ST7735_OK)
    {
        return;
    }

    /* Clear GRAM before enabling backlight */
    (void)st7735_fill_screen(&s_lcd, ST7735_UI_COLOR_BG);
    (void)st7735_set_backlight(&s_lcd, 100U);

    (void)st7735_ui_draw_header(&s_lcd, 16U, "H750 MON", "OK",
                                &st7735_font_7x10,
                                ST7735_UI_COLOR_TEXT,
                                ST7735_UI_COLOR_CARD,
                                ST7735_UI_COLOR_ACCENT);
}
```

### Build & Run Locally (CLI)

```bash
# Build & run unit tests on Arm FVP Cortex-M7
cbuild h750Display.csolution.yml --context DisplayTests.Debug+FVP_M7 --packs --frozen-packs
FVP_MPS2_Cortex-M7 -f ./DisplayTests/fvp_config.txt --simlimit 60 \
  -a out/DisplayTests/FVP_M7/Debug/DisplayTests.axf

# Build Release firmware for STM32H750VBT6
cbuild h750Display.csolution.yml --context h750Display.Release+STM32H750VBTx --packs --frozen-packs
```

### Operational Notes

- **Single-thread access:** concurrent calls to the same `st7735_t` handle are not yet mutex-protected; keep all drawing calls inside one RTX5 thread (`display_task`).
- **Thread stack size:** allocate at least `1536–2048 B` for the display thread due to transient chunk buffers (`256 + 256 B` peak during text rendering).
- **Excluding fonts:** pass `-DST7735_FONT_16X26_ENABLE=0` (etc.) in project defines to remove unused font tables from Flash.
- **Porting to other controllers (e.g., ST7789 240×240):** `gfx`, `draw`, `ui`, and the `st7735_io_t` interface require zero changes — only a new init sequence, 4-entry per-rotation offset arrays, and optional SPI mode / `RST` / `BL` polarity adjustments.

---

## Roadmap

- [ ] PWM backlight dimming on `PE10` (`TIM1_CH2N`) inside `st7735_port_h7.c`
- [ ] RTX5 message-queue display service for safe multi-threaded rendering
- [ ] Optional partial/full framebuffer in AXI SRAM with `SPI4` DMA transfer (non-cacheable / D-Cache maintenance)
- [ ] Per-file test suite grouping in JUnit XML output (`Unity.TestFile`)
- [ ] Automated GitHub Releases on `v*` version tags
- [ ] Panel profile support for `ST7789` (`240×240`)

---
## License

Copyright (c) 2026 DrGebb

The original code in this repository (the `st7735_core` layer — driver, fonts, gfx, draw, ui — the STM32H750 SPI4 port, `DisplayTests` suite, scripts, and documentation) is released under the **MIT License** — see [**LICENSE**](LICENSE).

### Third-party components

Build-time CMSIS pack components and ST generated files committed under `STM32CubeMX/` remain under their own licenses and are not relicensed by MIT:

| **Component** | **Source** | **License** |
|---|---|---|
| CMSIS-Core / CMSIS-RTOS2 API | `ARM::CMSIS@6.4.0` | Apache-2.0 |
| Keil RTX5 RTOS | `ARM::CMSIS-RTX@5.9.1` | Apache-2.0 |
| Unity test framework | `Arm-Packs::Unity@1.0.0` | Per-pack license |
| STM32H7xx device headers & startup | `Keil::STM32H7xx_DFP@4.1.3` | Per-pack license (ST) |
| MPS2 Cortex-M7 BSP | `Keil::V2M-MPS2_CMx_BSP@1.8.2` | Per-pack license (Keil) |
| STM32H7xx LL drivers & CubeMX-generated config | Committed in `STM32CubeMX/` | BSD-3-Clause (ST) |

When redistributing source or binaries, retain the license notices of these components. Do not strip the ST copyright headers from the LL driver files in `STM32CubeMX/Drivers/` — they are required by the ST license.

### Prebuilt CI artifacts

The `.axf` / `.hex` / `.map` artifacts uploaded by the GitHub Actions workflow are provided **as-is, for evaluation and non-commercial use only**.

They were built with Arm Compiler for Embedded under the **MDK-Community (non-commercial)** license and contain linked runtime portions of RTX5 (Apache-2.0) and the Arm C library that remain under their respective licenses.

**For commercial use, do not rely on prebuilt artifacts — obtain an Arm license (MDK Essential / Professional) and rebuild from source.**

### Toolchain notice

Built and tested with Keil MDK v6 (CMSIS-Toolbox) and Arm Virtual Hardware (FVP).

Arm tools are free for **non-commercial** use (MDK-Community); commercial use requires a paid Arm license:

- [**Keil MDK**](https://www.keil.arm.com/keil-mdk)
- [**Arm Virtual Hardware EULA**](https://www.arm.com/company/policies/terms-and-conditions/arm-virtual-hardware-eula)

This notice covers the build tools only and does not affect the license of the code in this repository.
