#ifndef VIN_H
#define VIN_H
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif


uint32_t fnv1a(const uint8_t* data, uint16_t len, uint32_t h);
//unsigned char k8(unsigned long h, unsigned char i);
	
#ifdef __cplusplus
}
#endif

#endif
