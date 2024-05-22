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
 * @details declarations of the Melexis loader base class.
 */

#ifndef MLX_LOADER_BASE_HPP_
#define MLX_LOADER_BASE_HPP_

#include <intelhex.h>
#include <cstdint>
#include <vector>
#include <memory>

#include "mlx_loader_command.hpp"

class CMlxLoaderBase {
 public:
    /** constructor */
    explicit CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj);

    /** destructor */
    virtual ~CMlxLoaderBase() = default;

    /** setup the bootloader
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  enter_prog_resp  enter programming mode extra info received from slave.
     * @param[in]  enter_prog_resp_len  length of the `enter_prog_resp`.
     * @param[in]  prot_key value of the protection key to be used. Nullptr if no key to be used.
     * @param[in]  prot_key_len  length of the `prot_key`.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int setup(uint8_t nad,
                      uint8_t * enter_prog_resp,
                      size_t enter_prog_resp_len,
                      std::shared_ptr < uint8_t * > prot_keys,
                      size_t prot_keys_len) = 0;



    /** teardown the bootloader
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    int teardown(uint8_t nad);

    /** Unlock a flash read/write protected device
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  prot_key  value of the protection key to be used.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int unlock_device(uint8_t nad, const std::vector < uint8_t >& prot_key);

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  flash_hex  hex data to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int write_flash(uint8_t nad, intelhex::hex_data& hex_data) const = 0;

    /**  verify the flash cs memory of the connected ic
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  flash_hex  hex data to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& flash_hex) const = 0;

    /**  Write EEPROM content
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
     * @param[in]  flash_hex  hex data to be programmed.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_flash(uint8_t nad, const intelhex::hex_data& flash_hex);

    /**  Read EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start reading data from.
     * @param[in]  nr_bytes  number of bytes to read.
     * @param[in]  rdata  bytes which where read.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvmemory(uint8_t nad, uint32_t start_addr, uint16_t nr_bytes,
                      std::vector < uint8_t >& rdata);

    /**   Verify the EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start verifying data from.
     * @param[in]  rdata  data to be verified in the memory.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& rdata);

    /**   Read the EEPROM/NVRAM content and write to a hex container
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  rhex_data  container for data to be read.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data);

    /**    Write EEPROM/NVRAM memory using a given hex container
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  rhex_data  container with data to be written.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvmemory_from_hex(uint8_t nad, const intelhex::hex_data& rhex_data);

    /**    Verify the EEPROM/NVRAM content with the content from a hex file
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  rhex_data  container with data to be compared.
     * @retval  >=  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_nvmemory_by_hex(uint8_t nad, const intelhex::hex_data& rhex_data);

    /** getter for the loader command object
     *
     * @returns currently used loader command object.
     */
    CMlxLoaderCommand * command(void) const {
        return this->cmd_obj.get();
    }

 protected:
    std::vector < uint8_t > unlock_key {};

 private:
    std::shared_ptr < CMlxLoaderCommand > cmd_obj {};
};

#endif  // MLX_LOADER_BASE_HPP_
