#ifndef LWIP_ARCH_CC_H
#define LWIP_ARCH_CC_H

#include <stdint.h>

/* Define platform endianness */
#define LITTLE_ENDIAN 1234
#define BIG_ENDIAN    4321

#define BYTE_ORDER LITTLE_ENDIAN

/* Compiler specific packing macros for Keil ARM */

/* 结构体开始标记 */
#define PACK_STRUCT_BEGIN __packed

/* 结构体中成员声明 */
#define PACK_STRUCT_FIELD(x) x

/* 结构体后标记，Keil中不需要 */
#define PACK_STRUCT_STRUCT

/* 结构体结束标记 */
#define PACK_STRUCT_END

/* 数据类型 */
typedef uint8_t  u8_t;
typedef int8_t   s8_t;
typedef uint16_t u16_t;
typedef int16_t  s16_t;
typedef uint32_t u32_t;
typedef int32_t  s32_t;

#endif /* LWIP_ARCH_CC_H */
