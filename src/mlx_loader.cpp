/**
 * @file
 * @brief Melexis loader class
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
 * @details implementations of the Melexis loader class.
 */
#include <cstdint>
#include <utility>

#include "./mlx_loader_transport_layer.hpp"
#include "./mlx_loader_command.hpp"
#include "./error_handler.h"

#include "mlx_loader.hpp"
#include "constants.hpp"
#include "utilities.hpp"

using constants::FAILURE;
using constants::SUCCESS;

CMlxLoader::CMlxLoader(std::shared_ptr < CLinProtocol > lin_obj, std::shared_ptr < CFastProtocol > fast_obj) {
    this->tl_obj = std::make_shared < CMlxLoaderTransportLayer > (lin_obj, fast_obj);
    this->cmd_obj = std::make_shared < CMlxLoaderCommand > (this->tl_obj);
    this->ldr_camcu_obj = std::make_unique < CMlxLoaderCamcu > (this->cmd_obj);
}

int CMlxLoader::setup() const {
    this->tl_obj->switch_physical_layer(CMlxLoaderTransportLayer::lin);
    return SUCCESS;
}

int CMlxLoader::load_hex_file(const std::string& pathname) {
    if( auto result = utilities::load_hex_file(pathname, hexfile); result >= 0 ) {
        hexpath = pathname;
    }
    return constants::SUCCESS;
}

