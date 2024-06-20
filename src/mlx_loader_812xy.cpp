/**
 * @file
 * @brief Melexis loader 812xy class
 * @internal
 *
 * @copyright (C) 2024 Melexis N.V.
 *
 * Melexis N.V. is supplying this code for use with Melexis N.V. processor based microcontrollers only.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY,
 * INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.  MELEXIS N.V. SHALL NOT IN ANY CIRCUMSTANCES,
 * BE LIABLE FOR SPECIAL, INCIDENTAL, OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 *
 * @endinternal
 *
 * @ingroup library
 *
 * @details implementations of the Melexis loader 812xy class.
 */
#include <utility>
#include <memory>
#include <vector>
#include <algorithm>

#include "./error_handler.hpp"
#include "mlx_loader_812xy.hpp"
#include "constants.hpp"
#include "crc.hpp"

using constants::FAILURE;
using constants::SUCCESS;

// helper function to retrieve mulan3-specific chip data
// this function has to be implemented somewhere else later and is only included here temporarily
// to avoid compiler errors
const MlxChip * get_812xy_chip(const std::string& identifier) {
    return nullptr;
}


CMlxLoader812xy::CMlxLoader812xy(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    CMlxLoaderBase(std::move(command_obj)) {}

const MlxChip * CMlxLoader812xy::get_mulan_chip(const std::string& identifier) const {
    return get_812xy_chip(identifier);
}

int CMlxLoader812xy::setup(uint8_t nad,
                           const std::vector < uint8_t >& enter_prog_resp,
                           const std::vector < uint8_t >& unlock_key) {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    std::string identifier = "MLX81206A04";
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

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;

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

    if ((start_addr != flash->start) || (length != flash->length)) {
        set_last_error(ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT);
        return constants::FAILURE;
    }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return hex_data.get(start_addr + index++);
    });

    // erase flash
    uint8_t rloader_state {};
    if (auto ret = this->command()->erase_entire_flash(nad, ERASE_ENTIRE_FLASH_DELAY, rloader_state); ret < 0) {
        return ret;
    }
    // write flash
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

    if ((start_addr != flash->start) || (length != flash->length)) {
        set_last_error(ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT);
        return constants::FAILURE;
    }

    constexpr uint16_t delay = CMlxLoader812xy::FLASH_CRC_CALC_TIME;
    uint16_t rcrc_value {};
    if (auto ret = this->command()->read_flash_crc(nad, start_addr, length, delay, rcrc_value); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return hex_data.get(start_addr + index++);
    });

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
    return this->command()->write_eeprom(nad, start_addr, data, nv_memory->page, delay);
}
