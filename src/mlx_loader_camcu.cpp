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

#include "./mlx_chips.hpp"
#include "./error_handler.h"

#include "mlx_loader_camcu.hpp"

CMlxLoaderCamcu::CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj) :
    CMlxLoaderBase(command_obj) {
    this->mlxchip = nullptr;
    this->has_write_data_lin_direct_response = false;
    this->has_write_data_fast_direct_response = false;
}

int CMlxLoaderCamcu::setup(uint8_t nad,
                           uint8_t * enter_prog_resp,
                           size_t enter_prog_resp_len,
                           std::shared_ptr < uint32_t * > prot_keys,
                           size_t prot_keys_len) {
    int retval = -1;
    uint16_t project_id = *(reinterpret_cast < uint16_t * > (&enter_prog_resp[0]));

    this->mlxchip = get_camcu_chip(project_id);

    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NOT_SUPPORTED);
    } else if (this->mlxchip->bootloaders.lin_loader) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
    } else {
        if (prot_keys) {
            this->prot_keys = std::move(prot_keys);
            this->prot_keys_len = prot_keys_len;
            /* retval = this->unlock_device(nad, prot_keys); */
        } else {
            retval = 0;
        }

        this->has_write_data_lin_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_lin_resp;
        this->has_write_data_fast_direct_response = this->mlxchip->bootloaders.lin_loader->write_data_fast_resp;
    }

    return retval;
}
