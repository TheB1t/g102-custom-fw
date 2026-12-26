// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <csetjmp>
#include <cstddef>

#include "services/plugin.hpp"
#include "util/crc32.hpp"

namespace services {

    namespace {

        jmp_buf g_trap;

        void trap() {
            longjmp(g_trap, 1);
        }
    } // namespace

    bool Plugin::valid() const {
        const Header& h = header();

        if (h.magic != kMagic || h.api_count > api_count_)
            return false;
        if (h.size < sizeof(Header) || h.size > slot_.size)
            return false;

        constexpr uint32_t kStart = offsetof(Header, init);
        return h.crc == util::crc32(reinterpret_cast<const uint8_t*>(&h) + kStart, h.size - kStart);
    }

    bool Plugin::start() {
        running_ = valid();
        if (!running_)
            return false;

        if (setjmp(g_trap) == 0)
            header().init(api_, trap);
        else
            running_ = false;

        return running_;
    }

    void Plugin::tick() {
        if (setjmp(g_trap) == 0)
            header().tick();
        else
            running_ = false;
    }

    bool Plugin::write(uint32_t offset, const uint8_t* data, uint32_t len) {
        uint32_t addr = slot_.base + offset;

        running_ = false;
        if (offset % platform::flash::kPageSize == 0 && !slot_.erase_page(addr))
            return false;

        return slot_.program(addr, data, len);
    }

    void Plugin::remove() {
        running_ = false;
        slot_.erase_page(slot_.base);
    }
} // namespace services
