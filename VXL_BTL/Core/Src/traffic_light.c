/**
 ******************************************************************************
 * @file    traffic_light.c
 * @brief   Two-road traffic light GPIO driver implementation.
 *          CO3009 Microprocessors - Microcontrollers Course Project.
 ******************************************************************************
 */

#include "traffic_light.h"
#include "main.h"

/* Private state -------------------------------------------------------------*/
static TrafficColor_t current[2] = { LIGHT_OFF, LIGHT_OFF };

/* Private helpers -----------------------------------------------------------*/
static uint8_t color_to_code(TrafficColor_t color)
{
    switch (color) {
        case LIGHT_GREEN: return TL_CODE_GREEN;
        case LIGHT_RED:   return TL_CODE_RED;
        case LIGHT_AMBER: return TL_CODE_AMBER;
        case LIGHT_OFF:
        default:          return TL_CODE_OFF;
    }
}

/* Public API ----------------------------------------------------------------*/

void traffic_init(void)
{
    traffic_set(TRAFFIC_ROAD_1, LIGHT_OFF);
    traffic_set(TRAFFIC_ROAD_2, LIGHT_OFF);
}

void traffic_set(uint8_t road, TrafficColor_t color)
{
    uint8_t code = color_to_code(color);
    GPIO_PinState sig_a = ((code & 0x02U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState sig_b = ((code & 0x01U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;

    TrafficColor_t normalized = (color == LIGHT_RED ||
                                 color == LIGHT_AMBER ||
                                 color == LIGHT_GREEN) ? color : LIGHT_OFF;

    if (road == TRAFFIC_ROAD_1) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, sig_a);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, sig_b);
        current[0] = normalized;
    } else if (road == TRAFFIC_ROAD_2) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, sig_a);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, sig_b);
        current[1] = normalized;
    }
}

TrafficColor_t traffic_get(uint8_t road)
{
    if (road == TRAFFIC_ROAD_1) {
        return current[0];
    }
    if (road == TRAFFIC_ROAD_2) {
        return current[1];
    }
    return LIGHT_OFF;
}

uint8_t traffic_is_safe_pair(TrafficColor_t c1, TrafficColor_t c2)
{
    if ((c1 == LIGHT_GREEN) && ((c2 == LIGHT_GREEN) || (c2 == LIGHT_AMBER))) {
        return 0U;
    }
    if ((c2 == LIGHT_GREEN) && ((c1 == LIGHT_GREEN) || (c1 == LIGHT_AMBER))) {
        return 0U;
    }
    return 1U;
}

uint8_t traffic_set_pair(TrafficColor_t c1, TrafficColor_t c2)
{
    if (traffic_is_safe_pair(c1, c2) != 0U) {
        /* Write the road that turns RED first so no unsafe pair is ever
         * visible between the two writes (e.g. RED1+AMBER2 -> GREEN1+RED2). */
        if (c2 == LIGHT_RED) {
            traffic_set(TRAFFIC_ROAD_2, c2);
            traffic_set(TRAFFIC_ROAD_1, c1);
        } else {
            traffic_set(TRAFFIC_ROAD_1, c1);
            traffic_set(TRAFFIC_ROAD_2, c2);
        }
        return 1U;
    }

    traffic_set(TRAFFIC_ROAD_1, LIGHT_RED);
    traffic_set(TRAFFIC_ROAD_2, LIGHT_RED);
    return 0U;
}
