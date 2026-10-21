#include "VIN.h"
#include "types.h"

uint32_t fnv1a(const uint8_t* data, uint16_t len, uint32_t h){
		uint16_t i = 0;
    for (; i < len; i++) {
        h ^= data[i];
        h *= 0x01000193u;
    }
    return h;
}

uint8_t k8(uint32_t h, uint8_t i) {
    h = fnv1a(&i, 1, h);
    return (uint8_t)(h ^ (h >> 8) ^ (h >> 16) ^ (h >> 24));
}

uint16_t k16(uint32_t h, uint16_t i) {
    uint8_t b[2] = { (uint8_t)i, (uint8_t)(i >> 8) };
    h = fnv1a(b, 2, h);
    return (uint16_t)(h ^ (h >> 16));
}