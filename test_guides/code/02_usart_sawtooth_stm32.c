#include "main.h"
#include <stdio.h>

#define CS_LOW()   (GPIOA->BRR = GPIO_PIN_4)
#define CS_HIGH()  (GPIOA->BSRR = GPIO_PIN_4)
#define DC_LOW()   (GPIOA->BRR = GPIO_PIN_2)
#define DC_HIGH()  (GPIOA->BSRR = GPIO_PIN_2)
#define RST_LOW()  (GPIOA->BRR = GPIO_PIN_3)
#define RST_HIGH() (GPIOA->BSRR = GPIO_PIN_3)

const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x5F, 0x00, 0x00},
    {0x00, 0x07, 0x00, 0x07, 0x00},
    {0x14, 0x7F, 0x14, 0x7F, 0x14},
    {0x24, 0x2A, 0x7F, 0x2A, 0x12},
    {0x23, 0x13, 0x08, 0x64, 0x62},
    {0x36, 0x49, 0x55, 0x22, 0x50},
    {0x00, 0x05, 0x03, 0x00, 0x00},
    {0x00, 0x1C, 0x22, 0x41, 0x00},
    {0x00, 0x41, 0x22, 0x1C, 0x00},
    {0x14, 0x08, 0x3E, 0x08, 0x14},
    {0x08, 0x08, 0x3E, 0x08, 0x08},
    {0x00, 0x50, 0x30, 0x00, 0x00},
    {0x08, 0x08, 0x08, 0x08, 0x08},
    {0x00, 0x60, 0x60, 0x00, 0x00},
    {0x20, 0x10, 0x08, 0x04, 0x02},
    {0x3E, 0x51, 0x49, 0x45, 0x3E},
    {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46},
    {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30},
    {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36},
    {0x06, 0x49, 0x49, 0x29, 0x1E},
    {0x00, 0x36, 0x36, 0x00, 0x00},
    {0x00, 0x56, 0x36, 0x00, 0x00},
    {0x08, 0x14, 0x22, 0x41, 0x00},
    {0x14, 0x14, 0x14, 0x14, 0x14},
    {0x00, 0x41, 0x22, 0x14, 0x08},
    {0x02, 0x01, 0x51, 0x09, 0x06},
    {0x32, 0x49, 0x79, 0x41, 0x3E},
    {0x7E, 0x11, 0x11, 0x11, 0x7E},
    {0x7F, 0x49, 0x49, 0x49, 0x36},
    {0x3E, 0x41, 0x41, 0x41, 0x22},
    {0x7F, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x49, 0x49, 0x49, 0x41},
    {0x7F, 0x09, 0x09, 0x09, 0x01},
    {0x3E, 0x41, 0x49, 0x49, 0x7A},
    {0x7F, 0x08, 0x08, 0x08, 0x7F},
    {0x00, 0x41, 0x7F, 0x41, 0x00},
    {0x20, 0x40, 0x41, 0x3F, 0x01},
    {0x7F, 0x08, 0x14, 0x22, 0x41},
    {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    {0x7F, 0x04, 0x08, 0x10, 0x7F},
    {0x3E, 0x41, 0x41, 0x41, 0x3E},
    {0x7F, 0x09, 0x09, 0x09, 0x06},
    {0x3E, 0x41, 0x51, 0x21, 0x5E},
    {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x46, 0x49, 0x49, 0x49, 0x31},
    {0x01, 0x01, 0x7F, 0x01, 0x01},
    {0x3F, 0x40, 0x40, 0x40, 0x3F},
    {0x1F, 0x20, 0x40, 0x20, 0x1F},
    {0x3F, 0x40, 0x38, 0x40, 0x3F},
    {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x07, 0x08, 0x70, 0x08, 0x07},
    {0x61, 0x51, 0x49, 0x45, 0x43},
    {0x00, 0x7F, 0x41, 0x41, 0x00},
    {0x02, 0x04, 0x08, 0x10, 0x20},
    {0x00, 0x41, 0x41, 0x7F, 0x00},
    {0x04, 0x02, 0x01, 0x02, 0x04},
    {0x40, 0x40, 0x40, 0x40, 0x40},
    {0x00, 0x01, 0x02, 0x04, 0x00},
    {0x20, 0x54, 0x54, 0x54, 0x78},
    {0x7F, 0x48, 0x44, 0x44, 0x38},
    {0x38, 0x44, 0x44, 0x44, 0x20},
    {0x38, 0x44, 0x44, 0x48, 0x7F},
    {0x38, 0x54, 0x54, 0x54, 0x18},
    {0x08, 0x7E, 0x09, 0x01, 0x02},
    {0x0C, 0x52, 0x52, 0x52, 0x3E},
    {0x7F, 0x08, 0x04, 0x04, 0x78},
    {0x00, 0x44, 0x7D, 0x40, 0x00},
    {0x20, 0x40, 0x44, 0x3D, 0x00},
    {0x7F, 0x10, 0x28, 0x44, 0x00},
    {0x00, 0x41, 0x7F, 0x40, 0x00},
    {0x7C, 0x04, 0x18, 0x04, 0x78},
    {0x7C, 0x08, 0x04, 0x04, 0x78},
    {0x38, 0x44, 0x44, 0x44, 0x38},
    {0x7C, 0x14, 0x14, 0x14, 0x08},
    {0x08, 0x14, 0x14, 0x18, 0x7C},
    {0x7C, 0x08, 0x04, 0x04, 0x08},
    {0x48, 0x54, 0x54, 0x54, 0x20},
    {0x04, 0x3E, 0x44, 0x40, 0x20},
    {0x3C, 0x40, 0x40, 0x20, 0x7C},
    {0x1C, 0x20, 0x40, 0x20, 0x1C},
    {0x3C, 0x40, 0x30, 0x40, 0x3C},
    {0x44, 0x28, 0x10, 0x28, 0x44},
    {0x0C, 0x50, 0x50, 0x50, 0x3C},
    {0x44, 0x64, 0x54, 0x4C, 0x44}
};


