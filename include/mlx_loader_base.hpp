/**
 * @file
 * @brief Melexis loader base class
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
 * @details declarations of the Melexis loader base class.
 */

#ifndef MLX_LOADER_BASE_HPP_
#define MLX_LOADER_BASE_HPP_

#include <memory>
#include <vector>
#include <cstdint>
#include <utility>

#include "i_mlx_loader_base.hpp"
#include "mlx_loader_command.hpp"
#include "mlx_chips.hpp"
#include "mlx_progress.hpp"

class CMlxLoaderBase: public IMlxLoaderBase {
 public:
    /** constructor */
    CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj,
                   std::shared_ptr < IMlxProgress > mlx_progress_obj);
    explicit CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        CMlxLoaderBase(std::move(command_obj), nullptr) { }

    /** destructor */
    ~CMlxLoaderBase() override = default;

    /** teardown the bootloader
     *
     * @param[in]  nad  slave node address.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    int teardown(uint8_t nad) final;

    /** Unlock a flash read/write protected device
     *
     * @note  This function shall be called before any access
     *        to the nvmemory or read from flash.
     * @param[in]  nad  slave node address.
     * @param[in]  unlock_key  value of the protection key to be used.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int unlock_device(uint8_t nad, const std::vector < uint8_t >& unlock_key) override;

    /** Verify the flash content of a chip
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  comparison data for the verification.
     * @retval  >=0  the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_flash(uint8_t nad, intelhex::hex_data& hex_data) const final;

    /** Read EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node address.
     * @param[in]  start_addr  address to start reading data from.
     * @param[in]  nr_bytes  number of bytes to read.
     * @param[out]  rdata  bytes which where read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvmemory(uint8_t nad, uint32_t start_addr, uint16_t nr_bytes,
                      std::vector < uint8_t >& rdata) const final;

    /** Verify the EEPROM/NVRAM content
     *
     * @param[in]  nad  slave node addres.
     * @param[in]  start_addr  address to start verifying data from.
     * @param[in]  data  comparison data for the verification.
     * @retval   0  the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const final;

    /** Read the EEPROM/NVRAM content and write to a hex container
     *
     * @param[in]  nad  slave node address.
     * @param[out]  rhex_data  container for data to be read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data) final;

    /** Write EEPROM/NVRAM memory using a given hex container
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  container with data to be written.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_nvmemory_from_hex(uint8_t nad, intelhex::hex_data& hex_data) const final;

    /** Verify the EEPROM/NVRAM content with the content from a hex container
     *
     * @param[in]  nad  slave node address.
     * @param[in]  hex_data  container with data to be compared.
     * @retval  0  the data are equal.
     * @retval  -1  otherwise.
     */
    int verify_nvmemory_by_hex(uint8_t nad, intelhex::hex_data& hex_data) const final;

    /** getter for the loader command object
     *
     * @returns currently used loader command object.
     */
    CMlxLoaderCommand * command(void) const final {
        if (this->cmd_obj) {
            return this->cmd_obj.get();
        }
        return nullptr;
    }

 protected:
    /** Checks whether the addressed hex data matches the memory area
     *
     * @param[in]  hex_data  container with addressed hex data.
     * @param[in]  start  start address from target memory area.
     * @param[in]  length  length of the target memory area.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int check_flash_ranges(const intelhex::hex_data& hex_data, const uint32_t start, const uint32_t length) const;

    /** Corrects the start address or the length specification according to the target memory area
     *
     * @param[out]  rstart_addr  start address to be checked and corrected.
     * @param[out]  rlength  length specification to be checked and corrected.
     * @param[in]  start  start address of the target memory area.
     * @param[in]  length  length of the target memory area.
     */
    void start_length_adjustment(uint32_t& rstart_addr, uint32_t& rlength, const uint32_t start,
                                 const uint32_t length) const;

    /** Checks whether the given memory region, specified by the starting address and length,
     *  is aligned to the hardware memory page size.
     *
     * @param[out]  rstart_addr  start address of the memory write operation.
     * @param[out]  rlength  length of the date to be written.
     * @param[in]  start  start address of the target memory area.
     * @param[in]  length  page or sector size of the target memory area.
     */
    int page_aligned_check(const uint32_t start_addr,
                           const uint32_t length,
                           const uint32_t hw_mem_start,
                           const uint32_t hw_mem_writesize) const;

    /**
     * @brief Checks if the specified memory range matches the full flash memory content.
     *
     * This function compares the provided start address and length with the
     * flash memory start address and length. If they do not match, it sets
     * the last error to indicate that the full memory content is needed and
     * returns a failure code.
     *
     * @param start_addr The starting address of the memory range to check.
     * @param length The length of the memory range to check.
     * @param flash_start The starting address of the flash memory.
     * @param flash_length The length of the flash memory.
     * @return An integer indicating success or failure.
     * @retval constants::SUCCESS if the memory range matches the full flash memory content.
     * @retval constants::FAILURE if the memory range does not match the full flash memory content.
     */
    int check_full_memory_content(uint32_t start_addr, uint32_t length, const uint32_t flash_start,
                                  const uint32_t flash_length) const;

    const MlxChip * mlxchip {};
    std::vector < uint8_t > unlock_key {};

    bool has_write_data_lin_direct_response {};
    bool has_write_data_fast_direct_response {};

    /** Retrieve a pointer to the current IMlxProgress object.
     *
     * This method returns a raw pointer to the IMlxProgress object managed by
     * the `mlx_progress_obj` shared pointer. If the shared pointer is null,
     * it returns `nullptr`.
     *
     * @return A pointer to the IMlxProgress object, or `nullptr` if none is set.
     */
    IMlxProgress* mlx_progress(void) const {
        if (this->mlx_progress_obj) {
            return this->mlx_progress_obj.get();
        }
        return nullptr;
    }

 private:
    std::shared_ptr < CMlxLoaderCommand > cmd_obj {};
    std::shared_ptr < IMlxProgress > mlx_progress_obj {};
};

#endif  // MLX_LOADER_BASE_HPP_
