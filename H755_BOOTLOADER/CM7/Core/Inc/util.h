/*
 * util.h
 *
 *  Created on: Dec 2, 2026
 *      Author: jefje
 */

#ifndef INC_UTIL_H_
#define INC_UTIL_H_

#include <stdint.h>

static inline uint32_t Get_Min_U32(uint32_t a, uint32_t b)
{
	return (a < b) ? a : b;
}

static inline uint32_t Align_Up_U32(uint32_t value, uint32_t alignment)
{
	return (value + alignment - 1U) & ~(alignment - 1U);  //alignment: a power of 2
}
#endif /* INC_UTIL_H_ */
