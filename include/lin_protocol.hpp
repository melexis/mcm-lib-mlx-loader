/**
 * @file
 * @brief LIN protocol wrapper for ESP-IDF.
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

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

#include "mlx_loader_err.hpp"
#include "lin_err.h"
#include "lin_master.h"
#include "lin_tl.h"

class CLinProtocol {
 public:
    CLinProtocol() = default;
    ~CLinProtocol() = default;

    int setup(void) {
        return (linmaster_enable() == LIN_OK) ? 0 : -1;
    }

    int teardown(void) {
        return (linmaster_disable() == LIN_OK) ? 0 : -1;
    }

    int send_wake_up(uint16_t pulse_time) {
        return (linmaster_send_wakeup(pulse_time) == LIN_OK) ? 0 : -1;
    }

    int send_master_2_slave_frame(uint8_t checksum_type,
                                  uint16_t baudrate,
                                  uint8_t identifier,
                                  const uint8_t *data,
                                  uint8_t data_length) {
        lin_err_t res = linmaster_send_m2s(baudrate, checksum_type != 0u, identifier, data, data_length);
        if (res != LIN_OK) {
            set_last_error_comm(res);
            return -1;
        }
        return 0;
    }

    int send_slave_2_master_frame(uint8_t checksum_type,
                                  uint16_t baudrate,
                                  uint8_t identifier,
                                  uint8_t **resp_data,
                                  uint8_t data_length) {
        if ((resp_data == nullptr) || (data_length == 0u)) {
            set_last_error(ERR_INV_POINTER);
            return -1;
        }
        uint8_t *buf = new(std::nothrow) uint8_t[1u + data_length] {};
        if (buf == nullptr) {
            set_last_error(ERR_BUFF_ALLOC_FAILED);
            return -1;
        }
        lin_err_t res = linmaster_send_s2m(baudrate, checksum_type != 0u, identifier, &buf[1], data_length);
        if (res != LIN_OK) {
            delete[] buf;
            set_last_error_comm(res);
            return -1;
        }
        *resp_data = buf;
        return 0;
    }

    int send_diagnostic_request(uint8_t nad,
                                uint16_t baudrate,
                                uint32_t inter_frame,
                                const uint8_t *data,
                                uint32_t data_length) {
        lin_err_t res = ld_send_message(nad, data, data_length, baudrate, inter_frame / 1000u);
        if (res != LIN_OK) {
            set_last_error_comm(res);
            return -1;
        }
        return 0;
    }

    int receive_diagnostic_response(uint8_t *nad,
                                    uint16_t baudrate,
                                    uint32_t inter_frame,
                                    uint8_t **resp_data) {
        if (nad == nullptr) {
            set_last_error(ERR_INV_POINTER);
            return -1;
        }
        uint8_t *c_data = nullptr;
        size_t c_len = 0u;
        lin_err_t res = ld_receive_message(nad, &c_data, &c_len, baudrate, inter_frame / 1000u);
        if (res != LIN_OK) {
            if (c_data != nullptr) {
                free(c_data);
            }
            set_last_error_comm(res);
            return -1;
        }
        if ((resp_data != nullptr) && (c_data != nullptr) && (c_len > 0u)) {
            uint8_t *payload = new(std::nothrow) uint8_t[c_len] {};
            if (payload == nullptr) {
                free(c_data);
                set_last_error(ERR_BUFF_ALLOC_FAILED);
                return -1;
            }
            memcpy(payload, c_data, c_len);
            *resp_data = payload;
        }
        if (c_data != nullptr) {
            free(c_data);
        }
        return static_cast<int>(c_len);
    }
};
