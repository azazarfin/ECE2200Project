# ECE 2200 Project — Temperature & Humidity Monitor

**Roll: 59, 60, 61**

> The active project direction is documented in [`AUDIO_USART_PLAN.md`](AUDIO_USART_PLAN.md). Follow the numbered [audio USART test guides](test_guides/00_TEST_GUIDES_INDEX.md) for the staged microphone-to-speaker bring-up.

For the final STM32 build, replace the complete CubeIDE application source with [`main.c`](main.c), and upload [`arduino_mic.ino`](arduino_mic.ino) to the Arduino Nano.

For the recorded bring-up history and troubleshooting evidence, see [`TestJourney.md`](TestJourney.md).

For the complete explanatory documentation, start with the [USART-focused guide index](guides/00_index.md). It explains the transition from the DHT11 demo, the clock and baud-rate calculations, the binary frame protocol, interrupt ownership, audio reconstruction, and the recorded debugging decisions.

A real-time temperature and humidity monitoring system using an **Arduino Nano** with a **DHT11** sensor and an **STM32F103** (Blue Pill) driving an **ILI9341 TFT display**.

## System Overview

```mermaid
graph LR
    subgraph Environment
        A((DHT11<br>Sensor))
    end
    
    subgraph Processing
        B[Arduino Nano<br>Data Acquisition]
        C[STM32F103<br>Display Controller]
    end
    
    subgraph UI
        D{{ILI9341 TFT<br>240x320 Display}}
    end

    A -- "Digital Pin D3<br>(1-wire protocol)" --> B
    B -- "UART TX -> PA10<br>(9600 baud)" --> C
    C -- "Bit-banged SPI<br>(PA2,3,4,5,7)" --> D
```

The Arduino reads temperature and humidity from the DHT11 sensor every 2 seconds and sends the data as a comma-separated string (e.g., `28,74`) over UART at 9600 baud. The STM32 receives the data, parses it, and displays both values on the ILI9341 TFT display.

## How It Works (The Basics)

The system is built on three different types of electronic communication:

1. **Reading the Sensor (1-Wire Protocol)**
   The DHT11 is a digital sensor. Instead of sending an analog voltage that changes with temperature, it sends a precise sequence of HIGH and LOW pulses over a single data wire (Pin D3). 
   - The Arduino first sends a "wakeup" signal by pulling the line LOW for 20 milliseconds.
   - The DHT11 responds with 40 bits of data (pulses). The length of each HIGH pulse determines whether the bit is a `0` (short pulse, ~26µs) or a `1` (long pulse, ~70µs).
   - The Arduino decodes these 40 bits into 5 bytes: Integer Humidity, Decimal Humidity, Integer Temp, Decimal Temp, and a Checksum to verify the data is correct.

2. **Microcontroller Chat (UART Serial)**
   Once the Arduino has the temperature and humidity, it needs to send it to the STM32. It uses UART (Universal Asynchronous Receiver-Transmitter) — the same protocol used by the Arduino Serial Monitor.
   - The Arduino sends the data over its TX (Transmit) pin at a speed of 9600 baud (bits per second).
   - The STM32 listens on its RX (Receive) pin (PA10). 
   - The data is sent as simple text, like `"28,74\n"`. The STM32 waits for the newline character (`\n`), splits the text at the comma, and extracts the two numbers.

3. **Driving the Display (SPI)**
   The STM32 acts as the "graphics card" for the ILI9341 LCD. It uses a protocol called SPI (Serial Peripheral Interface).
   - The STM32 sends commands to the screen to set up a "window" (a specific rectangular area on the screen).
   - It then rapidly pushes 16-bit color data (RGB565 format) into that window pixel-by-pixel to draw text and backgrounds.
   - Because we are drawing just text on a black background, the screen updates very quickly.

## Hardware

### Components
| Component | Description |
|---|---|
| Arduino Nano | ATmega328P, reads DHT11 sensor |
| DHT11 Module | 3-pin digital temperature & humidity sensor |
| STM32F103C8T6 | Blue Pill, drives ILI9341 display via bit-banged SPI |
| ILI9341 | 2.4" 240x320 TFT LCD display (SPI) |

