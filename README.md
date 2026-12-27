# STM32F411RE-Nucleo-FreeRTOS-AudioDSP-AliasingLab-ST7789


> *"Mundus digitalis mundo stellarum comparabilis est."*   **AVKrobotics**

---

## 🎯 Project Goal

**STM32F411RE-Nucleo-FreeRTOS-AudioDSP-AliasingLab-ST7789** (`Projekt24`) is an embedded audio DSP research platform built on the **STM32 NUCLEO-F411RE (MB1136)** board (`STM32F411RET6`, `96 MHz`).

The project investigates analog-to-digital sound capture from an electret microphone (**MAX4466**), I2S digital-to-analog playback through a Class-D amplifier (**MAX98357A** driving a `31 Ω` speaker/headphone load), and **digital information-loss phenomena** — specifically **spectral aliasing (`~2 kHz` periodic whistle)**, quantization noise, and time-stretching artifacts — by allowing the user to toggle 8 distinct DSP algorithms in real time via a 4-screen **FreeRTOS** graphical interface on a **2.4" `240×320` ST7789V (`GMT024-08`)** TFT display.

---

## 📸 Hardware, Datasheets & Live Display Photos

### GMT024-08-SPI (`ST7789V`) Display, Datasheets & Wiring

| GMT024-08-SPI `240×320` TFT | ST7789V Datasheet & Pinout 1 | 
| :---: | :---: | 
| ![GMT024-08 Display](docs/display.jpg) | ![Datasheet 2](docs/display3.jpg) | 
### Assembled Nucleo-F411RE Board & 4 FreeRTOS Screens

| Nucleo-F411RE (`MB1136`) Prototype | Screen 1: FX Menu (`1..8`) | Screen 2: Live VU-Meter | Screen 3: RAM Rec / Play | Screen 4: 5-Band Spectrum |
| :---: | :---: | :---: | :---: | :---: |
| ![Board Photo](docs/board1.jpg) | ![FX Menu](docs/screen1.jpg) | ![VU Meter](docs/screen2.jpg) | ![Rec Play Status](docs/screen3.jpg) | ![Spectrum Analyzer](docs/screen4.jpg) |

---

## 🏗 System Architecture Diagram (Top-Down Mermaid)

*(A standalone vector diagram is also available in `docs/architecture.svg`.)*

```mermaid
flowchart TD
    subgraph HW_IN ["1. Audio Capture, RTC & User Input"]
        direction LR
        MIC["MAX4466 Microphone Preamp<br/>PA0 (ADC1_IN0, 12-bit)"]
        BTN["Onboard Blue Button (B1)<br/>PC13 (Pull-Up, 400 ms Debounce)"]
        RTC["Hardware RTC (LSI)<br/>Top Status Bar Clock"]
    end

    subgraph RTOS ["2. STM32F411RET6 FreeRTOS Kernel (96 MHz PLL)"]
        direction TB
        DMA_IN["DMA2_Stream0 (Circular Ping-Pong)<br/>AdcRxBuffer[512 × 2]"]
        T_MIC["Task 1: vMicTask (osPriorityHigh)<br/>• Screen 0: 2-Note (440/659 Hz) Startup Test<br/>• Screen 1/3: Live Mic Gain (×32)<br/>• Screen 2: 96KB SRAM Recorder & FX 1..8 Engine"]
        T_FILT["Task 2: vAudioFilter (osPriorityAboveNormal)<br/>• Q15 Bandpass IIR Filter (200 Hz – 3500 Hz)<br/>• Stereo Peak Volume Calculation"]
        QUEUE{{"FreeRTOS Queue: displayQueueHandle<br/>DisplayMsg_t (peak_volume | spectrum_bars[5])"}}
        T_DISP["Task 3: vDisplayTask (osPriorityNormal)<br/>• 4-Screen Finite State Machine + Bottom Ticker<br/>• 5-Minute Auto-Switch Timer (Screens 2 & 3)"]

        DMA_IN --> T_MIC
        T_MIC <-->|"filter_bank_ready"| T_FILT
        T_MIC -->|"Goertzel 5-Bins"| QUEUE
        T_FILT -->|"Filtered Peak"| QUEUE
        QUEUE --> T_DISP
    end

    subgraph HW_OUT ["3. I2S Class-D Amplifier & Bit-Bang SPI TFT"]
        direction LR
        AMP["MAX98357A I2S DAC / Amp (5V)<br/>DMA1_Stream4 → I2S2 (44.117 kHz)<br/>PC3 (DIN), PB10 (BCLK), PB12 (LRC)"]
        TFT["GMT024-08 ST7789V TFT (240×320)<br/>Software Bit-Bang Mode 3 SPI (~1.5 MHz)<br/>PA5(SCK), PA7(MOSI), PA8(RST), PA9(DC), PB6(CS)"]
    end

    MIC --> DMA_IN
    BTN --> T_DISP
    RTC --> T_DISP
    T_FILT ==>|"I2sTxBuffer[512 × 2]"| AMP
    T_DISP ==>|"BSRR Direct GPIO"| TFT
```

