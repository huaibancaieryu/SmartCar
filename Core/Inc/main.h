/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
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
#include "stm32f1xx_hal.h"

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
#define TB6612_1_PWMA_Pin GPIO_PIN_2
#define TB6612_1_PWMA_GPIO_Port GPIOA
#define _1_PWMA_Pin GPIO_PIN_3
#define _1_PWMA_GPIO_Port GPIOA
#define _1_AIN2_Pin GPIO_PIN_4
#define _1_AIN2_GPIO_Port GPIOA
#define _1_AIN1_Pin GPIO_PIN_5
#define _1_AIN1_GPIO_Port GPIOA
#define _1_BIN1_Pin GPIO_PIN_6
#define _1_BIN1_GPIO_Port GPIOA
#define _1_BIN2_Pin GPIO_PIN_7
#define _1_BIN2_GPIO_Port GPIOA
#define _2_PWMA_Pin GPIO_PIN_0
#define _2_PWMA_GPIO_Port GPIOB
#define _2_PWMB_Pin GPIO_PIN_1
#define _2_PWMB_GPIO_Port GPIOB
/* [MG996] PA8 只接舵机信号线，舵机用外部 5V 供电，电源负极接小车 GND。 */
#define MG996_PWM_Pin GPIO_PIN_8
#define MG996_PWM_GPIO_Port GPIOA
#define _2_AIN1_Pin GPIO_PIN_4
#define _2_AIN1_GPIO_Port GPIOB
#define _2_AIN2_Pin GPIO_PIN_5
#define _2_AIN2_GPIO_Port GPIOB
#define _2_BIN1_Pin GPIO_PIN_6
#define _2_BIN1_GPIO_Port GPIOB
#define _2_BIN2_Pin GPIO_PIN_7
#define _2_BIN2_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
