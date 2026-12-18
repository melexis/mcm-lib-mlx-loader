/**
 * @file
 * @brief Melexis loader transport layer class
 * @internal
 *
 * @copyright (C) 2023-2026 Melexis N.V.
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
 *
 * @details implementations of the Melexis loader transport layer class.
 */
#include <cstring>
#include <cstdint>
#include <memory>
#include <utility>

#include "mlx_loader_err.hpp"

#include "mlx_loader_transport_layer.hpp"
#include "constants.hpp"


CMlxLoaderTransportLayer::CMlxLoaderTransportLayer(std::shared_ptr < CLinProtocol > lin_obj,
                                                   std::shared_ptr < CFastProtocol > fast_obj) :
    fast_prot_obj(std::move(fast_obj)), lin_prot_obj(std::move(lin_obj)) {
    this->lin_baud = 9600u;
    this->lin_delay_seg = 0u;
    this->current_pl = mlx::loader_pl_t::lin;
}

int CMlxLoaderTransportLayer::set_lin_baudrate(uint16_t value) {
    int retval = -1;
    if ((value > 1000) && (value <= 20000)) {
        this->lin_baud = value;
        retval = 0;
    } else {
        set_last_error(ERR_VALUE_OUT_OF_RANGE);
    }
    return retval;
}

int CMlxLoaderTransportLayer::set_fast_baudrate(uint32_t value) {
    int retval = -1;
    if (this->fast_phy() != nullptr) {
        retval = this->fast_phy()->set_baudrate(value);
    } else {
        set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
    }
    return retval;
}

uint16_t CMlxLoaderTransportLayer::get_lin_baudrate() const {
    return this->lin_baud;
}

uint32_t CMlxLoaderTransportLayer::get_fast_baudrate() const {
    uint32_t fast_baud = {};
    if (this->fast_phy() != nullptr) {
        (void)this->fast_phy()->get_baudrate(&fast_baud);
    } else {
        set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
    }
    return fast_baud;
}

int CMlxLoaderTransportLayer::switch_physical_layer(mlx::loader_pl_t new_pl) {
    int retval = -1;

    switch (new_pl) {
        case mlx::loader_pl_t::lin:
            if (this->lin_phy() != nullptr) {
                if (this->fast_phy() != nullptr) {
                    (void)this->fast_phy()->teardown();
                }
                this->current_pl = mlx::loader_pl_t::lin;
                this->lin_phy()->setup();
                retval = 0;
            } else {
                set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
            }
            break;
        case mlx::loader_pl_t::fast:
            if (this->fast_phy() != nullptr) {
                if (this->lin_phy() != nullptr) {
                    (void)this->lin_phy()->teardown();
                }
                this->current_pl = mlx::loader_pl_t::fast;
                this->fast_phy()->setup();
                retval = 0;
            } else {
                set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
            }
            break;
        default:
            set_last_error(ERR_BTL_PHY_UNKNOWN);
            break;
    }

    return retval;
}

int CMlxLoaderTransportLayer::ld_send_message(uint8_t nad,
                                              const uint8_t * data,
                                              size_t data_length,
                                              bool expect_response) {
    int retval = -1;

    if (this->current_pl == mlx::loader_pl_t::lin) {
        if (this->lin_phy() == nullptr) {
            set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
        } else {
            retval = this->lin_phy()->send_diagnostic_request(nad,
                                                              this->lin_baud,
                                                              this->lin_delay_seg,
                                                              data,
                                                              data_length);
        }
    } else if (this->current_pl == mlx::loader_pl_t::fast) {
        if (this->fast_phy() == nullptr) {
            set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
        } else if (data_length < 1) {
            set_last_error(ERR_INV_DATA_LENGTH);
        } else if (data == nullptr) {
            set_last_error(ERR_INV_POINTER);
        } else {
            /* fast protocol has no SID */
            retval = this->fast_phy()->send_message(false, expect_response, &data[1], data_length - 1);
        }
    } else {
        set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
    }

    return retval;
}

int CMlxLoaderTransportLayer::ld_receive_message(uint8_t nad, uint8_t ** resp_data) {
    int retval = -1;

    if (this->current_pl == mlx::loader_pl_t::lin) {
        if (this->lin_phy() == nullptr) {
            set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
        } else {
            uint8_t nad_copy = nad;
            retval = this->lin_phy()->receive_diagnostic_response(&nad_copy,
                                                                  this->lin_baud,
                                                                  this->lin_delay_seg,
                                                                  resp_data);
        }
    } else if (this->current_pl == mlx::loader_pl_t::fast) {
        if (this->fast_phy() == nullptr) {
            set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
        } else {
            uint8_t * response = nullptr;
            retval = this->fast_phy()->receive_message(&response);
            if (response != nullptr) {
                if ((retval >= 0) && (resp_data != nullptr)) {
                    uint8_t * message = nullptr;
                    message = new(std::nothrow) uint8_t[retval + 1] {};
                    if (message != nullptr) {
                        if ((retval == 2) && ((response[0] & 0x80) != 0)) {
                            /* an error is being reported */
                            message[0] = 0x7F;
                        } else {
                            /* a normal response */
                            message[0] = 0xF4;
                        }
                        memcpy(&message[1], response, retval);
                        *resp_data = message;
                        retval += 1;
                    } else {
                        retval = -1;
                        set_last_error(ERR_BUFF_ALLOC_FAILED);
                    }
                }
                delete[] response;
            }
        }
    } else {
        set_last_error(ERR_BTL_PHY_NOT_AVAILABLE);
    }

    return retval;
}

mlx::loader_pl_t CMlxLoaderTransportLayer::get_current_physical_layer() const {
    return this->current_pl;
}
