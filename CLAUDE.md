# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

CrowPanel is an Arduino/ESP32 tutorial codebase for the **Elecrow CrowPanel Advance** — a 7-inch ESP32-S3 AI display (800x480) with touch screen, microphone, and speaker. The repo provides progressive lessons (1–11) plus advanced AI chat examples.

## Board Version

The physical board in use is **V3.0 (SKU: DIS08070H)**. The repository only contains V1.0–V1.3 example code — do **not** use those examples as a reference for pin configs or init sequences. See `test_app/CrowPanel_Test/` for working V3.0 code.

Key V3.0 differences from V1.x:
- **Backlight**: direct PWM on GPIO2 (`Light_PWM` in LovyanGFX) — no I2C controller
- **Touch GT911**: I2C on GPIO19 (SDA) / GPIO20 (SCL), address **`0x5D`**, `I2C_NUM_1`
- **Touch reset**: via PCA9557 IO expander at I2C address `0x18` on the same GPIO19/20 bus
- **All RGB display bus pins are different** — see `test_app/CrowPanel_Test/LovyanGFX_Driver.h`
- **Sync timings different**: 12 MHz pclk, `pclk_active_neg=1`, `pclk_idle_high=0`

V3.0 GT911 reset sequence (must run before `gfx.init()`):
```cpp
Wire.begin(19, 20);
pca_write(0x03, 0x00);  // PCA9557: all pins output
pca_write(0x01, 0xFC);  // IO0=LOW (RST), IO1=LOW (INT), IO2-IO7=HIGH (keeps other board functions on)
delay(20);
pca_write(0x01, 0xFD);  // IO0=HIGH (RST released), IO1=LOW, IO2-IO7=HIGH
delay(100);
pca_write(0x03, 0x02);  // IO1 → input
Wire.end();             // release GPIO19/20 before LovyanGFX claims I2C_NUM_1
```

**Critical**: `0x5D` not `0x14`. The board's pull-up on INT drives it HIGH after RST release,
selecting address `0x5D`. Also, IO2-IO7 of PCA9557 must stay HIGH — they power other board
circuits; writing `0x00` to all outputs kills the GT911 power rail.

## Hardware & Platform Requirements

- **Board:** ESP32 v3.0.2 (Espressif Systems) in Arduino IDE
- **PSRAM optimization:** Replace the default ESP32-S3 libs with the custom `ESP32S3_120M` build (enables 120M PSRAM mode vs default 80M). Files hosted on Google Drive; copy to `AppData\Local\Arduino15\packages\esp32\tools\esp32-arduino-libs\idf-release_v5.1-bd2b9390ef`
- **Required Arduino libraries (exact versions):**
  - LVGL 8.3.3
  - LovyanGFX 1.1.16
  - Adafruit GFX Library 1.11.0
  - TCA9534 (I2C I/O expander)
  - WebSockets 2.6.1

## Build & Upload

There is no automated build system — all Arduino sketches are compiled and flashed via IDE:

**Arduino IDE:**
1. Open the `.ino` file for the relevant lesson
2. Select board: `ESP32S3 Dev Module`
3. Upload via USB

**ESP-IDF (lesson-10 Thread/OpenThread only):**
```bash
idf.py build
idf.py flash
```

**PlatformIO:** Example configs exist under `V1.3/PlatformIO/` but the full source is hosted on Google Drive.

## Python AI Server (Advance_AIchat / Meeting_Minutes)

The AI voice chat backend runs as a Python WebSocket server:

```bash
python -m venv venv
source venv/bin/activate          # Linux/macOS
# .\venv\Scripts\activate         # Windows

pip install -r requirements.txt
pip install openai dashscope

python ws.py                       # Start WebSocket server
```

Key server files:
- `ws.py` — WebSocket server entry point (AsyncIO)
- `config.py` — LLM provider config (OpenAI / DeepSeek / DashScope) and MySQL connection
- `llm_openai.py` — LLM API client
- `asr.py` — Speech recognition (FunASR / ModelScope)
- `tts.py` — Text-to-speech

Database: MySQL `AI_TOY` (default: `mysql+aiomysql://root:123456@localhost:3306/AI_TOY`)

Python deps: `websockets==12.0`, `aiohttp==3.10.5`, `funasr`, `modelscope==1.17.1`, `openai`, `torch`, `torchaudio`

## Repository Structure

```
example/
  V1.0/example_code7.0/    — Main 11-lesson tutorial series
    lesson-01/             — Hello World / Serial Port
    lesson-02/             — Internet audio streaming
    lesson-03/             — LVGL UI + LED control
    lesson-04/             — SD card image display
    lesson-05/             — Port introduction
    lesson-06/             — nRF24L01 wireless
    lesson-07/             — LoRaWAN
    lesson-08/             — Elementary chatbot (text-to-text)
    lesson-09/             — ZigBee (ESP32-H2)
    lesson-10/             — Thread / OpenThread (ESP-IDF)
    Advance_AIchat/        — Full AI voice chat (ESP32 + Python server)
    Desktop_Assistant/     — Desktop AI assistant
    Meeting_Minutes/       — Meeting transcription AI
  V1.2/                    — Earlier hardware revision
  V1.3/                    — Latest revision (mic/speaker variant)
    example_code_arduino_7.0/
    ESP_IDF/
    PlatformIO/
    Esphome/
```

## Architecture Notes

- **Display stack:** LovyanGFX (hardware driver) + LVGL 8.3.3 (UI framework). LVGL config lives in `lv_conf.h` inside each sketch's `libraries/` folder.
- **AI voice pipeline:** ESP32 captures audio via I2S → sends to Python WebSocket server → ASR (speech-to-text) → LLM → TTS → streams audio back to ESP32 speaker.
- **Wireless examples** are self-contained: nRF24L01 (SPI), LoRaWAN, ZigBee (ESP32-H2 co-processor), Thread (OpenThread via ESP-IDF).
- Each lesson folder is independent — no shared library across lessons except the Arduino library installs.

## Documentation

- Wiki: https://www.elecrow.com/pub/wiki/HMI_Display_course.html
- YouTube tutorials: https://www.youtube.com/playlist?list=PLwh4PlcPx2Gfrtm7TmlARyF4ccTmIy-gK
