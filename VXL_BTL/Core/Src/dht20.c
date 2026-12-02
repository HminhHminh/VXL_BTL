/**
 ******************************************************************************
 * @file    dht20.c
 * @brief   Non-blocking, scheduler-driven DHT20 I2C sensor driver.
 *
 * Design Notes:
 * - Non-blocking driver; splits measurement into two scheduler-driven steps:
 *   1. `dht20_task()` transmits the 3-byte trigger command `{0xAC, 0x33, 0x00}`
 *      and schedules a one-shot `dht20_read_result()` after `DHT20_MEASURE_MS`.
 *   2. `dht20_read_result()` reads 7 bytes, checks busy bit and CRC-8 (poly
 *      0x31, init 0xFF, no reflection, no xor-out), and converts raw 20-bit
 *      values to tenths using 64-bit integer arithmetic.
 ******************************************************************************
 */

#include "dht20.h"
#include "main.h"
#include "scheduler.h"

/* External peripheral handle defined in main.c ------------------------------*/
extern I2C_HandleTypeDef hi2c1;

/* Private constants ---------------------------------------------------------*/
#define DHT20_HAL_ADDR          ((uint16_t)(DHT20_I2C_ADDR << 1U))
#define DHT20_STATUS_BUSY_MASK  0x80U
#define DHT20_STATUS_CAL_MASK   0x18U
#define DHT20_FRAME_LEN         7U
#define DHT20_CRC_POLY          0x31U
#define DHT20_CRC_INIT          0xFFU

/* Private state -------------------------------------------------------------*/
static int16_t temperature_x10 = 0;
static int16_t humidity_x10    = 0;
static uint8_t data_valid      = 0U;
static uint8_t meas_pending    = 0U;

/* Private helpers -----------------------------------------------------------*/

/* CRC-8 over data[0..len-1]: poly 0x31, init 0xFF, no reflection, no xor-out */
static uint8_t dht20_crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = DHT20_CRC_INIT;

    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ DHT20_CRC_POLY);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }

    return crc;
}

/* One-shot scheduler callback executed DHT20_MEASURE_MS after trigger */
static void dht20_read_result(void)
{
    uint8_t buf[DHT20_FRAME_LEN];

    meas_pending = 0U;

    HAL_StatusTypeDef status = HAL_I2C_Master_Receive(&hi2c1,
                                                      DHT20_HAL_ADDR,
                                                      buf,
                                                      (uint16_t)sizeof(buf),
                                                      DHT20_I2C_TIMEOUT_MS);
    if (status != HAL_OK) {
        data_valid = 0U;
        return;
    }

    /* Check sensor is no longer busy (bit 7 == 0) */
    if ((buf[0] & DHT20_STATUS_BUSY_MASK) != 0U) {
        data_valid = 0U;
        return;
    }

    /* Verify CRC-8 over buf[0..5] against buf[6] */
    if (dht20_crc8(buf, 6U) != buf[6]) {
        data_valid = 0U;
        return;
    }

    uint32_t raw_h = ((uint32_t)buf[1] << 12U)
                   | ((uint32_t)buf[2] << 4U)
                   | ((uint32_t)buf[3] >> 4U);
    uint32_t raw_t = (((uint32_t)buf[3] & 0x0FU) << 16U)
                   | ((uint32_t)buf[4] << 8U)
                   | (uint32_t)buf[5];

    uint64_t hum_calc  = ((uint64_t)raw_h * 1000ULL) / 1048576ULL;
    int64_t  temp_calc = (int64_t)(((uint64_t)raw_t * 2000ULL) / 1048576ULL) - 500LL;

    humidity_x10    = (int16_t)hum_calc;
    temperature_x10 = (int16_t)temp_calc;
    data_valid      = 1U;
}

/* Public API ----------------------------------------------------------------*/

/* Reset calibration register per Aosong DHT20 datasheet Section 7.4 */
static void dht20_reset_reg(uint8_t reg)
{
    uint8_t cmd[3] = { reg, 0x00U, 0x00U };
    (void)HAL_I2C_Master_Transmit(&hi2c1,
                                  DHT20_HAL_ADDR,
                                  cmd,
                                  (uint16_t)sizeof(cmd),
                                  DHT20_I2C_TIMEOUT_MS);
}

void dht20_init(void)
{
    uint8_t status = 0U;

    temperature_x10 = 0;
    humidity_x10    = 0;
    data_valid      = 0U;
    meas_pending    = 0U;

    /* Read status byte (0x71 = (0x38 << 1) | 1); re-init registers if uncalibrated */
    if (HAL_I2C_Master_Receive(&hi2c1,
                               DHT20_HAL_ADDR,
                               &status,
                               1U,
                               DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
        if ((status & DHT20_STATUS_CAL_MASK) != DHT20_STATUS_CAL_MASK) {
            dht20_reset_reg(0x1BU);
            dht20_reset_reg(0x1CU);
            dht20_reset_reg(0x1EU);
        }
    }
}

void dht20_task(void)
{
    if (meas_pending != 0U) {
        return;
    }

    uint8_t cmd[3] = { 0xACU, 0x33U, 0x00U };
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1,
                                                       DHT20_HAL_ADDR,
                                                       cmd,
                                                       (uint16_t)sizeof(cmd),
                                                       DHT20_I2C_TIMEOUT_MS);
    if (status == HAL_OK) {
        uint32_t tid = SCH_Add_Task(dht20_read_result,
                                    DHT20_MEASURE_MS / SCH_TICK_MS,
                                    0U);
        if (tid != SCH_NO_TASK_ID) {
            meas_pending = 1U;
        } else {
            data_valid = 0U;
        }
    } else {
        data_valid = 0U;
    }
}

int16_t dht20_get_temperature_x10(void)
{
    return temperature_x10;
}

int16_t dht20_get_humidity_x10(void)
{
    return humidity_x10;
}

uint8_t dht20_is_valid(void)
{
    return data_valid;
}
