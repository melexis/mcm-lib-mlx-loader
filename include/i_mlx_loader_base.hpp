/**
 * @file
 * @brief Melexis loader base class interface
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
 * @details declarations of the Melexis loader base class interface.
 */

#pragma once
#include <cstdint>
#include <vector>

#include "intelhex.h"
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
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int teardown(uint8_t nad) = 0;

    /** Unlock a flash read/write protected device
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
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
     * @param[in]  fast_baudrate  applicable FAST protocol bus speed when not 0.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_flash(uint8_t nad, intelhex::hex_data& hex_data,
                            const intelhex::hex_data* ldr_hex = nullptr, uint32_t fast_baudrate = 0) const = 0;

    /** Verify the flash content of a chip using the HW BIST module
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  hex_data  hex data to be verified.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Write EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const = 0;

    /** Verify the flash content of a chip
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  hex_data  comparison data for the verification.
     * @retval  0  the data are equal.
     * @retval  -1  otherwise.
     */
    virtual int verify_flash(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Read EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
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
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start verifying data from.
     * @param[in]  data  pointer to the comparison data for the verification.
     * @retval   0  the data are equal.
     * @retval  -1  otherwise.
     */
    virtual int verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const = 0;

    /** Read the EEPROM/NVRAM content and write to a hex container
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[out]  rhex_data  container for data to be read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data) = 0;

    /** Write EEPROM/NVRAM memory using a given hex container
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  hex_data  container with data to be written.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_nvmemory_from_hex(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /** Verify the EEPROM/NVRAM content with the content from a hex file
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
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
