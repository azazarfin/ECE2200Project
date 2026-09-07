# Test 2: USART Sawtooth Link

## Objective

Prove the physical Arduino-to-STM32 link at 250000 baud before adding audio framing. The Arduino sends `0, 1, 2, ... 255` continuously; the STM32 checks that every received byte increments by one.

## Wiring

```text
Arduino Nano D1/TX  ->  STM32 PA10/USART1_RX
Arduino GND         ->  STM32 GND
```

Do not connect the amplifier yet. PA10 is 5 V tolerant on the STM32F103, but use a level shifter if your particular board does not document that property.

## Complete replacement files

Arduino: [`code/02_usart_sawtooth.ino`](code/02_usart_sawtooth.ino)

STM32: [`code/02_usart_sawtooth_stm32.c`](code/02_usart_sawtooth_stm32.c)

Upload the Arduino file and use the STM32 file as the complete application source for this test. The STM32 file expects the existing CubeIDE-generated `main.h` and HAL sources.

## Replacement workflow

1. Back up the project’s current `main.c`.
2. Copy the complete [`code/02_usart_sawtooth_stm32.c`](code/02_usart_sawtooth_stm32.c) file over the project `main.c`.
3. Build and flash the STM32 project.
4. After this test passes, restore the backup or replace `main.c` with the next numbered STM32 test file.

## Arduino code, for reference

Save as `02_usart_sawtooth.ino` and upload to the Nano.

```cpp
uint8_t value = 0;

void setup() {
  Serial.begin(250000);
}

void loop() {
  Serial.write(value++);
}
```

## STM32 receiver code

Use the complete [`code/02_usart_sawtooth_stm32.c`](code/02_usart_sawtooth_stm32.c) file exactly as provided. Its USART1 RX interrupt consumes bytes continuously while the main loop updates the ILI9341 counters. Do not replace it with a polling loop; the slow display writes can otherwise cause missed bytes and rising errors.

## Pass/fail

The Arduino sketch sends raw binary values, so the Arduino Serial Monitor will show symbols and replacement characters. That output is expected and is not a failure. Use the STM32 display's `GOOD BYTES` and `ERROR BYTES` counters for this test. The receiver is interrupt-driven so slow ILI9341 drawing cannot make it miss bytes.

**Pass:** `GOOD BYTES` increases continuously and `ERROR BYTES` stays at zero for at least 30 seconds. The receiver locks onto the first byte after reset, so the Arduino and STM32 do not need to be reset at exactly the same instant. **Fail:** check common ground, TX-to-RX direction, the 72 MHz clock configuration, and that both sides use exactly 250000 baud.
