/**
 * @file
 * @brief Melexis loader mulan3 class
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
 * @details implementations of the Melexis loader mulan3 class.
 */

#include <utility>
#include <algorithm>
#include <memory>
#include <vector>
#include <string>
#include <cstdint>

#include "mlx_loader_mulan3.hpp"
#include "mlx_loader_err.hpp"
#include "crc.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::ZERO;
using constants::ONE;

CMlxLoaderMulan3::CMlxLoaderMulan3(std::shared_ptr < CMlxLoaderCommand > command_obj,
                                   std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    CMlxLoaderMulanBase(std::move(command_obj), std::move(mlx_progress_obj)) {}

const MlxChip * CMlxLoaderMulan3::get_mulan_chip(const std::string& identifier) const {
    return ::get_mulan3_chip(identifier);
}

uint32_t CMlxLoaderMulan3::get_read_flash_crc_delay() const {
    return CMlxLoaderMulan3::FLASH_CRC_CALC_TIME;
}

int CMlxLoaderMulan3::write_flash(uint8_t nad,
                                  intelhex::hex_data& hex_data,
                                  const intelhex::hex_data* ldr_hex) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;

    auto start_addr = hex_data.min_address();
    auto length = hex_data.max_address() + 1 - flash->start;

    if (auto ret = check_full_memory_content(start_addr, length, flash->start, flash->length); ret < 0) {
        return ret;
    }

    if (auto ret = write_prog_keys(nad); ret < 0) {
        return ret;
    }

    constexpr uint16_t usDelay = 100;
    uint8_t rloader_state {};
    if (auto ret = this->command()->erase_entire_flash(nad, usDelay, rloader_state); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    this->mlx_progress()->update(0, 0, "writing memory", 10, 100);
    return this->command()->write_flash(nad, flash->start, content, flash->page, flash->write_time);
}

int CMlxLoaderMulan3::write_prog_keys(uint8_t nad) const {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    this->mlx_progress()->update(0, 0, "transferring programming keys", 0, 10);
    const std::vector < uint8_t > prog_keys_u8 = {0xD8, 0x52, 0x26, 0x20, 0x01, 0x54};
    return this->command()->write_ram(nad,
                                      this->mlxchip->bootloaders.lin_loader->addr_flash_keys,
                                      prog_keys_u8);
}

