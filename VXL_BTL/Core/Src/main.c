/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"
#include "dht20.h"
#include "global.h"
#include "fsm_automatic.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SCH_SELF_TEST 0
#define MODULE_DEMO   0

#if SCH_SELF_TEST
typedef struct {
  uint32_t pa5_runs;
  uint32_t pc9_runs;
  uint32_t temp_periodic_runs;
  uint32_t oneshot_head_runs;
  uint32_t oneshot_mid_runs;
  uint32_t oneshot_3s_runs;
  uint32_t oneshot_tail_runs;
  uint32_t head_fire_tick;
  uint32_t mid_fire_tick;
  uint32_t oneshot_3s_fire_tick;
  uint32_t tail_fire_tick;
  uint8_t  delete_result;
  uint8_t  active_tasks;
} SchTestStats_t;
#endif
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile uint32_t g_tick_10ms = 0U;
#if SCH_SELF_TEST
/* Inspect in STM32CubeIDE Live Expressions during Step 4 verification: */
volatile SchTestStats_t sch_stats       = {0};
static   uint32_t       g_temp_task_id  = SCH_NO_TASK_ID;
#else
#if MODULE_DEMO
static   uint16_t       demo_counter    = 0U;
#endif
#endif
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void uart_log(const char *msg);
#if SCH_SELF_TEST
static void task_toggle_pa5(void);
static void task_toggle_pc9(void);
static void task_temp_periodic(void);
static void task_oneshot_head(void);
static void task_oneshot_mid(void);
static void task_oneshot_3s(void);
static void task_oneshot_tail(void);
#else
static void           lcd_print_x10(int16_t val_x10);
#if MODULE_DEMO
static TrafficColor_t next_traffic_color(TrafficColor_t color);
static const char    *traffic_color_str(TrafficColor_t color);
static void           demo_task(void);
#else
static void           env_display_task(void);
static void           mode_placeholder_task(void);
#endif
#endif
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void uart_log(const char *msg)
{
  HAL_UART_Transmit(&huart2, (const uint8_t *)msg, (uint16_t)strlen(msg), 20);
}

#if SCH_SELF_TEST
static void task_toggle_pa5(void)
{
  HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
  sch_stats.pa5_runs++;
  sch_stats.active_tasks = SCH_Get_Task_Count();
}

static void task_toggle_pc9(void)
{
  char buf[80];
  HAL_GPIO_TogglePin(LED_PC9_GPIO_Port, LED_PC9_Pin);
  sch_stats.pc9_runs++;
  sch_stats.active_tasks = SCH_Get_Task_Count();
  snprintf(buf, sizeof(buf), "[t=%4lu ticks] PC9_runs=%lu PA5_runs=%lu active=%u\r\n",
           (unsigned long)g_tick_10ms,
           (unsigned long)sch_stats.pc9_runs,
           (unsigned long)sch_stats.pa5_runs,
           sch_stats.active_tasks);
  uart_log(buf);
}

static void task_temp_periodic(void)
{
  sch_stats.temp_periodic_runs++;
}

static void task_oneshot_head(void)
{
  char buf[80];
  sch_stats.oneshot_head_runs++;
  sch_stats.head_fire_tick = g_tick_10ms;
  snprintf(buf, sizeof(buf), "[t=%4lu ticks] One-shot HEAD fired (expected 20)\r\n",
           (unsigned long)g_tick_10ms);
  uart_log(buf);
}

static void task_oneshot_mid(void)
{
  char buf[80];
  sch_stats.oneshot_mid_runs++;
  sch_stats.mid_fire_tick = g_tick_10ms;
  snprintf(buf, sizeof(buf), "[t=%4lu ticks] One-shot MIDDLE fired (expected 150)\r\n",
           (unsigned long)g_tick_10ms);
  uart_log(buf);
}

static void task_oneshot_3s(void)
{
  char buf[96];
  sch_stats.oneshot_3s_runs++;
  sch_stats.oneshot_3s_fire_tick = g_tick_10ms;
  sch_stats.delete_result = SCH_Delete_Task(g_temp_task_id);
  sch_stats.active_tasks  = SCH_Get_Task_Count();
  snprintf(buf, sizeof(buf),
           "[t=%4lu ticks] One-shot 3s fired | Deleted temp task (res=%u, runs=%lu)\r\n",
           (unsigned long)g_tick_10ms,
           sch_stats.delete_result,
           (unsigned long)sch_stats.temp_periodic_runs);
  uart_log(buf);
}