---

## 📂 Project Structure & File Descriptions

```text
STM32F411RE-Nucleo-FreeRTOS-AudioDSP-AliasingLab-ST7789/
├── Projekt24.ioc                          # STM32CubeMX project configuration (96 MHz PLL, TIM3->ADC1, I2S2, FreeRTOS)
├── README.md                              # Project documentation, pinout, diagrams & DSP notes
├── docs/                                  # Hardware schematics, datasheets & live display photos
│   ├── board1.jpg                         # Assembled NUCLEO-F411RE (MB1136) prototype
│   ├── display.jpg                        # GMT024-08-SPI (ST7789V 240x320) TFT module
│   ├── display2.jpg                       # ST7789V pinout & electrical datasheet 1
│   ├── display3.jpg                       # ST7789V pinout & electrical datasheet 2
│   ├── STM8S_2_5_digit_2L.jpg             # Wiring reference diagram
│   ├── screen1.jpg                        # Screen 0: Auto-scan FX configuration menu (1..8)
│   ├── screen2.jpg                        # Screen 1: Real-time microphone VU-Meter
│   ├── screen3.jpg                        # Screen 2: 96 KB SRAM voice recorder & playback status
│   └── screen4.jpg                        # Screen 3: 5-band Goertzel spectrum analyzer
├── Core/
│   ├── Inc/                               # Application & HAL peripheral headers
│   │   ├── main.h                         # Pin definitions & FreeRTOS queue message struct (DisplayMsg_t)
│   │   ├── st7789.h                       # Bit-Bang SPI macros (BSRR), RGB565 palette & ST7789V prototypes
│   │   ├── fonts.h                        # FontDef structure & calibrated Font_7x10 / Font_11x18 exports
│   │   ├── audio_notes.h                  # 44.117 kHz sample rate define, note frequencies & 256-pt SINE_TABLE
│   │   ├── audio_effects.h                # Bitmasks (FX1..FX8) & DSP effect function prototypes
│   │   ├── audio_filter.h                 # DC-blocking HPF & peak limiter prototypes
│   │   ├── audio_playback.h               # Time-stretch & linear interpolation player header
│   │   ├── audio_analyzer.h               # 5-band integer Goertzel spectrum analyzer header
│   │   ├── screen_config_menu.h           # Auto-scan FX menu screen header
│   │   ├── task_mic_analog.h              # Real-time ADC/I2S DMA audio task header
│   │   ├── task_audio_filter.h            # Q15 bandpass IIR filter task header
│   │   ├── task_display.h                 # 4-screen GUI & scrolling ticker task header
│   │   ├── adc.h, crc.h, dma.h            # STM32CubeMX peripheral header files
│   │   ├── gpio.h, i2s.h, rtc.h, tim.h    # STM32CubeMX peripheral header files
│   │   └── stm32f4xx_it.h                 # Cortex-M4F & DMA/TIM interrupt handler prototypes
│   └── Src/                               # Application, DSP & HAL source files
│       ├── main.c                         # System clock (96 MHz), 2s startup audio test, 96KB RAM buffer & RTOS init
│       ├── task_mic_analog.c              # Core ping-pong DMA audio engine (TIM3 44.1kHz sync, synth, mic, rec/play)
│       ├── task_audio_filter.c            # Q15 bandpass IIR filter (200 Hz – 3500 Hz) & peak detector
│       ├── task_display.c                 # 4-screen finite state machine, RTC clock HUD, button handler & ticker
│       ├── screen_config_menu.c           # Screen 0: 2s/item auto-scanning FX menu with PC13 debounce (400 ms)
│       ├── st7789.c                       # Software Bit-Bang Mode 3 SPI driver (~1.5 MHz) & graphics primitives
│       ├── fonts.c                        # Calibrated ASCII bitmap tables (Font_7x10 & Font_11x18)
│       ├── audio_analyzer.c               # 5-band integer Goertzel filter bank (20, 40, 100, 200, 500 Hz)
│       ├── audio_effects.c                # ADPCM, Q16 phase math, Coleman HPF, Slew Rate Limiter & FX mutex logic
│       ├── audio_filter.c                 # Ultra-soft Q14 high-pass filter (< 30 Hz) with ×12 gain & soft clipper
│       ├── audio_playback.c               # SRAM circular player with 2x/4x/6x duplication & linear interpolation
│       ├── adc.c                          # ADC1_IN0 (PA0) triggered by TIM3_TRGO with circular DMA2_Stream0
│       ├── i2s.c                          # I2S2 (44.117 kHz, 16-bit Philips, CPOL_LOW) via PLLI2S & DMA1_Stream4
│       ├── tim.c                          # Hardware timers: TIM1 & TIM3 (44.117 kHz ADC sample rate trigger)
│       ├── dma.c                          # DMA1_Stream4 (I2S2_TX) & DMA2_Stream0 (ADC1) NVIC setup
│       ├── gpio.c                         # ST7789V display pins (PA5, PA7, PA8, PA9, PB6) & USER_BTN (PC13)
│       ├── rtc.c                          # Hardware RTC calendar/time initialization (LSI 32 kHz)
│       ├── crc.c                          # Hardware CRC peripheral initialization
│       ├── freertos.c                     # CMSIS-RTOS v2 initialization hooks
│       ├── stm32f4xx_hal_timebase_tim.c   # TIM2 1 kHz HAL timebase (keeps SysTick free for FreeRTOS)
│       ├── stm32f4xx_hal_msp.c            # Global MCU Support Package (MSP) & PendSV priority setup
│       ├── stm32f4xx_it.c                 # Interrupt Service Routines (DMA1_Stream4, DMA2_Stream0, TIM2)
│       ├── system_stm32f4xx.c             # CMSIS Cortex-M4F startup, FPU enable (CP10/CP11) & clock update
│       ├── syscalls.c                     # Newlib minimal system call stubs
│       └── sysmem.c                       # Newlib heap allocator (_sbrk)
└── Middlewares/
    └── Third_Party/
        └── FreeRTOS/                      # FreeRTOS kernel & CMSIS-RTOS v2 wrapper sources
```

