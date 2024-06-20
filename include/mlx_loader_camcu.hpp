/**
 * @file
 * @brief Melexis loader camcu class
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
 * @details declarations of the Melexis loader camcu class.
 */

#ifndef MLX_LOADER_CAMCU_HPP_
#define MLX_LOADER_CAMCU_HPP_

#include <memory>
#include <vector>
#include <cstdint>

#include "mlx_loader_base.hpp"

class CMlxLoaderCamcu: public CMlxLoaderBase {
 public:
    /** constructor */
    explicit CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj);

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
                    const intelhex::hex_data* ldr_hex = nullptr,
                    uint32_t fast_baudrate = 0 ) const final;

    /** Verify the flash content of a chip using the HW BIST module
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  hex_data  hex data to be verified.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& hex_data) const final;

    /** Write EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const final;

 private:
    /** write programming keys
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_prog_keys(uint8_t nad) const;
};

#endif  // MLX_LOADER_CAMCU_HPP_