static void task_oneshot_tail(void)
{
  char buf[96];
  sch_stats.oneshot_tail_runs++;
  sch_stats.tail_fire_tick = g_tick_10ms;
  sch_stats.active_tasks   = SCH_Get_Task_Count();
  snprintf(buf, sizeof(buf),
           "[t=%4lu ticks] One-shot TAIL fired (expected 500) | Remaining tasks=%u\r\n",
           (unsigned long)g_tick_10ms,
           sch_stats.active_tasks);
  uart_log(buf);
}
#else
static void lcd_print_x10(int16_t val_x10)
{
  int32_t v = (int32_t)val_x10;
  if (v < 0) {
    lcd_print_str("-");
    v = -v;
  }
  lcd_print_int(v / 10);
  lcd_print_str(".");
  lcd_print_int(v % 10);
}

#if MODULE_DEMO
static TrafficColor_t next_traffic_color(TrafficColor_t color)
{
  switch (color) {
    case LIGHT_OFF:   return LIGHT_RED;
    case LIGHT_RED:   return LIGHT_AMBER;
    case LIGHT_AMBER: return LIGHT_GREEN;
    case LIGHT_GREEN: return LIGHT_OFF;
    default:          return LIGHT_OFF;
  }
}

static const char *traffic_color_str(TrafficColor_t color)
{
  switch (color) {
    case LIGHT_RED:   return "R";
    case LIGHT_AMBER: return "A";
    case LIGHT_GREEN: return "G";
    case LIGHT_OFF:
    default:          return "O";
  }
}