### Key Module Responsibilities

* **Real-Time Audio & Synchronization (`task_mic_analog.c`, `adc.c`, `i2s.c`, `tim.c`):**
  * `TIM3` triggers `ADC1` (`PA0`) at **`44.117 kHz`** (`ARR = 2176` on the `96 MHz` timer clock), matching the `I2S2` (`PLLI2S`) playback clock `1:1` to prevent aliasing and pitch drift.
  * `DMA2_Stream0` fills `AdcRxBuffer` in ping-pong mode (`256` mono samples per half-buffer), while `DMA1_Stream4` streams stereo frames from `I2sTxBuffer` (`256` stereo pairs per half-buffer) to the **MAX98357A** Class-D amplifier (`I2S_CPOL_LOW`).
* **DSP Effects & Spectral Analysis (`audio_effects.c`, `audio_filter.c`, `audio_playback.c`, `audio_analyzer.c`):**
  * Implements 8 toggleable audio transformations (`ADPCM`, `Q16 Math`, `Coleman HPF`, `Slew Rate Limiter`, `2x/4x/6x` sample duplication, and `Linear Interpolation Smoother`) alongside a 5-band integer **Goertzel** spectrum analyzer (`20 Hz – 500 Hz`).
* **Graphics & HMI (`st7789.c`, `fonts.c`, `task_display.c`, `screen_config_menu.c`):**
  * Drives the `240×320` **GMT024-08 (`ST7789V`)** TFT display over software Bit-Bang Mode 3 SPI (`~1.5 MHz`) using direct `BSRR` register writes, rendering the RTC clock header, 4 interactive screens, and a smooth scrolling status ticker.


