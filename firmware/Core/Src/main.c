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
#include "tps274c65.h"
#include "ina226.h"
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;

UART_HandleTypeDef hlpuart1;
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */

//TPS274C65
static TPS274C65_Handle_t g_tps;

static uint32_t g_last_ina_trigger_ms = 0U;

static TPS274C65_FaultSnapshot_t g_last_faults;
static bool g_fault_latched[4] = {false, false, false, false};
static uint32_t g_last_fault_poll_ms = 0U;

static uint8_t g_last_led_sw_mask = 0xFFU;
static bool g_last_led_faults[4] = {true, true, true, true};
static uint32_t g_last_led_sync_ms = 0U;

//INA226
static INA226_Handle_t g_ina;

static volatile float g_bus_v = 0.0f;
static volatile float g_shunt_mv = 0.0f;
static volatile float g_current_a = 0.0f;
static volatile float g_power_w = 0.0f;

typedef struct {
	GPIO_TypeDef *port;
	uint16_t pin;
	GPIO_PinState active_state;
	GPIO_PinState last_raw;
	GPIO_PinState stable_state;
	uint32_t last_change_ms;
} Button_t;


// The channels are in the following order: 2-1-3-4
static Button_t g_btns[4] = {
		{ GPIOB, GPIO_PIN_12, GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_SET, 0U }, //Switch 2, output 2, output channel on TPS274C65 1
		{ GPIOB, GPIO_PIN_0, GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_SET, 0U }, 	//Switch 1, output 1, output channel on TPS274C65 2
		{ GPIOA, GPIO_PIN_7, GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_SET, 0U },	//Switch 3, output 3, output channel on TPS274C65 3
		{ GPIOA, GPIO_PIN_6, GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_SET, 0U },	//Switch 4, output 4, output channel on TPS274C65 4

};

static bool Button_FellIntoActive(Button_t *btn, uint32_t now_ms) {
	GPIO_PinState raw = HAL_GPIO_ReadPin(btn->port, btn->pin);
	if (raw != btn->last_raw) {
		btn->last_raw = raw;
		btn->last_change_ms = now_ms;
	}

	if ((now_ms - btn->last_change_ms) >= 25U  && raw != btn->stable_state) {
		btn->stable_state = raw;
		if (raw == btn->active_state) {
			return true;
		}
	}
	return false;
}

static void TPS274C65_ServiceFaults(TPS274C65_Handle_t *dev, uint32_t now_ms) {
	if (!TPS274C65_HasFault(dev)) {
		return;
	}

	if ((now_ms - g_last_fault_poll_ms) < 50U) {
		return;
	}
	g_last_fault_poll_ms = now_ms;

	TPS274C65_FaultSnapshot_t snap = {0};
	uint8_t fault_mask = 0U;

	if (TPS274C65_ReadFaults(dev, &snap) == HAL_OK) {
		g_last_faults = snap;
		fault_mask = (uint8_t)(snap.ch_stat & 0x0FU);
	}

	bool state_changed = false;
	for (uint8_t i = 0U; i < 4U; i++) {
		if ((fault_mask & (1U << i)) != 0U) {
			g_fault_latched[i] = true;
			if ((dev->sw_mask & (1U << i)) != 0U) {
				dev->sw_mask &= (uint8_t)~(1U << i);
				state_changed = true;
			}
		}
	}

	if (state_changed) {
		TPS274C65_WriteSwState(dev, dev->sw_mask);
	}
}

