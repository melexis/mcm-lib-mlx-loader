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

#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "mlx_loader.h"
#endif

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
        if (auto ret = this->command()->switch_to_fast_protocol(lin_device.nad, rfast_baud, rloader_state); ret < 0) {
            return ret;
        }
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

#ifdef ESP_PLATFORM

void mlxldr_init(void) {
    ESP_ERROR_CHECK(rmt_fast_init((gpio_num_t)CONFIG_FAST_PHY_TX, (gpio_num_t)CONFIG_FAST_PHY_RX));
}

esp_err_t mlxldr_enable(void) {
    return (linmaster_enable() == LIN_OK) ? ESP_OK : ESP_FAIL;
}

esp_err_t mlxldr_disable(void) {
    (void)rmt_fast_disable();
    (void)linmaster_disable();
    return ESP_OK;
}

const char *mlxldr_err_to_string(void) {
    return format_last_error();
}

int mlxldr_readChipInfo(uint8_t nad,
                        uint16_t lin_baudrate,
                        uint16_t *project_info,
                        size_t project_info_len) {
    if (mlxldr_chipPowered()) {
        mlxldr_chipPower(false);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    mlxldr_chipPower(true);
    vTaskDelay(pdMS_TO_TICKS(50));

    auto lin_prot = std::make_shared<CLinProtocol>();
    auto fast_prot = std::make_shared<CFastProtocol>();
    auto progress = std::make_shared<MlxProgress>();
    CMlxLoader loader(lin_prot, fast_prot, progress);

    if (loader.transport_layer()->set_lin_baudrate(lin_baudrate) < 0) {
        mlxldr_chipPower(false);
        return get_last_error();
    }

    (void)loader.transport_layer()->switch_physical_layer(mlx::loader_pl_t::lin);

    mlx::LoaderPlatform rplatform = mlx::LoaderPlatform::unknown;
    std::vector<uint8_t> rextra;
    int retval = loader.command()->enter_prog_mode(nad,
                                                   rplatform,
                                                   rextra,
                                                   CMlxLoaderCommand::OPERATION_FINISH_DELAY,
                                                   false);
    if (retval >= 0) {
        size_t nr_words = rextra.size() / sizeof(uint16_t);
        if (nr_words > project_info_len) {
            nr_words = project_info_len;
        }
        if ((project_info != nullptr) && (nr_words > 0u)) {
            memcpy(project_info, rextra.data(), nr_words * sizeof(uint16_t));
        }
        retval = static_cast<int>(nr_words);
    } else {
        retval = get_last_error();
    }

    (void)loader.command()->restart(nad, 0xFFu);
    (void)mlxldr_disable();
    mlxldr_chipPower(false);

    return retval;
}

int mlxldr_doAction(uint8_t nad,
                    uint16_t lin_baudrate,
                    bool fast_protocol,
                    uint32_t fast_baudrate,
                    const uint8_t *unlock_key,
                    size_t unlock_key_len,
                    mlxldr_platform_t platform,
                    mlxldr_memory_t memory,
                    mlxldr_action_t action,
                    ihexContainer_t *ihex,
                    ihexContainer_t *ldr_ihex) {
    if (ihex == nullptr) {
        return set_last_error(ERR_BTL_FILE_NOT_LOADED);
    }

    if (mlxldr_chipPowered()) {
        mlxldr_chipPower(false);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    mlxldr_chipPower(true);
    vTaskDelay(pdMS_TO_TICKS(50));

    auto lin_prot = std::make_shared<CLinProtocol>();
    auto fast_prot = std::make_shared<CFastProtocol>();
    auto progress = std::make_shared<MlxProgress>();
    CMlxLoader loader(lin_prot, fast_prot, progress);

    int retval = loader.transport_layer()->set_lin_baudrate(lin_baudrate);
    if ((retval >= 0) && fast_protocol) {
        retval = loader.transport_layer()->set_fast_baudrate(fast_baudrate);
    }

    std::vector<uint8_t> key_vec;
    if ((unlock_key != nullptr) && (unlock_key_len > 0u)) {
        key_vec.assign(unlock_key, unlock_key + unlock_key_len);
    }

    mlx::LoaderPlatform cpp_platform = mlx::LoaderPlatform::unknown;
    switch (platform) {
        case MLXLDR_PLTF_MULAN2:
            cpp_platform = mlx::LoaderPlatform::mulan2;
            break;
        case MLXLDR_PLTF_MULAN3:
            cpp_platform = mlx::LoaderPlatform::mulan3;
            break;
        case MLXLDR_PLTF_CAMCU:
            cpp_platform = mlx::LoaderPlatform::camcu;
            break;
        case MLXLDR_PLTF_812XY:
            cpp_platform = mlx::LoaderPlatform::mlx812xy;
            break;
        default:
            cpp_platform = mlx::LoaderPlatform::unknown;
            break;
    }

    mlx::loader_pl_t pl = fast_protocol ? mlx::loader_pl_t::fast : mlx::loader_pl_t::lin;
    if (retval >= 0) {
        retval = loader.setup(nad, key_vec, pl, cpp_platform);
    }

    if (retval >= 0) {
        intelhex::hex_data hexdata(ihex, false);
        std::unique_ptr<intelhex::hex_data> ldr_hexdata;
        if (ldr_ihex != nullptr) {
            ldr_hexdata = std::make_unique<intelhex::hex_data>(ldr_ihex, false);
        }
        if (memory == MLXLDR_MEM_FLASH) {
            if (action == MLXLDR_ACT_PROGRAM) {
                retval = loader.write_flash(hexdata, ldr_hexdata.get());
            } else if (action == MLXLDR_ACT_VERIFY) {
                retval = loader.verify_flash(hexdata);
            } else if (action == MLXLDR_ACT_VERIFY_CRC) {
                retval = loader.verify_flash_by_crc(hexdata);
            } else {
                retval = set_last_error(ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED);
            }
        } else if (memory == MLXLDR_MEM_NVRAM) {
            if (action == MLXLDR_ACT_PROGRAM) {
                retval = loader.write_nvram_from_hex(hexdata);
            } else if ((action == MLXLDR_ACT_VERIFY) || (action == MLXLDR_ACT_VERIFY_CRC)) {
                retval = loader.verify_nvmemory_by_hex(hexdata);
            } else {
                retval = set_last_error(ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED);
            }
        } else {
            retval = set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
        }
    }

    (void)loader.teardown();
    (void)mlxldr_disable();
    mlxldr_chipPower(false);

    if (retval < 0) {
        retval = get_last_error();
        if (retval >= 0) {
            retval = ERR_UNKNOWN;
        }
    }

    return retval;
}

extern "C" void __attribute__((weak)) mlxldr_chipPower(bool enable) {
    (void)enable;
}

extern "C" bool __attribute__((weak)) mlxldr_chipPowered(void) {
    return false;
}

#endif  // ESP_PLATFORM