---

## 🔌 Hardware Pinout & Wiring (`NUCLEO-F411RE / MB1136`)

| Peripheral / Module | Module Pin | STM32F411 Pin | Mode / Configuration | Function |
| :--- | :--- | :--- | :--- | :--- |
| **MAX4466 Mic Preamp** | `OUT` | **`PA0`** (`ADC1_IN0`) | Analog (`12-bit`, `DMA2_Stream0`) | Continuous circular audio capture |
| **MAX98357A I2S Amp** | `DIN` (`SD`) | **`PC3`** (`I2S2_SD`) | `AF5_SPI2` (`Very High Speed`) | Digital I2S audio data (`16-bit` Philips) |
| **MAX98357A I2S Amp** | `BCLK` (`CK`) | **`PB10`** (`I2S2_CK`) | `AF5_SPI2` (`Very High Speed`) | Bit clock (`44.117 kHz × 32`) |
| **MAX98357A I2S Amp** | `LRC` (`WS`) | **`PB12`** (`I2S2_WS`) | `AF5_SPI2` (`Very High Speed`) | Left/Right word select frame clock |
| **GMT024-08 (`ST7789V`)** | `SCK` (`SCL`) | **`PA5`** | `GPIO_Output` (`Very High Speed`) | Bit-Bang SPI clock (`~1.5 MHz`, `Mode 3`) |
| **GMT024-08 (`ST7789V`)** | `MOSI` (`SDA`) | **`PA7`** | `GPIO_Output` (`Very High Speed`) | Bit-Bang SPI serial data |
| **GMT024-08 (`ST7789V`)** | `RST` | **`PA8`** | `GPIO_Output` (`Very High Speed`) | Hardware display reset |
| **GMT024-08 (`ST7789V`)** | `DC` (`RS`) | **`PA9`** | `GPIO_Output` (`Very High Speed`) | Data / Command register select |
| **GMT024-08 (`ST7789V`)** | `CS` | **`PB6`** | `GPIO_Output` (`Very High Speed`) | Chip Select |
| **User Pushbutton (`B1`)** | `USER_BTN` | **`PC13`** | `GPIO_Input` (`Pull-Up`) | FX checkbox selection & screen cycling |

---

## ⚙️ STM32CubeMX Configuration (`Projekt24.ioc`)

1. **System & Clock Tree (`96 MHz` CPU + `96 MHz` PLLI2S):**
   * Main `PLL`: `HSI` (`16 MHz`), `PLLM = 8`, `PLLN = 96`, `PLLP = /2` → **`SYSCLK = 96 MHz`**, `APB1 = 48 MHz`, `APB2 = 96 MHz` (`FLASH_LATENCY_3`).
   * Dedicated `PLLI2S`: `PLLI2SN = 192`, `PLLI2SM = 16`, `PLLI2SR = 2` → **`96 MHz`** I2S clock (`44.117 kHz`, `0.26%` error).
   * `SYS → Timebase Source`: **`TIM2`** (`1 kHz`) so `SysTick` is dedicated solely to **FreeRTOS**.
2. **Analog (`ADC1` + `DMA2_Stream0`):**
   * `ADC1_IN0` (`PA0`), `12-bit`, `ContinuousConvMode = ENABLE`, `DMAContinuousRequests = ENABLE`, `SamplingTime = 84 Cycles`, `DMA2_Stream0` Circular Half-Word.
