# ECE 2200 Project — Temperature & Humidity Monitor

**Roll: 59, 60, 61**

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
| DHT11 Pin | Arduino Pin |
|---|---|
| VCC | 5V |
| DATA | D3 |
| GND | GND |

#### Arduino Nano → STM32
| Arduino Pin | STM32 Pin |
|---|---|
| TX (pin 1) | PA10 (UART1 RX) |
| GND | GND |

> PA10 on STM32F103 is 5V tolerant — no voltage divider needed.

#### STM32 → ILI9341 Display
| ILI9341 Pin | STM32 Pin |
|---|---|
| CS | PA4 |
| DC | PA2 |
| RST | PA3 |
| SCK | PA5 |
| MOSI | PA7 |
| VCC | 3.3V |
| GND | GND |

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
