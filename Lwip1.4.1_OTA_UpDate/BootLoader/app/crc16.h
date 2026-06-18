#ifndef _CRC16_H_
#define _CRC16_H_

#include <stdint.h>
#include <stddef.h>

uint16_t xmodem_crc16(uint8_t *data, uint16_t length);

#endif
