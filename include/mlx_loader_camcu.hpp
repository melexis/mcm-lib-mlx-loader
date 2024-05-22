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

#include <intelhex.h>
#include <cstdint>
#include <memory>
#include <vector>

#include "mlx_loader_base.hpp"
#include "mlx_chips.hpp"

class CMlxLoaderCamcu: public CMlxLoaderBase {
 public:
    /** constructor */
    explicit CMlxLoaderCamcu(std::shared_ptr < CMlxLoaderCommand > command_obj);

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
    int setup(uint8_t nad,
              uint8_t * enter_prog_resp,
              size_t enter_prog_resp_len,
              std::shared_ptr < uint8_t * > prot_keys,
              size_t prot_keys_len) override;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  flash_hex  hex data to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_flash(uint8_t nad, intelhex::hex_data& hex_data) const override;

    /**  verify the flash cs memory of the connected ic
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  flash_hex  hex data to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int verify_flash_by_crc(uint8_t nad, intelhex::hex_data& flash_hex) const override;

    /**  Write EEPROM content
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @param[in]  start_addr  address to start writing data from.
     * @param[in]  data  to be written to the memory.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const override;

 private:
    /**   # write programming keys
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_prog_keys(uint8_t nad) const;

    const MlxChip * mlxchip {};
    bool has_write_data_lin_direct_response {};
    bool has_write_data_fast_direct_response {};
};

#endif  // MLX_LOADER_CAMCU_HPP_