static void demo_task(void)
{
  if (isButtonPressed(0U) != 0U) {
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
  }

  if (isButtonPressed(1U) != 0U) {
    TrafficColor_t next1 = next_traffic_color(traffic_get(TRAFFIC_ROAD_1));
    uint8_t ok = traffic_set_pair(next1, traffic_get(TRAFFIC_ROAD_2));
    HAL_GPIO_WritePin(LED_PC9_GPIO_Port, LED_PC9_Pin,
                      (ok != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
  }

  if (isButtonPressed(2U) != 0U) {
    TrafficColor_t next2 = next_traffic_color(traffic_get(TRAFFIC_ROAD_2));
    uint8_t ok = traffic_set_pair(traffic_get(TRAFFIC_ROAD_1), next2);
    HAL_GPIO_WritePin(LED_PC9_GPIO_Port, LED_PC9_Pin,
                      (ok != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
  }

  if (isButtonLongPressed(3U) != 0U) {
    demo_counter++;
  }

  if (isTimerExpired(TIMER_TEST) != 0U) {
    setTimer(TIMER_TEST, 1000U);

    lcd_clear();
    lcd_set_cursor(0U, 0U);
    if (dht20_is_valid() != 0U) {
      lcd_print_str("T:");
      lcd_print_x10(dht20_get_temperature_x10());
      lcd_print_str("C H:");
      lcd_print_x10(dht20_get_humidity_x10());
      lcd_print_str("%");
    } else {
      lcd_print_str("T:--.- H:--.-");
    }

    lcd_set_cursor(1U, 0U);
    lcd_print_str("R1:");
    lcd_print_str(traffic_color_str(traffic_get(TRAFFIC_ROAD_1)));
    lcd_print_str(" R2:");
    lcd_print_str(traffic_color_str(traffic_get(TRAFFIC_ROAD_2)));
    lcd_print_str(" N:");
    lcd_print_int((int32_t)demo_counter);
  }
}
#else
static void env_display_task(void)
{
  lcd_set_cursor(1U, 0U);
  if (dht20_is_valid() != 0U) {
    lcd_print_str("T:");
    lcd_print_x10(dht20_get_temperature_x10());
    lcd_print_str("C H:");
    lcd_print_x10(dht20_get_humidity_x10());
    lcd_print_str("%    ");
  } else {
    lcd_print_str("T:--.-C H:--.-% ");
  }
}

/* TODO: remove when fsm_manual and fsm_tuning are integrated */
static void mode_placeholder_task(void)
{
  static uint8_t manual_drawn = 0U;

  if (g_mode != MODE_AUTO) {
    if (manual_drawn == 0U) {
      lcd_set_cursor(0U, 0U);
      lcd_print_str("MANUAL (TODO)   ");
      manual_drawn = 1U;
    }
    if (isButtonPressed(0U) != 0U) {
      g_mode       = MODE_AUTO;
      manual_drawn = 0U;
    }
  } else {
    manual_drawn = 0U;
  }
}
#endif
#endif
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
#if SCH_SELF_TEST
  uart_log("\r\n=== CO3009 VXL_BTL - Phase 1: O(1) Scheduler Test ===\r\n");

  SCH_Init();

  /* Add tasks deliberately out of delay order to test head, middle, tail & equal-delay insertion */
  (void)SCH_Add_Task(task_oneshot_3s,   300U,   0U); /* Initial head (300) */
  g_temp_task_id = SCH_Add_Task(task_temp_periodic, 40U, 40U); /* Inserted ahead of 300 */
  (void)SCH_Add_Task(task_oneshot_tail, 500U,   0U); /* Inserted at tail (after 300) */
  (void)SCH_Add_Task(task_oneshot_mid,  150U,   0U); /* Inserted in middle (between 40 and 300) */
  (void)SCH_Add_Task(task_oneshot_head,  20U,   0U); /* Inserted ahead of 40 */
  (void)SCH_Add_Task(task_toggle_pa5,     0U,  50U); /* Inserted at head (0), 500 ms period */
  (void)SCH_Add_Task(task_toggle_pc9,     0U, 100U); /* Chained at 0, 1000 ms period */

  sch_stats.active_tasks = SCH_Get_Task_Count();
#else
#if MODULE_DEMO
  uart_log("\r\n=== CO3009 VXL_BTL - Phase 2: Supporting Modules Demo ===\r\n");

  SCH_Init();
  software_timer_init();
  button_init();
  traffic_init();
  lcd_init();
  dht20_init();

  (void)SCH_Add_Task(timerRun,    0U,   1U); /* 10 ms software timer tick */
  (void)SCH_Add_Task(button_read, 0U,   1U); /* 10 ms button scan & debounce */
  (void)SCH_Add_Task(demo_task,   1U,   1U); /* 10 ms Phase 2 smoke test */
  (void)SCH_Add_Task(lcd_update,  2U,   5U); /* 50 ms LCD dirty-row flush */
  (void)SCH_Add_Task(dht20_task, 10U, 200U); /* 2 s DHT20 non-blocking read */

  setTimer(TIMER_TEST, 1000U);
#else
  uart_log("=== CO3009 VXL_BTL - Traffic Light (AUTO) ===\r\n");

  SCH_Init();
  global_init();
  software_timer_init();
  button_init();
  traffic_init();
  lcd_init();
  dht20_init();
  fsm_automatic_init();

  (void)SCH_Add_Task(timerRun,              0U,   1U); /* 10 ms software timer tick */
  (void)SCH_Add_Task(button_read,           0U,   1U); /* 10 ms button scan & debounce */
  (void)SCH_Add_Task(fsm_automatic_run,     1U,   1U); /* 10 ms automatic traffic FSM */
  (void)SCH_Add_Task(mode_placeholder_task, 1U,   1U); /* 10 ms temporary mode placeholder */
  (void)SCH_Add_Task(env_display_task,      5U,  50U); /* 500 ms LCD row 1 env display */
  (void)SCH_Add_Task(lcd_update,            2U,   5U); /* 50 ms LCD dirty-row flush */
  (void)SCH_Add_Task(dht20_task,           10U, 200U); /* 2 s DHT20 non-blocking read */
#endif
#endif

  /* Start 10 ms scheduler tick on TIM2 */
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    SCH_Dispatch_Tasks();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 6399;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 99;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_PC9_GPIO_Port, LED_PC9_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TL2_B_Pin TL1_A_Pin TL2_A_Pin TL1_B_Pin */
  GPIO_InitStruct.Pin = TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_3_Pin */
  GPIO_InitStruct.Pin = BTN_3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_3_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_PC9_Pin */
  GPIO_InitStruct.Pin = LED_PC9_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PC9_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_1_Pin BTN_2_Pin */
  GPIO_InitStruct.Pin = BTN_1_Pin|BTN_2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : BTN_4_Pin */
  GPIO_InitStruct.Pin = BTN_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_4_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2) {
    g_tick_10ms++;
    SCH_Update();
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
