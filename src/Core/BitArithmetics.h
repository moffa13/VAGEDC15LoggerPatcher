#pragma once

#include <cstdint>

namespace MemoryOperations {

    uint16_t ror(uint16_t value, uint16_t count);
    uint16_t rol(uint16_t value, uint16_t count);
    uint16_t rolCarry(uint16_t value, uint16_t count, uint16_t* carry);

}