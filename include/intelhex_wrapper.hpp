/**
 * @file
 * @brief C++ wrapper for C intelhex container on ESP-IDF.
 * @internal
 *
 * @copyright (C) 2026 Melexis N.V.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * @endinternal
 *
 * @ingroup lib_mlx_loader
 */
#pragma once

#include "intelhex.h"

#ifdef ESP_PLATFORM

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace intelhex {

class hex_data {
 public:
    hex_data() = default;

    explicit hex_data(ihexContainer_t *container, bool own = false)
        : container_(container), own_(own) {}

    ~hex_data() {
        if (own_ && (container_ != nullptr)) {
            intelhex_free(container_);
            container_ = nullptr;
        }
    }

    hex_data(const hex_data &) = delete;
    hex_data &operator=(const hex_data &) = delete;

    hex_data(hex_data &&other) noexcept
        : container_(other.container_), own_(other.own_) {
        other.container_ = nullptr;
        other.own_ = false;
    }

    hex_data &operator=(hex_data &&other) noexcept {
        if (this != &other) {
            if (own_ && (container_ != nullptr)) {
                intelhex_free(container_);
            }
            container_ = other.container_;
            own_ = other.own_;
            other.container_ = nullptr;
            other.own_ = false;
        }
        return *this;
    }

    uint32_t min_address() const {
        return intelhex_minAddress(container_);
    }

    uint32_t max_address() const {
        return intelhex_maxAddress(container_);
    }

    bool is_set(uint32_t address) const {
        return intelhex_countBytesInRange(container_, address, 1u) > 0u;
    }

    uint8_t get(uint32_t address) const {
        uint8_t val = 0xFFu;
        (void)intelhex_get(container_, address, &val, 1u);
        return val;
    }

    void set(uint32_t address, uint8_t value, bool overwrite = true) {
        ihexContainer_t *cur = container_;
        ihexContainer_t *last = nullptr;
        while (cur != nullptr) {
            if ((address >= cur->start_address) && (address <= cur->end_address)) {
                if (overwrite) {
                    cur->data[address - cur->start_address] = value;
                }
                return;
            }
            last = cur;
            cur = static_cast<ihexContainer_t *>(cur->next);
        }

        if ((last != nullptr) && (address == (last->end_address + 1u))) {
            size_t old_len = (last->end_address - last->start_address) + 1u;
            uint8_t *new_data = static_cast<uint8_t *>(realloc(last->data, old_len + 1u));
            if (new_data != nullptr) {
                last->data = new_data;
                last->data[old_len] = value;
                last->end_address = address;
            }
            return;
        }

        auto *node = static_cast<ihexContainer_t *>(calloc(1u, sizeof(ihexContainer_t)));
        if (node == nullptr) {
            return;
        }
        node->data = static_cast<uint8_t *>(malloc(1u));
        if (node->data == nullptr) {
            free(node);
            return;
        }
        node->start_address = address;
        node->end_address = address;
        node->data[0] = value;
        node->prev = last;
        node->next = nullptr;
        if (last != nullptr) {
            last->next = node;
        } else {
            container_ = node;
            own_ = true;
        }
    }

    void clear() {
        if (own_ && (container_ != nullptr)) {
            intelhex_free(container_);
        }
        container_ = nullptr;
        own_ = false;
    }

    void load(const std::string &pathname) {
        (void)pathname;
    }

    void compact() {}

    ihexContainer_t *container() const {
        return container_;
    }

 private:
    ihexContainer_t *container_ {};
    bool own_ {};
};

}  // namespace intelhex

#endif  // ESP_PLATFORM
