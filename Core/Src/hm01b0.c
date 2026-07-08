/*
 * hm01b0.c
 *
 *  Created on: May 21, 2026
 *      Author: matteo-fiorenza
 */
#include "hm01b0.h"

volatile uint8_t double_buffer[RECEIVED_PIXELS_PER_ROW*2] __attribute__((section(".sram2_bss")));

volatile uint8_t buffer_A[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
volatile uint8_t buffer_B[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));
volatile uint8_t buffer_C[BYTES_PER_HEADER + RESOLUTION_TRANSMITTED] __attribute__((section(".sram1_bss")));

volatile uint16_t counter_received_rows = 0;


volatile uint16_t pixel_out = 0; 		//Rappresenta l'indice del pixel tra trasmettere

volatile uint8_t toggle_rows = 0;	// 0 = indici pari, 1 = indici dispari


volatile uint8_t* buffer_TX = 0;
volatile uint8_t* buffer_RX = buffer_A;
volatile uint8_t* buffer_READY = 0;


const struct sensor_reg hm01b0_324x324[] = {
    {0x0103, 0x0},
    {0x0100,0x00},
    {0x1003,0x08},
    {0x1007,0x08},
    {0x3044,0x0A},
    {0x3045,0x00},
    {0x3047,0x0A},
    {0x3050,0xC0},
    {0x3051,0x42},
    {0x3052,0x50},
    {0x3053,0x00},
    {0x3054,0x03},
    {0x3055,0xF7},
    {0x3056,0xF8},
    {0x3057,0x29},
    {0x3058,0x1F},
    {0x3059,0x1E},
    {0x3064,0x00},
    {0x3065,0x04},
    {0x1000,0x43},
    {0x1001,0x40},
    {0x1002,0x32},
    {0x0350,0x7F},
    {0x1006,0x01},
    {0x1008,0x00},
    {0x1009,0xA0},
    {0x100A,0x60},
    {0x100B,0x90},
    {0x100C,0x40},
    {0x3022,0x01},
    {0x1012,0x01},
    {0x2000,0x07},
    {0x2003,0x00},
    {0x2004,0x1C},
    {0x2007,0x00},
    {0x2008,0x58},
    {0x200B,0x00},
    {0x200C,0x7A},
    {0x200F,0x00},
    {0x2010,0xB8},
    {0x2013,0x00},
    {0x2014,0x58},
    {0x2017,0x00},
    {0x2018,0x9B},
    {0x2100,0x01},
    {0x2101,0x5F},
    {0x2102,0x0A},
    {0x2103,0x03},
    {0x2104,0x05},
    {0x2105,0x02},
    {0x2106,0x14},
    {0x2107,0x02},
    {0x2108,0x03},
    {0x2109,0x03},
    {0x210A,0x00},
    {0x210B,0x80},
    {0x210C,0x40},
    {0x210D,0x20},
    {0x210E,0x03},
    {0x210F,0x00},
    {0x2110,0x85},
    {0x2111,0x00},
    {0x2112,0xA0},
    {0x2150,0x03},
    {0x0340,0x01},
    {0x0341,0x7A},
    {0x0342,0x01},
    {0x0343,0x77},
    {0x3010,0x00},  //bit[0] 1 enable QVGA
    {0x0383,0x01},
    {0x0387,0x01},
    {0x0390,0x00},
    {0x3011,0x70},
    {0x3059,0x22},
    {0x3060,0x30},
    {0x0101,0x01},
    {0x0104,0x01},
    //{0x0390,0x03},  //1/4 binning
    //{0x0383,0x03},
    //{0x0387,0x03},
    //{0x1012,0x03},
    {0x0100,0x01},
};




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



	// Inviamo l'indirizzo a 7-bit dello Slave seguito da un bit di Read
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

	//Aspettiamo che l'interfaccia I2C sia libera.
	start_time = HAL_GetTick();
	while(LL_I2C_IsActiveFlag_BUSY(camera->I2C)){
		I2C_MANAGE_TIMEOUT(camera->I2C, I2C_TIMEOUT_BUSY, I2C_ERROR_TIMEOUT_BUSY, start_time);
	}

	return 0;

}


