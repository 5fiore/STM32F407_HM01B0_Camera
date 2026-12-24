/*
 * hm01b0.h
 *
 *  Created on: May 21, 2026
 *      Author: matteo-fiorenza
 */

#ifndef INC_HM01B0_H_
#define INC_HM01B0_H_

#include "main.h"
#include "i2c.h"

struct sensor_reg{
	uint16_t reg;
	uint8_t val;
};


struct HM01B0_HandlerTypeDef{
	I2C_TypeDef* I2C;
	uint8_t camera_address;							//Indirizzo I2C della camera
	DMA_TypeDef* DMA;
	uint32_t DMA_ReceivingStream;
	SPI_TypeDef* SPI;
	volatile uint8_t* receiving_double_buffer;		//Double-Buffer in RAM dove il DMA scrive i pixel ricevuti dalla SPI
	GPIO_TypeDef* VSYNC_GPIO;						//Porta GPIO a cui colleghiamo VSYNC
	uint32_t VSYNC_Pin;								//Pin a cui colleghiamo VSYNC
	TIM_TypeDef* TIMER;								//Per implementare i Timeout con Timer. Va implementato a 1MHz, così che conti i us
	uint32_t DMA_TransmittingStream;
	USART_TypeDef* UART;
	uint16_t header;
};

#define I2C_REQUEST_WRITE			0x00
#define I2C_REQUEST_READ			0x01

#define I2C_TIMEOUT_SB				5		//Si parla di ms. Infatti, useremo il SysTick per implementare il timeout
#define I2C_TIMEOUT_ADDR			5
#define I2C_TIMEOUT_TXE				5
#define I2C_TIMEOUT_BTF				5
#define I2C_TIMEOUT_RXNE			5
#define I2C_TIMEOUT_BUSY			5

#define I2C_ERROR_TIMEOUT_SB		-1
#define I2C_ERROR_TIMEOUT_ADDR		-2
#define I2C_ERROR_TIMEOUT_TXE		-3
#define I2C_ERROR_TIMEOUT_BTF		-4
#define I2C_ERROR_TIMEOUT_RXNE		-5
#define I2C_ERROR_TIMEOUT_BUSY		-6


//Insieme di istruzioni per gestire le trasmissioni I2C
#define I2C_MANAGE_TIMEOUT(I2C_ISTANCE, I2C_TIMEOUT, I2C_ERROR_TIMEOUT, start_time)	\
do { \
	if((HAL_GetTick() - start_time) > (I2C_TIMEOUT)) { \
		LL_I2C_GenerateStopCondition(I2C_ISTANCE); \
		return (I2C_ERROR_TIMEOUT); \
	} \
} while(0)
/*I caratteri "\" di continuazione di riga servono per dire al compilatore di trattare tutto come se fosse scritto su unica riga.
 * In questo modo non darà errore.
 *
 * Il costrutto "do con while" garantisce che la macro si comporti come una singola istruzione in qualsiasi contesto venga inserita
 */


#define REG_MODE_SELECT 			((uint16_t)(0x0100))
#define REG_BIT_CONTROL				((uint16_t)(0x3059))
#define REG_FRAME_LENGTH_LINES_H 	((uint16_t)(0x0340))
#define REG_FRAME_LENGTH_LINES_L 	((uint16_t)(0x0341))
#define REG_LINE_LENGTH_PCK_H		((uint16_t)(0x0342))
#define REG_LINE_LENGTH_PCK_L 		((uint16_t)(0x0343))
#define REG_OSC_CLK_DIV 			((uint16_t)(0x3060))
#define REG_TEST_PATTERN_MODE		((uint16_t)(0x0601))
#define REG_BLACK_LEVEL_CORRECTION	((uint16_t)(0x1000))
#define REG_AUTOMATIC_EXPOSURE_CTRL	((uint16_t)(0x2100))
#define REG_DIGITAL_GAIN_H 			((uint16_t)(0x020E))
#define REG_DIGITAL_GAIN_L			((uint16_t)(0x020F))
#define REG_ANALOG_GAIN 			((uint16_t)(0x0205))
#define REG_STATISTIC_CTRL			((uint16_t)(0x2000))
#define REG_SW_RESET				((uint16_t)(0x0103))
#define REG_ANA_REGISTER_17			((uint16_t)(0x3067))



