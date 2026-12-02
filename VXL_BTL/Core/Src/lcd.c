/**
 ******************************************************************************
 * @file    lcd.c
 * @brief   16x2 I2C LCD driver supporting PCF8574 4-bit HD44780 backpacks and
 *          Grove AiP31068L/JHD1313 native I2C LCD modules.
 *
 * Design Notes:
 * - Auto-probes standard 7-bit LCD I2C addresses at `lcd_init()` (skipping
 *   DHT20 at 0x38) so the firmware adapts seamlessly across kit revisions
 *   (PCF8574 at 0x21/0x27/0x3F/0x20..0x26 or Grove AiP31068L at 0x3E).
 * - Maintains a 2x16 character frame buffer with per-half-row dirty bits
 *   (bit 0 = cols 0..7, bit 1 = cols 8..15).
 * - `lcd_update()` flushes at most ONE 8-character half-row per call (36 bytes
 *   in PCF8574 mode = ~3.3 ms at 100 kHz; 11 bytes in AiP31068L mode = ~1.0 ms),
 *   keeping every scheduler dispatch well inside the 10 ms tick budget.
 * - `HAL_Delay()` is used strictly inside `lcd_init()` before the scheduler
 *   timer starts; runtime operations are strictly non-delaying.
 ******************************************************************************
 */

#include "lcd.h"
#include "main.h"
#include <stddef.h>

/* External peripheral handle defined in main.c ------------------------------*/
extern I2C_HandleTypeDef hi2c1;

/* Private constants & types -------------------------------------------------*/
#define LCD_PCF_HALF_PACKET_BYTES  ((1U + LCD_HALF_COLS) * 4U)  /* 36 bytes */
#define LCD_AIP_CTRL_CMD           0x80U
#define LCD_AIP_CTRL_DATA          0x40U
#define LCD_DIRTY_LEFT             0x01U
#define LCD_DIRTY_RIGHT            0x02U

typedef enum {
    LCD_PROTO_PCF8574 = 0,
    LCD_PROTO_AIP31068
} LcdProto_t;

/* Private state -------------------------------------------------------------*/
static char       buf[LCD_ROWS][LCD_COLS];
static uint8_t    dirty[LCD_ROWS];
static uint8_t    cur_row    = 0U;
static uint8_t    cur_col    = 0U;
static uint8_t    lcd_ok     = 0U;
static uint8_t    lcd_addr   = LCD_I2C_ADDR;
static LcdProto_t lcd_proto  = LCD_PROTO_PCF8574;

/* Private helpers -----------------------------------------------------------*/

static uint16_t lcd_hal_addr(void)
{
    return (uint16_t)((uint16_t)lcd_addr << 1U);
}

/* Probe common 7-bit LCD addresses (excluding DHT20 at 0x38) */
static uint8_t lcd_probe_bus(void)
{
    static const uint8_t candidates[] = {
        LCD_I2C_ADDR,       /* 0x21 (OhStem / PCF8574 A0=1)          */
        0x27U,              /* 0x27 (Standard PCF8574 A0=A1=A2=1)    */
        0x3FU,              /* 0x3F (Standard PCF8574A A0=A1=A2=1)   */
        LCD_Grove_I2C_ADDR, /* 0x3E (Seeed/Grove JHD1313 / AiP31068) */
        0x20U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U
    };

    for (uint8_t i = 0U; i < (uint8_t)(sizeof(candidates) / sizeof(candidates[0])); i++) {
        uint8_t addr = candidates[i];
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)((uint16_t)addr << 1U), 2U, 5U) == HAL_OK) {
            lcd_addr  = addr;
            lcd_proto = (addr == LCD_Grove_I2C_ADDR) ? LCD_PROTO_AIP31068 : LCD_PROTO_PCF8574;
            return 1U;
        }
    }

    lcd_addr  = LCD_I2C_ADDR;
    lcd_proto = LCD_PROTO_PCF8574;
    return 0U;
}

/* Encode one LCD byte (command when rs==0, data when rs!=0) into 4 PCF8574 bytes */
static void lcd_encode_pcf_byte(uint8_t *out, uint8_t value, uint8_t rs)
{
    uint8_t ctrl = LCD_BIT_BL | ((rs != 0U) ? LCD_BIT_RS : 0U);
    uint8_t hi   = (uint8_t)((value & 0xF0U) | ctrl);
    uint8_t lo   = (uint8_t)(((value << 4U) & 0xF0U) | ctrl);

    out[0] = (uint8_t)(hi | LCD_BIT_EN);
    out[1] = hi;
    out[2] = (uint8_t)(lo | LCD_BIT_EN);
    out[3] = lo;
}

/* Transmit a single 4-bit nibble (used during PCF8574 HD44780 initialization) */
static HAL_StatusTypeDef lcd_send_init_nibble(uint8_t nibble)
{
    uint8_t base   = (uint8_t)(((nibble & 0x0FU) << 4U) | LCD_BIT_BL);
    uint8_t pkt[2] = { (uint8_t)(base | LCD_BIT_EN), base };

    return HAL_I2C_Master_Transmit(&hi2c1,
                                   lcd_hal_addr(),
                                   pkt,
                                   (uint16_t)sizeof(pkt),
                                   LCD_I2C_TIMEOUT_MS);
}