/*
 * Ritorna 0 se non ci sono stati errori. Altrimenti ritorna l'indice del registro in cui si è verificato l'errore.
 * - reg_list = puntatore ad un array di sensor_reg
 */
int HM01B0_Write_RegsList(struct HM01B0_HandlerTypeDef* camera, const struct sensor_reg* reg_list, int list_dim){

	int err = 0;

	for(int i = 0; i < list_dim; i++){

		err = HM01B0_Write_Reg(camera, (uint16_t) reg_list[i].reg, (uint8_t) reg_list[i].val);

		if( err != 0 ) return (i + 1);

	}

	return 0;
}

/*
 * Per settare un determinato bit di un registro.
 * - bit_number: intero da 0 a 7 che indica il bit da settare
 */
int HM01B0_SetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number){
	int err = 0;
	uint8_t data = 0;

	err = HM01B0_Read_Reg(camera, reg, &data);

	if(err != 0) return err;

	data = data | (uint8_t)( 1 << (bit_number) );	//Prendiamo il dato letto dal registro e ci facciamo l'OR Bit-Wise in base al bit che vogliamo settare

	err = HM01B0_Write_Reg(camera, (uint16_t) reg, (uint8_t) data);

	return err;
}

/*
 * Per resettare un determinato bit di un registro.
 * - bit_number: intero da 0 a 7 che indica il bit da resettare
 */
int HM01B0_ResetBit(struct HM01B0_HandlerTypeDef* camera, uint16_t reg, int bit_number){
	int err = 0;
	uint8_t data = 0;

	err = HM01B0_Read_Reg(camera, reg, &data);

	if(err != 0) return err;

	data = data & ~(uint8_t)( 1 << (bit_number) );	//Prendiamo il dato letto dal registro e ci facciamo l'AND Bit-Wise in base al bit che vogliamo settare

	err = HM01B0_Write_Reg(camera, (uint16_t) reg, (uint8_t) data);

	return err;
}


/*
 * Accendiamo la camera in modalità Streaming_1 e con un interfaccia 1-bit
 */
int HM01B0_EnableCam(struct HM01B0_HandlerTypeDef* camera){

	int err = 0;

	//Eseguiamo un Software Reset della camera
	err = HM01B0_ResetBit(camera, REG_SW_RESET, 0);
	if( err != 0 ) return err;

	//Implementiamo un timer dopo il SW Reset
	uint32_t start_time_us = camera->TIMER->CNT;
	while( (uint32_t)( camera->TIMER->CNT - start_time_us ) <= TIMER_SW_RESET_US ) {}


	/*
	 * La camera di default pensa di trasmettere con interfaccia ad 8-bit.
	 * Perciò la frequenza di uscita dei bit non è quella dell'oscillatore sul PCB (MCLK) ma viene scalata.
	 * Dobbiamo quindi attivare la trasmissione seriale. Per farlo occorre configurare la frequenza di lavoro
	 * di Sensor Core e di Sensor Register come specifica il datasheet, e attivare la trasmissione seriale.
	 */


/*
	//Impostiamo la modalità MCLK
	err = HM01B0_SetBit(camera, REG_ANA_REGISTER_17, 0);
	if( err != 0 ) return err;
*/


	//Configuriamo il Clock Divider del sistema della camera a /8, settando [1:0] del registro OSC_CLK_DIV a '00'
	err = HM01B0_ResetBit(camera, REG_OSC_CLK_DIV, 0);
	if( err != 0 ) return err;

	err = HM01B0_ResetBit(camera, REG_OSC_CLK_DIV, 1);
	if( err != 0 ) return err;

	//Configuriamo il Clock Divider dei registri della camera a /1, settando [3:2] del registro OSC_CLK_DIV a '10'
	err = HM01B0_ResetBit(camera, REG_OSC_CLK_DIV, 2);
	if( err != 0 ) return err;

	err = HM01B0_SetBit(camera, REG_OSC_CLK_DIV, 3);
	if( err != 0 ) return err;


	//Attiviamo la trasmissione seriale, settando il bit 5 del registro BIT_CONTROL
	err = HM01B0_SetBit(camera, REG_BIT_CONTROL, 5);
	if( err != 0 ) return err;

	//Disattiviamo l'interfaccia di trasmissione a 4-bit, resettando il bit 6 del registro BIT_CONTROL
	err = HM01B0_ResetBit(camera, REG_BIT_CONTROL, 6);
	if( err != 0 ) return err;


	//Attiviamo il Gated Clock
	err = HM01B0_SetBit(camera, REG_OSC_CLK_DIV, 5);
	if( err != 0 ) return err;


	//Abilitiamo lo Streaming, settando il bit 0 del registro MODE_SELECT
	err = HM01B0_SetBit(camera, REG_MODE_SELECT, 0);



	return err;
}




