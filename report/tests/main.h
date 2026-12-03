#ifndef MOCK_MAIN_H
#define MOCK_MAIN_H
#include <stdint.h>
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef struct { int id; } GPIO_TypeDef;
extern GPIO_TypeDef PA, PB, PC;
#define BTN_1_GPIO_Port (&PA)
#define BTN_1_Pin 0x100
#define BTN_2_GPIO_Port (&PA)
#define BTN_2_Pin 0x200
#define BTN_3_GPIO_Port (&PC)
#define BTN_3_Pin 0x80
#define BTN_4_GPIO_Port (&PB)
#define BTN_4_Pin 0x40
#define TL1_A_GPIO_Port (&PB)
#define TL1_A_Pin 0x8
#define TL1_B_GPIO_Port (&PB)
#define TL1_B_Pin 0x20
#define TL2_A_GPIO_Port (&PB)
#define TL2_A_Pin 0x10
#define TL2_B_GPIO_Port (&PB)
#define TL2_B_Pin 0x400
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s);
#endif
