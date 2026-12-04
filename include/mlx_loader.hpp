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
 * @addtogroup lib_mlx_loader Melexis Loader Library
 *
 * @details declarations of the Melexis loader class.
 */

#ifndef MLX_LOADER_HPP_
#define MLX_LOADER_HPP_

#include <cstdint>
#include <memory>
#include <utility>
#include <string>
#include <vector>

#include "intelhex_wrapper.hpp"
#include "fast_protocol.hpp"
#include "lin_protocol.hpp"
#include "mlx_loader_transport_layer.hpp"
#include "mlx_loader_command.hpp"
#include "i_mlx_loader_base.hpp"
#include "mlx_progress.hpp"

class CLinDevice {
 public:
    uint8_t nad;
    mlx::loader_pl_t protocol_typ;
};

class CMlxLoader {
 public:
    /** constructor */
    CMlxLoader(std::shared_ptr < CLinProtocol > lin_obj,
               std::shared_ptr < CFastProtocol > fast_obj,
               std::shared_ptr < IMlxProgress > mlx_progress);
    CMlxLoader(std::shared_ptr < CLinProtocol > lin_obj, std::shared_ptr < CFastProtocol > fast_obj) :
        CMlxLoader(std::move(lin_obj), std::move(fast_obj), nullptr) { }
    explicit CMlxLoader(std::shared_ptr < CLinProtocol > (lin_obj)) :
        CMlxLoader(std::move(lin_obj), nullptr, nullptr) { }

    /** destructor */
    ~CMlxLoader() = default;

    /** Setup the interface
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  unlock_key  value of the protection key to be used.
     * @param[in]  protocol_typ lin or fast lin protocol type to be used
     * @param[in]  platform hardware platform (camcu, mulan3...) of the chip. When unknown the library
     *                      will try to auto-detect the platform type.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int setup(uint8_t nad,
              const std::vector < uint8_t >& unlock_key,
              mlx::loader_pl_t protocol_typ = mlx::loader_pl_t::fast,
              mlx::LoaderPlatform platform = mlx::LoaderPlatform::unknown);

    /** Teardown the interface
     *
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int teardown() const;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  pathname  containing the path to the application hex file
     * @param[out]  rhexdata  returns a hexdata container containing the hex data of the read hex file.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int load_hex_file(const std::string& pathname, intelhex::hex_data& rhexdata);

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  hexdata  application hex data to be programmed.
     * @param[in]  ldr_hex  the loader hex to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_flash(intelhex::hex_data& hexdata, const intelhex::hex_data* ldr_hex = nullptr) const;

    /** Verify the flash content of a chip
     *
     * @param[in]  hexdata comparison data for the verification.
     * @retval  >=0  the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_flash(intelhex::hex_data& hexdata) const;

    /** Verify the flash content of a chip using the HW BIST module
     *
     * @param[in]  hexdata  containing the application hex data.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_flash_by_crc(intelhex::hex_data& hexdata) const;

    /** Read EEPROM/NVRAM content
     *
     * @param[in]  start_addr  address to start reading data from.
     * @param[in]  nr_bytes  number of bytes to read.
     * @param[out]  rdata  bytes which where read
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvram(uint32_t start_addr, uint16_t nr_bytes, std::vector < uint8_t >& rdata) const;

    /** Write EEPROM/NVRAM content
     *
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvram(uint32_t start_addr, const std::vector < uint8_t >& data) const;

    /** Verify the EEPROM/NVRAM content
     *
     * @param[in]  start_addr  address to start verifying data from.
     * @param[in]  data  pointer to the comparison data for the verification.
     * @retval   0  the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_nvram(uint32_t start_addr, const std::vector < uint8_t >& data) const;

    /** Read the EEPROM/NVRAM content and write to a hex container
     *
     * @param[out]  rhex_data  container for data to be read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvram_to_hex(intelhex::hex_data& rhexdata) const;

    /** Write EEPROM/NVRAM memory using a given hex container
     *
     * @param[in]  hex_data  container with data to be written.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvram_from_hex(intelhex::hex_data& hexdata) const;

    /** Verify the EEPROM/NVRAM content with the content from a hex container
     *
     * @param[in]  hex_data  container with data to be compared.
     * @retval  0 the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_nvmemory_by_hex(intelhex::hex_data& hexdata) const;

    /** getter for the loader transport layer object
     *
     * @returns currently used loader transport layer object.
     */
    CMlxLoaderTransportLayer * transport_layer(void) const {
        return this->tl_obj.get();
    }

    /** getter for the loader command object
     *
     * @returns currently used loader command object.
     */
    CMlxLoaderCommand * command(void) const {
        return this->cmd_obj.get();
    }

    /** getter for the loader camcu object
     *
     * @returns currently used loader camcu object.
     */
    IMlxLoaderBase* loader(void) const {
        if (ldr_obj) {
            return ldr_obj.get();
        }
        return nullptr;
    }

    /** Retrieve a pointer to the current IMlxProgress object.
     *
     * This method returns a raw pointer to the IMlxProgress object managed by
     * the `mlx_progress_obj` shared pointer. If the shared pointer is null,
     * it returns `nullptr`.
     *
     * @return A pointer to the IMlxProgress object, or `nullptr` if none is set.
     */
    IMlxProgress* mlx_progress(void) const {
        if (this->mlx_progress_obj) {
            return this->mlx_progress_obj.get();
        }
        return nullptr;
    }

 private:
    std::shared_ptr < CMlxLoaderTransportLayer > tl_obj {};
    std::shared_ptr < CMlxLoaderCommand > cmd_obj {};
    std::unique_ptr < IMlxLoaderBase > ldr_obj {};

    /**
     * @brief Shared pointer to an IMlxProgress instance.
     *
     * This shared pointer manages the lifecycle of an IMlxProgress instance.
     * It ensures that the progress tracking object is shared and properly
     * cleaned up when no longer in use.
     */
    std::shared_ptr < IMlxProgress > mlx_progress_obj {};

    CLinDevice lin_device {};
};

#endif  // MLX_LOADER_HPP_