3. **Multimedia (`I2S2` + `DMA1_Stream4`):**
   * `Half-Duplex Master TX`, `Standard = Philips`, `Data Format = 16-bit`, `AudioFreq = 44 kHz`, `CPOL = High`, `DMA1_Stream4` Circular Half-Word.
4. **Middleware (`FREERTOS` CMSIS-RTOS v2):**
   * `vMicTask` (`osPriorityHigh`, `2 KB` stack), `vAudioFilter` (`osPriorityAboveNormal`, `2 KB` stack), and `vDisplayTask` (`osPriorityNormal`, `2 KB` stack) communicating via `displayQueueHandle`.
   * 
    **Variant2:**
 5. **Analog (`ADC1` + `DMA2_Stream0`):**
    • Continuous Conversion Mode: Disabled 
	• External Trigger Conversion Source: Timer 3 Trigger Out event
	• External Trigger Conversion Edge: Trigger detection on the rising edge
	• (Параметр DMA Continuous Requests  Enabled).
6. **Sample-Rate Synchronization (`TIM3` → `ADC1` @ `44.117 kHz`):**
   * `TIM3` (`APB1` timer clock = `48 MHz`): `Prescaler = 0`, `Counter Period (ARR) = 1087`, `Trigger Event Selection (TRGO) = Update Event` → exact **`44,117.6 Hz`** (`48,000,000 / 1088`), matching the `I2S2` (`44.117 kHz`) playback rate 1:1 with zero pitch/tempo drift.
   * `I2S2`: `Clock Polarity (CPOL) = Low` (`I2S_CPOL_LOW`) for glitch-free Philips I2S framing into the **MAX98357A** amplifier.
---

## 💻 Detailed Software & DSP Analysis

### 1. 4-Screen FreeRTOS User Interface (`task_display.c` & `st7789.c`)
* **Custom Bit-Bang ST7789V Driver (`~1.5 MHz` SPI):** Written specifically for cloned Chinese `2.4" 240×320` (`GMT024-08`) modules that require `SCL_H()` prior to hardware reset and color inversion (`0x21`) for accurate RGB565 colors.
* **Persistent HUD:** Top bar displays real-time **RTC** date/time (`Font_7x10`), while the bottom bar renders a continuous pixel-scrolled status ticker (`ST7789_UpdateTicker()`).
* **Screen 0 — Auto-Scan FX Menu (`screen_config_menu.c`):** Plays a 2-note (`440 Hz` / `659 Hz`) sine startup check (`audio_notes.h`) to verify the amplifier and `31 Ω` speaker, then blinks through checkboxes `1..8` (`2.0 s` per item). Pressing **`PC13`** activates the highlighted effect (`●`) while enforcing mutual exclusion among time-stretch modes (`6`, `7`, `8`).
* **Screen 1 — Live Mic VU-Meter:** Passes live `MAX4466` audio through the Q15 bandpass filter (`200–3500 Hz`) and renders a responsive horizontal `VU-Meter` bar.
* **Screen 2 — 96 KB RAM Voice Recorder & Looped FX Player:** Counts down `5 s → 1 s` (`GET READY`), records `4.0 s` of audio (`48,000` 16-bit samples = `96 KB` SRAM) with selected input effects (`1..4`), and automatically loops `6.0 s` of time-stretched playback (`STATUS: PLAYBACK LOOPING`) for `5 minutes` with selected output effects (`5..8`).
* **Screen 3 — 5-Band Goertzel Spectrum Analyzer (`audio_analyzer.c`):** Replaces heavy FFT computation with 5 integer **Goertzel digital filters** (`Q14` fixed-point), calculating spectral energy across 5 audio bands (`0..100 px` vertical bars) in real time for `5 minutes` before cycling back to Screen 0.

