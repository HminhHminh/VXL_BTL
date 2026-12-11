/**
 ******************************************************************************
 * @file    traffic_light.h
 * @brief   Two-road traffic light GPIO driver with intersection safety check.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Road Identifiers ----------------------------------------------------------*/
#define TRAFFIC_ROAD_1  1U
#define TRAFFIC_ROAD_2  2U

/* Signal codes: bit1 = signal A (D3/D5), bit0 = signal B (D4/D6)
 * Verified against ACLAB-HCMUT/3LED-Demultiplexer (74HC138D: A0=TLx_A, A1=TLx_B) */
#define TL_CODE_OFF     0x0U  /* A=0 B=0 -> ~Y0 (NC) : OFF    */
#define TL_CODE_AMBER   0x1U  /* A=0 B=1 -> ~Y2 (D2) : YELLOW */
#define TL_CODE_GREEN   0x2U  /* A=1 B=0 -> ~Y1 (D1) : GREEN  */
#define TL_CODE_RED     0x3U  /* A=1 B=1 -> ~Y3 (D3) : RED    */

/* Traffic Light Colors ------------------------------------------------------*/
typedef enum {
    LIGHT_OFF = 0,
    LIGHT_RED,
    LIGHT_AMBER,
    LIGHT_GREEN
} TrafficColor_t;

/* Public API ----------------------------------------------------------------*/
void           traffic_init(void);                                  /* both roads OFF */
void           traffic_set(uint8_t road, TrafficColor_t color);     /* road 1 or 2; else ignored */
TrafficColor_t traffic_get(uint8_t road);                           /* last color set; OFF for bad road */
uint8_t        traffic_is_safe_pair(TrafficColor_t c1, TrafficColor_t c2);
uint8_t        traffic_set_pair(TrafficColor_t c1, TrafficColor_t c2);

#ifdef __cplusplus
}
#endif

#endif /* INC_TRAFFIC_LIGHT_H_ */
