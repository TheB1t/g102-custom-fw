// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>

namespace util {

    // IEEE 802.3, without a table to save flash. Pass the previous result as crc to
    // continue over another block.
    inline uint32_t crc32(const uint8_t* data, size_t len, uint32_t crc = 0) {
        uint32_t c = ~crc;
        for (size_t i = 0; i < len; ++i) {
            c ^= data[i];
            for (int k = 0; k < 8; ++k) {
                uint32_t m = -static_cast<int32_t>(c & 1u);
                c = (c >> 1) ^ (0xEDB88320u & m);
            }
        }
        return ~c;
    }
} // namespace util
