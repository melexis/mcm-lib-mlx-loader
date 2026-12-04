/**
 * @file
 * @brief Melexis loader base class interface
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
 * @details declarations of the Melexis loader base class interface.
 */

#pragma once
#include <cstdint>
#include <vector>

#include "intelhex_wrapper.hpp"
#include "mlx_loader_command.hpp"

class IMlxLoaderBase {
 public:
    /** constructor */
    IMlxLoaderBase() = default;

    /** destructor */
    virtual ~IMlxLoaderBase() = default;

    /** setup the bootloader
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  enter_prog_resp  enter programming mode extra info received from slave.
     * @param[in]  unlock_key  value of the protection key to be used.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int setup(uint8_t nad,
                      const std::vector < uint8_t >& enter_prog_resp,
                      const std::vector < uint8_t >& unlock_key) = 0;

    /** teardown the bootloader
     *
     * @param[in]  nad  slave node address.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int teardown(uint8_t nad) = 0;

    /** Unlock a flash read/write protected device
     *
     * @note  This function shall be called before any access
     *        to the nvmemory or read from flash.
     * @param[in]  nad  slave node address.
     * @param[in]  unlock_key  value of the protection key to be used.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int unlock_device(uint8_t nad, const std::vector < uint8_t >& unlock_key) = 0;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to program.
     * @param[in]  hex_data  application hex data to be programmed.
     * @param[in]  ldr_hex  the loader hex to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_flash(uint8_t nad, intelhex::hex_data& hex_data,
                            const intelhex::hex_data* ldr_hex = nullptr) const = 0;

    /** Verify the flash content of a chip using the HW BIST module
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  hex data to be verified.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Write EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address.
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const = 0;

    /** Verify the flash content of a chip
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  comparison data for the verification.
     * @retval  0  the data are equal.
     * @retval  -1  otherwise.
     */
    virtual int verify_flash(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Read EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address.
     * @param[in]  start_addr  address to start reading data from.
     * @param[in]  nr_bytes  number of bytes to read.
     * @param[out]  rdata  bytes which where read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int read_nvmemory(uint8_t nad, uint32_t start_addr, uint16_t nr_bytes,
                              std::vector < uint8_t >& rdata) const = 0;

    /** Verify the EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address.
     * @param[in]  start_addr  address to start verifying data from.
     * @param[in]  data  comparison data for the verification.
     * @retval   0  the data are equal.
     * @retval  -1  otherwise.
     */
    virtual int verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const = 0;

    /** Read the EEPROM/NVRAM content and write to a hex container
     *
     * @param[in]  nad  slave node address.
     * @param[out]  rhex_data  container for data to be read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data) = 0;

    /** Write EEPROM/NVRAM memory using a given hex container
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  container with data to be written.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_nvmemory_from_hex(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Verify the EEPROM/NVRAM content with the content from a hex container
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  container with data to be compared.
     * @retval  0  the data are equal.
     * @retval  -1  otherwise.
     */
    virtual int verify_nvmemory_by_hex(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** getter for the loader command object
     *
     * @returns currently used loader command object.
     */
    virtual CMlxLoaderCommand * command(void) const = 0;
};
