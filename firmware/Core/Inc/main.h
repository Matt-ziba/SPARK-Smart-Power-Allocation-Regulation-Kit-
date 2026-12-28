/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define CONF_LED1_Pin GPIO_PIN_0
#define CONF_LED1_GPIO_Port GPIOA
#define CONF_LED2_Pin GPIO_PIN_1
#define CONF_LED2_GPIO_Port GPIOA
#define CONF_LED3_Pin GPIO_PIN_4
#define CONF_LED3_GPIO_Port GPIOA
#define CONF_LED4_Pin GPIO_PIN_5
#define CONF_LED4_GPIO_Port GPIOA
#define CONF_SW3_Pin GPIO_PIN_6
#define CONF_SW3_GPIO_Port GPIOA
#define CONF_SW2_Pin GPIO_PIN_7
#define CONF_SW2_GPIO_Port GPIOA
#define ADDR_SW_Pin GPIO_PIN_0
#define ADDR_SW_GPIO_Port GPIOB
#define LED_Rx2_Pin GPIO_PIN_1
#define LED_Rx2_GPIO_Port GPIOB
#define LED_Tx2_Pin GPIO_PIN_2
#define LED_Tx2_GPIO_Port GPIOB
#define CONF_SW1_Pin GPIO_PIN_12
#define CONF_SW1_GPIO_Port GPIOB
#define LED_Tx1_Pin GPIO_PIN_13
#define LED_Tx1_GPIO_Port GPIOB
#define LED_Rx1_Pin GPIO_PIN_14
#define LED_Rx1_GPIO_Port GPIOB
#define RS_SW_Pin GPIO_PIN_8
#define RS_SW_GPIO_Port GPIOA
#define SIT3491_DE_Pin GPIO_PIN_6
#define SIT3491_DE_GPIO_Port GPIOC
#define SIT3491_RE_Pin GPIO_PIN_7
#define SIT3491_RE_GPIO_Port GPIOC
#define READY_Pin GPIO_PIN_0
#define READY_GPIO_Port GPIOD
#define FLT_Pin GPIO_PIN_1
#define FLT_GPIO_Port GPIOD
#define FLT_EXTI_IRQn EXTI0_1_IRQn
#define DO_EN_Pin GPIO_PIN_2
#define DO_EN_GPIO_Port GPIOD
#define SPI1_CS_Pin GPIO_PIN_3
#define SPI1_CS_GPIO_Port GPIOD
#define ALRT_Pin GPIO_PIN_8
#define ALRT_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
