/**
 * @file
 * @brief Melexis loader camcu class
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
 * @details implementations of the Melexis loader camcu class.
 */

#include <utility>
#include <numeric>
#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

#include "./error_handler.h"
#include "./mlx_chips.hpp"
#include "mlx_loader_camcu.hpp"
#include "crc.hpp"
#include "constants.hpp"

using constants::FAILURE;
using constants::SUCCESS;
using constants::MASK_0XFF;


CMlxLoaderCamcu::CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    CMlxLoaderBase(std::move(command_obj)) {}

int CMlxLoaderCamcu::setup(uint8_t nad,
                           const std::vector < uint8_t >& enter_prog_resp,
                           const std::vector < uint8_t >& unlock_key) {
    if (enter_prog_resp.size() < sizeof(uint16_t)) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    uint16_t project_id {};
    std::memcpy(&project_id, enter_prog_resp.data(), sizeof(project_id));

    this->mlxchip = get_camcu_chip(project_id);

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

    return SUCCESS;
}

int CMlxLoaderCamcu::write_flash(uint8_t nad, intelhex::hex_data& hex_data, intelhex::hex_data& ldr_hex) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (hex_data.max_address() <= this->mlxchip->memories.flash->start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    if (hex_data.min_address() >= (this->mlxchip->memories.flash->start + mlxchip->memories.flash->length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    auto start_addr = hex_data.min_address();
    if (start_addr < this->mlxchip->memories.flash->start) {
        start_addr = this->mlxchip->memories.flash->start;
    }

    auto length = hex_data.max_address() + 1 - start_addr;
    if (length > this->mlxchip->memories.flash->length) {
        length = this->mlxchip->memories.flash->length;
    }

    uint32_t writesize = this->mlxchip->memories.flash->write_unit;
    if (((start_addr - this->mlxchip->memories.flash->start) % writesize != 0) ||
        (length % writesize != 0)) {
        set_last_error(ERR_MLX_LOADER_BLOCK_WRITE);
        return FAILURE;
    }

    if (auto ret = write_prog_keys(nad); ret < 0) {
        return ret;
    }

    uint8_t rloader_state {};
    constexpr uint16_t usDelay = 100;
    constexpr uint16_t usLength = 0;

    for (unsigned i = 0; i < length / writesize; ++i) {
        if ( auto ret =
                 this->command()->erase_flash(nad, start_addr + (writesize * i), usLength, usDelay, rloader_state);
             ret < 0) {
            return ret;
        }
    }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return hex_data.get(start_addr + index++);
    });

    return this->command()->write_flash(nad, start_addr, content, this->mlxchip->memories.flash->length);
}

int CMlxLoaderCamcu::verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (hex_data.max_address() <= this->mlxchip->memories.flash->start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    if (hex_data.min_address() >= (this->mlxchip->memories.flash->start + this->mlxchip->memories.flash->length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    auto start_addr = hex_data.min_address();
    if (start_addr < this->mlxchip->memories.flash->start) {
        start_addr = this->mlxchip->memories.flash->start;
    }

    auto length = hex_data.max_address() + 1 - start_addr;
    if (length > this->mlxchip->memories.flash->length) {
        length = this->mlxchip->memories.flash->length;
    }

    constexpr uint16_t delay = 100;
    uint16_t rcrc_value {};
    if (auto ret = this->command()->read_flash_crc(nad, start_addr, length, delay, rcrc_value); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return hex_data.get(start_addr + index++);
    });

    uint16_t hex_crc = Crc::calc_16_bit_crc(content.data(), content.size());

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

    if (start_addr < this->mlxchip->memories.nv_memory->start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    if ((start_addr + data.size()) >
        (this->mlxchip->memories.nv_memory->start + this->mlxchip->memories.nv_memory->length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return FAILURE;
    }

    uint32_t writesize = this->mlxchip->memories.nv_memory->page;
    if (((start_addr - this->mlxchip->memories.nv_memory->start) % writesize != 0) ||
        ((start_addr + data.size() - this->mlxchip->memories.nv_memory->start) % writesize != 0)) {
        set_last_error(ERR_MLX_LOADER_BLOCK_WRITE);
        return FAILURE;
    }

    if (auto ret = write_prog_keys(nad); ret < 0) {
        return ret;
    }

    auto delay = static_cast < uint16_t > (this->mlxchip->memories.nv_memory->write_time);
    return this->command()->write_eeprom(nad,
                                         start_addr,
                                         data,
                                         this->mlxchip->memories.nv_memory->page,
                                         delay);
}


int CMlxLoaderCamcu::write_prog_keys(uint8_t nad) const {
    std::vector < uint8_t > prog_keys_u8(this->mlxchip->bootloaders.lin_loader->prog_keys.size() * sizeof(uint16_t));
    auto prog_keys_u8_Iter = prog_keys_u8.begin();
    std::for_each(this->mlxchip->bootloaders.lin_loader->prog_keys.begin(),
                  this->mlxchip->bootloaders.lin_loader->prog_keys.end(),
                  [&](uint16_t element) {
        for (size_t i = 0; i < sizeof(uint16_t); ++i) {
            *(prog_keys_u8_Iter++) =
                static_cast < uint8_t > ((element >> (8 * (sizeof(uint16_t) - 1 - i))) & MASK_0XFF);
        }
    });

    return this->command()->write_ram(nad,
                                      this->mlxchip->bootloaders.lin_loader->addr_flash_keys,
                                      prog_keys_u8);
}