int HM01B0_EnableTestPatternMode(struct HM01B0_HandlerTypeDef* camera){
	int err = 0;


	//Disabilitiamo la Black Level Correction
	err = HM01B0_ResetBit(camera, REG_BLACK_LEVEL_CORRECTION, 0);
	if( err != 0 ) return err;

	//Disabilitiamo l'Automatic Exposure del blocco AEG (Automatic Exposure Gain)
	err = HM01B0_ResetBit(camera, REG_AUTOMATIC_EXPOSURE_CTRL, 0);
	if( err != 0 ) return err;

	//Disabilitiamo l'Automatic Exposure del blocco STAT (Statistic)
	err = HM01B0_ResetBit(camera, REG_STATISTIC_CTRL, 0);
	if( err != 0 ) return err;



	//Finora abbiamo cambiato la configurazione di default dei registri.
	//Adesso, invece, impostiamo i registri che di default sarebbero già corretti,
	//ma magari sono stati modificati precedentemente dall'utente

	//Forziamo il Digital Gain a 1x (nessun moltiplicatore)
	//Scriviamo 0x01 nel registro alto di DIGITAL_GAIN, e 0x00 nel registro basso
	err = HM01B0_Write_Reg(camera, REG_DIGITAL_GAIN_H, 0x01);
	if( err != 0 ) return err;

	err = HM01B0_Write_Reg(camera, REG_DIGITAL_GAIN_L, 0x00);
	if( err != 0 ) return err;

	//Forziamo l'Analog Gain a 1x (nessun moltiplicatore)
	err = HM01B0_Write_Reg(camera, REG_ANALOG_GAIN, 0x00);



	//Attiviamo la modalità Test Pattern
	err = HM01B0_SetBit(camera, REG_TEST_PATTERN_MODE, 0);
	if( err != 0 ) return err;

	//Configuriamo la modalità "Walking 1"
	err = HM01B0_SetBit(camera, REG_TEST_PATTERN_MODE, 4);
	if( err != 0 ) return err;


	return err;

}



