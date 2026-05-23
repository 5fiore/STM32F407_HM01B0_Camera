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


};

#define I2C_REQUEST_WRITE	0x00
#define I2C_REQUEST_READ	0x01


void HM01B0_Write_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t value);
int HM01B0_Read_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t* data_received, int rx_size);


#endif /* INC_HM01B0_H_ */
