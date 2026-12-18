/**
 * @file
 * @brief Melexis loader camcu class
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
 * @details implementations of the Melexis loader camcu class.
 */

#include <utility>
#include <algorithm>
#include <memory>
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>

#include "mlx_loader_camcu.hpp"
#include "mlx_loader_err.hpp"
#include "crc.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::FAILURE;
using constants::SUCCESS;
using constants::MASK_0XFF;

CMlxLoaderCamcu::CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj,
                                 std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    CMlxLoaderBase(std::move(command_obj), std::move(mlx_progress_obj)) {}

int CMlxLoaderCamcu::setup(uint8_t nad,
                           const std::vector < uint8_t >& enter_prog_resp,
                           const std::vector < uint8_t >& unlock_key) {
    if (enter_prog_resp.size() < sizeof(uint16_t)) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    uint16_t project_id {};
    std::memcpy(&project_id, enter_prog_resp.data(), sizeof(project_id));

    this->mlxchip = ::get_camcu_chip(project_id);

    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return FAILURE;
    }

    if (this->mlxchip->bootloaders.lin_loader == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (!unlock_key.empty()) {
        if (auto ret = this->unlock_device(nad, unlock_key); ret < 0) {
            return ret;
        }
    }

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;
    if (this->command() != nullptr) {
        this->command()->set_write_data_lin_direct_response(this->has_write_data_lin_direct_response);
        this->command()->set_write_data_fast_direct_response(this->has_write_data_fast_direct_response);
    }

    return SUCCESS;
}

int CMlxLoaderCamcu::write_flash(uint8_t nad,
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

    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;
    if (auto ret = check_flash_ranges(hex_data, flash->start, flash->length); ret < 0) {
        return ret;
    }

    auto start_addr = hex_data.min_address();
    auto length = hex_data.max_address() + 1 - start_addr;
    start_length_adjustment(start_addr, length, flash->start, flash->length);

    uint32_t erasesize = flash->erase_unit;
    if (auto ret = page_aligned_check(start_addr, length, flash->start, erasesize); ret < 0) {
        return ret;
    }

    if (auto ret = write_prog_keys(nad); ret < 0) {
        return ret;
    }

    uint8_t rloader_state {};
    constexpr uint16_t usLength = 0;

    if (erasesize == flash->length) {
        this->mlx_progress()->update(0, 0, "erase entire flash", 10, 15);
        if (auto ret = this->command()->erase_entire_flash(nad, flash->erase_time, rloader_state); ret < 0) {
            return ret;
        }
    } else {
        this->mlx_progress()->update(0, length, "erase flash", 10, 15);
        for (unsigned i = 0; i < length / erasesize; ++i) {
            this->mlx_progress()->update(erasesize * i);
            if (auto ret = this->command()->erase_flash(nad,
                                                        start_addr + (erasesize * i),
                                                        usLength,
                                                        flash->erase_time,
                                                        rloader_state); ret < 0) {
                return ret;
            }
        }
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    this->mlx_progress()->update(0, 0, "writing memory", 15, 100);
    return this->command()->write_flash(nad, start_addr, content, flash->write_unit, flash->write_time);
}

int CMlxLoaderCamcu::verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const {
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

    uint16_t rcrc_value {};
    if (auto ret = this->command()->read_flash_crc(nad, start_addr, length, FLASH_CRC_CALC_TIME, rcrc_value); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    uint16_t hex_crc = Crc::calc_16_bit_crc(content.data(), content.size(), 0xFFFFu);

    if (hex_crc != rcrc_value) {
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return FAILURE;
    }
    return SUCCESS;
}

int CMlxLoaderCamcu::write_nvmemory(uint8_t nad,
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
        return constants::FAILURE;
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

    if (auto ret = page_aligned_check(start_addr, data.size(), nv_memory->start, nv_memory->page); ret < 0) {
        return ret;
    }

    if (auto ret = write_prog_keys(nad); ret < 0) {
        return ret;
    }

    auto delay = static_cast < uint16_t > (nv_memory->write_time);
    this->mlx_progress()->update(0, 0, "writing memory", 15, 100);
    return this->command()->write_eeprom(nad, start_addr, data, nv_memory->page, delay);
}

int CMlxLoaderCamcu::write_prog_keys(uint8_t nad) const {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }

    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    if (this->mlxchip->bootloaders.lin_loader->prog_keys == nullptr) {
        return constants::SUCCESS;
    }

    std::vector < uint8_t > prog_keys_u8;
#ifdef ESP_PLATFORM
    for (size_t i = 0; i < this->mlxchip->bootloaders.lin_loader->prog_keys->length; ++i) {
        uint16_t element = this->mlxchip->bootloaders.lin_loader->prog_keys->values[i];
        /* prog keys are little endian, other comm is big */
        prog_keys_u8.push_back((uint8_t)((element >> 0) & MASK_0XFF));
        prog_keys_u8.push_back((uint8_t)((element >> 8) & MASK_0XFF));
    }
#else
    std::for_each(this->mlxchip->bootloaders.lin_loader->prog_keys->begin(),
                  this->mlxchip->bootloaders.lin_loader->prog_keys->end(),
                  [&](uint16_t element) {
        /* prog keys are little endian, other comm is big */
        prog_keys_u8.push_back((uint8_t)((element >> 0) & MASK_0XFF));
        prog_keys_u8.push_back((uint8_t)((element >> 8) & MASK_0XFF));
    });
#endif

    this->mlx_progress()->update(0, 0, "transferring programming keys", 0, 10);
    return this->command()->write_ram(nad,
                                      this->mlxchip->bootloaders.lin_loader->addr_flash_keys,
                                      prog_keys_u8);
}
