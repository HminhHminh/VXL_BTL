/**
 ******************************************************************************
 * @file    lcd.h
 * @brief   16x2 I2C LCD driver supporting both PCF8574 4-bit HD44780 backpacks
 *          (0x20..0x27, 0x3F) and Grove AiP31068L/JHD1313 native I2C LCDs (0x3E),
 *          with automatic I2C address discovery at startup.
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
#define LCD_I2C_ADDR        0x21U   /* Default 7-bit address (auto-probed at init) */
#define LCD_Grove_I2C_ADDR  0x3EU   /* Grove 16x2 LCD (AiP31068L / JHD1313) 7-bit addr */
#define LCD_ROWS            2U
#define LCD_COLS            16U
#define LCD_HALF_COLS       8U
#define LCD_I2C_TIMEOUT_MS  15U

/* PCF8574 bit mapping: P0=RS P1=RW P2=EN P3=Backlight P4..P7=D4..D7 ---------*/
#define LCD_BIT_RS          0x01U   /* P0: Register Select (0=command, 1=data) */
#define LCD_BIT_RW          0x02U   /* P1: Read/Write (0=write)                */
#define LCD_BIT_EN          0x04U   /* P2: Enable strobe                       */
#define LCD_BIT_BL          0x08U   /* P3: Backlight control (1=on)            */

/* Public API ----------------------------------------------------------------*/
void    lcd_init(void);                       /* pre-scheduler init & I2C auto-probe */
void    lcd_clear(void);                      /* fill buffer with spaces, cursor (0,0) */
void    lcd_set_cursor(uint8_t row, uint8_t col);
void    lcd_print_char(char c);
void    lcd_print_str(const char *s);
void    lcd_print_int(int32_t value);         /* decimal, with '-' for negatives */
void    lcd_update(void);                     /* scheduler task: flush ONE dirty 8-char half-row (~3.3 ms max) */
uint8_t lcd_is_ok(void);                      /* 1 if LCD responded on I2C, 0 otherwise */
uint8_t lcd_get_addr(void);                   /* detected 7-bit I2C address */

#ifdef __cplusplus
}
#endif

#endif /* INC_LCD_H_ */
