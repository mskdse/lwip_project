#include "crc16.h"

// 计算 XModem CRC（即 CRC-16-CCITT 初始值为 0x0000）
uint16_t xmodem_crc16(uint8_t *data, uint16_t length) 
{
    uint16_t crc = 0x0000;
    for (uint16_t i = 0; i < length; ++i) {
        crc ^= ((uint16_t)data[i]) << 8;
        for (uint8_t j = 0; j < 8; ++j) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}
