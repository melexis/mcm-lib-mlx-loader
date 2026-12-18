/**
 * @file
 * @brief Melexis loader 812xy class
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
 * @details implementations of the Melexis loader 812xy class.
 */

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "mlx_loader_812xy.hpp"
#include "mlx_loader_err.hpp"
#include "crc.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::FAILURE;
using constants::SUCCESS;

CMlxLoader812xy::CMlxLoader812xy(std::shared_ptr < CMlxLoaderCommand > command_obj,
                                 std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    CMlxLoaderBase(std::move(command_obj), std::move(mlx_progress_obj)) {}

const MlxChip * CMlxLoader812xy::get_812xy_chip(const std::string& identifier) const {
    return ::get_812xy_chip("MLX81206A04");
}

int CMlxLoader812xy::setup(uint8_t nad,
                           const std::vector < uint8_t >& enter_prog_resp,
                           const std::vector < uint8_t >& unlock_key) {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const std::string identifier = "MLX81206A04";
    this->mlxchip = get_812xy_chip(identifier);
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return constants::FAILURE;
    }

    if (!unlock_key.empty()) {
        if (auto ret = this->unlock_device(nad, unlock_key); ret < 0) {
            return ret;
        }
    }

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;
    this->command()->set_write_data_lin_direct_response(this->has_write_data_lin_direct_response);
    this->command()->set_write_data_fast_direct_response(this->has_write_data_fast_direct_response);

    return SUCCESS;
}

int CMlxLoader812xy::write_flash(uint8_t nad,
                                 intelhex::hex_data& hex_data,
                                 const intelhex::hex_data* ldr_hex) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;
    if (auto ret = check_flash_ranges(hex_data, flash->start, flash->length); ret < 0) {
        return ret;
    }

    auto start_addr = hex_data.min_address();
    auto length = hex_data.max_address() + 1 - start_addr;
    start_length_adjustment(start_addr, length, flash->start, flash->length);

    if (auto ret = check_full_memory_content(start_addr, length, flash->start, flash->length); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    // erase flash
    uint8_t rloader_state {};
    if (auto ret = this->command()->erase_entire_flash(nad, ERASE_ENTIRE_FLASH_DELAY, rloader_state); ret < 0) {
        return ret;
    }
    // write flash
    this->mlx_progress()->update(0, 0, "writing memory", 0, 100);
    return this->command()->write_flash(nad, start_addr, content, flash->page, flash->write_time);
}

int CMlxLoader812xy::verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;
    if (auto ret = check_flash_ranges(hex_data, flash->start, flash->length); ret < 0) {
        return ret;
    }

    auto start_addr = hex_data.min_address();
    auto length = hex_data.max_address() + 1 - start_addr;
    start_length_adjustment(start_addr, length, flash->start, flash->length);

    if (auto ret = check_full_memory_content(start_addr, length, flash->start, flash->length); ret < 0) {
        return ret;
    }

    constexpr uint16_t delay = CMlxLoader812xy::FLASH_CRC_CALC_TIME;
    uint16_t rcrc_value {};
    if (auto ret = this->command()->read_flash_crc(nad, start_addr, length, delay, rcrc_value); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    uint16_t hex_crc = Crc::calc_16_bit_crc(content.data(), content.size(), 0xFFFFu);

    if (hex_crc != rcrc_value) {
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return constants::FAILURE;
    }

    return constants::SUCCESS;
}

int CMlxLoader812xy::write_nvmemory(uint8_t nad,
                                    uint32_t start_addr,
                                    const std::vector < uint8_t >& data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }

    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return FAILURE;
    }

    const NvMemory* nv_memory = this->mlxchip->memories.nv_memory;
    if (start_addr < nv_memory->start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    if ((start_addr + data.size()) >
        (nv_memory->start + nv_memory->length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    auto delay = static_cast < uint16_t > (nv_memory->write_time);
    this->mlx_progress()->update(0, 0, "writing memory", 0, 100);
    return this->command()->write_eeprom(nad, start_addr, data, nv_memory->page, delay);
}