static void TPS274C65_HandleButtonPress(TPS274C65_Handle_t *dev, uint8_t ch) {
	if (ch >= 4U) {
		return;
	}

	if (g_fault_latched[ch]) {

		TPS274C65_FaultSnapshot_t snap = {0};

		if (TPS274C65_ClearFaults(dev, &snap) == HAL_OK) {
			g_last_faults = snap;
		}

		if (!TPS274C65_HasFault(dev) && ((snap.ch_stat & (1U << ch)) == 0U)) {
			g_fault_latched[ch] = false;
		}

		dev->sw_mask &= (uint8_t)~(1U << ch);
		TPS274C65_WriteSwState(dev, dev->sw_mask);
		return;
	}
	TPS274C65_ToggleChannel(dev, ch);
}
static void TPS274C65_SyncStatusLeds(TPS274C65_Handle_t *dev) {
		uint8_t enabled_mask = (uint8_t)(dev->sw_mask & 0x0FU);
		uint8_t green_mask = 0U;
		uint8_t red_mask = 0U;

		for (uint8_t i = 0U; i < 4U; i++) {
			uint8_t bit = (uint8_t)(1U << i);

			if (g_fault_latched[i]) {
				red_mask |= bit;
			} else if ((enabled_mask & bit) != 0U) {
				green_mask |= bit;
			}
		}

		(void)TPS274C65_WriteLeds(dev, green_mask, red_mask);
	}
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_LPUART1_UART_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_I2C2_Init();
  MX_LPUART1_UART_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  	  	 //TPS274C65
