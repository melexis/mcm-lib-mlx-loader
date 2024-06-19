/**
 * @file
 * @brief Melexis loader mulan3 class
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
 * @details implementations of the Melexis loader mulan3 class.
 */

#include <utility>
#include <numeric>
#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>
#include <string>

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
    constexpr uint16_t usDelay = 250;
    return usDelay;
}
