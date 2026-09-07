#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
sources=(
  "$root/test_guides/code/01_clock_display_stm32.c"
  "$root/test_guides/code/02_usart_sawtooth_stm32.c"
  "$root/test_guides/code/03_pwm_rc_filter_stm32.c"
  "$root/test_guides/code/05_audio_pipeline_stm32.c"
)

for source in "${sources[@]}"; do
  test "$(rg -c '^int main\(' "$source")" = 1
  test "$(rg -c '^void Error_Handler\(void\)$' "$source")" = 1
  ! rg -n '#include[[:space:]]+"(main|stm32)\.c"' "$source"
  rg -q '#include[[:space:]]+"main\.h"' "$source"
  rg -q '^void ILI9341_Init\(void\)' "$source"
  rg -q '^void ILI9341_WriteString\(' "$source"
  rg -q 'ILI9341_WriteData\(0xC8\)' "$source"
done

rg -q '^void USART1_IRQHandler\(void\)' "$root/test_guides/code/02_usart_sawtooth_stm32.c"
! rg -q 'if \(USART1->SR & USART_SR_RXNE\)' "$root/test_guides/code/02_usart_sawtooth_stm32.c"

for guide in \
  "$root/test_guides/01_clock_display.md" \
  "$root/test_guides/02_usart_sawtooth.md" \
  "$root/test_guides/03_pwm_rc_filter.md" \
  "$root/test_guides/05_audio_pipeline.md"; do
  rg -qi 'back up.*main\.c' "$guide"
  rg -qi 'copy.*main\.c|replace.*main\.c' "$guide"
  rg -qi 'build|compile' "$guide"
  rg -qi 'flash|upload' "$guide"
done

echo "standalone source checks passed"
