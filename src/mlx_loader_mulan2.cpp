/**
 * @file
 * @brief Melexis loader mulan2 class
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
 * @details implementations of the Melexis loader mulan2 class.
 */

#include <utility>
#include <algorithm>
#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <chrono>
#include <thread>

#include "mlx_loader_mulan2.hpp"
#include "mlx_loader_err.hpp"
#include "crc.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::ZERO;
using constants::ONE;

CMlxLoaderMulan2::CMlxLoaderMulan2(std::shared_ptr < CMlxLoaderCommand > command_obj,
                                   std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    CMlxLoaderMulanBase(std::move(command_obj), std::move(mlx_progress_obj)) {}

const MlxChip * CMlxLoaderMulan2::get_mulan_chip(const std::string& identifier) const {
    return ::get_mulan2_chip("generic");
}

uint32_t CMlxLoaderMulan2::get_read_flash_crc_delay() const {
    return CMlxLoaderMulan2::FLASH_CRC_CALC_TIME;
}

int CMlxLoaderMulan2::write_flash(uint8_t nad,
                                  intelhex::hex_data& hex_data,
                                  const intelhex::hex_data* ldr_hex) const {
    if (ldr_hex == nullptr) {
        set_last_error(ERR_MLX_LOADER_LDR_HEX_FILE_MISSING);
        return constants::FAILURE;
    }

    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;

    uint32_t start_addr = ldr_hex->min_address();

    if (start_addr != (flash->start + flash->length / 2)) {
        set_last_error(ERR_MLX_LOADER_LDR_INVALID_START_ADDR);
        return constants::FAILURE;
    }

    const uint32_t ulStartPos = flash->start + flash->length / 2;

    intelhex::hex_data* loader_hex = const_cast < intelhex::hex_data * > (ldr_hex);
    intelhex::hex_data& loader_hex_ref = *loader_hex;
    std::vector < uint8_t > ldr_flash_block1 = utilities::generateVectorFromHexData(
        loader_hex_ref, ulStartPos, (flash->length / 2));

    start_addr = hex_data.min_address();
    uint32_t length = hex_data.max_address() + 1 - flash->start;

    if (auto ret = check_full_memory_content(start_addr, length, flash->start, flash->length); ret < 0) {
        return ret;
    }

    std::vector < uint8_t >
    app_flash_block1 = utilities::generateVectorFromHexData(hex_data, flash->start, (flash->length / 2));

    std::vector < uint8_t >
    app_flash_block2 = utilities::generateVectorFromHexData(hex_data, ulStartPos, (flash->length / 2));

    std::vector < uint8_t >
    app_vector = utilities::generateVectorFromHexData(hex_data, ADR_VECTOR_START, (flash->page));

    std::optional < uint8_t > rloader_state;
    std::optional < uint16_t > rblock_size;
    std::optional < uint16_t > ropp_time;
    if (auto ret = this->command()->status(nad, rloader_state, rblock_size, ropp_time); ret < 0) {
        return ret;
    }

    if (!rloader_state.has_value()) {
        set_last_error(ERR_MLX_LOADER_VALUE_EXPECTED);
        return constants::FAILURE;
    }

    bool boProgramming = true;
    while (boProgramming) {
        switch (rloader_state.value()) {
            case 0: {
                // switch to loader state 1 by disabling user program
                this->mlx_progress()->update(0, 0, "", 0, 5);
                const std::vector < uint8_t > content = {0x01, 0x00};
                if (auto ret =
                        this->command()->write_flash(nad, ADR_DISABLE_USER_PRG, content, flash->page,
                                                     flash->write_time);
                    ret < 0) {
                    return ret;
                }
            }
            break;

            case 1: {
                // write upper half of the Flash with LoaderB content
                this->mlx_progress()->update(0, 0, "writing loader", 5, 35);
                if (auto ret =
                        this->command()->write_flash(nad, ulStartPos, ldr_flash_block1, flash->page, flash->write_time);
                    ret < 0) {
                    return ret;
                }
            }
            break;

            case 2: {
                // write lower half of the Flash with app content
                this->mlx_progress()->update(0, 0, "writing app stage1", 35, 65);
                if (auto ret =
                        this->command()->write_flash(nad, flash->start, app_flash_block1, flash->page,
                                                     flash->write_time);
                    ret < 0) {
                    return ret;
                }

                // write vectors page
                this->mlx_progress()->update(0, 0, "writing vector", 65, 70);
                if (auto ret =
                        this->command()->write_flash(nad, CMlxLoaderMulan2::ADR_VECTOR_START, app_vector, flash->page,
                                                     flash->write_time);
                    ret < 0) {
                    return ret;
                }
            }
            break;

            case 3: {
                // write upper half of the Flash with app content
                this->mlx_progress()->update(0, 0, "writing app stage2", 70, 100);
                if (auto ret =
                        this->command()->write_flash(nad, ulStartPos, app_flash_block2, flash->page, flash->write_time);
                    ret < 0) {
                    return ret;
                }

                // done programming, enable user program
                const std::vector < uint8_t > content = {0x00, 0x00};
                if (auto ret =
                        this->command()->write_flash(nad, ADR_ENABLE_USER_PRG, content, flash->page, flash->write_time);
                    ret < 0) {
                    return ret;
                }

                boProgramming = false;
            }
            break;
            default: {
                /* NOTHING */
            }
            break;
        }

        if (boProgramming) {
            auto next_state = rloader_state.value() + 1;

            if (auto ret = this->command()->status(nad, rloader_state, rblock_size, ropp_time); ret < 0) {
                return ret;
            }

            if (!rloader_state.has_value()) {
                set_last_error(ERR_MLX_LOADER_VALUE_EXPECTED);
                return constants::FAILURE;
            }

            if (rloader_state.value() != next_state) {
                set_last_error(ERR_MLX_LOADER_LDR_INVALID_STATE);
                return constants::FAILURE;
            }

            mlx::loader_pl_t expected_phy, current_phy;
            current_phy = expected_phy = this->command()->transport_layer()->get_current_physical_layer();
            if (current_phy == mlx::loader_pl_t::fast) {
                next_state = 0xFF;
            }

            if (auto ret = this->command()->restart(nad, next_state); ret < 0) {
                return ret;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(TIME_RESTART));

            mlx::LoaderPlatform rplatform;
            std::vector < uint8_t > rextra;
            if (auto ret = this->command()->enter_prog_mode(nad, rplatform, rextra, TIME_ENTER_PROG); ret < 0) {
                return ret;
            }

            // re-unlock since the chip was reset
            if (!unlock_key.empty()) {
                if (auto ret = const_cast < CMlxLoaderMulan2 * > (this)->unlock_device(nad, unlock_key); ret < 0) {
                    return ret;
                }
            }

            // switch back to fast protocol
            if (expected_phy == mlx::loader_pl_t::fast) {
                uint32_t rfast_baud = this->command()->transport_layer()->get_fast_baudrate();
                uint8_t ldr_state {};
                this->command()->switch_to_fast_protocol(nad, rfast_baud, ldr_state);
            }
        }
    }

    return constants::SUCCESS;
}

