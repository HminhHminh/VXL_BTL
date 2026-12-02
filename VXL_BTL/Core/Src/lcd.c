/**
 ******************************************************************************
 * @file    lcd.c
 * @brief   HD44780 16x2 LCD driver over PCF8574 I2C backpack (4-bit mode).
 *
 * Design Notes:
 * - Maintains a 2x16 character frame buffer and per-row dirty flags so print
 *   functions never touch I2C.
 * - `lcd_update()` flushes at most one dirty row per call in a single 68-byte
 *   `HAL_I2C_Master_Transmit()` call (1 DDRAM address command + 16 chars,
 *   4 PCF8574 bytes per LCD byte).
 * - Blocking delays are used strictly inside `lcd_init()` before the scheduler
 *   starts; all runtime operations are non-blocking with a 10 ms I2C timeout.
 ******************************************************************************
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

/* External peripheral handle defined in main.c ------------------------------*/
extern I2C_HandleTypeDef hi2c1;

/* Private constants ---------------------------------------------------------*/
#define LCD_HAL_ADDR            ((uint16_t)(LCD_I2C_ADDR << 1U))
#define LCD_ROW_PACKET_BYTES    ((1U + LCD_COLS) * 4U)

/* Private state -------------------------------------------------------------*/
static char    buf[LCD_ROWS][LCD_COLS];
static uint8_t dirty[LCD_ROWS];
static uint8_t cur_row = 0U;
static uint8_t cur_col = 0U;
static uint8_t lcd_ok  = 0U;

/* Private helpers -----------------------------------------------------------*/

/* Encode one LCD byte (command when rs==0, data when rs!=0) into 4 PCF8574 bytes */
static void lcd_encode_byte(uint8_t *out, uint8_t value, uint8_t rs)
{
    uint8_t ctrl = LCD_BIT_BL | ((rs != 0U) ? LCD_BIT_RS : 0U);
    uint8_t hi   = (uint8_t)((value & 0xF0U) | ctrl);
    uint8_t lo   = (uint8_t)(((value << 4U) & 0xF0U) | ctrl);

    out[0] = (uint8_t)(hi | LCD_BIT_EN);
    out[1] = hi;
    out[2] = (uint8_t)(lo | LCD_BIT_EN);
    out[3] = lo;
}

/* Transmit a single 4-bit nibble (used during HD44780 4-bit initialization) */
static HAL_StatusTypeDef lcd_send_init_nibble(uint8_t nibble)
{
    uint8_t base   = (uint8_t)(((nibble & 0x0FU) << 4U) | LCD_BIT_BL);
    uint8_t pkt[2] = { (uint8_t)(base | LCD_BIT_EN), base };

    return HAL_I2C_Master_Transmit(&hi2c1,
                                   LCD_HAL_ADDR,
                                   pkt,
                                   (uint16_t)sizeof(pkt),
                                   LCD_I2C_TIMEOUT_MS);
}

/* Transmit a single 8-bit command in 4-bit mode */
static HAL_StatusTypeDef lcd_send_cmd(uint8_t cmd)
{
    uint8_t pkt[4];

    lcd_encode_byte(pkt, cmd, 0U);
    return HAL_I2C_Master_Transmit(&hi2c1,
                                   LCD_HAL_ADDR,
                                   pkt,
                                   (uint16_t)sizeof(pkt),
                                   LCD_I2C_TIMEOUT_MS);
}

/* Public API ----------------------------------------------------------------*/

