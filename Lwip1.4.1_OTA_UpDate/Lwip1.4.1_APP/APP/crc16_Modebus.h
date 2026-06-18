#ifndef _CRC16_MODEBUS_H_
#define _CRC16_MODEBUS_H_

#include <stdint.h>
#include <stddef.h>

uint16_t crc16_modbus(const uint8_t* data, uint32_t len);

#endif
