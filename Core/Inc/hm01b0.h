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
	uint8_t camera_address;
	DMA_TypeDef* DMA;
	uint32_t DMA_Stream;
	SPI_TypeDef* SPI;
	volatile uint8_t* receiving_double_buffer;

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



int HM01B0_Write_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t value);
int HM01B0_Read_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t* data_received);
int HM01B0_Write_RegsList(struct HM01B0_HandlerTypeDef* camera, const struct sensor_reg* reg_list, int list_dim);
int HM01B0_SetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number);
int HM01B0_ResetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number);
int HM01B0_EnableCam(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_EnableTestPatternMode(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_PrepareDMA(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_EnableDMA(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_PrepareSPI(struct HM01B0_HandlerTypeDef* camera);
int HM01B0_EnableSPI(struct HM01B0_HandlerTypeDef* camera);



#define THRESHOLD_TIMER_VSYNC 5000
#define THRESHOLD_TIMER_HREF 30

extern const struct sensor_reg hm01b0_324x324[];


#define EFFECTIVE_PIXELS_PER_ROW	320
#define ACTIVE_PIXELS_PER_ROW		(EFFECTIVE_PIXELS_PER_ROW + 4)
#define RECEIVED_PIXELS_PER_ROW		(ACTIVE_PIXELS_PER_ROW + 2)



#define PREPARATION_OK				0
#define DMA_PREP_ERROR_TIMEOUT		-7
#define SPI_PREP_ERROR_TIMEOUT 		-8
#define DMA_PREP_TIMEOUT			5
#define SPI_PREP_TIMEOUT			5


//Insieme di istruzioni per gestire la preparazione del DMA
#define PREP_MANAGE_TIMEOUT(PREP_TIMEOUT, PREP_ERROR_TIMEOUT, start_time)	\
do { \
	if((HAL_GetTick() - start_time) > (PREP_TIMEOUT)) { \
		\
		return (PREP_ERROR_TIMEOUT); \
	} \
} while(0)
/*I caratteri "\" di continuazione di riga servono per dire al compilatore di trattare tutto come se fosse scritto su unica riga.
 * In questo modo non darà errore.
 *
 * Il costrutto "do con while" garantisce che la macro si comporti come una singola istruzione in qualsiasi contesto venga inserita
 */







#endif /* INC_HM01B0_H_ */