void lcd_init(void)
{
    uint8_t all_ok = 1U;

    /* Power-on stabilization wait (datasheet >= 40 ms) */
    HAL_Delay(50U);

    /* HD44780 4-bit initialization sequence: 0x3 x3, then 0x2 */
    if (lcd_send_init_nibble(0x03U) != HAL_OK) {
        all_ok = 0U;
    }
    HAL_Delay(5U);

    if (lcd_send_init_nibble(0x03U) != HAL_OK) {
        all_ok = 0U;
    }
    HAL_Delay(1U);

    if (lcd_send_init_nibble(0x03U) != HAL_OK) {
        all_ok = 0U;
    }
    HAL_Delay(1U);

    if (lcd_send_init_nibble(0x02U) != HAL_OK) {
        all_ok = 0U;
    }

    /* Function set: 4-bit, 2 lines, 5x8 font */
    if (lcd_send_cmd(0x28U) != HAL_OK) {
        all_ok = 0U;
    }

    /* Display ON, cursor OFF, blink OFF */
    if (lcd_send_cmd(0x0CU) != HAL_OK) {
        all_ok = 0U;
    }

    /* Entry mode: increment cursor, no display shift */
    if (lcd_send_cmd(0x06U) != HAL_OK) {
        all_ok = 0U;
    }

    /* Clear display (requires >= 1.52 ms) */
    if (lcd_send_cmd(0x01U) != HAL_OK) {
        all_ok = 0U;
    }
    HAL_Delay(2U);

    lcd_ok = all_ok;

    /* Reset frame buffer to spaces, all rows clean */
    for (uint8_t r = 0U; r < LCD_ROWS; r++) {
        for (uint8_t c = 0U; c < LCD_COLS; c++) {
            buf[r][c] = ' ';
        }
        dirty[r] = 0U;
    }
    cur_row = 0U;
    cur_col = 0U;
}

void lcd_clear(void)
{
    for (uint8_t r = 0U; r < LCD_ROWS; r++) {
        for (uint8_t c = 0U; c < LCD_COLS; c++) {
            if (buf[r][c] != ' ') {
                buf[r][c] = ' ';
                dirty[r]  = 1U;
            }
        }
    }
    cur_row = 0U;
    cur_col = 0U;
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    cur_row = row;
    cur_col = col;
}

void lcd_print_char(char c)
{
    if (cur_row >= LCD_ROWS || cur_col >= LCD_COLS) {
        return;
    }

    if (buf[cur_row][cur_col] != c) {
        buf[cur_row][cur_col] = c;
        dirty[cur_row]        = 1U;
    }
    cur_col++;
}

void lcd_print_str(const char *s)
{
    if (s == NULL) {
        return;
    }

    while (*s != '\0') {
        lcd_print_char(*s);
        s++;
    }
}

void lcd_print_int(int32_t value)
{
    char     digits[12];
    uint8_t  len = 0U;
    uint32_t mag;

    if (value < 0) {
        lcd_print_char('-');
        mag = (uint32_t)(-(value + 1)) + 1U;
    } else {
        mag = (uint32_t)value;
    }

    do {
        digits[len] = (char)('0' + (mag % 10U));
        len++;
        mag /= 10U;
    } while (mag > 0U);

    while (len > 0U) {
        len--;
        lcd_print_char(digits[len]);
    }
}

void lcd_update(void)
{
    uint8_t row;

    for (row = 0U; row < LCD_ROWS; row++) {
        if (dirty[row] != 0U) {
            break;
        }
    }

    if (row >= LCD_ROWS) {
        return;
    }

    uint8_t tx[LCD_ROW_PACKET_BYTES];
    uint8_t ddram_cmd = (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U));

    lcd_encode_byte(&tx[0], ddram_cmd, 0U);
    for (uint8_t col = 0U; col < LCD_COLS; col++) {
        lcd_encode_byte(&tx[(1U + col) * 4U], (uint8_t)buf[row][col], 1U);
    }

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1,
                                                       LCD_HAL_ADDR,
                                                       tx,
                                                       (uint16_t)sizeof(tx),
                                                       LCD_I2C_TIMEOUT_MS);
    if (status == HAL_OK) {
        dirty[row] = 0U;
        lcd_ok     = 1U;
    } else {
        lcd_ok     = 0U;
    }
}

uint8_t lcd_is_ok(void)
{
    return lcd_ok;
}
