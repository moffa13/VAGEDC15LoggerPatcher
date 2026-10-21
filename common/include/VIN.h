#ifndef VIN_H
#define VIN_H
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif


uint32_t fnv1a(const uint8_t* data, uint16_t len, uint32_t h);
uint8_t k8(uint32_t h, uint8_t i);
uint16_t k16(uint32_t h, uint16_t i);
	
#ifdef __cplusplus
}
#endif

#endif
