/*
 * hm01b0.c
 *
 *  Created on: May 21, 2026
 *      Author: matteo-fiorenza
 */
#include "hm01b0.h"





int HM01B0_Read_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t* data_received){

	uint8_t data[2];

	//Poniamo la parte alta del registro nella prima cella di "data"
	data[0] = (uint8_t) (reg>>8) & 0xFF;

	//Poniamo la parte bassa del registro nella seconda cella di "data"
	data[1] = (uint8_t) (reg) & 0xFF;

	/*
	 * Implementiamo una Dummy Write per dire alla camera di "puntare" l'indirizzo desiderato. In questo modo, quando
	 * successivamente invieremo una richiesta di lettura, il sensore risponderà con il dato presente nel registro
	 * "puntato".
	 */

	//Generiamo la Start Condition
	LL_I2C_GenerateStartCondition(camera->I2C);

	//Salviamo l'istante corrente contato dal SysTick
	uint32_t start_time = HAL_GetTick();

	//Aspettiamo (con un Timeout) che il flag SB (Start Bit) sia alto.
	while(!LL_I2C_IsActiveFlag_SB(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_SB, I2C_ERROR_TIMEOUT_SB, start_time);
	}


	// Inviamo l'indirizzo a 7-bit dello Slave seguito da un bit di Write
	LL_I2C_TransmitData8(camera->I2C, (uint8_t)((camera->camera_address)<<1)| I2C_REQUEST_WRITE);

	//Aspettiamo (con un Timeout) fino a che il flag ADDR non è alto. Informa se lo Slave ha trasmesso l'Acknoledgement.
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_ADDR(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_ADDR, I2C_ERROR_TIMEOUT_ADDR, start_time);
	}

	//Puliamo il flag ADDR. L'hardware non lo fa in automatico
	LL_I2C_ClearFlag_ADDR(camera->I2C);



	//Inviamo la parte alta del registro
	LL_I2C_TransmitData8(camera->I2C, data[0]);

	/*
	 * Stavolta non aspettiamo il flag ADDR perchè l'hardware lo alza solo quando riceve l'Ack della trasmissione
	 * dell'indirizzo dello Slave.
	 * Il flag di TXE informa se il Data Register dell'I2C è vuoto.
	 *
	 */
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_TXE(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_TXE, I2C_ERROR_TIMEOUT_TXE, start_time);
	}


	//Inviamo la parte bassa del registro
	LL_I2C_TransmitData8(camera->I2C, data[1]);

	/*
	 * Aspettiamo (con un Timeout) che il flag BTF (Byte Transfer Finished) sia alto.
	 * Il BTF informa se il DR è vuoto, se lo Shift Register (il quale viene caricato con i bit del DR per poi
	 * trasmetterli su SDA) è vuoto e se è stato ricevuto l'ACK.
	 * Si usa quando si ha trasmesso l'ultimo byte.
	 */
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_BTF(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_BTF, I2C_ERROR_TIMEOUT_BTF, start_time);
	}


	/*
	 * Effettiamo adesso la Repeated Start. Non bisogna generare lo Stop Bit prima del secondo Start Bit altrimenti
	 * il sensore potrebbe resettare il proprio puntatore interno che prima abbiamo configurato per indicare il
	 * registro da leggere
	 */



	// Iniziamo la lettura

	// Generiamo la Start Condition
	LL_I2C_GenerateStartCondition(camera->I2C);

	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_SB(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_SB, I2C_ERROR_TIMEOUT_SB, start_time);
	}



	// Inviamo l'indirizzo a 7-bit dello Slave seguito da un bit di Write
	LL_I2C_TransmitData8(camera->I2C, (uint8_t)((camera->camera_address)<<1)| I2C_REQUEST_READ);

	//Aspettiamo (con un Timeout) fino a che il flag ADDR non è alto. Informa se lo Slave ha trasmesso l'Acknoledgement.
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_ADDR(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_ADDR, I2C_ERROR_TIMEOUT_ADDR, start_time);
	}

	LL_I2C_ClearFlag_ADDR(camera->I2C);



	// Riceviamo il dato a 8-bit

	// NACK terminerà la trasmissione
	LL_I2C_AcknowledgeNextData(camera->I2C, LL_I2C_NACK);

	//Aspettiamo che il dato venga ricevuto
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_RXNE(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_RXNE, I2C_ERROR_TIMEOUT_RXNE, start_time);
	}

	//Salviamo il dato
	*data_received = LL_I2C_ReceiveData8(camera->I2C);



	//Generiamo la Stop Condition
	LL_I2C_GenerateStopCondition(camera->I2C);

	//Aspettiamo che i'interfaccia I2C sia libera.
	start_time = HAL_GetTick();
	while(LL_I2C_IsActiveFlag_BUSY(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_BUSY, I2C_ERROR_TIMEOUT_BUSY, start_time);
	}

	return 0;

}





