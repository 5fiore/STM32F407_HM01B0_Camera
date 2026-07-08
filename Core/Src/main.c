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
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "hm01b0.h"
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

/* USER CODE BEGIN PV */
struct HM01B0_HandlerTypeDef type_def_camera;

extern volatile uint8_t double_buffer[RECEIVED_PIXELS_PER_ROW*2] __attribute__((section(".sram2_bss")));


extern volatile uint8_t buffer_A[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
extern volatile uint8_t buffer_B[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
extern volatile uint8_t buffer_C[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));

extern volatile uint16_t counter_received_rows;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */
  //per disattivare gli interrupt sulla Line1 durante la configurazione dei registri della camera, così che il
  //debug sia lineare e non debba entrare a ripetizioni nel relativo Handler


  LL_EXTI_DisableIT_0_31(LL_EXTI_LINE_2);

  type_def_camera.I2C = I2C1;
  type_def_camera.camera_address = 0x24;
  type_def_camera.DMA = DMA2;
  type_def_camera.DMA_ReceivingStream = LL_DMA_STREAM_2;
  type_def_camera.SPI = SPI1;
  type_def_camera.receiving_double_buffer = double_buffer;
  type_def_camera.VSYNC_GPIO = GPIOE;
  type_def_camera.VSYNC_Pin = LL_GPIO_PIN_1;
  type_def_camera.TIMER = TIM2;
  type_def_camera.DMA_TransmittingStream = LL_DMA_STREAM_6;
  type_def_camera.UART = USART6;
  type_def_camera.header = (uint16_t) 0xAA55;

  LL_TIM_EnableCounter(TIM2);



  int res_receive_init = HM01B0_ReceiveInit(&type_def_camera);

  int res_transmit_init = HM01B0_TransmitInit(&type_def_camera);
  //LL_USART_Enable((&type_def_camera)->UART);

  uint32_t contenuto_CR1_SPI1 = SPI1->CR1;






  uint8_t contenuto_0103;	//REG_SW_RESET
  int res_lett_0103 = HM01B0_Read_Reg(&type_def_camera, 0x0103, &contenuto_0103);


  //HM01B0_EnableTestPatternMode(&type_def_camera);
  uint8_t contenuto_0601; 	//REG_TEST_PATTERN_MODE
  int res_lett_0601 = HM01B0_Read_Reg(&type_def_camera, REG_TEST_PATTERN_MODE, &contenuto_0601);




  uint8_t contenuto_0100;	//REG_MODE_SELECT
  int res_lett_0100 = HM01B0_Read_Reg(&type_def_camera, REG_MODE_SELECT, &contenuto_0100);


  uint8_t contenuto_3059;	//REG_BIT_CONTROL
  int res_lett_3059 = HM01B0_Read_Reg(&type_def_camera, REG_BIT_CONTROL, &contenuto_3059);


  uint8_t contenuto_3060;	//REG_OSC_CLK_DIV
  int res_lett_3060 = HM01B0_Read_Reg(&type_def_camera, REG_OSC_CLK_DIV, &contenuto_3060);



  LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_2);
  LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_2);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	/*
	const char *test_str = "Test UART STM32F4\r\n";
	const char *ptr = test_str;

	// Iteriamo lungo la stringa fino al terminatore nullo
	while (*ptr != '\0')
	{
		// Attendiamo che il Data Register (DR) sia vuoto
		while (!LL_USART_IsActiveFlag_TXE((&type_def_camera)->UART)) {}

		// Inseriamo il carattere nel DR (la trasmissione inizia fisicamente ora)
		LL_USART_TransmitData8((&type_def_camera)->UART, *ptr);
		ptr++;
	}

	// Attendiamo che l'ultimo bit dell'ultimo carattere sia fisicamente uscito dal pin TX
	while (!LL_USART_IsActiveFlag_TC((&type_def_camera)->UART)) {}

	// Pausa per non inondare il terminale Putty
	HAL_Delay(1000);
	*/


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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
