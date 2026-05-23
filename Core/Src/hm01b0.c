/*
 * hm01b0.c
 *
 *  Created on: May 21, 2026
 *      Author: matteo-fiorenza
 */
#include "hm01b0.h"

/*
void HM01B0_Write_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t value){
}
*/

int HM01B0_Read_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t* data_received, int rx_size){

	uint8_t data[2];

	/* High Reg */
	data[0] = (uint8_t) (reg>>8) & 0xFF;
	/* Low Reg */
	data[1] = (uint8_t) (reg) & 0xFF;

	/*Starting the tx part to ping the sensor */
	/* Master generates Start condition */
	LL_I2C_GenerateStartCondition(camera->I2C);

	/* Wait for the start bit to show up */
	while(!LL_I2C_IsActiveFlag_SB(camera->I2C));

	/* Send Slave address with a 7-Bit SLAVE_OWN_ADDRESS for a write request */
	LL_I2C_TransmitData8(camera->I2C, (uint8_t)((camera->camera_address)<<1)| I2C_REQUEST_WRITE);

	/* Wait until the ADDR is acknowledged */
	while(!LL_I2C_IsActiveFlag_ADDR(camera->I2C));

	/* Clear ADDR flag value in ISR register */
	LL_I2C_ClearFlag_ADDR(camera->I2C);


	/* Send High Reg */
	LL_I2C_TransmitData8(camera->I2C, data[0]);

	/* Don't wait for ADDR to be High, because the hardware pull it up just for the communication of the Slave Address */
	while(!LL_I2C_IsActiveFlag_TXE(camera->I2C));



	/* Send Low Reg */
	LL_I2C_TransmitData8(camera->I2C, data[1]);

	/* We check for BTF (Byte Transfer Finished) because we want to make sure that physic transmission (byte sent and
	 * ACK received) of Low Reg is over
	 */
	while(!LL_I2C_IsActiveFlag_BTF(camera->I2C));




	/*Starting the read part! */
	/* Master generates Start condition */
	LL_I2C_GenerateStartCondition(camera->I2C);

	/* Wait for the start bit to show up */
	while(!LL_I2C_IsActiveFlag_SB(camera->I2C));

	/* Send Slave address with a 7-Bit SLAVE_OWN_ADDRESS for a write request */
	LL_I2C_TransmitData8(camera->I2C, (uint8_t)((camera->camera_address)<<1)| I2C_REQUEST_READ);

	/* Wait until the ADDR is acknowledged */
	while(!LL_I2C_IsActiveFlag_ADDR(camera->I2C));

	/* Clear ADDR flag value in ISR register */
	LL_I2C_ClearFlag_ADDR(camera->I2C);

	/* Start receiving the data */
	for(int inx_data = 0; inx_data<rx_size; inx_data++)
	{
		/* Set the (N)ACK depending on the state. NACK will terminate the transmission.
		 * It is for this that is commanded for the last read */
		if(inx_data<(rx_size-1))
			LL_I2C_AcknowledgeNextData(camera->I2C, LL_I2C_ACK);
		else
			LL_I2C_AcknowledgeNextData(camera->I2C, LL_I2C_NACK);

		/* Wait until the data arrives */
		while(!LL_I2C_IsActiveFlag_RXNE(camera->I2C));

		/* Store the data */
		data_received[inx_data] = LL_I2C_ReceiveData8(camera->I2C);
	}

	/* Master generates Stop condition */
	LL_I2C_GenerateStopCondition(camera->I2C);

	/* Make sure all is completed */
	while(LL_I2C_IsActiveFlag_BUSY(camera->I2C));

	return 0;

}
