/**
 * @file
 * @brief FAST protocol wrapper for ESP-IDF.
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

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

#include "mlx_loader_err.hpp"
#include "fast_err.h"
#include "fast_tl.h"
#include "rmt_fast.h"

class CFastProtocol {
 public:
    CFastProtocol() : baudrate(50000u), delay_seg(0u) {}
    ~CFastProtocol() = default;

    int setup(void) {
        if (rmt_fast_enable() != ESP_OK) {
            return ERR_BTL_PHY_NOT_AVAILABLE;
        }
        return this->set_baudrate(this->baudrate);
    }

    int teardown(void) {
        return (rmt_fast_disable() == ESP_OK) ? 0 : ERR_BTL_PHY_NOT_AVAILABLE;
    }

    int set_baudrate(uint32_t value) {
        if ((value > 7000u) && (value <= 285000u)) {
            this->baudrate = value;
            (void)rmt_fast_set_bitrate(value);
            return 0;
        }
        return ERR_VALUE_OUT_OF_RANGE;
    }

    int get_baudrate(uint32_t *value) const {
        if (value == nullptr) {
            return ERR_INV_POINTER;
        }
        *value = this->baudrate;
        return 0;
    }

    int set_delay_seg(uint32_t value) {
        if ((value > 7000u) && (value <= 285000u)) {
            this->delay_seg = value;
            return 0;
        }
        return ERR_VALUE_OUT_OF_RANGE;
    }

    int get_delay_seg(uint32_t *value) const {
        if (value == nullptr) {
            return ERR_INV_POINTER;
        }
        *value = this->delay_seg;
        return 0;
    }

    int send_message(bool exit_fast, bool expect_response, const uint8_t *data, size_t data_length) {
        if (data == nullptr) {
            return ERR_INV_POINTER;
        }
        fast_err_t res = fast_ld_send_message(data,
                                              data_length,
                                              this->baudrate,
                                              this->delay_seg,
                                              exit_fast,
                                              expect_response);
        if (res != FAST_OK) {
            return mlxldr_err_fast_tl(res);
        }
        return 0;
    }

    int receive_message(uint8_t **resp_data) {
        uint8_t *c_data = nullptr;
        size_t c_len = 0u;
        fast_err_t res = fast_ld_receive_message(&c_data, &c_len, this->baudrate, this->delay_seg);
        if (res != FAST_OK) {
            if (c_data != nullptr) {
                free(c_data);
            }
            return mlxldr_err_fast_tl(res);
        }
        if ((resp_data != nullptr) && (c_data != nullptr) && (c_len > 0u)) {
            uint8_t *retmsg = new(std::nothrow) uint8_t[c_len] {};
            if (retmsg == nullptr) {
                free(c_data);
                return ERR_BUFF_ALLOC_FAILED;
            }
            memcpy(retmsg, c_data, c_len);
            *resp_data = retmsg;
        }
        if (c_data != nullptr) {
            free(c_data);
        }
        return static_cast<int>(c_len);
    }

 private:
    uint32_t baudrate {};
    uint32_t delay_seg {};
};
