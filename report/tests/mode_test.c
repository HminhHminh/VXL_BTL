#include <assert.h>
#include <stdio.h>
#include "main.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
GPIO_TypeDef PA, PB, PC;
static int pressed[4];             /* which button is held */
static int pins[0x800];            /* pin -> level */
static int unsafe = 0;
static TrafficColor_t decode(int a, int b) { int c = (a << 1) | b;
  return c == TL_CODE_RED ? LIGHT_RED : c == TL_CODE_GREEN ? LIGHT_GREEN : c == TL_CODE_AMBER ? LIGHT_AMBER : LIGHT_OFF; }
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) {
  int idx = (p == &PA && pin == 0x100) ? 0 : (p == &PA && pin == 0x200) ? 1 : (p == &PC) ? 2 : 3;
  return pressed[idx] ? GPIO_PIN_RESET : GPIO_PIN_SET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s) { (void)p; pins[pin] = s;
  /* evaluate after each road's second (B) pin write */
  if (pin == TL1_B_Pin || pin == TL2_B_Pin) {
    TrafficColor_t c1 = decode(pins[TL1_A_Pin], pins[TL1_B_Pin]), c2 = decode(pins[TL2_A_Pin], pins[TL2_B_Pin]);
    if (!traffic_is_safe_pair(c1, c2)) unsafe++; } }
void lcd_set_cursor(uint8_t r, uint8_t c) { (void)r; (void)c; }
void lcd_print_char(char ch) { (void)ch; }
void lcd_print_str(const char *s) { (void)s; }
static void tick(void) { timerRun(); button_read(); fsm_automatic_run(); fsm_manual_run(); fsm_tuning_run(); }
static void run(int n) { while (n--) tick(); }
static void press(int b) { pressed[b] = 1; run(5); pressed[b] = 0; run(5); }
int main(void) {
  global_init(); software_timer_init(); button_init(); traffic_init();
  fsm_automatic_init(); fsm_manual_init(); fsm_tuning_init();
  /* enter MANUAL at many different points in the AUTO cycle, step through, go TUNING, back to AUTO */
  for (int offset = 0; offset < 1000; offset += 37) {
    run(offset);
    press(0); assert(g_mode == MODE_MANUAL);
    for (int k = 0; k < 4; k++) { press(1); run(250); }
    press(0); assert(g_mode == MODE_TUNING);
    run(100);
    press(0); assert(g_mode == MODE_AUTO);
  }
  printf("unsafe transitions seen: %d\n", unsafe);
  assert(unsafe == 0);
  puts("MODE SWITCH SAFETY TEST PASSED"); return 0;
}