void Error_Handler(void);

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
  clk.APB1CLKDivider = RCC_HCLK_DIV2;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
}

static void UART1_Init(void)
{
  GPIO_InitTypeDef gpio = {0};
  __HAL_RCC_USART1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_10;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &gpio);
  USART1->BRR = 72000000u / 250000u;
  USART1->CR1 = USART_CR1_UE | USART_CR1_RE | USART_CR1_RXNEIE;
  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

volatile uint32_t saw_ok = 0;
volatile uint32_t saw_errors = 0;
volatile uint32_t saw_ore = 0;
static uint8_t saw_expected = 0;
static uint8_t saw_locked = 0;

void USART1_IRQHandler(void)
{
  uint32_t sr = USART1->SR;

  if (sr & USART_SR_ORE) {
    (void)USART1->DR;
    saw_ore++;
    saw_errors++;
    return;
  }

  if (sr & USART_SR_RXNE) {
    uint8_t received = (uint8_t)USART1->DR;

    /* The Arduino may already be mid-stream when STM32 reset completes. */
    if (!saw_locked) {
      saw_expected = (uint8_t)(received + 1u);
      saw_locked = 1;
      saw_ok++;
      return;
    }

    if (received == saw_expected) saw_ok++;
    else {
      saw_errors++;
      saw_expected = received;
    }
    saw_expected++;
  }
}

static void delay_ms(uint32_t ms)
{
  HAL_Delay(ms);
}

static inline void SPI_WriteByte(uint8_t data)
{
  for (uint8_t i = 0; i < 8; i++)
  {
    if (data & 0x80) GPIOA->BSRR = GPIO_PIN_7;
    else GPIOA->BRR = GPIO_PIN_7;
    GPIOA->BSRR = GPIO_PIN_5;
    GPIOA->BRR = GPIO_PIN_5;
    data <<= 1;
  }
}

void ILI9341_WriteCmd(uint8_t cmd)
{
  DC_LOW();
  CS_LOW();
  SPI_WriteByte(cmd);
  CS_HIGH();
}

void ILI9341_WriteData(uint8_t data)
{
  DC_HIGH();
  CS_LOW();
  SPI_WriteByte(data);
  CS_HIGH();
}

void ILI9341_Init(void)
{
  RST_LOW();
  delay_ms(50);
  RST_HIGH();
  delay_ms(50);

  ILI9341_WriteCmd(0x01);
  delay_ms(100);

  ILI9341_WriteCmd(0x3A);
  ILI9341_WriteData(0x55);

  ILI9341_WriteCmd(0x36);
  ILI9341_WriteData(0xC8); /* rotate the panel 180 degrees */

  ILI9341_WriteCmd(0x11);
  delay_ms(120);

  ILI9341_WriteCmd(0x29);
  delay_ms(20);
}

