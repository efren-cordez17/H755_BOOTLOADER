/*
 * crc32.h
 *
 *
 *
 */

#ifndef INC_CRC32_H_
#define INC_CRC32_H_

#include <stdint.h>
#define CRC32_INITIAL_VALUE 0u

/* Feed consecutive chunks; pass previous result back in */
uint32_t Update_Crc32(uint32_t crc, const void *data, uint32_t size_bytes);

#endif /* INC_CRC32_H_ */
