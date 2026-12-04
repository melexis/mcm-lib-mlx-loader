/**
 * @file
 * @brief Melexis loader class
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
 * @details implementations of the Melexis loader class.
 */
#include <cstdint>
#ifdef DEBUG
#include <iostream>
#endif
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "mlx_loader_transport_layer.hpp"
#include "mlx_loader_command.hpp"
#include "mlx_loader_err.hpp"
#include "mlx_loader.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_loader_mulan3.hpp"
#include "mlx_loader_mulan2.hpp"
#include "mlx_loader_812xy.hpp"
#include "mlx_loader_camcu.hpp"

using constants::FAILURE;
using constants::SUCCESS;

CMlxLoader::CMlxLoader(std::shared_ptr < CLinProtocol > lin_obj, std::shared_ptr < CFastProtocol > fast_obj,
                       std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    mlx_progress_obj(std::move(mlx_progress_obj)) {
    this->tl_obj = std::make_shared < CMlxLoaderTransportLayer > (lin_obj, fast_obj);
    this->cmd_obj = std::make_shared < CMlxLoaderCommand > (this->tl_obj, this->mlx_progress_obj);

    lin_device.nad = 0x7Fu;
    lin_device.protocol_typ = mlx::loader_pl_t::fast;
}

int CMlxLoader::setup(uint8_t nad,
                      const std::vector < uint8_t >& unlock_key,
                      mlx::loader_pl_t protocol_typ,
                      mlx::LoaderPlatform platform) {
    lin_device.nad = nad;
    lin_device.protocol_typ = protocol_typ;

    // make sure the transport layer is in LIN mode
    this->tl_obj->switch_physical_layer(mlx::loader_pl_t::lin);

    bool skip_response = false;
    mlx::LoaderPlatform rplatform = mlx::LoaderPlatform::unknown;
    if (platform == mlx::LoaderPlatform::mlx812xy) {
        skip_response = true;
    }

    // enter programming mode, mlx812xy bootloader does not send a response when entering programming mode
    std::vector < uint8_t > rextra;
    if (auto ret = this->cmd_obj->enter_prog_mode(lin_device.nad, rplatform, rextra,
                                                  CMlxLoaderCommand::OPERATION_FINISH_DELAY, skip_response); ret < 0) {
        return ret;
    }

#ifdef DEBUG
    std::ios_base::fmtflags original_flags = std::cout.flags();
    std::cout << "Detected platform type :" <<  rplatform << std::endl;
    std::cout.flags(original_flags);
#endif

    if (platform == mlx::LoaderPlatform::unknown) {
        /* user requested platform to be detected based on EPM response */
        if (rplatform == mlx::LoaderPlatform::unknown) {
            set_last_error(ERR_MLX_LOADER_UNKOWN_PLTF);
            return FAILURE;
        }
        platform = rplatform;
    }

    switch (platform) {
        case mlx::LoaderPlatform::camcu:
            this->ldr_obj = std::make_unique < CMlxLoaderCamcu > (this->cmd_obj, this->mlx_progress_obj);
            break;
        case mlx::LoaderPlatform::mulan2:
            this->ldr_obj = std::make_unique < CMlxLoaderMulan2 > (this->cmd_obj, this->mlx_progress_obj);
            break;
        case mlx::LoaderPlatform::mulan3:
            this->ldr_obj = std::make_unique < CMlxLoaderMulan3 > (this->cmd_obj, this->mlx_progress_obj);
            break;
        case mlx::LoaderPlatform::mlx812xy:
            this->ldr_obj = std::make_unique < CMlxLoader812xy > (this->cmd_obj, this->mlx_progress_obj);
            break;
        default:
            // Nothing
            break;
    }

    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_UNKOWN_PLTF);
        return FAILURE;
    }

    if (auto ret = this->loader()->setup(nad, rextra, unlock_key); ret < 0) {
        return ret;
    }

    if (lin_device.protocol_typ == mlx::loader_pl_t::fast) {
        uint32_t rfast_baud = this->transport_layer()->get_fast_baudrate();
        uint8_t rloader_state {};
        this->command()->switch_to_fast_protocol(lin_device.nad, rfast_baud, rloader_state);
    }

    return SUCCESS;
}

int CMlxLoader::teardown() const {
    if (this->loader() != nullptr) {
        if (auto ret = this->loader()->teardown(lin_device.nad); ret < 0) {
            return ret;
        }
    }

    constexpr uint8_t INVALID_STATE = 0xFF;
    return this->command()->restart(lin_device.nad, INVALID_STATE);
}

int CMlxLoader::load_hex_file(const std::string& pathname, intelhex::hex_data& rhexdata) {
    return utilities::load_hex_file(pathname, rhexdata);
}

int CMlxLoader::write_flash(intelhex::hex_data& hexdata, const intelhex::hex_data* ldr_hex) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->write_flash(lin_device.nad, hexdata, ldr_hex);
}

int CMlxLoader::verify_flash(intelhex::hex_data& hexdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->verify_flash(lin_device.nad, hexdata);
}

int CMlxLoader::verify_flash_by_crc(intelhex::hex_data& hexdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->verify_flash_by_crc(lin_device.nad, hexdata);
}

int CMlxLoader::read_nvram(uint32_t start_addr, uint16_t nr_bytes, std::vector < uint8_t >& rdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->read_nvmemory(lin_device.nad, start_addr, nr_bytes, rdata);
}

int CMlxLoader::write_nvram(uint32_t start_addr, const std::vector < uint8_t >& data) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->write_nvmemory(lin_device.nad, start_addr, data);
}

int CMlxLoader::verify_nvram(uint32_t start_addr, const std::vector < uint8_t >& data) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->verify_nvmemory(lin_device.nad, start_addr, data);
}

int CMlxLoader::read_nvram_to_hex(intelhex::hex_data& rhexdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->read_nvmemory_to_hex(lin_device.nad, rhexdata);
}

int CMlxLoader::write_nvram_from_hex(intelhex::hex_data& hexdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->write_nvmemory_from_hex(lin_device.nad, hexdata);
}

int CMlxLoader::verify_nvmemory_by_hex(intelhex::hex_data& hexdata) const {
    if (this->loader() == nullptr) {
        set_last_error(ERR_MLX_LOADER_OBJECT_EXPECTED);
        return FAILURE;
    }

    return this->loader()->verify_nvmemory_by_hex(lin_device.nad, hexdata);
}
