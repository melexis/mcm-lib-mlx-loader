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
 * @details implementations of the Melexis loader base class.
 */
#include <utility>
#include <memory>
#include <vector>
#include <algorithm>

#include "mlx_loader_err.hpp"
#include "mlx_loader_base.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "mlx_progress.hpp"

using constants::FAILURE;
using constants::SUCCESS;

CMlxLoaderBase::CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj,
                               std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    cmd_obj(std::move(command_obj)), mlx_progress_obj(std::move(mlx_progress_obj)) { }

int CMlxLoaderBase::teardown(uint8_t nad) {
    int ret = constants::SUCCESS;
    if (!unlock_key.empty()) {
        std::fill(this->unlock_key.begin(), this->unlock_key.end(), 0);
        ret = this->unlock_device(nad, this->unlock_key);
        this->unlock_key.clear();
    }
    return ret;
}

int CMlxLoaderBase::unlock_device(uint8_t nad, const std::vector < uint8_t >& unlock_key) {
    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }
    this->unlock_key = unlock_key;
    return this->command()->set_key(nad, this->unlock_key);
}

int CMlxLoaderBase::verify_flash(uint8_t nad, intelhex::hex_data& hex_data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return constants::FAILURE;
    }

    const Flash* flash = this->mlxchip->memories.flash;
    if (auto ret = check_flash_ranges(hex_data, flash->start, flash->length); ret < 0) {
        return ret;
    }

    auto start_addr = hex_data.min_address();
    auto length = hex_data.max_address() + 1 - start_addr;
    start_length_adjustment(start_addr, length, flash->start, flash->length);

    std::vector < uint8_t > hex_content = utilities::generateVectorFromHexData(hex_data, start_addr, length);

    auto end_addr = hex_data.max_address() + 1;

    std::vector < uint8_t > chip_content;
    uint32_t page_size = flash->page;
    for (uint32_t addr_2_read = start_addr; addr_2_read < end_addr; addr_2_read += page_size) {
        uint32_t read_end = addr_2_read + page_size;
        read_end = std::min(read_end, end_addr);

        std::vector < uint8_t > rcontent;
        uint8_t rloader_state {};
        if (auto ret =
                this->command()->read_flash(nad, addr_2_read, read_end - addr_2_read, rloader_state, rcontent);
            ret < 0) {
            return ret;
        }

        chip_content.insert(chip_content.end(), rcontent.begin(), rcontent.end());
    }

    if (hex_content != chip_content) {
#ifdef DEBUG
        utilities::printVectorDiff(hex_content, chip_content);
#endif
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return constants::FAILURE;
    }
    return constants::SUCCESS;
}

int CMlxLoaderBase::read_nvmemory(uint8_t nad, uint32_t start_addr, uint16_t nr_bytes,
                                  std::vector < uint8_t >& rdata) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return FAILURE;
    }

    if (this->command() == nullptr) {
        set_last_error(ERR_MLX_LOADER_CMD_OBJECT_EXPECTED);
        return FAILURE;
    }

    for (auto start_nr = 0; start_nr < nr_bytes; start_nr += mlxchip->memories.nv_memory->page) {
        uint16_t end_nr = start_nr + mlxchip->memories.nv_memory->page;
        end_nr = std::min(end_nr, nr_bytes);

        std::vector < uint8_t > rcontent;
        uint8_t rloader_state {};
        if (auto ret =
                this->command()->read_eeprom(nad, start_addr + start_nr, end_nr - start_nr, rloader_state, rcontent);
            ret < 0) {
            return ret;
        }

        rdata.insert(rdata.end(), rcontent.begin(), rcontent.end());
    }

    return constants::SUCCESS;
}

int CMlxLoaderBase::verify_nvmemory(uint8_t nad, uint32_t start_addr, const std::vector < uint8_t >& data) const {
    std::vector < uint8_t > rnvmemory_content;
    if (auto ret = read_nvmemory(nad, start_addr, data.size(), rnvmemory_content); ret < 0) {
        return ret;
    }

    if (data != rnvmemory_content) {
#ifdef DEBUG
        utilities::printVectorDiff(data, rnvmemory_content);
#endif
        set_last_error(ERR_BTL_VERIFICATION_FAILED);
        return constants::FAILURE;
    }
    return constants::SUCCESS;
}

int CMlxLoaderBase::read_nvmemory_to_hex(uint8_t nad, intelhex::hex_data& rhex_data) {
    const NvMemory* nv_memory = this->mlxchip->memories.nv_memory;
    std::vector < uint8_t > rnvmemory_content;
    int ret = constants::FAILURE;
    if (ret =
            read_nvmemory(nad, nv_memory->start, nv_memory->length, rnvmemory_content);
        ret < 0) {
        return ret;
    }

    size_t address = nv_memory->start;
    for (const auto& value : rnvmemory_content) {
        rhex_data.set(address, value, true);
        ++address;
    }
    return ret;
}

