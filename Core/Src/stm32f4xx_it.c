/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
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
#include "stm32f4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "hm01b0.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
volatile uint32_t tick_VSYNC[] = {0, 0};
volatile uint32_t tick_HREF[] = {0, 0};
volatile uint32_t current_time_us = 0;
volatile uint32_t counter_rows_per_frame = 0;
volatile uint32_t freezed_counter_rows_per_frame = 0;

volatile uint16_t spi_vector[64];
volatile int index_spi = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/

/* USER CODE BEGIN EV */
extern struct HM01B0_HandlerTypeDef type_def_camera;


extern volatile uint8_t double_buffer[RECEIVED_PIXELS_PER_ROW*2] __attribute__((section(".sram2_bss")));

extern volatile uint8_t buffer_A[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
extern volatile uint8_t buffer_B[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
extern volatile uint8_t buffer_C[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));

extern volatile uint16_t counter_received_rows;



extern volatile uint16_t pixel_out;

extern volatile uint8_t toggle_rows;


extern volatile uint8_t* buffer_TX;
extern volatile uint8_t* buffer_RX;
extern volatile uint8_t* buffer_READY;

extern struct HM01B0_HandlerTypeDef type_def_camera;

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles EXTI line1 interrupt.
  */
void EXTI1_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI1_IRQn 0 */

  /* USER CODE END EXTI1_IRQn 0 */
  if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_1) != RESET)
  {
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_1);
    /* USER CODE BEGIN LL_EXTI_LINE_1 */


    current_time_us = TIM2->CNT;

    if( (current_time_us - tick_VSYNC[1]) > THRESHOLD_TIMER_VSYNC){
    	tick_VSYNC[0] = current_time_us - tick_VSYNC[1];

		tick_VSYNC[1] = current_time_us;


		freezed_counter_rows_per_frame = counter_rows_per_frame;
		counter_rows_per_frame = 0;


		counter_received_rows = 0;
		pixel_out = 0;
		toggle_rows = 0;

    }






    /* USER CODE END LL_EXTI_LINE_1 */
  }
  /* USER CODE BEGIN EXTI1_IRQn 1 */

  /* USER CODE END EXTI1_IRQn 1 */
}

/**
  * @brief This function handles EXTI line2 interrupt.
  */
void EXTI2_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI2_IRQn 0 */

  /* USER CODE END EXTI2_IRQn 0 */
  if (LL_EXTI_IsActiveFlag_0_31(LL_EXTI_LINE_2) != RESET)
  {
    LL_EXTI_ClearFlag_0_31(LL_EXTI_LINE_2);
    /* USER CODE BEGIN LL_EXTI_LINE_2 */
    current_time_us = TIM2->CNT;

    if( (current_time_us - tick_HREF[1]) > THRESHOLD_TIMER_HREF){
    	tick_HREF[0] = current_time_us - tick_HREF[1];

    	tick_HREF[1] = current_time_us;

    	counter_rows_per_frame++;
    }
    /* USER CODE END LL_EXTI_LINE_2 */
  }
  /* USER CODE BEGIN EXTI2_IRQn 1 */

  /* USER CODE END EXTI2_IRQn 1 */
}

/**
  * @brief This function handles SPI1 global interrupt.
  */
void SPI1_IRQHandler(void)
{
  /* USER CODE BEGIN SPI1_IRQn 0 */
	spi_vector[index_spi] = SPI1->DR;
	index_spi++;

	if(index_spi >= 63) index_spi = 0;
  /* USER CODE END SPI1_IRQn 0 */
  /* USER CODE BEGIN SPI1_IRQn 1 */

  /* USER CODE END SPI1_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */

  /* USER CODE END USART1_IRQn 0 */
  /* USER CODE BEGIN USART1_IRQn 1 */

  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream2 global interrupt.
  */
void DMA2_Stream2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream2_IRQn 0 */
	counter_received_rows++;

	if(LL_DMA_IsActiveFlag_TC2(DMA2)){
		LL_DMA_ClearFlag_TC2(DMA2);

		if( (CROP_START_Y < counter_received_rows) && (counter_received_rows < CROP_END_Y) ){

			//Decidiamo se salvare gli indici pari o dispari
			uint16_t start_pixel = CROP_START_X + 1 + toggle_rows;

			for( int x = start_pixel; x < CROP_END_X; x += 2 ){

				buffer_RX[(BYTES_PER_HEADER + pixel_out++)] = double_buffer[RECEIVED_PIXELS_PER_ROW + x];		//Salviamo nel buffer di trasmissione il pixel della seconda riga del buffer di ricezione
			}

			toggle_rows = ( toggle_rows == 0 ) ? 1 : 0;

			if( pixel_out == RESOLUTION_TRANSMITTED ) {
				buffer_READY = buffer_RX;	//Quando il frame 96x96 è stato completamente scritto, è pronto (READY) per essere trasmesso

				buffer_RX = HM01B0_WhoIsFree();
			}

		} else pixel_out = 0;			//Dopo aver popolato tutto il buffer di trasmissione, azzeriamo l'indice relativo



	} else if(LL_DMA_IsActiveFlag_HT2(DMA2)){
		LL_DMA_ClearFlag_HT2(DMA2);
	}




  /* USER CODE END DMA2_Stream2_IRQn 0 */
  /* USER CODE BEGIN DMA2_Stream2_IRQn 1 */

  /* USER CODE END DMA2_Stream2_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream6 global interrupt.
  */
void DMA2_Stream6_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream6_IRQn 0 */
	if(LL_DMA_IsActiveFlag_TC6(DMA2)){
		LL_DMA_ClearFlag_TC6(DMA2);

		buffer_TX = buffer_READY;

		HM01B0_UpdateTransmittingDMA(&type_def_camera);
	}

  /* USER CODE END DMA2_Stream6_IRQn 0 */
  /* USER CODE BEGIN DMA2_Stream6_IRQn 1 */

  /* USER CODE END DMA2_Stream6_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream7 global interrupt.
  */
void DMA2_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream7_IRQn 0 */
	if(LL_DMA_IsActiveFlag_TC7(DMA2)){
		LL_DMA_ClearFlag_TC7(DMA2);

		buffer_TX = buffer_READY;

		HM01B0_UpdateTransmittingDMA(&type_def_camera);
	}

  /* USER CODE END DMA2_Stream7_IRQn 0 */
  /* USER CODE BEGIN DMA2_Stream7_IRQn 1 */

  /* USER CODE END DMA2_Stream7_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
