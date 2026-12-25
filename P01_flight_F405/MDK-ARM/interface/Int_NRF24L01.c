/* 使用 SPI 配置管道 0，固定长度收发，发送超时后尝试恢复接收。 */
#include "Int_NRF24L01.h"
#include "spi.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

enum {
    REG_CONFIG = 0x00, REG_EN_AA = 0x01, REG_EN_RXADDR = 0x02,
    REG_SETUP_AW = 0x03, REG_SETUP_RETR = 0x04, REG_RF_CH = 0x05,
    REG_RF_SETUP = 0x06, REG_STATUS = 0x07, REG_RX_ADDR_P0 = 0x0A,
    REG_TX_ADDR = 0x10, REG_RX_PW_P0 = 0x11, REG_FIFO_STATUS = 0x17,
    CMD_W_REGISTER = 0x20, CMD_R_RX_PAYLOAD = 0x61, CMD_W_TX_PAYLOAD = 0xA0,
    CMD_FLUSH_TX = 0xE1, CMD_FLUSH_RX = 0xE2,
    IRQ_RX_DR = 0x40, IRQ_TX_DS = 0x20, IRQ_MAX_RT = 0x10,
    RX_EMPTY_MASK = 0x01, CONFIG_TX = 0x0E, CONFIG_RX = 0x0F
};

static const uint8_t address[5] = {0x0A, 0x01, 0x06, 0x1E, 0x01};

static void ce(GPIO_PinState level)
{
    HAL_GPIO_WritePin(NRF_CE_GPIO_Port, NRF_CE_Pin, level);
}

static uint8_t transfer(uint8_t cmd, const uint8_t *src, uint8_t *dst, uint8_t len)
{
    uint8_t tx[1 + NRF24_PAYLOAD_SIZE], rx[1 + NRF24_PAYLOAD_SIZE];
    HAL_StatusTypeDef result;
    if (len > NRF24_PAYLOAD_SIZE) return 1;
    tx[0] = cmd;
    if (src != NULL) memcpy(tx + 1, src, len);
    else memset(tx + 1, 0xFF, len);

    HAL_GPIO_WritePin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin, GPIO_PIN_RESET);
    result = HAL_SPI_TransmitReceive(&hspi1, tx, rx, len + 1U, 2U);
    HAL_GPIO_WritePin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin, GPIO_PIN_SET);
    if (result != HAL_OK || (rx[0] & 0x80U)) return 1;
    if (dst != NULL) memcpy(dst, rx + 1, len);
    return 0;
}

static uint8_t write_reg(uint8_t reg, uint8_t value)
{
    return transfer(CMD_W_REGISTER | reg, &value, NULL, 1);
}

static uint8_t enter_rx(void)
{
    if (write_reg(REG_CONFIG, CONFIG_RX)) return 1;
    ce(GPIO_PIN_SET);
    return 0;
}

uint8_t Int_NRF24L01_Init(void)
{
    uint8_t check[sizeof(address)];
    uint8_t value;
    ce(GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SPI1_NSS_GPIO_Port, SPI1_NSS_Pin, GPIO_PIN_SET);
    HAL_Delay(110);
    if (write_reg(REG_CONFIG, 0x0C) ||
        write_reg(REG_SETUP_AW, 0x03) ||
        write_reg(REG_EN_RXADDR, 0x01) ||
        write_reg(REG_EN_AA, 0x01) ||
        write_reg(REG_SETUP_RETR, 0x1A) ||
        write_reg(REG_RF_CH, NRF24_CHANNEL) ||
        write_reg(REG_RF_SETUP, 0x07) ||
        write_reg(REG_RX_PW_P0, NRF24_PAYLOAD_SIZE) ||
        transfer(CMD_W_REGISTER | REG_TX_ADDR, address, NULL, sizeof(address)) ||
        transfer(CMD_W_REGISTER | REG_RX_ADDR_P0, address, NULL, sizeof(address)) ||
        transfer(REG_TX_ADDR, NULL, check, sizeof(check)) ||
        memcmp(check, address, sizeof(address)) ||
        transfer(REG_RX_ADDR_P0, NULL, check, sizeof(check)) ||
        memcmp(check, address, sizeof(address)) ||
        transfer(CMD_FLUSH_RX, NULL, NULL, 0) ||
        transfer(CMD_FLUSH_TX, NULL, NULL, 0) ||
        write_reg(REG_STATUS, IRQ_RX_DR | IRQ_TX_DS | IRQ_MAX_RT) ||
        write_reg(REG_CONFIG, CONFIG_RX)) return 1;

    HAL_Delay(5);
    if (transfer(REG_CONFIG, NULL, &value, 1) || value != CONFIG_RX ||
        transfer(REG_RF_CH, NULL, &value, 1) || value != NRF24_CHANNEL ||
        transfer(REG_RX_PW_P0, NULL, &value, 1) || value != NRF24_PAYLOAD_SIZE) return 1;
    ce(GPIO_PIN_SET);
    return 0;
}

uint8_t Int_NRF24L01_RxPacket(uint8_t *payload)
{
    uint8_t fifo;

    if (transfer(REG_FIFO_STATUS, NULL, &fifo, 1) || (fifo & RX_EMPTY_MASK)) return 1;
    if (transfer(CMD_R_RX_PAYLOAD, NULL, payload, NRF24_PAYLOAD_SIZE)) return 1;
    return write_reg(REG_STATUS, IRQ_RX_DR);
}

uint8_t Int_NRF24L01_TxPacket(const uint8_t *payload)
{
    uint8_t status, failed = 1;
    TickType_t start;
    ce(GPIO_PIN_RESET);
    if (write_reg(REG_CONFIG, CONFIG_TX) ||
        write_reg(REG_STATUS, IRQ_TX_DS | IRQ_MAX_RT) ||
        transfer(CMD_FLUSH_TX, NULL, NULL, 0) ||
        transfer(CMD_W_TX_PAYLOAD, payload, NULL, NRF24_PAYLOAD_SIZE)) goto done;

    start = xTaskGetTickCount();
    ce(GPIO_PIN_SET);
    do {
        if (transfer(REG_STATUS, NULL, &status, 1) || (status & IRQ_MAX_RT)) break;
        if (status & IRQ_TX_DS) {
            failed = 0;
            break;
        }
        vTaskDelay(1);
    } while ((TickType_t)(xTaskGetTickCount() - start) < pdMS_TO_TICKS(12));

done:
    ce(GPIO_PIN_RESET);
    if (failed) (void)transfer(CMD_FLUSH_TX, NULL, NULL, 0);
    if (write_reg(REG_STATUS, IRQ_TX_DS | IRQ_MAX_RT)) failed = 1;
    if (enter_rx()) failed = 1;
    return failed;
}
