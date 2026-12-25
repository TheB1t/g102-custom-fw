// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Settings in flash, stored in two pages.
//
// save() writes the older page and gives it a higher sequence number, load() takes the
// newest valid page. If power is lost during save(), the previous settings survive.
#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include "platform/flash.hpp"

namespace services {

    // A slot is a trivially copyable Data struct with default values. Slots are listed in
    // Settings::Store.
    struct LightingSlot {
        static constexpr uint16_t kId = 0x0001;
        struct Data {
            uint8_t  mode;          // 0 = off, 1 = breathing
            uint8_t  brightness;    // 0..255
            uint8_t  r1, g1, b1;
            uint8_t  r2, g2, b2;
            uint8_t  r3, g3, b3;
            uint8_t  _reserved;
        };
        static constexpr Data kDefault{
            .mode = 1, .brightness = 255,
            .r1 = 255, .g1 = 0, .b1 = 0,
            .r2 = 0,   .g2 = 255, .b2 = 0,
            .r3 = 0,   .g3 = 0,   .b3 = 255,
            ._reserved = 0,
        };
    };

    struct DpiSlot {
        static constexpr uint16_t kId = 0x0002;
        struct Data {
            uint16_t cpi[5];
            uint8_t  count;         // used entries
            uint8_t  active;        // index in cpi
            uint16_t _pad;
        };
        static constexpr Data kDefault{
            .cpi = { 800, 1600, 2400, 3200, 0 },
            .count = 4, .active = 1,
            ._pad = 0,
        };
    };

    constexpr uint32_t kMagic   = 0x53434647u;   // "GFCS"
    // Change it when slots change. A DFU update normally does not reach the settings
    // pages, so old data stays there.
    constexpr uint16_t kVersion = 0x0001u;
    constexpr uint32_t kPageSize = platform::flash::kPageSize;

    struct Header {
        uint32_t magic;
        uint16_t version;
        uint16_t seq;
        uint16_t size;      // payload bytes after the header
        uint16_t _pad;
        uint32_t crc;
    };
    static_assert(sizeof(Header) == 16, "settings header must be 16 bytes");

    namespace detail {

        template <typename Target>
        constexpr size_t offset_impl(size_t acc) { return acc; }

        template <typename Target, typename Head, typename... Tail>
        constexpr size_t offset_impl(size_t acc) {
            return std::is_same<Target, Head>::value
                    ? acc
                    : offset_impl<Target, Tail...>(acc + sizeof(typename Head::Data));
        }

    } // namespace detail

    template <typename... Slots>
    class Arena {
        public:
            static constexpr size_t kPayloadSize = (sizeof(typename Slots::Data) + ... + 0);
            static_assert(sizeof(Header) + kPayloadSize <= kPageSize,
                          "settings blob exceeds one flash page, add another page or shrink slots");

            template <typename S>
            static constexpr size_t offset_of() { return detail::offset_impl<S, Slots...>(0); }

            template <typename S>
            typename S::Data& get() {
                return *reinterpret_cast<typename S::Data*>(&payload_[offset_of<S>()]);
            }

            void load_defaults() { (load_one<Slots>(), ...); }

            uint8_t* payload() { return payload_; }
            const uint8_t* payload() const { return payload_; }

        private:
            template <typename S>
            void load_one() {
                std::memcpy(&payload_[offset_of<S>()], &S::kDefault, sizeof(typename S::Data));
            }

            alignas(4) uint8_t payload_[kPayloadSize] {};
    };

    class Settings {
        public:
            using Store = Arena<LightingSlot, DpiSlot>;

            // Loads defaults if there is no valid page.
            static void load();

            // Returns false on a flash error. The previous settings stay valid.
            static bool save();

            template <typename S>
            static typename S::Data& get() { return store_.get<S>(); }

            static uint32_t crc32(const uint8_t* data, size_t len);

        private:
            static Store    store_;
            static uint32_t active_addr_;
            static uint16_t active_seq_;
    };
} // namespace services
