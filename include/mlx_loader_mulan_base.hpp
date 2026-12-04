/**
 * @file
 * @brief Melexis loader mulan base class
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
 * @details declarations of the Melexis loader mulan base class.
 */

#ifndef MLX_LOADER_MULAN_BASE_HPP_
#define MLX_LOADER_MULAN_BASE_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <utility>

#include "mlx_progress.hpp"
#include "mlx_loader_base.hpp"

class CMlxLoaderMulanBase: public CMlxLoaderBase {
 public:
    /** constructor */
    CMlxLoaderMulanBase(std::shared_ptr < CMlxLoaderCommand > command_obj,
                        std::shared_ptr < IMlxProgress > mlx_progress_obj);
    explicit CMlxLoaderMulanBase(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        CMlxLoaderMulanBase(std::move(command_obj), nullptr) { }

    /** function to get the mulan2 or mulan3 chip description class
     *
     * @param[in]  identifier detected MULAN2 platform or detected MULAN3 chip
     * @returns   mulan chip description class
     */
    virtual const MlxChip * get_mulan_chip(const std::string& identifier) const = 0;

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
    bool slave_timeout {};
};

#endif  // MLX_LOADER_MULAN_BASE_HPP_
