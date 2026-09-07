# Test 1: STM32 Clock and Display

## Objective

Switch the STM32F103 from its reset HSI clock to an 8 MHz HSE crystal with PLL x9 (72 MHz), while keeping the ILI9341 reset and power-on delays correct.

## Hardware

- STM32F103 board with its 8 MHz HSE crystal populated
- ILI9341 wired as in the repository README: CS PA4, DC PA2, RST PA3, SCK PA5, MOSI PA7
- No Arduino or amplifier is needed yet

## Complete replacement source

Use [`code/01_clock_display_stm32.c`](code/01_clock_display_stm32.c) as the complete application source for this test. It retains the existing ILI9341 font and drawing code, adds the 72 MHz HSE/PLL setup, and replaces the timing loop with `HAL_Delay()`.

The file expects the CubeIDE-generated `main.h` and HAL sources already used by the current project.

## Key change, for reference only

The following excerpt explains what is inside the complete replacement source;
it is not an integration recipe. Do not add it to `stm32.c` or compile it beside
the numbered source. Copy the complete
[`code/01_clock_display_stm32.c`](code/01_clock_display_stm32.c) over the
project `main.c` as described below.

```c
static void SystemClock_Config_72MHz(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2; /* 36 MHz; timer clocks remain 72 MHz */
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}
```

Replace the existing busy-loop delay with the HAL delay. The busy loop becomes nine times too short at 72 MHz.

```c
/* Replace delay_ms(...) calls in ILI9341_Init with this wrapper. */
static void delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

int main(void)
{
    HAL_Init();
    SystemClock_Config_72MHz();
    /* existing GPIO, UART, and ILI9341 initialization follows */
```

## Procedure

1. Back up the project’s current `main.c`.
2. Copy the complete [`code/01_clock_display_stm32.c`](code/01_clock_display_stm32.c) file over the project `main.c`.
3. Build and flash the STM32 project.
4. After this test passes, restore the backup or replace `main.c` with the next numbered STM32 test file.

Then perform the hardware checks below:

5. Flash the STM32 firmware with the Arduino disconnected.
6. Confirm the display resets, fills black, and renders the existing title.
7. Leave the firmware running for 60 seconds; the display must not randomly reset.

## Pass/fail

The ILI9341 orientation byte is `0xC8`, which rotates the panel 180 degrees so text is upright for the pictured mounting orientation.

**Pass:** the display initializes normally and all reset delays are visibly reliable. **Fail:** a blank or partially initialized display usually means the old busy-loop delay is still being used, the HSE is absent, or `SystemClock_Config_72MHz()` was called before `HAL_Init()`.
