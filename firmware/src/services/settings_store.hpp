// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Settings in flash, stored in two pages.
//
// save() writes the older page and gives it a higher sequence number, load() takes the
// newest valid page. If power is lost during save(), the previous settings survive.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include "platform/flash.hpp"
#include "util/crc32.hpp"

namespace services {

    // A slot is a type with a trivially copyable Data struct and a constant kDefault.
    // Change Version when slots change, or old data is loaded into the new layout.
    template <uint16_t Version, typename... Slots>
    class SettingsStore {
        public:
            // region must be two flash pages.
            explicit SettingsStore(platform::flash::Region region) : region_(region) {}

            template <typename S>
            typename S::Data& get() {
                return *reinterpret_cast<typename S::Data*>(&payload_[offset_of<S, Slots...>()]);
            }

            // Loads defaults if there is no valid page.
            void load() {
                const Header* a = valid_header(page_a());
                const Header* b = valid_header(page_b());

                const Header* h = a ? a : b;
                // Signed difference, so it also works after seq wraps.
                if (a && b && static_cast<int16_t>(a->seq - b->seq) < 0)
                    h = b;

                if (h) {
                    std::memcpy(payload_, h + 1, kPayloadSize);
                    active_addr_ = (h == a) ? page_a() : page_b();
                    active_seq_  = h->seq;
                } else {
                    load_defaults();
                    active_addr_ = 0;
                    active_seq_  = 0;
                }
            }

            // Returns false on a flash error. The previous settings stay valid.
            bool save() {
                uint32_t target = (active_addr_ == page_a()) ? page_b() : page_a();

                if (!region_.erase_page(target))
                    return false;

                Header h{};
                h.magic   = kMagic;
                h.version = Version;
                h.seq     = static_cast<uint16_t>(active_seq_ + 1);
                h.size    = kPayloadSize;

                alignas(4) uint8_t blob[sizeof(Header) + kPayloadSize];
                std::memcpy(blob, &h, sizeof(h));
                std::memcpy(blob + sizeof(h), payload_, kPayloadSize);
                h.crc = page_crc(blob);
                std::memcpy(blob, &h, sizeof(h));

                if (!region_.program(target, blob, sizeof(blob)))
                    return false;

                active_addr_ = target;
                active_seq_  = h.seq;
                return true;
            }

        private:
            struct Header {
                uint32_t magic;
                uint16_t version;
                uint16_t seq;
                uint16_t size;      // payload bytes after the header
                uint16_t _pad;
                uint32_t crc;
            };
            static_assert(sizeof(Header) == 16, "settings header must be 16 bytes");

            static constexpr uint32_t kMagic       = 0x53434647u;   // "GFCS"
            static constexpr size_t   kPayloadSize = (sizeof(typename Slots::Data) + ... + 0);
            static_assert(sizeof(Header) + kPayloadSize <= platform::flash::kPageSize,
                          "settings do not fit in one flash page");

            template <typename Target, typename Head, typename... Tail>
            static constexpr size_t offset_of() {
                if constexpr (std::is_same<Target, Head>::value)
                    return 0;
                else
                    return sizeof(typename Head::Data) + offset_of<Target, Tail...>();
            }

            void load_defaults() { (load_default<Slots>(), ...); }

            template <typename S>
            void load_default() {
                std::memcpy(&payload_[offset_of<S, Slots...>()], &S::kDefault,
                            sizeof(typename S::Data));
            }

            // FIXME: this range includes the crc field. save() fills it with 0, but in flash
            // it is already set, so a saved page never validates.
            static uint32_t page_crc(const uint8_t* page) {
                size_t from = offsetof(Header, version);
                size_t len  = sizeof(Header) - from - sizeof(uint32_t) + kPayloadSize;
                return util::crc32(page + from, len);
            }

            static const Header* valid_header(uint32_t addr) {
                const Header* h = reinterpret_cast<const Header*>(addr);
                if (h->magic != kMagic || h->version != Version || h->size != kPayloadSize)
                    return nullptr;
                if (page_crc(reinterpret_cast<const uint8_t*>(addr)) != h->crc)
                    return nullptr;

                return h;
            }

            uint32_t page_a() const { return region_.base; }
            uint32_t page_b() const { return region_.base + platform::flash::kPageSize; }

            platform::flash::Region region_;
            uint32_t                active_addr_ = 0;
            uint16_t                active_seq_  = 0;
            alignas(4) uint8_t      payload_[kPayloadSize] = {};
    };
} // namespace services
