/**
 * @file
 * @brief Melexis loader 812xy class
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
 * @details declarations of the Melexis loader 812xy class.
 */

#ifndef MLX_LOADER_812XY_HPP_
#define MLX_LOADER_812XY_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <utility>

#include "mlx_progress.hpp"
#include "mlx_loader_base.hpp"

class CMlxLoader812xy: public CMlxLoaderBase {
 public:
    /** constructor */
    CMlxLoader812xy(std::shared_ptr < CMlxLoaderCommand > command_obj,
                    std::shared_ptr < IMlxProgress > mlx_progress_obj);
    explicit CMlxLoader812xy(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        CMlxLoader812xy(std::move(command_obj), nullptr) { }

    /** function to get the 812xy chip description class
     *
     * @param[in]  identifier detected 812xy platform/chip
     * @returns   812xy chip description class
     */
    const MlxChip * get_812xy_chip(const std::string& identifier) const;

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
