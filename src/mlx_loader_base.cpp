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
#include <cstdint>
#include <utility>

#include "./error_handler.h"

#include "mlx_loader_base.hpp"

CMlxLoaderBase::CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    cmd_obj(std::move(command_obj)) {
    prot_keys = nullptr;
}

int CMlxLoaderBase::teardown(uint8_t nad) {
    int retval = 0;

    if (prot_keys != nullptr) {
        /* this->command()->set_key(nad, 0x00); */
        prot_keys = nullptr;
    }

    return retval;
}
