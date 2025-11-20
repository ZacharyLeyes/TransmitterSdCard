#ifndef INC_NRF24L01_H_
#define INC_NRF24L01_H_

// Function Prototypes

// Single-byte register write
void nrf24_WriteReg(uint8_t Register, uint8_t data);

// Multi-byte register write
void nrf24_WriteRegMulti(uint8_t Register, uint8_t *data, int size);

// Multi-byte register read
void nrf24_ReadRegMulti(uint8_t Register, uint8_t *data, int size);

// Single-byte register read
uint8_t nrf24_ReadReg(uint8_t Register);

// Send single-byte SPI command
void nrfCommand(uint8_t cmd);

// Configure NRF24L01 registers
void configure(void);

// Set transceiver to TX mode
void tx_mode(uint8_t *address, uint8_t channel);

// Transmit payload data
uint8_t nrf24_transmit(uint8_t *data);

//Check if fifo is clear for reciever
uint8_t isDataAvailable (int pipenum);

// sets up rx mode
void rx_mode (uint8_t *address, uint8_t channel);

// Receives data;
void nrf24_Receive (uint8_t *data);

// CE (Chip Enable) pin control
void CE_Select(void);
void CE_Unselect(void);

// CSN (Chip Select Not) pin control
void CSN_Select(void);
void CSN_Unselect(void);

//Commands
#define R_REGISTER    0x00
#define W_REGISTER    0x20
#define REGISTER_MASK 0x1F
#define ACTIVATE      0x50
#define R_RX_PL_WID   0x60
#define R_RX_PAYLOAD  0x61
#define W_TX_PAYLOAD  0xA0
#define W_ACK_PAYLOAD 0xA8
#define FLUSH_TX      0xE1
#define FLUSH_RX      0xE2
#define REUSE_TX_PL   0xE3
#define NOP           0xFF


// Register map
#define CONFIG      0x00
#define EN_AA       0x01
#define EN_RXADDR   0x02
#define SETUP_AW    0x03
#define SETUP_RETR  0x04
#define RF_CH       0x05
#define RF_SETUP    0x06
#define STATUS      0x07
#define OBSERVE_TX  0x08
#define CD          0x09
#define RX_ADDR_P0  0x0A
#define RX_ADDR_P1  0x0B
#define RX_ADDR_P2  0x0C
#define RX_ADDR_P3  0x0D
#define RX_ADDR_P4  0x0E
#define RX_ADDR_P5  0x0F
#define TX_ADDR     0x10
#define RX_PW_P0    0x11
#define RX_PW_P1    0x12
#define RX_PW_P2    0x13
#define RX_PW_P3    0x14
#define RX_PW_P4    0x15
#define RX_PW_P5    0x16
#define FIFO_STATUS 0x17
#define DYNPD	    0x1C
#define FEATURE	    0x1D

// GPIO control
void CE_Select(void);
void CE_Unselect(void);
void CSN_Select(void);
void CSN_Unselect(void);


#endif /* INC_NRF24_H_ */

