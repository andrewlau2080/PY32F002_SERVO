/* Exercise the actual GPIO PWM ISR with a simulated timer tick. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "board.h"
#include "hbridge.h"
GPIO_TypeDef gpioa, gpiob;
TIM_TypeDef tim1;
RCC_TypeDef rcc;
uint32_t SystemCoreClock = 24000000U;
static uint32_t tick_ms;
uint32_t HAL_GetTick(void) { return tick_ms; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t mask, GPIO_PinState state)
{
  if (state == GPIO_PIN_SET) p->ODR |= mask;
  else p->ODR &= ~(uint32_t)mask;
}
void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *cfg) { (void)p; (void)cfg; }
static void measure(uint16_t frequency, int16_t duty, unsigned ticks, unsigned expected_on)
{
  unsigned on = 0;
  HBridge_Init(); HBridge_SetFrequency(frequency); HBridge_SetSignedDuty(duty);
  for (unsigned i = 0; i < ticks; i++) {
    HBridge_TickISR();
    unsigned a1 = !!(gpioa.ODR & BOARD_HB_IN1_PIN);
    unsigned a2 = !!(gpioa.ODR & BOARD_HB_IN2_PIN);
    unsigned a6 = !!(gpioa.ODR & BOARD_HB_IN3_PIN);
    unsigned b0 = !!(gpiob.ODR & BOARD_HB_IN4_PIN);
    assert(a1 == a2 && a6 == b0 && !(a1 && a6));
    if (duty > 0) { assert(!a1); on += a6; }
    else { assert(!a6); on += a1; }
  }
  printf("requested %u Hz duty %d: %u/%u on ticks\n", frequency, duty, on, ticks);
  assert(on == expected_on);
}
int main(void)
{
  measure(1000, 20, 50, 1);
  measure(1000, 260, 50, 13);
  measure(16000, 20, 4, 1);
  measure(16000, -20, 4, 1);
  HBridge_Init(); HBridge_SetFrequency(1000); HBridge_SetSignedDuty(260);
  HBridge_SetFrequency(16000);
  unsigned on = 0;
  for (unsigned i = 0; i < 4; i++) { HBridge_TickISR(); on += !!(gpioa.ODR & BOARD_HB_IN3_PIN); }
  assert(on == 1); /* changing frequency recalculates on-time */
  HBridge_SetFrequency(1000); HBridge_SetSignedDuty(-260);
  HBridge_SetHardCoastDeadline(10); tick_ms = 10; HBridge_TickISR();
  assert(HBridge_GetDuty() == 0 && HBridge_GetState() == HBRIDGE_COAST);
  assert(!(gpioa.ODR & (BOARD_HB_IN1_PIN | BOARD_HB_IN2_PIN | BOARD_HB_IN3_PIN)) &&
         !(gpiob.ODR & BOARD_HB_IN4_PIN));
  puts("frequency update and hard-coast checks passed");
  tick_ms = 0;
  const uint16_t rates[] = {100, 1000, 16000, 20000};
  for (unsigned f = 0; f < sizeof(rates) / sizeof(rates[0]); f++) {
    uint32_t period = 1000000U / rates[f];
    for (int duty = -1000; duty <= 1000; duty++) {
      uint32_t phase = 0;
      unsigned magnitude = duty < 0 ? (unsigned)-duty : (unsigned)duty;
      uint32_t on_time = magnitude * period / 1000U;
      HBridge_Init(); HBridge_SetFrequency(rates[f]); HBridge_SetSignedDuty((int16_t)duty);
      unsigned cycle_ticks = (period + 19U) / 20U;
      for (unsigned i = 0; i < cycle_ticks; i++) {
        phase += 20U; if (phase >= period) phase = 0U;
        HBridge_TickISR();
        unsigned forward = !!(gpioa.ODR & BOARD_HB_IN3_PIN);
        unsigned reverse = !!(gpioa.ODR & BOARD_HB_IN1_PIN);
        unsigned expected = (duty != 0 && phase < on_time);
        assert(forward == (expected && duty > 0));
        assert(reverse == (expected && duty < 0));
      }
    }
  }
  puts("all signed duties and four frequencies match original tick equation");
  return 0;
}