int HM01B0_SetupReceivingDMA(struct HM01B0_HandlerTypeDef* camera){


	//Disabilitiamo lo Stream
	LL_DMA_DisableStream(camera->DMA, camera->DMA_ReceivingStream);

	//Attendiamo che lo Stream sia effettivamente spento prima di effettuare configurazioni, implementando il Timeout
	uint32_t start_time_ms = HAL_GetTick();
	while( LL_DMA_IsEnabledStream(camera->DMA, camera->DMA_ReceivingStream) ){
		MANAGE_TIMEOUT_SYSTICK(DMA_PREP_TIMEOUT_MS, DMA_PREP_ERROR_TIMEOUT, start_time_ms);

	}

	//Puliamo i flag
	LL_DMA_ClearFlag_HT2(camera->DMA);
	LL_DMA_ClearFlag_TC2(camera->DMA);
	LL_DMA_ClearFlag_TE2(camera->DMA);
	LL_DMA_ClearFlag_DME2(camera->DMA);
	LL_DMA_ClearFlag_FE2(camera->DMA);


	//Configuriamo sorgente e destinazione del trasferimento
	LL_DMA_SetM2MSrcAddress(camera->DMA, camera->DMA_ReceivingStream, (uint32_t) &(camera->SPI->DR));
	LL_DMA_SetM2MDstAddress(camera->DMA, camera->DMA_ReceivingStream, (uint32_t) camera->receiving_double_buffer);

	//Scriviamo il numero di dati da trasferire nel registro NDTR
	LL_DMA_SetDataLength(camera->DMA, camera->DMA_ReceivingStream, (uint32_t) (RECEIVED_PIXELS_PER_ROW * 2));



	//Attiviamo gli interrupt desiderati

	//LL_DMA_EnableIT_HT(camera->DMA, camera->DMA_ReceivingStream);
	LL_DMA_EnableIT_TC(camera->DMA, camera->DMA_ReceivingStream);
	//LL_DMA_EnableIT_TE(camera->DMA, camera->DMA_ReceivingStream);
	//LL_DMA_EnableIT_DME(camera->DMA, camera->DMA_ReceivingStream);
	//LL_DMA_EnableIT_FE(camera->DMA, camera->DMA_ReceivingStream);


	return PREPARATION_OK;
}



int HM01B0_SetupSPI(struct HM01B0_HandlerTypeDef* camera){

	uint32_t dummy_read;


	//Prima di disattivare la SPI, dobbiamo accertarci di disabilitare lo Stream del DMA a cui è connessa. Vedi "Reference Manual", sezione 10.3.17
	LL_DMA_DisableStream(camera->DMA, camera->DMA_ReceivingStream);

	//Attendiamo che lo Stream sia effettivamente spento, implementando il Timeout
	uint32_t start_time_ms = HAL_GetTick();
	while( LL_DMA_IsEnabledStream(camera->DMA, camera->DMA_ReceivingStream) ){
		MANAGE_TIMEOUT_SYSTICK(DMA_PREP_TIMEOUT_MS, DMA_PREP_ERROR_TIMEOUT, start_time_ms);

	}


	//Disabilitiamo la SPI, resettando la FSM interna
	LL_SPI_Disable(camera->SPI);

	//Controllo del Flag BSY (Busy), con implementazione del Timeout. Vedi "Reference Manual", sezione 28.3.8
	start_time_ms = HAL_GetTick();
	while( LL_SPI_IsActiveFlag_BSY(camera->SPI) ){
		MANAGE_TIMEOUT_SYSTICK(SPI_PREP_TIMEOUT_MS, SPI_PREP_ERROR_TIMEOUT, start_time_ms);
	}


	//Puliamo il Flag OVR (Overrun)
	LL_SPI_ClearFlag_OVR(camera->SPI);


	//Puliamo eventualmente il Data Register, così da abbassare il flag RXNE
	if(LL_SPI_IsActiveFlag_RXNE(camera->SPI)){
		dummy_read = camera->SPI->DR;
		(void) dummy_read;	//per evitare warning del compilatore
	}


	//Abilitiamo gli interrupt desiderati

	//LL_SPI_EnableIT_RXNE(camera->SPI);
	//LL_SPI_EnableIT_ERR(camera->SPI);


	//Attiviamo le DMA Request che verranno generate quando il Data Register è pieno
	LL_SPI_EnableDMAReq_RX(camera->SPI);


	return PREPARATION_OK;

}


int HM01B0_SetupEXTI(struct HM01B0_HandlerTypeDef* camera){

	//Disabilita l'interrupt della linea EXTI
	LL_EXTI_DisableIT_0_31(camera->VSYNC_Pin);

	//Pulisci il flag pendente nell'EXTI
	LL_EXTI_ClearFlag_0_31(camera->VSYNC_Pin);

	counter_received_rows = 0;

	return PREPARATION_OK;

}


