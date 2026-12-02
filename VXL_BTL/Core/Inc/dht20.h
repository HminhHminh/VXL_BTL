/**
 ******************************************************************************
 * @file    dht20.h
 * @brief   Non-blocking, scheduler-driven DHT20 I2C temperature & humidity
 *          sensor driver.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware-dependent Configuration ------------------------------------------*/
#define DHT20_I2C_ADDR          0x38U   /* 7-bit address. TODO: verify on board (Phase 0, I2C scan) */
#define DHT20_MEASURE_MS        100U    /* wait between trigger and read (datasheet >= 80 ms) */
#define DHT20_I2C_TIMEOUT_MS    10U

/* Public API ----------------------------------------------------------------*/
void    dht20_init(void);                 /* read status byte once (0x71); no delay */
void    dht20_task(void);                 /* scheduler task (e.g. every 2 s): trigger + schedule read */
int16_t dht20_get_temperature_x10(void);  /* e.g. 253 = 25.3 C */
int16_t dht20_get_humidity_x10(void);     /* e.g. 601 = 60.1 % */
uint8_t dht20_is_valid(void);             /* 1 after at least one good reading; 0 after an error */

#ifdef __cplusplus
}
#endif

#endif /* INC_DHT20_H_ */
