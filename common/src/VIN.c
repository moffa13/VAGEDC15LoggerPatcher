#include "VIN.h"
#include "types.h"

/*static unsigned long fnv1a(const unsigned char *d, unsigned char n, unsigned long h) {
    while (n--) { h ^= *d++; h *= 0x01000193UL; }
    return h;
}*/
uint32_t fnv1a(const uint8_t* data, uint16_t len, uint32_t h){
		uint16_t i = 0;
    for (; i < len; i++) {
        h ^= data[i];
        h *= 0x01000193u;
    }
    return h;
}

/*static unsigned char k8(unsigned long h, unsigned char i) {
    h = fnv1a(&i, 1, h);
    return (unsigned char)(h ^ (h >> 8) ^ (h >> 16) ^ (h >> 24));
}*/