int HM01B0_ReceiveInit(struct HM01B0_HandlerTypeDef* camera){

	int err = 0;

	err = HM01B0_SetupReceivingDMA(camera);
	if( err != 0 ) return err;

	err = HM01B0_SetupSPI(camera);
	if( err != 0 ) return err;

	err = HM01B0_SetupEXTI(camera);
	if( err != 0 ) return err;

	err = HM01B0_EnableCam(camera);
	if( err != 0 ) return err;



	//Aspettiamo che VSYNC vada alto. Sta per iniziare la trasmissione della prima riga
	uint32_t start_time_us = camera->TIMER->CNT;
	while( LL_GPIO_IsInputPinSet(camera->VSYNC_GPIO, camera->VSYNC_Pin) == 0 ){
		MANAGE_TIMEOUT_TIMER(VSYNC_H_TIMEOUT_US, VSYNC_ERROR_TIMEOUT, start_time_us);
	}


	//Aspettiamo che VSYNC vada basso. Vuol dire che è iniziato il Vertical Blanking o ci siamo già
	start_time_us = camera->TIMER->CNT;
	while( LL_GPIO_IsInputPinSet(camera->VSYNC_GPIO, camera->VSYNC_Pin) != 0 ){
		MANAGE_TIMEOUT_TIMER(VSYNC_L_TIMEOUT_US, VSYNC_ERROR_TIMEOUT, start_time_us);
	}





	//Attiviamo l'interrupt EXTI, lo Stream del DMA e la SPI prima che inizi la trasmissione della prima riga
	LL_EXTI_EnableIT_0_31(camera->VSYNC_Pin);

	LL_DMA_EnableStream(camera->DMA, camera->DMA_ReceivingStream);

	LL_SPI_Enable(camera->SPI);




	return err;

}


volatile uint8_t* HM01B0_WhoIsFree(){

	if( (buffer_A == buffer_TX) || (buffer_A == buffer_READY) ){

		if( (buffer_B == buffer_TX) || (buffer_B == buffer_READY) ) {
			return buffer_C;
		}
		else return buffer_B;


	} else return buffer_A;


}




int HM01B0_SetupTransmittingDMA(struct HM01B0_HandlerTypeDef* camera){


	//Disabilitiamo lo Stream
	LL_DMA_DisableStream(camera->DMA, camera->DMA_TransmittingStream);

	//Attendiamo che lo Stream sia effettivamente spento prima di effettuare configurazioni, implementando il Timeout
	uint32_t start_time_ms = HAL_GetTick();
	while( LL_DMA_IsEnabledStream(camera->DMA, camera->DMA_TransmittingStream ) ){
		MANAGE_TIMEOUT_SYSTICK(DMA_PREP_TIMEOUT_MS, DMA_PREP_ERROR_TIMEOUT, start_time_ms);

	}

	//Puliamo i flag
	LL_DMA_ClearFlag_HT6(camera->DMA);
	LL_DMA_ClearFlag_TC6(camera->DMA);
	LL_DMA_ClearFlag_TE6(camera->DMA);
	LL_DMA_ClearFlag_DME6(camera->DMA);
	LL_DMA_ClearFlag_FE6(camera->DMA);


	//Configuriamo sorgente e destinazione del trasferimento
	LL_DMA_SetMemoryAddress(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) buffer_READY);		//solo la prima volta impostiamo buffer_READY come sorgente
	LL_DMA_SetPeriphAddress(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) &(camera->UART->DR));

	//Scriviamo il numero di dati da trasferire nel registro NDTR
	LL_DMA_SetDataLength(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) (RESOLUTION_TRANSMITTED + BYTES_PER_HEADER));



	//Attiviamo gli interrupt desiderati

	//LL_DMA_EnableIT_HT(camera->DMA, camera->DMA_TransmittingStream);
	//LL_DMA_EnableIT_TC(camera->DMA, camera->DMA_TransmittingStream);
	//LL_DMA_EnableIT_TE(camera->DMA, camera->DMA_TransmittingStream);
	//LL_DMA_EnableIT_DME(camera->DMA, camera->DMA_TransmittingStream);
	//LL_DMA_EnableIT_FE(camera->DMA, camera->DMA_TransmittingStream);


	return PREPARATION_OK;
}



