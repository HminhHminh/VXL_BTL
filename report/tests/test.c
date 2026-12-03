#include <assert.h>
#include <stdio.h>
#include "main.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
GPIO_TypeDef PA, PB, PC;
static GPIO_PinState btn_level = GPIO_PIN_SET;   /* released (active-low) */
static int writes = 0, unsafe_seen = 0;
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) { return (p == &PA && pin == 0x100) ? btn_level : GPIO_PIN_SET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s) { (void)p; (void)pin; (void)s; writes++; }
static void ticks(int n) { while (n--) { timerRun(); button_read(); } }
int main(void) {
  /* software timer: 1000 ms -> expires after exactly 100 ticks, flag sticky */
  software_timer_init(); setTimer(TIMER_TEST, 1000);
  for (int i = 0; i < 99; i++) timerRun();
  assert(!isTimerExpired(TIMER_TEST)); timerRun(); assert(isTimerExpired(TIMER_TEST));
  timerRun(); assert(isTimerExpired(TIMER_TEST));
  setTimer(TIMER_TEST, 15); assert(!isTimerExpired(TIMER_TEST)); timerRun(); timerRun(); assert(isTimerExpired(TIMER_TEST));
  /* button: bounce must give one press; long press after 1 s, repeat every 200 ms */
  button_init(); assert(!isButtonPressed(0));
  for (int i = 0; i < 6; i++) { btn_level = (i & 1) ? GPIO_PIN_SET : GPIO_PIN_RESET; button_read(); }
  btn_level = GPIO_PIN_RESET; ticks(3);
  assert(isButtonPressed(0)); assert(!isButtonPressed(0)); assert(isButtonHeld(0));
  ticks(97); assert(!isButtonLongPressed(0)); ticks(5); assert(isButtonLongPressed(0));
  ticks(17); assert(!isButtonLongPressed(0)); ticks(1); assert(isButtonLongPressed(0));
  btn_level = GPIO_PIN_SET; ticks(5); assert(!isButtonHeld(0)); assert(!isButtonPressed(0));
  /* traffic safety */
  assert(!traffic_is_safe_pair(LIGHT_GREEN, LIGHT_GREEN));
  assert(!traffic_is_safe_pair(LIGHT_AMBER, LIGHT_GREEN));
  assert(traffic_is_safe_pair(LIGHT_AMBER, LIGHT_AMBER));
  assert(traffic_set_pair(LIGHT_RED, LIGHT_GREEN) == 1);
  assert(traffic_set_pair(LIGHT_GREEN, LIGHT_GREEN) == 0);
  assert(traffic_get(1) == LIGHT_RED && traffic_get(2) == LIGHT_RED);
  (void)unsafe_seen; (void)writes;
  puts("HOST TESTS PASSED"); return 0;
}
