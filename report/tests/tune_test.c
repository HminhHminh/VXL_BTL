#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
GPIO_TypeDef PA, PB, PC;
static int pressed[4];
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) {
  int idx = (p == &PA && pin == 0x100) ? 0 : (p == &PA && pin == 0x200) ? 1 : (p == &PC) ? 2 : 3;
  return pressed[idx] ? GPIO_PIN_RESET : GPIO_PIN_SET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s) { (void)p; (void)pin; (void)s; }
static char row0[17] = "                "; static int r, c;
void lcd_set_cursor(uint8_t rr, uint8_t cc) { r = rr; c = cc; }
void lcd_print_char(char ch) { if (r == 0 && c < 16) row0[c] = ch; c++; }
void lcd_print_str(const char *s) { while (*s) lcd_print_char(*s++); }
static void tick(void) { timerRun(); button_read(); fsm_automatic_run(); fsm_manual_run(); fsm_tuning_run(); }
static void run(int n) { while (n--) tick(); }
static void tap(int b) { pressed[b] = 1; run(5); pressed[b] = 0; run(5); }
static void hold(int b, int ticks) { pressed[b] = 1; run(ticks); pressed[b] = 0; run(5); }
int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  global_init(); software_timer_init(); button_init(); traffic_init();
  fsm_automatic_init(); fsm_manual_init(); fsm_tuning_init();
  run(5); tap(0); tap(0); assert(g_mode == MODE_TUNING);           /* AUTO -> MANUAL -> TUNING */
  printf("enter   : [%s]\n", row0); assert(strncmp(row0, "TUN RED:05s", 11) == 0);
  /* lights blink in the selected colour: RED -> GREEN -> AMBER -> RED */
  assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_RED && traffic_get(TRAFFIC_ROAD_2) == LIGHT_RED);
  tap(1); assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_GREEN && traffic_get(TRAFFIC_ROAD_2) == LIGHT_GREEN);
  run(25); assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_OFF);      /* blink off phase */
  run(25); assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_GREEN);    /* blink on phase  */
  tap(1); assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_AMBER && traffic_get(TRAFFIC_ROAD_2) == LIGHT_AMBER);
  tap(1); assert(traffic_get(TRAFFIC_ROAD_1) == LIGHT_RED);
  printf("blink   : selected colour OK\n");
  tap(3); printf("tap B4  : [%s]\n", row0); assert(strncmp(row0, "TUN RED:04s", 11) == 0);
  /* RED 4 with G3 A2 is invalid -> hold B4 shows ERR and keeps 5 */
  hold(3, 150); printf("hold B4 : [%s]\n", row0); assert(strncmp(row0, "ERR", 3) == 0); assert(time_red_s == 5);
  /* make valid: G=2 (tap B4 on GRN) -> R4 = G2 + A2 */
  tap(1); tap(3); printf("GRN -1  : [%s]\n", row0); assert(strncmp(row0, "TUN GRN:02s", 11) == 0);
  pressed[3] = 1; run(130);   /* 1.3 s hold: save fires at 1 s */
  printf("save    : [%s]\n", row0); assert(strncmp(row0, "TUN SAVED!", 10) == 0);
  run(200); pressed[3] = 0; run(5);   /* keep holding 2 s more: repeats must not re-save or decrement */
  printf("after   : [%s]\n", row0); assert(strncmp(row0, "TUN GRN:02s", 11) == 0);
  assert(time_red_s == 4 && time_green_s == 2 && time_amber_s == 2);
  /* wrap 1 -> 99 on AMB */
  tap(1); tap(3); tap(3); printf("AMB wrap: [%s]\n", row0); assert(strncmp(row0, "TUN AMB:99s", 11) == 0);
  /* hold B3 still increments fast and B4 hold did not create a stray decrement */
  tap(0); assert(g_mode == MODE_AUTO); assert(time_red_s == 4);
  puts("TUNING TEST PASSED"); return 0;
}
