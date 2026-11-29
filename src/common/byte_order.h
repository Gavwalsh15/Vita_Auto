#pragma once

#include <stddef.h>
#include <stdint.h>

namespace common {

inline uint16_t readBe16(const uint8_t* p)
{
    return static_cast<uint16_t>((p[0] << 8) | p[1]);
}

inline uint32_t readBe32(const uint8_t* p)
{
    return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

inline void writeBe16(uint8_t* p, uint16_t value)
{
    p[0] = static_cast<uint8_t>(value >> 8);
    p[1] = static_cast<uint8_t>(value);
}

inline void writeBe32(uint8_t* p, uint32_t value)
{
    writeBe16(p, static_cast<uint16_t>(value >> 16));
    writeBe16(p + 2, static_cast<uint16_t>(value));
}

// Decimal text and a terminating NUL (out holds 21 bytes); returns the digit count. By repeated
// subtraction: the toolchain has no 64-bit division helper.
inline size_t formatDecimal(uint64_t value, char* out)
{
    static const uint64_t POWERS[] = {10000000000000000000ull, 1000000000000000000ull, 100000000000000000ull,
                                      10000000000000000ull, 1000000000000000ull, 100000000000000ull,
                                      10000000000000ull, 1000000000000ull, 100000000000ull, 10000000000ull,
                                      1000000000ull, 100000000ull, 10000000ull, 1000000ull, 100000ull,
                                      10000ull, 1000ull, 100ull, 10ull, 1ull};
    size_t count = 0;
    for (uint64_t power : POWERS) {
        char digit = '0';
        while (value >= power) {
            value -= power;
            ++digit;
        }
        if (digit != '0' || count != 0 || power == 1)
            out[count++] = digit;
    }
    out[count] = 0;
    return count;
}

} // namespace common