//  declare pins for the TPS274C65 interface
  g_tps.hspi 		= &hspi1;
  g_tps.cs_port 	= GPIOD;
  g_tps.cs_pin 		= GPIO_PIN_3;
  g_tps.en_port 	= GPIOD;
  g_tps.en_pin 		= GPIO_PIN_2;
  g_tps.ready_port 	= GPIOD;
  g_tps.ready_pin 	= GPIO_PIN_0;
  g_tps.flt_port 	= GPIOD;
  g_tps.flt_pin 	= GPIO_PIN_1;
  g_tps.chip_addr	= 0U;

  TPS274C65_Init(&g_tps);
  (void)TPS274C65_WaitReady(&g_tps, 100U);

  if (TPS274C65_WriteReg(&g_tps, TPS274C65_REG_CRC_CONFIG, 0x00U) != HAL_OK) {
	  Error_Handler();
  }

  //Configure latching
  if (TPS274C65_UpdateBits(&g_tps,
		  	  	  	  TPS274C65_REG_DEV_CONFIG5,
					  TPS274C65_CFG5_FLT_LTCH_DIS,
					  TPS274C65_CFG5_AUTO_RETRY_DIS) != HAL_OK) {
	  Error_Handler();
  }
  //Unmask key faults
  if (TPS274C65_UpdateBits(&g_tps,
		  	  	  	  TPS274C65_REG_FAULT_MASK,
					  TPS274C65_MASK_ILIMIT |
					  TPS274C65_MASK_SHRT_VS |
					  TPS274C65_MASK_VSUV |
					  TPS274C65_MASK_RVRS_BLK,
					  0U) != HAL_OK) {
	  Error_Handler();
  }

  (void)TPS274C65_ClearFaults(&g_tps, &g_last_faults);

  //  Turn on TPS274C65 outputs on startup
  if(TPS274C65_WriteSwState(&g_tps, 0x0FU) != HAL_OK) {
	  Error_Handler();
  }

  TPS274C65_SyncStatusLeds(&g_tps);
  g_last_led_sw_mask = (uint8_t)(g_tps.sw_mask & 0x0FU);
  memcpy(g_last_led_faults, g_fault_latched, sizeof(g_fault_latched));
  g_last_led_sync_ms = HAL_GetTick();

 	 //INA226
  if (INA226_Init(&g_ina,
		  	  	  &hi2c1,
				  INA226_ADDR_DEFAULT,
				  0x0A00U,
				  0x4127U,
				  0.00025f,
				  5U) != HAL_OK) {
	  Error_Handler();
  }

  g_last_ina_trigger_ms = HAL_GetTick();
  (void)INA226_Trigger(&g_ina, g_last_ina_trigger_ms);

  /* USER CODE END 2 */

  /* Infinite loop */
	  /* USER CODE BEGIN WHILE */
	  while (1)
	  {
		  uint32_t now = HAL_GetTick();

		  TPS274C65_ServiceFaults(&g_tps, now);
		  for(uint8_t i = 0U; i < 4U; i++) {
			  if (Button_FellIntoActive(&g_btns[i], now)) {
				  TPS274C65_HandleButtonPress(&g_tps, i);
			  }

		  }

		  INA226_Tick(&g_ina, now);
		  if (g_ina.state 	== INA226_STATE_DATA_READY) {
			  g_bus_v 		= INA226_BusVolts(&g_ina);
			  g_shunt_mv 	= INA226_ShuntMillivolts(&g_ina);
			  g_current_a 	= INA226_CurrentAmps(&g_ina);
			  g_power_w 	= INA226_PowerWatts(&g_ina);
			  g_ina.state = INA226_STATE_IDLE;
		  }

		  if ((now - g_last_ina_trigger_ms) >= 500U) {
			  if (INA226_Trigger(&g_ina, now)) {
				  g_last_ina_trigger_ms = now;
			  }
		  }

		  bool faults_changed = (memcmp(g_last_led_faults, g_fault_latched, sizeof(g_fault_latched)) != 0);
		  bool sw_changed = ((g_tps.sw_mask & 0x0FU) != g_last_led_sw_mask);
		  bool heartbeat_due = ((now - g_last_led_sync_ms) >= 250U);

		  if (faults_changed || sw_changed || heartbeat_due) {
			  TPS274C65_SyncStatusLeds(&g_tps);
			  g_last_led_sw_mask = (uint8_t)(g_tps.sw_mask & 0x0FU);
			  memcpy(g_last_led_faults, g_fault_latched, sizeof(g_fault_latched));
			  g_last_led_sync_ms = now;
		  }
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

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
  hi2c1.Init.Timing = 0x00C12166;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x10B17DB5;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{

  /* USER CODE BEGIN LPUART1_Init 0 */

  /* USER CODE END LPUART1_Init 0 */

  /* USER CODE BEGIN LPUART1_Init 1 */

  /* USER CODE END LPUART1_Init 1 */
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, CONF_LED1_Pin|CONF_LED2_Pin|CONF_LED3_Pin|CONF_LED4_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LED_Rx2_Pin|LED_Tx2_Pin|LED_Tx1_Pin|LED_Rx1_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, SIT3491_DE_Pin|SIT3491_RE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(DO_EN_GPIO_Port, DO_EN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : CONF_LED1_Pin CONF_LED2_Pin CONF_LED3_Pin CONF_LED4_Pin */
  GPIO_InitStruct.Pin = CONF_LED1_Pin|CONF_LED2_Pin|CONF_LED3_Pin|CONF_LED4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : CONF_SW3_Pin CONF_SW2_Pin RS_SW_Pin */
  GPIO_InitStruct.Pin = CONF_SW3_Pin|CONF_SW2_Pin|RS_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : ADDR_SW_Pin CONF_SW1_Pin ALRT_Pin */
  GPIO_InitStruct.Pin = ADDR_SW_Pin|CONF_SW1_Pin|ALRT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_Rx2_Pin LED_Tx2_Pin LED_Tx1_Pin LED_Rx1_Pin */
  GPIO_InitStruct.Pin = LED_Rx2_Pin|LED_Tx2_Pin|LED_Tx1_Pin|LED_Rx1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : SIT3491_DE_Pin SIT3491_RE_Pin */
  GPIO_InitStruct.Pin = SIT3491_DE_Pin|SIT3491_RE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : READY_Pin */
  GPIO_InitStruct.Pin = READY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(READY_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : FLT_Pin */
  GPIO_InitStruct.Pin = FLT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(FLT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : DO_EN_Pin SPI1_CS_Pin */
  GPIO_InitStruct.Pin = DO_EN_Pin|SPI1_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c) {
	INA226_OnI2cTxCplt(&g_ina, hi2c);
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c) {
	INA226_OnI2cRxCplt(&g_ina, hi2c);
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
	INA226_OnI2cError(&g_ina, hi2c);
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
#ifdef USE_FULL_ASSERT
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
