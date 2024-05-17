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

#include <cstdint>
#include <utility>
#include <vector>
#include <numeric>
#include <algorithm>

#include "./error_handler.h"

#include "./mlx_chips.hpp"
#include "mlx_loader_camcu.hpp"
#include "crc.hpp"

CMlxLoaderCamcu::CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    CMlxLoaderBase(std::move(command_obj)) {}

int CMlxLoaderCamcu::setup(uint8_t nad,
                           uint16_t project_id,
                           const std::vector < uint8_t >& prot_key) {
    this->mlxchip = get_camcu_chip(project_id);

    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return FAILURE;
    }

    if (!this->mlxchip->bootloaders.lin_loader == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    this->unlock_key = prot_key;

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;

    return SUCCESS;
}


int CMlxLoaderCamcu::write_flash(uint8_t nad, intelhex::hex_data& flash_hex) {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return FAILURE;
    }

    if (this->mlxchip->memories.flash->start < flash_hex.min_address()) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if (flash_hex.max_address() < (this->mlxchip->memories.flash->start + mlxchip->memories.flash->length)) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if (write_prog_keys(nad) == FAILURE) {
        return FAILURE;
    }

    auto start_addr = flash_hex.min_address();
    auto length = flash_hex.max_address() + 1 - start_addr;

    uint8_t loader_state {};
    constexpr uint16_t usDelay = 100;
    constexpr uint16_t usLength = 0;
    for (unsigned i = 0; i < length / 0x800; ++i) {
        this->command()->erase_flash(nad, start_addr + (0x800 * i), usLength, usDelay, loader_state);
    }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return flash_hex.get(start_addr + index++);
    });

    return this->command()->write_flash(nad, start_addr, content, this->mlxchip->memories.flash->page);
}

int CMlxLoaderCamcu::verify_flash_by_crc(uint8_t nad, intelhex::hex_data& flash_hex) {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return FAILURE;
    }

    if (this->mlxchip->memories.flash->start < flash_hex.min_address()) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if (flash_hex.max_address() < (this->mlxchip->memories.flash->start + mlxchip->memories.flash->length)) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    auto start_addr = flash_hex.min_address();
    auto length = flash_hex.max_address() + 1 - start_addr;

    constexpr uint16_t delay = 100;
    uint16_t crc_value {};
    this->command()->read_flash_crc(nad, start_addr, length, delay, crc_value);

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return flash_hex.get(start_addr + index++);
    });

    uint16_t hex_crc = Crc::calc_16_bit_crc(content.data(), content.size());

    if (hex_crc != crc_value) {
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return FAILURE;
    }
    return SUCCESS;
}

int CMlxLoaderCamcu::write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
        return FAILURE;
    }

    if (start_addr < this->mlxchip->memories.nv_memory->start) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if ((start_addr + data.size()) >
        (this->mlxchip->memories.nv_memory->start + this->mlxchip->memories.nv_memory->length)) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if (write_prog_keys(nad) == FAILURE) {
        return FAILURE;
    }

    return this->command()->write_eeprom(nad,
                                         start_addr,
                                         data,
                                         this->mlxchip->memories.nv_memory->page,
                                         this->mlxchip->memories.nv_memory->write_time);
}

int CMlxLoaderCamcu::write_prog_keys(uint8_t nad) const {
    std::vector < uint8_t > prog_keys_u8(this->mlxchip->bootloaders.lin_loader->prog_keys.size() * sizeof(uint16_t));
    auto prog_keys_u8_Iter = prog_keys_u8.begin();
    std::for_each(this->mlxchip->bootloaders.lin_loader->prog_keys.begin(),
                  this->mlxchip->bootloaders.lin_loader->prog_keys.end(),
                  [&](uint16_t element) {
        for (size_t i = 0; i < sizeof(uint16_t); ++i) {
            *(prog_keys_u8_Iter++) = static_cast < uint8_t > ((element >> (8 * i)) & 0xFF);
        }
    });

    return this->command()->write_ram(nad,
                                      this->mlxchip->bootloaders.lin_loader->addr_flash_keys,
                                      prog_keys_u8);
}
