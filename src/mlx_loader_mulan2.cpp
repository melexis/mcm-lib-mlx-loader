/**
 * @file
 * @brief Melexis loader mulan2 class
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

#include "./error_handler.hpp"
#include "./mlx_chips.hpp"
#include "mlx_loader_mulan2.hpp"
#include "crc.hpp"
#include "constants.hpp"

using constants::ZERO;
using constants::ONE;

// helper function to retrieve mulan3-specific chip data
// this function has to be implemented somewhere else later and is only included here temporarily
// to avoid compiler errors
const MlxChip * get_mulan2_chip(const std::string& identifier) {
    return nullptr;
}

CMlxLoaderMulan2::CMlxLoaderMulan2(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    CMlxLoaderMulanBase(std::move(command_obj)) {}

const MlxChip * CMlxLoaderMulan2::get_mulan_chip(const std::string& identifier) const {
    return get_mulan2_chip(identifier);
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

    const Flash* flash = this->mlxchip->memories.flash;

    uint32_t start_addr = ldr_hex->min_address();
    uint32_t length = ldr_hex->max_address() + 1 - start_addr;

    if (start_addr != (flash->start + flash->length / 2)) {
        set_last_error(ERR_MLX_LOADER_LDR_INVALID_START_ADDR);
        return constants::FAILURE;
    }

    const uint32_t ulStartPos = flash->start + flash->length / 2;

    intelhex::hex_data* loader_hex = const_cast < intelhex::hex_data * > (ldr_hex);
    std::vector < uint8_t > ldr_flash_block1(flash->length / 2);
    std::generate(ldr_flash_block1.begin(), ldr_flash_block1.end(), [ =, index = 0]() mutable {
        return loader_hex->get(ulStartPos + index++);
    });

    start_addr = hex_data.min_address();
    length = hex_data.max_address() + 1 - flash->start;
    if ((start_addr != flash->start) || (length != flash->length)) {
        set_last_error(ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT);
        return constants::FAILURE;
    }

    std::vector < uint8_t > app_flash_block1(flash->length / 2);
    std::generate(app_flash_block1.begin(), app_flash_block1.end(), [ =, index = 0]() mutable {
        return hex_data.get(flash->start + index++);
    });

    std::vector < uint8_t > app_flash_block2(flash->length / 2);
    std::generate(app_flash_block2.begin(), app_flash_block2.end(), [ =, index = 0]() mutable {
        return hex_data.get(ulStartPos + index++);
    });

    std::vector < uint8_t > app_vector(flash->page);
    std::generate(app_vector.begin(), app_vector.end(), [ =, index = 0]() mutable {
        return hex_data.get(ADR_VECTOR_START + index++);
    });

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
                if (auto ret =
                        this->command()->write_flash(nad, ulStartPos, ldr_flash_block1, flash->page, flash->write_time);
                    ret < 0) {
                    return ret;
                }
            }
            break;

            case 2: {
                // write lower half of the Flash with app content
                if (auto ret =
                        this->command()->write_flash(nad, flash->start, app_flash_block1, flash->page,
                                                     flash->write_time);
                    ret < 0) {
                    return ret;
                }

                // write vectors page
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

            mlx::loader_pl_t expected_phy = this->command()->transport_layer()->get_current_physical_layer();
            if (this->command()->transport_layer()->get_current_physical_layer() == mlx::loader_pl_t::fast) {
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
                uint8_t rloader_state {};
                this->command()->switch_to_fast_protocol(nad, rfast_baud, rloader_state);
            }
        }
    }

    return constants::SUCCESS;
}