int HM01B0_Write_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t value);
int HM01B0_Read_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t* data_received);
int HM01B0_Write_RegsList(struct HM01B0_HandlerTypeDef* camera, const struct sensor_reg* reg_list, int list_dim);
int HM01B0_SetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number);
int HM01B0_ResetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number);
int HM01B0_EnableCam(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_EnableTestPatternMode(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_SetupReceivingDMA(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_SetupSPI(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_SetupEXTI(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_ReceiveInit(struct HM01B0_HandlerTypeDef* camera);
volatile uint8_t* HM01B0_WhoIsFree();
int HM01B0_SetupTransmittingDMA(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_TransmitInit(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_UpdateTransmittingDMA(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_SetupUART(struct HM01B0_HandlerTypeDef* camera);




#define THRESHOLD_TIMER_VSYNC 5000
#define THRESHOLD_TIMER_HREF 30

extern const struct sensor_reg hm01b0_324x324[];


#define EFFECTIVE_PIXELS_PER_ROW	320
#define ACTIVE_PIXELS_PER_ROW		(EFFECTIVE_PIXELS_PER_ROW + 4)
#define RECEIVED_PIXELS_PER_ROW		(ACTIVE_PIXELS_PER_ROW + 2)



#define PREPARATION_OK				0
#define DMA_PREP_ERROR_TIMEOUT		-7
#define SPI_PREP_ERROR_TIMEOUT 		-8
#define DMA_PREP_TIMEOUT_MS			5
#define SPI_PREP_TIMEOUT_MS			5


//Implementazione del Timeout tramite SysTick. Da non usare in ISR con priorità maggiore del SysTick.
#define MANAGE_TIMEOUT_SYSTICK(TIMEOUT_MS, ERROR_TIMEOUT, start_time_ms)	\
do { \
	if((HAL_GetTick() - start_time_ms) > (TIMEOUT_MS)) { \
		\
		return (ERROR_TIMEOUT); \
	} \
} while(0)
/*I caratteri "\" di continuazione di riga servono per dire al compilatore di trattare tutto come se fosse scritto su unica riga.
 * In questo modo non darà errore.
 *
 * Il costrutto "do con while" garantisce che la macro si comporti come una singola istruzione in qualsiasi contesto venga inserita
 */




#define VSYNC_ERROR_TIMEOUT			-9
/*
 * Un frame dura circa 69,3 ms.
 * Quando aspettiamo che VSYNC vada alto, il caso peggiore è che sia appena iniziato il Vertical Blanking. In questo caso bisognerebbe
 * aspettare (FRAME_LENGTH_LINES - 324)*RECEIVED_PIXELS_PER_ROW*CYCLES_PER_PIXEL*T_PCLK
 *
 * Quando aspettiamo che VSYNC vada basso, il caso peggiore è che sia appena iniziato il Frame. In questo caso bisognerebbe
 * aspettare 324*RECEIVED_PIXELS_PER_ROW*CYCLES_PER_PIXEL*T_PCLK.
 *
 * Considerando che ogni volta che chiamiamo HM01B0_EnableCam eseguiamo un Software Reset, bisogna considerare anche il tempo di Boot
 *
 *
 * Per il momento, per semplicità, impostiamo come Timeout sia per aspettare che VSYNC vada alto (H) che basso (L) a 1s = 1000000
 */
#define VSYNC_H_TIMEOUT_US			1000000
#define VSYNC_L_TIMEOUT_US			1000000


//Implementazione del Timeout tramite Timer
#define MANAGE_TIMEOUT_TIMER(TIMEOUT_US, ERROR_TIMEOUT, start_time_us)	\
do { \
	if( ( (uint32_t)(camera->TIMER->CNT - start_time_us) ) > (TIMEOUT_US) ) { \
		\
		return (ERROR_TIMEOUT); \
	} \
} while(0)
/*I caratteri "\" di continuazione di riga servono per dire al compilatore di trattare tutto come se fosse scritto su unica riga.
 * In questo modo non darà errore.
 *
 * Il costrutto "do con while" garantisce che la macro si comporti come una singola istruzione in qualsiasi contesto venga inserita
 */



#define TIMER_SW_RESET_US 			50000



#define RESOLUTION_TRANSMITTED		(96*96)

#define CROP_START_X				(68-1)			//Partiremo da double_buffer[68], se riga di indici pari, oppure double_buffer[69], se riga di indici dispari
#define CROP_END_X					260				//Termineremo con double_buffer[258], se riga di indici pari, oppure double_buffer[259], se riga di indici dispari

#define CROP_START_Y				66				//Partiremo da counter_received_rows = 68
#define CROP_END_Y					260				//Termineremo con counter_received_rows = 258



#define UART_TIMEOUT_US				1000
#define UART_ERROR_TIMEOUT			-10
#define BUFFER_READY_TIMEOUT_US		1000000			//Diamo un secondo di tempo al buffer per essere pronto. Se HM01B0_ReceiveInit è stata chiamata, dovrebbe metterci circa 70ms
#define BUFFER_READY_ERROR_TIMEOUT	-11


#define BYTES_PER_HEADER			2


#endif /* INC_HM01B0_H_ */