/* Transmit a single 8-bit command according to detected LCD controller */
static HAL_StatusTypeDef lcd_send_cmd(uint8_t cmd)
{
    if (lcd_proto == LCD_PROTO_AIP31068) {
        uint8_t pkt[2] = { LCD_AIP_CTRL_CMD, cmd };
        return HAL_I2C_Master_Transmit(&hi2c1,
                                       lcd_hal_addr(),
                                       pkt,
                                       (uint16_t)sizeof(pkt),
                                       LCD_I2C_TIMEOUT_MS);
    } else {
        uint8_t pkt[4];
        lcd_encode_pcf_byte(pkt, cmd, 0U);
        return HAL_I2C_Master_Transmit(&hi2c1,
                                       lcd_hal_addr(),
                                       pkt,
                                       (uint16_t)sizeof(pkt),
                                       LCD_I2C_TIMEOUT_MS);
    }
}

/* Public API ----------------------------------------------------------------*/

void lcd_init(void)
{
    uint8_t all_ok = 1U;

    /* Power-on stabilization wait (datasheet >= 40 ms) */
    HAL_Delay(50U);

    if (lcd_probe_bus() == 0U) {
        all_ok = 0U;
    } else if (lcd_proto == LCD_PROTO_AIP31068) {
        /* Grove AiP31068L / JHD1313 native I2C initialization */
        if (lcd_send_cmd(0x28U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(5U);
        if (lcd_send_cmd(0x28U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(1U);
        if (lcd_send_cmd(0x0CU) != HAL_OK) { all_ok = 0U; }
        if (lcd_send_cmd(0x01U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(2U);
        if (lcd_send_cmd(0x06U) != HAL_OK) { all_ok = 0U; }
    } else {
        /* HD44780 4-bit initialization sequence over PCF8574: 0x3 x3, then 0x2 */
        if (lcd_send_init_nibble(0x03U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(5U);
        if (lcd_send_init_nibble(0x03U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(1U);
        if (lcd_send_init_nibble(0x03U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(1U);
        if (lcd_send_init_nibble(0x02U) != HAL_OK) { all_ok = 0U; }

        /* Function set: 4-bit, 2 lines, 5x8 font */
        if (lcd_send_cmd(0x28U) != HAL_OK) { all_ok = 0U; }
        /* Display ON, cursor OFF, blink OFF */
        if (lcd_send_cmd(0x0CU) != HAL_OK) { all_ok = 0U; }
        /* Entry mode: increment cursor, no display shift */
        if (lcd_send_cmd(0x06U) != HAL_OK) { all_ok = 0U; }
        /* Clear display (requires >= 1.52 ms) */
        if (lcd_send_cmd(0x01U) != HAL_OK) { all_ok = 0U; }
        HAL_Delay(2U);
    }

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
                dirty[r] |= (c < LCD_HALF_COLS) ? LCD_DIRTY_LEFT : LCD_DIRTY_RIGHT;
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
        dirty[cur_row]       |= (cur_col < LCD_HALF_COLS) ? LCD_DIRTY_LEFT : LCD_DIRTY_RIGHT;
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

    /* Fast non-blocking guard if LCD was unplugged or absent at boot */
    if (lcd_ok == 0U) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, lcd_hal_addr(), 1U, 2U) != HAL_OK) {
            return;
        }
    }

    uint8_t half_mask = ((dirty[row] & LCD_DIRTY_LEFT) != 0U) ? LCD_DIRTY_LEFT : LCD_DIRTY_RIGHT;
    uint8_t col_base  = (half_mask == LCD_DIRTY_LEFT) ? 0U : LCD_HALF_COLS;
    uint8_t ddram_cmd = (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U) | col_base);
    HAL_StatusTypeDef status;

    if (lcd_proto == LCD_PROTO_AIP31068) {
        uint8_t cmd_pkt[2] = { LCD_AIP_CTRL_CMD, ddram_cmd };
        status = HAL_I2C_Master_Transmit(&hi2c1,
                                         lcd_hal_addr(),
                                         cmd_pkt,
                                         (uint16_t)sizeof(cmd_pkt),
                                         LCD_I2C_TIMEOUT_MS);
        if (status == HAL_OK) {
            uint8_t data_pkt[1U + LCD_HALF_COLS];
            data_pkt[0] = LCD_AIP_CTRL_DATA;
            for (uint8_t i = 0U; i < LCD_HALF_COLS; i++) {
                data_pkt[1U + i] = (uint8_t)buf[row][col_base + i];
            }
            status = HAL_I2C_Master_Transmit(&hi2c1,
                                             lcd_hal_addr(),
                                             data_pkt,
                                             (uint16_t)sizeof(data_pkt),
                                             LCD_I2C_TIMEOUT_MS);
        }
    } else {
        uint8_t tx[LCD_PCF_HALF_PACKET_BYTES];
        lcd_encode_pcf_byte(&tx[0], ddram_cmd, 0U);
        for (uint8_t i = 0U; i < LCD_HALF_COLS; i++) {
            lcd_encode_pcf_byte(&tx[(1U + i) * 4U], (uint8_t)buf[row][col_base + i], 1U);
        }
        status = HAL_I2C_Master_Transmit(&hi2c1,
                                         lcd_hal_addr(),
                                         tx,
                                         (uint16_t)sizeof(tx),
                                         LCD_I2C_TIMEOUT_MS);
    }

    if (status == HAL_OK) {
        dirty[row] = (uint8_t)(dirty[row] & (uint8_t)(~half_mask));
        lcd_ok     = 1U;
    } else {
        lcd_ok     = 0U;
    }
}

uint8_t lcd_is_ok(void)
{
    return lcd_ok;
}

uint8_t lcd_get_addr(void)
{
    return lcd_addr;
}
