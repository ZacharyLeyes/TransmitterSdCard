
#include "stm32f4xx_hal.h"
#include "nrf24.h"

extern SPI_HandleTypeDef hspi3;

#define NRF24_SPI &hspi3

#define NRF24_CE_PORT GPIOC
#define NRF24_CE_PIN GPIO_PIN_2

#define NRF24_CSN_PORT GPIOC
#define NRF24_CSN_PIN GPIO_PIN_0


/* Notes
 writeReg/readReg only when in standby mode
 least significant byte comes first if registers are multi byte

 */


void nrf24_WriteReg (uint8_t Register, uint8_t data) {

	uint8_t buff[2];
	buff[0] = Register | 0b00100000;
	buff[1] = data;

	// Pulls CSN low = talk to slave device

	// HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, 0);

	CSN_Select();

	HAL_SPI_Transmit(NRF24_SPI, buff, 2, 1000); //pointer to spi handle structure, pointer to buffer, size of bytes, max time

	CSN_Unselect();

}


void nrf24_WriteRegMulti (uint8_t Register, uint8_t *data, int size) {
	uint8_t buff[2];
	buff[0] = Register | 0b00100000;
	// buff[1] = data;

	// Pulls CSN low = talk to slave device

	// HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, 0);

	CSN_Select();

	HAL_SPI_Transmit(NRF24_SPI, buff, 1, 100);
	HAL_SPI_Transmit(NRF24_SPI, data, size, 100);

	CSN_Unselect();
}


// *data pointer = where you want to store the data, size = number of bytes you want to read
void nrf24_ReadRegMulti (uint8_t Register, uint8_t *data, int size) {
	CSN_Select();

	HAL_SPI_Transmit(NRF24_SPI, &Register, 1, 100);
	HAL_SPI_Receive(NRF24_SPI, data, size, 1000);

	CSN_Unselect();


}

// configures nrf24
void configure() {
	CE_Unselect();

	// sets up registers
	nrf24_WriteReg(CONFIG, 0); // sets up CRC and EN_AA/shockburst crc is forced high when EN_AA is high
	nrf24_WriteReg(EN_AA, 0); // turns on shockburst
	nrf24_WriteReg(EN_RXADDR, 0); // disable pipes
	nrf24_WriteReg(SETUP_AW, 0x03); // 5 bytes for tx/rx address
	nrf24_WriteReg(SETUP_RETR, 0); // controls number of retransmissions for AA (auto acknownledgment)
	nrf24_WriteReg(RF_CH, 0); // channel number
	nrf24_WriteReg(RF_SETUP, 0b00001110); // sets data rate and power (bits 1 to 3) 2Mbps data rate

	CE_Select();
}



void tx_mode(uint8_t *address, uint8_t channel) {
	CE_Unselect();

	nrf24_WriteReg(RF_CH, channel); // sets frequency

	nrf24_WriteRegMulti(TX_ADDR, address, 5); // Set RX_ADDR_P0 equal to this address to handle automatic acknowledge

	// power up 1st bit in config reg = 1
	uint8_t config = nrf24_ReadReg(CONFIG);
	config |= (1 << 1);     // PWR_UP = 1
	config &= ~(1 << 0);    // PRIM_RX = 0
	nrf24_WriteReg(CONFIG, config);
	CE_Select();
}


uint8_t nrf24_ReadReg(uint8_t Register) {
	CSN_Select();

	uint8_t data = 0;
	HAL_SPI_Transmit(NRF24_SPI, &Register, 1, 100);
	HAL_SPI_Receive(NRF24_SPI, &data, 1, 100);

	CSN_Unselect();
	return data;
}

//transmit data
uint8_t nrf24_transmit (uint8_t *data) {
	uint8_t cmdtosend = 0;

	CSN_Select();

	// Payload command
	cmdtosend = W_TX_PAYLOAD;
	HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 100);

	//send payload
	HAL_SPI_Transmit(NRF24_SPI, data, 32, 1000);

	CSN_Unselect();

	HAL_Delay(1);

	uint8_t fifostatus = nrf24_ReadReg(FIFO_STATUS);

	// check the fourth bit of FIFO_STATUS to know if the TX fifo is empty
	if ((fifostatus&(1<<4)) && (!(fifostatus&(1<<3))))
	{
		cmdtosend = FLUSH_TX;
		nrfCommand(cmdtosend);

//		// reset FIFO_STATUS
//		nrf24_reset(FIFO_STATUS);

		return 1;
	}

	return 0;
}

void rx_mode (uint8_t *address, uint8_t channel) {
	// disable the chip before configuring the device
	CE_Unselect();

	nrf24_WriteReg(RF_CH, channel);  // select the channel

	uint8_t en_rxaddr = nrf24_ReadReg(EN_RXADDR);
	en_rxaddr = en_rxaddr | (1<<1);
	nrf24_WriteReg(EN_RXADDR, en_rxaddr);


	nrf24_WriteRegMulti(RX_ADDR_P1, address, 5);  // Write the Pipe1 address

	nrf24_WriteReg (RX_PW_P1, 32);   // 32 bit payload size for pipe 2


	// power up the device in Rx mode
	uint8_t config = nrf24_ReadReg(CONFIG);
	config = config | (1<<1) | (1<<0);
	nrf24_WriteReg(CONFIG, config);

	// Enable the chip after configuring the device
	CE_Select();
}

uint8_t isDataAvailable (int pipenum) {
	uint8_t status = nrf24_ReadReg(STATUS);

	if ((status&(1<<6))&&(status&(pipenum<<1))) {

		nrf24_WriteReg(STATUS, (1<<6));

		return 1;
	}

	return 0;
}

void nrf24_Receive (uint8_t *data) {
	uint8_t cmdtosend = 0;

	// select the device
	CSN_Select();

	// payload command
	cmdtosend = R_RX_PAYLOAD;
	HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 100);

	// Receive the payload
	HAL_SPI_Receive(NRF24_SPI, data, 32, 1000);

	// Unselect the device
	CSN_Unselect();

	HAL_Delay(1);

	cmdtosend = FLUSH_RX;
	nrfCommand(cmdtosend);
}


void nrfCommand(uint8_t cmd) {
	CSN_Select();

	HAL_SPI_Transmit(NRF24_SPI,&cmd, 1, 100);

	CSN_Unselect();
}


void CE_Select() {
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, 1);
}


void CE_Unselect() {
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, 0);
}


// pulls low to activate
void CSN_Select() {
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, 0);
}

void CSN_Unselect() {
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, 1);
}





