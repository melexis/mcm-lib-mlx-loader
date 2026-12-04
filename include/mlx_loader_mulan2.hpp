/**
 * @file
 * @brief Melexis loader mulan2 class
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
 * @details declarations of the Melexis loader mulan2 class.
 */

#ifndef MLX_LOADER_MULAN2_HPP_
#define MLX_LOADER_MULAN2_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <utility>

#include "mlx_progress.hpp"
#include "mlx_loader_mulan_base.hpp"

class CMlxLoaderMulan2: public CMlxLoaderMulanBase {
 public:
    /** constructor */
    CMlxLoaderMulan2(std::shared_ptr < CMlxLoaderCommand > command_obj,
                     std::shared_ptr < IMlxProgress > mlx_progress_obj);
    explicit CMlxLoaderMulan2(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        CMlxLoaderMulan2(std::move(command_obj), nullptr) { }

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
    static constexpr uint16_t FLASH_CRC_CALC_TIME = 250;
    static constexpr uint16_t TIME_ENTER_PROG = 65;
    static constexpr uint16_t TIME_RESTART = 65;
    static constexpr uint16_t ADR_VECTOR_START = 0xBF00;
    static constexpr uint16_t ADR_DISABLE_USER_PRG = 0xBF66;
    static constexpr uint16_t ADR_ENABLE_USER_PRG = 0xBF66;
};

#endif  // MLX_LOADER_MULAN2_HPP_
