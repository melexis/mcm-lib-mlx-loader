/**
 * @file
 * @brief Melexis loader 812xy class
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
 * @details declarations of the Melexis loader 812xy class.
 */

#ifndef MLX_LOADER_812XY_HPP_
#define MLX_LOADER_812XY_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>

#include "mlx_loader_base.hpp"

class CMlxLoader812xy: public CMlxLoaderBase {
 public:
    /** constructor */
    explicit CMlxLoader812xy(std::shared_ptr < CMlxLoaderCommand > command_obj);

    /** function to get the mulan2 or mulan3 chip description class
     *
     * @param[in]  identifier detected 812xy platform/chip
     */
    const MlxChip * get_mulan_chip(const std::string& identifier) const;

    /** function to get the platform specific delay time for the function read_flash_crc
     *
     * @retval  -1  delay time.
     */
    virtual uint32_t get_read_flash_crc_delay() const = 0;

    /** setup the bootloader
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  enter_prog_resp  enter programming mode extra info received from slave.
     * @param[in]  unlock_key  value of the protection key to be used.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    int setup(uint8_t nad,
              const std::vector < uint8_t >& enter_prog_resp,
              const std::vector < uint8_t >& unlock_key) final;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to program.
     * @param[in]  hex_data  application hex data to be programmed.
     * @param[in]  ldr_hex  the loader hex to be programmed.
     * @param[in]  fast_baudrate  applicable FAST protocol bus speed when not 0.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_flash(uint8_t nad,
                    intelhex::hex_data& hex_data,
                    const intelhex::hex_data* ldr_hex = nullptr) const final;
                    
    /** Verify the flash content of a chip using the HW BIST module
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  hex data to be verified.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const final;

    /** Write EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const final;

 protected:
    static constexpr uint16_t FLASH_CRC_CALC_TIME = 250;
    static constexpr uint16_t ERASE_ENTIRE_FLASH_DELAY = 2000;
};

#endif  // MLX_LOADER_812XY_HPP_
