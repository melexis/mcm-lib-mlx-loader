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

#include "./mlx_chips.hpp"
#include "./error_handler.h"

#include "mlx_loader_camcu.hpp"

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

    if (this->mlxchip->bootloaders.lin_loader == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    this->unlock_key = prot_key;

    this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
    this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;

    return SUCCESS;
}

int CMlxLoaderCamcu::write_flash(uint8_t nad, const intelhex::hex_data& flash_hex) {
    this->flash_hex = flash_hex;

    if (this->flash_hex.min_address() < this->mlxchip->memories.flash->start) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    if (this->flash_hex.max_address() > this->mlxchip->memories.flash->start + mlxchip->memories.flash->length) {
        set_last_error(ERR_BTL_ADDRESS_NOT_MATCH);
        return FAILURE;
    }

    auto start_addr = this->flash_hex.min_address();
    auto length = this->flash_hex.max_address() + 1 - start_addr;

    // if ( (((start_addr - this->mlxchip->memories.flash->start) % this->mlxchip->memories.flash->writesize) != 0) ||
    //      (length % this->mlxchip->memories.flash.writesize != 0)) {
    //     set_last_error(ERR_BTL_ADDRESS_ALIGNMENT);
    //     return FAILURE;
    // }

    std::vector < uint8_t > content(length);
    std::generate(content.begin(), content.end(), [ =, index = 0]() mutable {
        return this->flash_hex.get(start_addr + index++);
    });

    // write programming keys
    //auto prog_keys = this->mlxchip->bootloaders.lin_loader.prog_keys;
    //ram_data = struct.pack(f"<{len(prog_keys)}H", *prog_keys)

    //this->command()->write_ram(nad, this->mlxchip.lin_loader.addr_flash_keys, ram_data)

    uint8_t loader_state {};
    for (unsigned i = 0; i < length / 0x800; ++i) {
        this->command()->erase_flash(nad, start_addr + (0x800 * i), 0x0000, 100, loader_state);
    }

    this->>command()->write_flash(nad, start_addr, content, block=self._mlxchip.flash.pagesize)

    return SUCCESS;
}

