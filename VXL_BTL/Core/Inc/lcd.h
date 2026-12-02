/**
 ******************************************************************************
 * @file    lcd.h
 * @brief   HD44780 16x2 LCD driver over PCF8574 I2C backpack (4-bit mode).
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware-dependent Configuration ------------------------------------------*/
#define LCD_I2C_ADDR        0x21U   /* 7-bit address. TODO: verify on board (Phase 0, I2C scan) */
#define LCD_ROWS            2U
#define LCD_COLS            16U
#define LCD_I2C_TIMEOUT_MS  10U

/* PCF8574 bit mapping: P0=RS P1=RW P2=EN P3=Backlight P4..P7=D4..D7
 * TODO: verify on board (Phase 0) */
#define LCD_BIT_RS          0x01U   /* P0: Register Select (0=command, 1=data) */
#define LCD_BIT_RW          0x02U   /* P1: Read/Write (0=write)                */
#define LCD_BIT_EN          0x04U   /* P2: Enable strobe                       */
#define LCD_BIT_BL          0x08U   /* P3: Backlight control (1=on)            */

/* Public API ----------------------------------------------------------------*/
void    lcd_init(void);                       /* blocking HD44780 init; ONLY place allowed to use HAL_Delay */
void    lcd_clear(void);                      /* fill buffer with spaces, cursor (0,0) */
void    lcd_set_cursor(uint8_t row, uint8_t col);
void    lcd_print_char(char c);
void    lcd_print_str(const char *s);
void    lcd_print_int(int32_t value);         /* decimal, with '-' for negatives */
void    lcd_update(void);                     /* scheduler task: flush ONE dirty row per call */
uint8_t lcd_is_ok(void);                      /* 0 if the last I2C transfer failed */

#ifdef __cplusplus
}
#endif

#endif /* INC_LCD_H_ */
