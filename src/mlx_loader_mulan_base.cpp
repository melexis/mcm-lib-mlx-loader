/**
 * @file
 * @brief Melexis loader mulan base class
 * @internal
 *
 * @copyright (C) 2024-2026 Melexis N.V.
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
 * @details implementations of the Melexis loader mulan base class.
 */

#include <utility>
#include <algorithm>
#include <memory>
#include <vector>
#include <string>
#include <cstdint>

#include "mlx_loader_mulan_base.hpp"
#include "mlx_loader_err.hpp"
#include "crc.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::ZERO;
using constants::ONE;

CMlxLoaderMulanBase::CMlxLoaderMulanBase(std::shared_ptr < CMlxLoaderCommand > command_obj,
                                         std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    CMlxLoaderBase(std::move(command_obj), std::move(mlx_progress_obj)) { }

int CMlxLoaderMulanBase::setup(uint8_t nad,
                               const std::vector < uint8_t >& enter_prog_resp,
                               const std::vector < uint8_t >& unlock_key) {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    std::string identifier {};
    if (enter_prog_resp.size() >= 4) {
        identifier = "v" + std::to_string(enter_prog_resp[0]) + "." +
                     std::to_string(enter_prog_resp[1]) + "." +
                     std::to_string(enter_prog_resp[2]) + "." +
                     std::to_string(enter_prog_resp[3]);
    }

    this->mlxchip = get_mulan_chip(identifier);
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return constants::FAILURE;
    }

    if (!unlock_key.empty()) {
        if (auto ret = this->unlock_device(nad, unlock_key); ret < 0) {
            return ret;
        }
    }

    constexpr uint8_t table_number = 8;
    constexpr uint16_t table_length = 1;
    uint8_t rloader_state {};
    std::vector < uint8_t > resp;
    if (auto ret = this->command()->read_table(nad, table_number, table_length, rloader_state, resp); ret < 0) {
        return ret;
    }

    if (resp[ZERO] == ONE) {
        this->slave_timeout = true;
    }

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;
    this->command()->set_write_data_lin_direct_response(this->has_write_data_lin_direct_response);
    this->command()->set_write_data_fast_direct_response(this->has_write_data_fast_direct_response);

    return constants::SUCCESS;
}

int CMlxLoaderMulanBase::verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;

    const uint16_t usDelay = get_read_flash_crc_delay();
    uint16_t rcrc_value {};
    if (auto ret = this->command()->read_flash_crc(nad, flash->start, flash->length, usDelay, rcrc_value); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, flash->start, flash->length);

    uint16_t hex_crc = Crc::calc_16_bit_crc(content.data(), content.size(), 0xFFFFu);

    if (hex_crc != rcrc_value) {
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return constants::FAILURE;
    }

    return constants::SUCCESS;
}

int CMlxLoaderMulanBase::write_nvmemory(uint8_t nad,
                                        uint32_t start_addr,
                                        const std::vector < uint8_t >& data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const NvMemory* nv_memory = this->mlxchip->memories.nv_memory;

    if (start_addr < nv_memory->start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return constants::FAILURE;
    }

    if ((start_addr + data.size()) >
        (nv_memory->start + nv_memory->length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return constants::FAILURE;
    }

    uint16_t usDelay = static_cast < uint16_t > (nv_memory->write_time);
    return this->command()->write_eeprom(nad, start_addr, data, nv_memory->page, usDelay);
}
