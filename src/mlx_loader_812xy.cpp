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