### 2. Studied Digital Distortion & 8 DSP Modules (`audio_effects.c` & `audio_playback.c`)
When decimating and time-stretching `44.117 kHz` audio in limited SRAM, periodic wave artifacts around **`~2 kHz`** emerge due to **spectral aliasing** and zero-order hold step discontinuities. This lab lets you isolate and mitigate these effects using 8 toggleable algorithms:
1. **`ADPCM` (`FX1`):** Adaptive Differential Pulse-Code Modulation (4:1 memory compression/decompression simulation).
2. **`Whole Numbers Q16` (`FX2`):** Pure integer `Q16` phase accumulation and bit-quantization smoothing to suppress `~2 kHz` interpolation whistle.
3. **`Coleman High-Pass Filter` (`FX3`):** Classic fixed-point DC-blocking and low-frequency rumble HPF at the ADC input.
4. **`Slew Rate Limiter` (`FX4`):** Step-slope approximation (`max_change = 1200`) to tame sharp transient spikes.
5. **`Double I2S Stream` (`FX5`):** Outputs each sample from `RecordAudioBuffer` twice (`2×` time-stretch).
6. **`Quadruple Duplication I2S` (`FX6`):** Repeats each sample 4 times (`4×` pitch/tempo lowering, mutually exclusive with `7` & `8`).
7. Sixfold Duplication I2S (FX7): Repeats each sample 6 times (6× slow-down stretching 1 s into 6 s).
8. Linear Interpolation Smoother (FX8): Linearly interpolates intermediate points between adjacent buffer samples (current + (next - current) * step / repeat_target), acting as a hardware-like low-pass anti-aliasing filter.

## 📜 License & Credits

Developed by **AVKROBOTICS**— Kyiv, Ukraine, 2026. 
## 🔧 Engineering Fixes & Audio Calibration (`v1.0.1 — December 27, 2026`)

During hardware bring-up on the **NUCLEO-F411RE (`MB1136`)**, four low-level audio pipeline issues were diagnosed and resolved to achieve clean, artifact-free 1:1 voice reproduction:

1. **Exact `44.117 kHz` ADC–I2S Clock Lock (`TIM3_TRGO`, `ARR = 1087`):**
   * Replaced free-running software-triggered `ADC1` conversion (`~250 kHz` asynchronous drift) with hardware-triggered sampling driven by `TIM3_TRGO`. Setting `ARR = 1087` on the `48 MHz` `APB1` timer clock produces **`44,117.6 Hz`**, eliminating `2×` slow-motion pitch shift and spectral aliasing.
2. **Synchronous Single-Pass DSP Filtering (`task_mic_analog.c`):**
   * Eliminated the DMA buffer data race between `vMicTask` and `vAudioFilter` by executing the DC-blocking HPF and `200 Hz – 3500 Hz` Q15 bandpass IIR filter (`Process_Clean_Voice_Sample`) synchronously before writing stereo frames into `I2sTxBuffer`.
3. **Gain Staging & `MAX98357A` I2S Framing (`I2S_CPOL_LOW`):**
   * Switched `I2S2` clock polarity from `CPOL_HIGH` to **`I2S_CPOL_LOW`** per the MAX98357A datasheet and calibrated digital gain (`×6` pre-filter / `×3` post-filter) to prevent hard clipping into a `31 Ω` speaker load.
4. **Sine Lookup Table Correction (`audio_notes.h`):**
   * Fixed a single-sample typo (`320` → `3280` at index 47 of `SINE_TABLE[256]`) to remove the startup tone click.
## 👨‍💻 Author & Platform

* **Author:** AVKrobotics 
* **Location:** Kyiv, Ukraine
* **Hardware Platform:** STMicroelectronics **NUCLEO-F411RE (MB1136)** **(STM32F411RET6, 96 MHz Cortex-M4F)** + **GMT024-08 (ST7789V 240×320 TFT)** + **MAX4466** + **MAX98357A** (31 Ω load)
* **IDE & Toolchain:** STM32CubeIDE / STM32CubeMX (`arm-none-eabi-gcc`, FreeRTOS CMSIS-RTOS v2)
* **Release Date:** December 23, 2026