int CMlxLoaderBase::write_nvmemory_from_hex(uint8_t nad, intelhex::hex_data& hex_data) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    auto start_addr = hex_data.min_address();
    auto end_addr = hex_data.max_address() + 1;

    const NvMemory* nv_memory = this->mlxchip->memories.nv_memory;
    if (start_addr < nv_memory->start) {
        start_addr = nv_memory->start;
    }

    if (end_addr > nv_memory->start + nv_memory->length) {
        end_addr = nv_memory->start + nv_memory->length;
    }

    start_addr = start_addr - (start_addr % nv_memory->page);
    if (end_addr % nv_memory->page) {
        end_addr = (end_addr - (end_addr % nv_memory->page)) + nv_memory->page;
    }
    auto length = end_addr - start_addr;
    std::vector < uint8_t > original_mem;
    if (auto ret = read_nvmemory(nad, start_addr, length, original_mem); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > new_content;
    uint32_t address = start_addr;
    for (uint8_t byte_value : original_mem) {
        if (hex_data.is_set(address)) {
            new_content.push_back(hex_data.get(address));
        } else {
            new_content.push_back(byte_value);
        }
        ++address;
    }

    uint32_t page_size = nv_memory->page;
    for (uint32_t page_addr = 0; page_addr < (end_addr - start_addr); page_addr += page_size) {
        std::vector < uint8_t > new_val(new_content.begin() + page_addr, new_content.begin() + page_addr + page_size);
        std::vector < uint8_t > original_val(original_mem.begin() + page_addr,
                                             original_mem.begin() + page_addr + page_size);

        if (new_val != original_val) {
            if (auto ret = this->write_nvmemory(nad, start_addr + page_addr, new_val); ret < 0) {
                return ret;
            }
        }
    }

    return constants::SUCCESS;
}

int CMlxLoaderBase::verify_nvmemory_by_hex(uint8_t nad, intelhex::hex_data& hex_data) const {
    const NvMemory* nv_memory = this->mlxchip->memories.nv_memory;
    std::vector < uint8_t > nvmemory_content;
    if (auto ret =
            this->read_nvmemory(nad, nv_memory->start, nv_memory->length, nvmemory_content);
        ret < 0) {
        return ret;
    }

    uint32_t address = nv_memory->start;
    for (uint8_t byte_value : nvmemory_content) {
        if (hex_data.is_set(address)) {
            if (byte_value != hex_data.get(address)) {
                set_last_error(ERR_BTL_VERIFICATION_FAILED);
                return constants::FAILURE;
            }
        } else {
            /* this byte was not specified in the hex file, don't care... */
        }

        ++address;
    }
    return constants::SUCCESS;
}

int CMlxLoaderBase::check_flash_ranges(const intelhex::hex_data& hex_data, const uint32_t flash_start,
                                       const uint32_t flash_length) const {
    if (this->mlxchip == nullptr) {
        set_last_error(ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL);
        return constants::FAILURE;
    }

    if (hex_data.max_address() <= flash_start) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return constants::FAILURE;
    }

    if (hex_data.min_address() >= (flash_start + flash_length)) {
        set_last_error(ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM);
        return constants::FAILURE;
    }

    return constants::SUCCESS;
}

void CMlxLoaderBase::start_length_adjustment(uint32_t& rstart_addr, uint32_t& rlength, const uint32_t flash_start,
                                             const uint32_t flash_length) const {
    if (rstart_addr < flash_start) {
        uint32_t diff = flash_start - rstart_addr;
        rstart_addr = flash_start;
        rlength = (rlength > diff) ? (rlength - diff) : 0u;
    }

    if (rlength > flash_length) {
        rlength = flash_length;
    }
}

int CMlxLoaderBase::page_aligned_check(const uint32_t start_addr,
                                       const uint32_t length,
                                       const uint32_t hw_mem_start,
                                       const uint32_t hw_mem_writesize) const {
    if (((start_addr - hw_mem_start) % hw_mem_writesize != 0) ||
        (length % hw_mem_writesize != 0)) {
        set_last_error(ERR_MLX_LOADER_BLOCK_WRITE);
        return constants::FAILURE;
    }

    return constants::SUCCESS;
}

int CMlxLoaderBase::check_full_memory_content(uint32_t start_addr, uint32_t length, const uint32_t flash_start,
                                              const uint32_t flash_length) const {
    if ((start_addr != flash_start) || (length != flash_length)) {
        set_last_error(ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT);
        return constants::FAILURE;
    }

    return constants::SUCCESS;
}