### Wiring

#### DHT11 → Arduino Nano
| DHT11 Pin | Arduino Pin | Explanation |
|---|---|---|
| **VCC** | 5V | Provides 5V power to the sensor. |
| **DATA** | D3 | The digital line where the 1-wire protocol pulses are sent. We chose D3 as it's a standard digital I/O pin. |
| **GND** | GND | Completes the electrical circuit. |

#### Arduino Nano → STM32
| Arduino Pin | STM32 Pin | Explanation |
|---|---|---|
| **TX (Pin 1)** | PA10 (UART1 RX) | Arduino Transmit (TX) connects to STM32 Receive (RX). This is how the text string (e.g., `28,74`) is sent. |
| **GND** | GND | **Critical:** Both boards must share a common ground so they have the same 0V reference to understand the data signals. |

> **Note on Voltage:** The Arduino Nano runs at 5V, so its TX pin outputs a 5V signal. The STM32 runs at 3.3V. Normally this would damage the STM32, but pin **PA10 is 5V tolerant**, so it's safe to connect directly.

#### STM32 → ILI9341 Display
This display uses **SPI (Serial Peripheral Interface)**. We manually control these pins (bit-banging) to send graphics data.

| ILI9341 Pin | STM32 Pin | Explanation |
|---|---|---|
| **CS** | PA4 | **Chip Select:** Pulled LOW to tell the display "I am talking to you now". |
| **DC** | PA2 | **Data/Command:** Pulled LOW when sending a command (like "set window"), pulled HIGH when sending pixel color data. |
| **RST** | PA3 | **Reset:** Pulled LOW momentarily during startup to reset the screen hardware. |
| **SCK** | PA5 | **Serial Clock:** Toggles HIGH and LOW to synchronize the data bits being sent. |
| **MOSI**| PA7 | **Master Out, Slave In:** The actual pixel/command data bits are pushed out through this pin to the display. |
| **VCC** | 3.3V | Provides 3.3V power to the display logic. |
| **GND** | GND | Completes the electrical circuit. |

## Software

### Files

| File | Description |
|---|---|
| `arduino_dht11.ino` | Arduino sketch — reads DHT11 sensor, sends `temp,humidity` via UART |
| `stm32.c` | STM32 firmware — receives UART data, drives ILI9341 display |
| `arduino_lm35.ino` | (Legacy) Arduino sketch for LM35 analog sensor with noise filtering |

### Communication Protocol

The Arduino sends ASCII text over UART at **9600 baud**:

```
28,74\n
```

Where:
- `28` = temperature in °C (integer)
- `74` = relative humidity in % (integer)
- `\n` = newline terminator

The STM32 parses on the comma and displays both values on the TFT.

### Display Layout

```
┌────────────────────────┐
│   ECE 2200 Project     │  White, size 2
│   Roll: 59, 60, 61     │  Gray, size 1
│                        │
│     Temperature        │  Green, size 2
│       28 C             │  White, size 3
│                        │
│       Humidity         │  Cyan, size 2
│       74 %             │  White, size 3
│                        │
│        ONLINE          │  Green, size 1
└────────────────────────┘
```

## How to Build & Flash

### Arduino Nano
1. Open `arduino_dht11.ino` in Arduino IDE
2. Select **Board: Arduino Nano** and the correct **Port**
3. Click **Upload**

### STM32
1. Compile `stm32.c` using your STM32 toolchain (STM32CubeIDE, Keil, or PlatformIO)
2. Flash to the STM32F103 via ST-Link or serial bootloader

## Sensor Specifications

| Parameter | DHT11 Spec |
|---|---|
| Temperature Range | 0–50 °C |
| Temperature Accuracy | ±2 °C |
| Temperature Resolution | 1 °C |
| Humidity Range | 20–80 % RH |
| Humidity Accuracy | ±5 % |
| Sampling Rate | 1 reading / second max |