int HM01B0_Write_Reg(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, uint8_t value){

	uint8_t data[2];

	//Poniamo la parte alta del registro nella prima cella di "data"
	data[0] = (uint8_t) (reg>>8) & 0xFF;

	//Poniamo la parte bassa del registro nella seconda cella di "data"
	data[1] = (uint8_t) (reg) & 0xFF;


	//Generiamo la Start Condition
	LL_I2C_GenerateStartCondition(camera->I2C);

	//Salviamo l'istante corrente contato dal SysTick
	uint32_t start_time = HAL_GetTick();

	//Aspettiamo (con un Timeout) che il flag SB (Start Bit) sia alto.
	while(!LL_I2C_IsActiveFlag_SB(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_SB, I2C_ERROR_TIMEOUT_SB, start_time);
	}


	// Inviamo l'indirizzo a 7-bit dello Slave seguito da un bit di Write
	LL_I2C_TransmitData8(camera->I2C, (uint8_t)((camera->camera_address)<<1)| I2C_REQUEST_WRITE);

	//Aspettiamo (con un Timeout) fino a che il flag ADDR non è alto. Informa se lo Slave ha trasmesso l'Acknoledgement.
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_ADDR(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_ADDR, I2C_ERROR_TIMEOUT_ADDR, start_time);
	}

	//Puliamo il flag ADDR. L'hardware non lo fa in automatico
	LL_I2C_ClearFlag_ADDR(camera->I2C);



	//Inviamo la parte alta del registro
	LL_I2C_TransmitData8(camera->I2C, data[0]);

	/*
	 * Stavolta non aspettiamo il flag ADDR perchè l'hardware lo alza solo quando riceve l'Ack della trasmissione
	 * dell'indirizzo dello Slave
	 */
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_TXE(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_TXE, I2C_ERROR_TIMEOUT_TXE, start_time);
	}


	//Inviamo la parte bassa del registro
	LL_I2C_TransmitData8(camera->I2C, data[1]);


	start_time = HAL_GetTick();
		while(!LL_I2C_IsActiveFlag_TXE(camera->I2C)){
			I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_TXE, I2C_ERROR_TIMEOUT_TXE, start_time);
	}



	//Inviamo il valore da scrivere nel registro
	LL_I2C_TransmitData8(camera->I2C, value);



	// Aspettiamo (con un Timeout) che il flag BTF (Byte Transfer Finished) sia alto.
	// Ci assicuriamo dunque che il byte è stato trasmesso correttamente e l'ACK ricevuto.
	start_time = HAL_GetTick();
	while(!LL_I2C_IsActiveFlag_BTF(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_BTF, I2C_ERROR_TIMEOUT_BTF, start_time);
	}

	//Generiamo la Stop Condition
	LL_I2C_GenerateStopCondition(camera->I2C);

	//Aspettiamo che i'interfaccia I2C sia libera.
	start_time = HAL_GetTick();
	while(LL_I2C_IsActiveFlag_BUSY(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_BUSY, I2C_ERROR_TIMEOUT_BUSY, start_time);
	}

	return 0;

}
