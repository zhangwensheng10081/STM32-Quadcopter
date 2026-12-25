#ifndef INT_NRF24L01_H
#define INT_NRF24L01_H

#include <stdint.h>

#define NRF24_CHANNEL       40
#define NRF24_PAYLOAD_SIZE  17

uint8_t Int_NRF24L01_Init(void);
uint8_t Int_NRF24L01_TxPacket(const uint8_t *payload);
uint8_t Int_NRF24L01_RxPacket(uint8_t *payload);

#endif
