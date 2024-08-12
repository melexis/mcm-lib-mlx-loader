/**
 * @file
 * @brief Melexis loader mulan3 class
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
 * @details declarations of the Melexis loader mulan3 class.
 */

#ifndef MLX_LOADER_MULAN3_HPP_
#define MLX_LOADER_MULAN3_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <utility>

#include "mlx_progress.hpp"
#include "mlx_loader_mulan_base.hpp"

class CMlxLoaderMulan3: public CMlxLoaderMulanBase {
 public:
    /** constructor */
    CMlxLoaderMulan3(std::shared_ptr < CMlxLoaderCommand > command_obj,
                     std::shared_ptr < IMlxProgress > mlx_progress_obj);
    explicit CMlxLoaderMulan3(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        CMlxLoaderMulan3(std::move(command_obj), nullptr) { }

    /** function to get the mulan2 or mulan3 chip description class
     *
     * @param[in]  identifier detected MULAN2 platform or detected MULAN3 chip
     * @returns   mulan chip description class
     */
    const MlxChip * get_mulan_chip(const std::string& identifier) const final;

    /** function to get the platform specific delay time for the function read_flash_crc
     *
     * @returns  flash crc calculation time [msec].
     */
    uint32_t get_read_flash_crc_delay() const final;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to program.
     * @param[in]  hex_data  application hex data to be programmed.
     * @param[in]  ldr_hex  the loader hex to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_flash(uint8_t nad,
                    intelhex::hex_data& hex_data,
                    const intelhex::hex_data* ldr_hex = nullptr) const final;

 protected:
    /** write programming keys
     *
     * @param[in]  nad  slave node address.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_prog_keys(uint8_t nad) const;

    static constexpr uint16_t FLASH_CRC_CALC_TIME = 200;
};

#endif  // MLX_LOADER_MULAN3_HPP_
