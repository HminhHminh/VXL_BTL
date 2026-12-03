#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "global.h"
#include "fsm_automatic.h"
GPIO_TypeDef PA, PB, PC;
static GPIO_PinState btn1 = GPIO_PIN_SET;
static int unsafe = 0;
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) { return (p == &PA && pin == 0x100) ? btn1 : GPIO_PIN_SET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s) { (void)p; (void)pin; (void)s; }
/* LCD stub: capture row 0 */
static char row0[17] = "                "; static int r, c;
void lcd_set_cursor(uint8_t rr, uint8_t cc) { r = rr; c = cc; }
void lcd_print_char(char ch) { if (r == 0 && c < 16) row0[c] = ch; c++; }
void lcd_print_str(const char *s) { while (*s) lcd_print_char(*s++); }
static void tick(void) {
  timerRun(); button_read(); fsm_automatic_run();
  if (!traffic_is_safe_pair(traffic_get(1), traffic_get(2))) unsafe++;
}
int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  global_init(); software_timer_init(); button_init(); traffic_init(); fsm_automatic_init();
  AutoState_t last = AUTO_INIT; int t;
  /* run 25 s; print every state change with time */
  for (t = 0; t < 2500; t++) {
    tick();
    if (fsm_automatic_get_state() != last) { last = fsm_automatic_get_state(); printf("t=%5d ms state=%d LCD[%s]\n", t * 10, last, row0); }
    if (t == 150) printf("t= 1500 ms            LCD[%s]\n", row0);
  }
  assert(unsafe == 0);
  /* press BTN_1 -> MANUAL, lights unchanged and safe, FSM frozen */

  btn1 = GPIO_PIN_RESET; for (int i = 0; i < 5; i++) tick(); btn1 = GPIO_PIN_SET; for (int i = 0; i < 5; i++) tick();
  assert(g_mode == MODE_MANUAL);
  AutoState_t before = fsm_automatic_get_state();
  for (int i = 0; i < 1000; i++) tick();
  printf("mode=%d state=%d before=%d\n", g_mode, fsm_automatic_get_state(), before);
  assert(fsm_automatic_get_state() == before);
  /* back to AUTO -> must restart at RED1_GREEN2 */
  g_mode = MODE_AUTO; tick();
  assert(fsm_automatic_get_state() == AUTO_RED1_GREEN2);
  assert(traffic_get(1) == LIGHT_RED && traffic_get(2) == LIGHT_GREEN);
  printf("re-entry LCD[%s]\n", row0);
  assert(unsafe == 0);
  puts("FSM HOST TESTS PASSED"); return 0;
}