int HM01B0_SetupUART(struct HM01B0_HandlerTypeDef* camera){

	//Prima di resettare la UART, verifichiamo che la precedente trasmissione sia conclusa, monitorando il flag TC (Transfer Complete)
	uint32_t start_time_us = camera->TIMER->CNT;
	while( LL_USART_IsActiveFlag_TC(camera->UART) == 0 ){
		MANAGE_TIMEOUT_TIMER(UART_TIMEOUT_US, UART_ERROR_TIMEOUT, start_time_us);
	}

	LL_USART_Disable(camera->UART);

	start_time_us = camera->TIMER->CNT;
	while( LL_USART_IsEnabled(camera->UART) ){
		MANAGE_TIMEOUT_TIMER(UART_TIMEOUT_US, UART_ERROR_TIMEOUT, start_time_us);
	}


	//Attiviamo la UART
	LL_USART_Enable(camera->UART);


	//Attiviamo le richieste DMA
	LL_USART_EnableDMAReq_TX(camera->UART);

	//Puliamo il flag TC. Solo dopo sarà possibile attivare il canale del DMA; si veda sezione 30.3.13 del "Reference Manual"
	LL_USART_ClearFlag_TC(camera->UART);


	return PREPARATION_OK;


}




int HM01B0_TransmitInit(struct HM01B0_HandlerTypeDef* camera){

	int err = 0;

	uint8_t byte_0 = (uint8_t) (camera->header);				//scriviamo il byte basso dell'header (0x55 di default) in byte_0
	uint8_t byte_1 = (uint8_t) ((camera->header) >> 8);			//scriviamo il byte alto dell'header (0xAA di default) in byte_1

	//Scriviamo gli header in tutti i buffer
	buffer_A[0] = byte_0;
	buffer_A[1] = byte_1;

	buffer_B[0] = byte_0;
	buffer_B[1] = byte_1;

	buffer_C[0] = byte_0;
	buffer_C[1] = byte_1;


	//Aspettiamo che ci sia almeno un buffer pronto (READY) per essere trasmesso.
	uint32_t start_time_us = camera->TIMER->CNT;
	while( buffer_READY == 0 ){
		MANAGE_TIMEOUT_TIMER(BUFFER_READY_TIMEOUT_US, BUFFER_READY_ERROR_TIMEOUT, start_time_us);
	}


	err = HM01B0_SetupUART(camera);
	if( err != 0 ) return err;


	err = HM01B0_SetupTransmittingDMA(camera);
	if( err != 0 ) return err;


	//Attiviamo prima l'interrupt di TC del DMA e poi lo Stream del DMA.
	LL_DMA_EnableIT_TC(camera->DMA, camera->DMA_TransmittingStream);

	LL_DMA_EnableStream(camera->DMA, camera->DMA_TransmittingStream);


	return err;

}




int HM01B0_UpdateTransmittingDMA(struct HM01B0_HandlerTypeDef* camera){

	//Puliamo il flag TC
	LL_DMA_ClearFlag_TC6(camera->DMA);


	//Configuriamo sorgente e destinazione del trasferimento
	LL_DMA_SetMemoryAddress(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) buffer_TX);
	LL_DMA_SetPeriphAddress(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) &(camera->UART->DR));

	//Scriviamo il numero di dati da trasferire nel registro NDTR
	LL_DMA_SetDataLength(camera->DMA, camera->DMA_TransmittingStream, (uint32_t) (RESOLUTION_TRANSMITTED + BYTES_PER_HEADER));



	//Attiviamo l'interrupt di TC
	LL_DMA_EnableIT_TC(camera->DMA, camera->DMA_TransmittingStream);


	LL_DMA_EnableStream(camera->DMA, camera->DMA_TransmittingStream);

	return 0;
}
