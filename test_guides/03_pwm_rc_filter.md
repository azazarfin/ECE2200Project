# Test 3: PWM and RC Filter

## Objective

Generate audio-rate PWM on PB6 / TIM4_CH1 and verify the 2.2 kOhm + 10 nF low-pass filter with an oscilloscope before connecting the PAM8403.

## Wiring

```text
STM32 PB6 ---- 2.2 kOhm --+---- test point / PAM8403 input later
                           |
                         10 nF ceramic
                           |
                          GND
```

Leave the amplifier input disconnected during this test. The resistor and capacitor form approximately a 7.23 kHz low-pass filter. This has the same RC time constant as 1 kOhm + 22 nF.

## Complete replacement source

Use [`code/03_pwm_rc_filter_stm32.c`](code/03_pwm_rc_filter_stm32.c) as the complete STM32 application source. It configures the 72 MHz clock, PB6 alternate-function output, TIM4_CH1, and cycles through three duty values once per second.

The file expects the CubeIDE-generated `main.h` and HAL sources already used by the current project.

## Replacement workflow

1. Back up the project’s current `main.c`.
2. Copy the complete [`code/03_pwm_rc_filter_stm32.c`](code/03_pwm_rc_filter_stm32.c) file over the project `main.c`.
3. Build and flash the STM32 project.
4. After this test passes, restore the backup or replace `main.c` with the next numbered STM32 test file.

## Timer code, for reference

Enable GPIOB and TIM4, configure PB6 as alternate-function push-pull, then start PWM. This standalone test holds a mid-scale duty cycle; later the audio ISR writes `TIM4->CCR1` for each sample.

```c
static void AudioPwm_TestInit(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_6;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);

    TIM4->PSC = 0;
    TIM4->ARR = 255;                 /* 72 MHz / 256 = 281.25 kHz */
    TIM4->CCR1 = 128;                /* 50% duty for scope check */
    TIM4->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    TIM4->CCER = TIM_CCER_CC1E;
    TIM4->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    TIM4->EGR = TIM_EGR_UG;
}
```

## Procedure

1. Probe PB6 directly: a stable approximately 281 kHz square wave should be visible.
2. Probe the filtered node after the resistor. At `CCR1 = 128`, it should be near the PWM midpoint with a small carrier ripple.
3. Change `TIM4->CCR1` to `32`, `128`, and `224`; the filtered DC level must move correspondingly.
4. Confirm that the filtered node never exceeds the STM32 supply range.

## Procedure without an oscilloscope

A multimeter cannot show the 281 kHz edges, but it can verify the part of this test that matters before connecting the amplifier: the RC node must produce three different, safe average voltages.

1. Set the multimeter to DC volts.
2. Connect the black probe to the STM32 GND.
3. Connect the red probe to the filtered node, after the 2.2 kOhm resistor and before the amplifier input.
4. Watch the value while the display cycles through `32`, `128`, and `224`.

For a 3.3 V STM32 output, the approximate readings are:

| Display duty | Expected average |
|---:|---:|
| `32 / 255` | 0.41 V |
| `128 / 255` | 1.65 V |
| `224 / 255` | 2.90 V |

Readings may differ by a few hundred millivolts because of meter averaging, board supply voltage, resistor/capacitor tolerance, and probe loading. The important checks are that the values change in the correct order, remain between 0 V and 3.3 V, and do not collapse to one constant value.

Do not connect the PAM8403 yet. A multimeter verifies the filtered average voltage but cannot prove the exact carrier waveform; the 281.25 kHz carrier is established by the timer register settings in the source.

## Pass/fail

The display shows the current duty value while the test is running. If you do not have an oscilloscope, use the multimeter procedure above.

**Pass:** carrier frequency is about 281.25 kHz and the filtered level tracks duty cycle. **Fail:** a flat PB6 pin indicates missing TIM4/GPIO clocks or alternate-function setup; excessive ripple indicates the probe is before the filter or the capacitor value is wrong.

## Recorded hardware result

**Passed:** the multimeter readings matched the expected average voltages at duty values `32`, `128`, and `224`. The amplifier remained disconnected during this test. The installed filter is 2.2 kOhm + 10 nF.
