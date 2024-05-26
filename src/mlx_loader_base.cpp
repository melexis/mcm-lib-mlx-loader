/**
 * @file
 * @brief Melexis loader base class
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
 * @details implementations of the Melexis loader base class.
 */
#include <utility>
#include <memory>
#include <vector>

#include "./error_handler.h"
#include "mlx_loader_base.hpp"
#include "constants.hpp"

using constants::FAILURE;
using constants::SUCCESS;

CMlxLoaderBase::CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    cmd_obj(std::move(command_obj)) { }

int CMlxLoaderBase::teardown(uint8_t nad) {
    this->unlock_key.clear();
    return SUCCESS;
}

int CMlxLoaderBase::unlock_device(uint8_t nad, const std::vector < uint8_t >& unlock_key) {
    this->unlock_key = unlock_key;
    return this->command()->set_key(nad, this->unlock_key);
}

int CMlxLoaderBase::verify_flash(uint8_t nad, const intelhex::hex_data& hex_data) {
    return FAILURE;
}

int CMlxLoaderBase::read_nvmemory(uint8_t nad, uint32_t start_addr, uint16_t nr_bytes, std::vector < uint8_t >& rdata) {
    return FAILURE;
}

int CMlxLoaderBase::verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) {
    return FAILURE;
}

int CMlxLoaderBase::read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data) {
    return FAILURE;
}

int CMlxLoaderBase::write_nvmemory_from_hex(uint8_t nad, const intelhex::hex_data& hex_data) {
    return FAILURE;
}

int CMlxLoaderBase::verify_nvmemory_by_hex(uint8_t nad, const intelhex::hex_data& hex_data) {
    return FAILURE;
}