void ILI9341_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  ILI9341_WriteCmd(0x2A);
  ILI9341_WriteData(x0 >> 8);
  ILI9341_WriteData(x0 & 0xFF);
  ILI9341_WriteData(x1 >> 8);
  ILI9341_WriteData(x1 & 0xFF);

  ILI9341_WriteCmd(0x2B);
  ILI9341_WriteData(y0 >> 8);
  ILI9341_WriteData(y0 & 0xFF);
  ILI9341_WriteData(y1 >> 8);
  ILI9341_WriteData(y1 & 0xFF);

  ILI9341_WriteCmd(0x2C);
}

void ILI9341_FillScreen(uint16_t color)
{
  ILI9341_SetWindow(0, 0, 239, 319);
  DC_HIGH();
  CS_LOW();
  uint8_t hi = color >> 8;
  uint8_t lo = color & 0xFF;
  for (uint32_t i = 0; i < 240 * 320; i++)
  {
    SPI_WriteByte(hi);
    SPI_WriteByte(lo);
  }
  CS_HIGH();
}

void ILI9341_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
  if (x + w > 240 || y + h > 320) return;
  ILI9341_SetWindow(x, y, x + w - 1, y + h - 1);
  DC_HIGH();
  CS_LOW();
  uint8_t hi = color >> 8;
  uint8_t lo = color & 0xFF;
  for (uint32_t i = 0; i < (uint32_t)w * h; i++)
  {
    SPI_WriteByte(hi);
    SPI_WriteByte(lo);
  }
  CS_HIGH();
}

void ILI9341_DrawChar(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg, uint8_t size)
{
  if (c < 32 || c > 122) c = ' ';
  uint8_t idx = c - 32;

  ILI9341_SetWindow(x, y, x + (6 * size) - 1, y + (8 * size) - 1);
  DC_HIGH();
  CS_LOW();

  uint8_t hi_col = color >> 8, lo_col = color & 0xFF;
  uint8_t hi_bg = bg >> 8, lo_bg = bg & 0xFF;

  for (uint8_t j = 0; j < 8; j++)
  {
    for (uint8_t sy = 0; sy < size; sy++)
    {
      for (uint8_t i = 0; i < 6; i++)
      {
        uint8_t pixel = 0;
        if (i < 5 && j < 7)
        {
          pixel = (font5x7[idx][i] >> j) & 0x01;
        }
        for (uint8_t sx = 0; sx < size; sx++)
        {
          if (pixel)
          {
            SPI_WriteByte(hi_col);
            SPI_WriteByte(lo_col);
          }
          else
          {
            SPI_WriteByte(hi_bg);
            SPI_WriteByte(lo_bg);
          }
        }
      }
    }
  }
  CS_HIGH();
}

void ILI9341_WriteString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg, uint8_t size)
{
  uint16_t cur_x = x;
  while (*str)
  {
    ILI9341_DrawChar(cur_x, y, *str, color, bg, size);
    cur_x += (6 * size);
    str++;
  }
}




int main(void)
{
  HAL_Init();
  SystemClock_Config_72MHz();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIO_InitTypeDef gpio = {0};
  gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_7;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &gpio);

  UART1_Init();
  ILI9341_Init();
  ILI9341_FillScreen(0x0000);
  ILI9341_WriteString(24, 15, "USART SAWTOOTH", 0xFFFF, 0x0000, 2);
  ILI9341_WriteString(42, 40, "250000 8N1", 0x7BEF, 0x0000, 1);
  ILI9341_WriteString(10, 80, "GOOD BYTES", 0x07E0, 0x0000, 1);
  ILI9341_WriteString(10, 140, "ERROR BYTES", 0xF800, 0x0000, 1);

  uint32_t next_display = HAL_GetTick() + 250u;

  while (1)
  {
    if ((int32_t)(HAL_GetTick() - next_display) >= 0)
    {
      char line[20];
      ILI9341_DrawRect(10, 98, 220, 30, 0x0000);
      snprintf(line, sizeof(line), "%lu", (unsigned long)saw_ok);
      ILI9341_WriteString(10, 98, line, 0xFFFF, 0x0000, 2);

      ILI9341_DrawRect(10, 158, 220, 30, 0x0000);
      snprintf(line, sizeof(line), "%lu", (unsigned long)saw_errors);
      ILI9341_WriteString(10, 158, line, 0xFFFF, 0x0000, 2);

      next_display += 250u;
    }
  }
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}
