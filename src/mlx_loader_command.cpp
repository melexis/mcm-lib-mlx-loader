/**
 * @file
 * @brief Melexis loader command class
 * @internal
 *
 * @copyright (C) 2023-2026 Melexis N.V.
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
 * @details implementations of the Melexis loader command class.
 */
#include <cstring>
#include <chrono>
#include <thread>
#include <utility>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <memory>
#include <vector>

#include "mlx_loader_err.hpp"
#include "mlx_loader_command.hpp"
#include "constants.hpp"
#include "utilities.hpp"

using constants::FAILURE;
using constants::SUCCESS;

using constants::ZERO;
using constants::ONE;

using constants::MASK_0XFF;
using constants::MASK_0X0F;
using constants::MASK_0XF0;
using constants::MASK_0XFFFF;
using constants::MASK_0x0FFD;
using constants::MASK_0x0FFF;
using constants::MASK_0xFFFFF;

CMlxLoaderCommand::CMlxLoaderCommand(std::shared_ptr < CMlxLoaderTransportLayer > transport_obj,
                                     std::shared_ptr < IMlxProgress > mlx_progress_obj) :
    tl_obj(std::move(transport_obj)),
    mlx_progress_obj(std::move(mlx_progress_obj)),
    has_write_data_lin_direct_response(false),
    has_write_data_fast_direct_response(false) {}

int CMlxLoaderCommand::enter_prog_mode(uint8_t nad,
                                       mlx::LoaderPlatform& rplatform,
                                       std::vector < uint8_t >& rextra,
                                       uint16_t delay,
                                       bool skip_response) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    std::vector < uint8_t > epm_data = {SID_READ_BY_ID, 0x33, 0x13, 0x00, 0xFE, 0xCA};

    int retval = this->transport_layer()->ld_send_message(nad, epm_data.data(), epm_data.size(), true);

    if (retval >= 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));

        if (skip_response) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            rplatform = mlx::LoaderPlatform::unknown;
            retval = SUCCESS;
        } else {
            uint8_t * epm_response = nullptr;
            retval = this->transport_layer()->ld_receive_message(nad, &epm_response);
            size_t epm_resp_len = retval;
            if (retval >= 0) {
                std::vector < uint8_t > rcv(epm_response, epm_response + epm_resp_len);
                retval = this->check_for_error_resp(SID_READ_BY_ID, rcv);

                if (retval >= 0) {
                    if (epm_resp_len != 6) {
                        /* Incorrect enter programming mode response length */
                        set_last_error(ERR_MLX_LOADER_INV_RESP_LEN);
                        retval = FAILURE;
                    }
                }
            }

            if (retval >= 0) {
                uint8_t loader_state = epm_response[5];

                rplatform = mlx::LoaderPlatform::unknown;
                if (loader_state < 4) {
                    /* mulan1/2/melexcm report platform version, assume mulan2 when verion is `>=v4.x.x` */
                    if (epm_response[1] >= 4) {
                        rplatform = mlx::LoaderPlatform::mulan2;
                    }
                } else if (loader_state == 4) {
                    rplatform = mlx::LoaderPlatform::mulan3;
                } else if (loader_state == 5) {
                    rplatform = mlx::LoaderPlatform::camcu;
                } else if (loader_state == 6) {
                    rplatform = mlx::LoaderPlatform::mlx812xy;
                } else {
                    /* empty */
                }

                rextra.assign(&epm_response[1], epm_response + epm_resp_len - 1);
                retval = loader_state;
            }

            if (epm_response != nullptr) {
                delete[] epm_response;
            }
        }
    }

    return retval;
}

int CMlxLoaderCommand::restart(uint8_t nad, uint8_t new_state) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_RESTART, new_state};
    if (auto ret = this->transport_layer()->ld_send_message(nad, snd.data(), snd.size(), false); ret < 0) {
        return ret;
    }

    return this->transport_layer()->switch_physical_layer(mlx::loader_pl_t::lin);
}

int CMlxLoaderCommand::exit_prog_mode(uint8_t nad, uint16_t delay,
                                      std::optional < uint8_t >& rloader_state) const {
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_EXIT};
    std::vector < uint8_t > rcv;

    if (auto ret = send_and_verify(nad, snd, rcv, delay); ret < 0) {
        return ret;
    }

    std::optional < uint16_t > block_size;
    std::optional < uint16_t > opp_time;
    return this->parse_status_response(rcv, rloader_state, block_size, opp_time);
}

int CMlxLoaderCommand::status(uint8_t nad,
                              std::optional < uint8_t >& rloader_state,
                              std::optional < uint16_t >& rblock_size,
                              std::optional < uint16_t >& ropp_time) const {
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_STATUS};
    std::vector < uint8_t > rcv;

    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    return this->parse_status_response(rcv, rloader_state, rblock_size, ropp_time);
}

int CMlxLoaderCommand::set_key(uint8_t nad, const std::vector < uint8_t >& unlock_key) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    constexpr uint8_t UNLOCK_KEY_LENGTH = 8U;

    if (unlock_key.size() > UNLOCK_KEY_LENGTH) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_SET_KEY};
    std::copy(unlock_key.begin(), unlock_key.end(), std::back_inserter(snd));

    return this->transport_layer()->ld_send_message(nad, snd.data(), snd.size(), true);
}

int CMlxLoaderCommand::switch_to_fast_protocol(uint8_t nad, uint32_t& rfast_baud,
                                               uint8_t& rloader_state) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    constexpr uint8_t FST_PRT_RSP_LENGTH = 3U;
    constexpr uint8_t FST_PRT_RSP_IDX_STATUS   = 1U;
    constexpr uint8_t FST_PRT_RSP_IDX_BAUDRATE = 2U;
    constexpr uint16_t BAUDRATE_CALC_FACTOR = 1000U;

    const auto baud = static_cast < uint8_t > (rfast_baud / BAUDRATE_CALC_FACTOR);
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_FAST_PROT, baud};
    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    if (rcv.size() != FST_PRT_RSP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    if (auto ret = this->transport_layer()->switch_physical_layer(mlx::loader_pl_t::fast); ret < 0) {
        return ret;
    }
    if (auto ret = this->transport_layer()->set_fast_baudrate(rcv[FST_PRT_RSP_IDX_BAUDRATE] * BAUDRATE_CALC_FACTOR);
        ret < 0) {
        return ret;
    }

    rfast_baud = rcv[FST_PRT_RSP_IDX_BAUDRATE] * BAUDRATE_CALC_FACTOR;
    rloader_state = rcv[FST_PRT_RSP_IDX_STATUS];

    return SUCCESS;
}

int CMlxLoaderCommand::switch_to_slow_protocol(uint8_t nad, uint16_t slow_baud) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    constexpr uint16_t BAUDRATE_CALC_FACTOR = 1000U;
    const auto baud = static_cast < uint8_t > (slow_baud / BAUDRATE_CALC_FACTOR);
    std::vector < uint8_t > slowprot_req_data = {SID_DATA_DUMP, CMD_SLOW_PROT, baud};

    if (auto ret = this->transport_layer()->ld_send_message(nad,
                                                            slowprot_req_data.data(),
                                                            slowprot_req_data.size(),
                                                            true); ret < 0) {
        return ret;
    }

    if (auto ret = this->transport_layer()->switch_physical_layer(mlx::loader_pl_t::lin); ret < 0) {
        return ret;
    }
    if (auto ret =  this->transport_layer()->set_lin_baudrate(slow_baud); ret < 0) {
        return ret;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::erase_flash(uint8_t nad
                                   , uint32_t address
                                   , uint16_t length
                                   , uint16_t delay
                                   , uint8_t& rloader_state) const {
    if (auto ret = check_address_range(address, length, MemoryType::Flash, MemoryOperation::erase); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_ERASE_FLASH};
    // cppcheck-suppress knownConditionTrueFalse
    if (auto ret = set_adr_length(snd, address, length, MemoryType::Flash, MemoryOperation::erase); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv, delay); ret < 0) {
        return ret;
    }

    std::optional < uint8_t > loader_state = 0;
    std::optional < uint16_t > block_size = std::nullopt;
    std::optional < uint16_t > opp_time = std::nullopt;
    if (auto ret = this->parse_status_response(rcv, loader_state, block_size, opp_time); ret < 0) {
        return ret;
    }
    rloader_state = loader_state.value_or(0xFFu);
    return SUCCESS;
}

int CMlxLoaderCommand::erase_entire_flash(uint8_t nad, uint16_t delay, uint8_t& rloader_state) const {
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_ERASE_ENTIRE_FLASH, ZERO};

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv, delay); ret < 0) {
        return ret;
    }

    std::optional < uint8_t > loader_state;
    std::optional < uint16_t > block_size;
    std::optional < uint16_t > opp_time;
    if (auto ret = this->parse_status_response(rcv, loader_state, block_size, opp_time); ret < 0) {
        return ret;
    }
    rloader_state = loader_state.value_or(0xFFu);
    return SUCCESS;
}

int CMlxLoaderCommand::write_flash(uint8_t nad,
                                   uint32_t address,
                                   const std::vector < uint8_t >& data,
                                   uint32_t block,
                                   uint16_t delay) const {
    return write_memory(nad, address, data, block, delay, MemoryType::Flash);
}

int CMlxLoaderCommand::write_data(uint8_t nad, const std::vector < uint8_t >& data, uint16_t delay) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }
    bool direct_response = false;
    if ((has_write_data_lin_direct_response &&
         (this->transport_layer()->get_current_physical_layer() == mlx::loader_pl_t::lin)) ||
        (has_write_data_fast_direct_response &&
         (this->transport_layer()->get_current_physical_layer() == mlx::loader_pl_t::fast))) {
        direct_response = true;
    }

    std::vector < uint8_t > snd {SID_DATA_DUMP, CMD_WRITE_DATA};
    std::copy(data.begin(), data.end(), std::back_inserter(snd));
    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv, delay, direct_response); ret < 0) {
        return ret;
    }

    if (!direct_response) {
        std::optional < uint8_t > loader_state;
        std::optional < uint16_t > block_size;
        std::optional < uint16_t > opp_time;
        return this->status(nad, loader_state, block_size, opp_time);
    }

    return SUCCESS;
}

int CMlxLoaderCommand::read_flash(const uint8_t nad,
                                  uint32_t address,
                                  uint16_t length,
                                  uint8_t& rloader_state,
                                  std::vector < uint8_t >& resp) const {
#ifdef DEBUG
    std::ios_base::fmtflags original_flags = std::cout.flags();
    std::cout << "Request flash read at 0x" << std::setw(5U) << std::setfill('0') << std::hex << std::uppercase <<
        address << " length: " << length << std::endl;
    std::cout.flags(original_flags);
#endif
    constexpr uint8_t SUB_CMD_READ_FLASH = 0x00U;

    if (auto ret = check_address_range(address, length, MemoryType::Flash, MemoryOperation::read); ret < 0) {
        return ret;
    }

    std::vector < uint8_t >
    snd = {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_READ_FLASH_OR_CRC, SUB_CMD_READ_FLASH};

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    return read_memory(nad, address, length, rloader_state, resp, MemoryType::Flash);
}

int CMlxLoaderCommand::read_flash_crc(uint8_t nad,
                                      uint32_t address,
                                      uint32_t length,
                                      uint16_t delay,
                                      uint16_t& rcrc_value) const {
#ifdef DEBUG
    std::ios_base::fmtflags original_flags = std::cout.flags();
    std::cout << "Request flash crc read at 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase <<
        address << " length: " << length << std::endl;
    std::cout.flags(original_flags);
#endif
    constexpr uint8_t SUB_CMD_READ_CRC = 1U;
    constexpr uint8_t IDX_CRC_VALUE = 2U;
    constexpr uint8_t IDX_CRC_LENGTH = 4U;

    if (auto ret = check_address_range(address, length, MemoryType::Flash, MemoryOperation::read); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_READ_FLASH_OR_CRC, SUB_CMD_READ_CRC};

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    snd = std::vector < uint8_t > {SID_DATA_DUMP};
    snd.push_back(add_command_parity(CMD_READ_FLASH_OR_CRC | ((address >> 16U) & MASK_0X0F)));
    if (auto ret = set_adr_length(snd, address, length, MemoryType::Flash, MemoryOperation::read);
        ret < 0) {
        return ret;
    }

    rcv.clear();
    if (auto ret = send_and_verify(nad, snd, rcv, delay); ret < 0) {
        return ret;
    }

    constexpr uint8_t EXPECTED_RESP_LENGTH = 6U;
    if (rcv.size() != EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    constexpr uint8_t IDX_D1_READY = 1U;
    constexpr uint8_t CRC_WAS_CALCULATED = 0xFFU;
    if (rcv[IDX_D1_READY] != CRC_WAS_CALCULATED) {
        set_last_error(ERR_MLX_LOADER_CRC_NOT_FINISHED);
        return FAILURE;
    }

    rcrc_value = unpack_uint16(&rcv[IDX_CRC_VALUE]);
    uint16_t crc_length = unpack_uint16(&rcv[IDX_CRC_LENGTH]);

    if (crc_length != length) {
        set_last_error(ERR_MLX_LOADER_CRC_LENGTH);
        return FAILURE;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::write_eeprom(uint8_t nad,
                                    uint32_t address,
                                    const std::vector < uint8_t >& data,
                                    uint32_t block,
                                    uint16_t delay) const {
    return write_memory(nad, address, data, block, delay, MemoryType::Eeprom);
}

int CMlxLoaderCommand::read_eeprom(uint8_t nad, uint32_t address, uint16_t length, uint8_t& rloader_state,
                                   std::vector < uint8_t >& resp) const {
    return read_memory(nad, address, length, rloader_state, resp, MemoryType::Eeprom);
}

int CMlxLoaderCommand::write_memory(uint8_t nad,
                                    uint32_t address,
                                    const std::vector < uint8_t >& data,
                                    uint32_t block,
                                    uint16_t delay,
                                    MemoryType memorytyp) const {
    if (this->mlx_progress() == nullptr) {
        set_last_error(ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED);
        return FAILURE;
    }

    if (auto ret = check_address_range(address, 0U, memorytyp, MemoryOperation::write); ret < 0) {
        return ret;
    }

    auto end_address = address + data.size();
#ifdef DEBUG
    std::ios_base::fmtflags original_flags = std::cout.flags();
    std::cout << "Request write memory from 0x" << std::setw(5U) << std::setfill('0') << std::hex << std::uppercase <<
        address << "to 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase << end_address <<
        std::endl;
    std::cout.flags(original_flags);
#endif
    uint32_t current_address = address;
    uint32_t current_array_pos = ZERO;

    this->mlx_progress()->update(current_array_pos, data.size());

    while (current_address < end_address) {
        auto block_size = end_address - current_address;
        if ((block > ZERO) && (block_size > block)) {
            block_size = block;
        }
        std::vector < uint8_t > snd = {SID_DATA_DUMP};
        if (memorytyp == MemoryType::Flash) {
            snd.push_back(static_cast < uint8_t >
                          (add_command_parity(CMD_WRITE_FLASH) | ((current_address >> 16U) & MASK_0X0F)));
        } else if (memorytyp == MemoryType::Eeprom) {
            std::back_inserter(snd) = CMD_WRITE_EEPROM;
        } else if (memorytyp == MemoryType::Ram) {
            std::back_inserter(snd) = CMD_WRITE_RAM;
        } else {
            set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
            return FAILURE;
        }

        if (auto ret = set_adr_length(snd, current_address, block_size, memorytyp, MemoryOperation::write); ret < 0) {
            return ret;
        }

        std::vector < uint8_t > rcv;
        if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
            return ret;
        }

        std::optional < uint8_t > loader_state;
        std::optional < uint16_t > rcv_block_size = block_size;
        std::optional < uint16_t > opp_time;
        if (auto ret = this->parse_status_response(rcv, loader_state, rcv_block_size, opp_time); ret < 0) {
            return ret;
        }

        if (opp_time.value_or(ZERO) == ZERO) {
            opp_time = delay;
        }

        if (!rcv_block_size.has_value()) {
            set_last_error(ERR_MLX_LOADER_VALUE_EXPECTED);
            return FAILURE;
        }

        if (current_array_pos + rcv_block_size.value() <= data.size()) {
            if (auto ret = this->write_data(nad,
                                            std::vector < uint8_t >
                                            (data.begin() + current_array_pos,
                                             data.begin() + current_array_pos + rcv_block_size.value()),
                                            opp_time.value()); ret < 0) {
                return ret;
            }
        } else {
            set_last_error(ERR_MLX_LOADER_WRITE_DATA_SIZE);
            return FAILURE;
        }

        current_address += rcv_block_size.value();
        current_array_pos += rcv_block_size.value();
        this->mlx_progress()->update(current_array_pos);
    }
    return SUCCESS;
}

int CMlxLoaderCommand::read_memory(uint8_t nad, uint32_t address, uint16_t length, uint8_t& rloader_state,
                                   std::vector < uint8_t >& resp, MemoryType memorytyp) const {
    if (auto ret = check_address_range(address, length, memorytyp, MemoryOperation::read); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP};
    if (memorytyp == MemoryType::Flash) {
        std::back_inserter(snd) = add_command_parity(CMD_READ_FLASH_OR_CRC | ((address >> 16U) & MASK_0X0F));
    } else if (memorytyp == MemoryType::Eeprom) {
        std::back_inserter(snd) = CMD_READ_EEPROM;
    } else if (memorytyp == MemoryType::Ram) {
        std::back_inserter(snd) = CMD_READ_RAM;
    } else {
        set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
        return FAILURE;
    }

    if (auto ret = set_adr_length(snd, address, length, memorytyp, MemoryOperation::read); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    constexpr uint8_t EXPECTED_RESP_LENGTH = 3U;
    if (rcv.size() < EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    constexpr uint8_t IDX_STATUS_BYTE = 1U;
    constexpr uint8_t IDX_START_DATA = 2U;
    rloader_state = rcv[IDX_STATUS_BYTE];
    std::copy(rcv.begin() + IDX_START_DATA, rcv.end(), std::back_inserter(resp));

    return SUCCESS;
}

int CMlxLoaderCommand::write_ram(uint8_t nad,
                                 uint32_t address,
                                 const std::vector < uint8_t >& data,
                                 uint32_t block,
                                 uint16_t delay) const {
    return write_memory(nad, address, data, block, delay, MemoryType::Ram);
}

int CMlxLoaderCommand::read_ram(uint8_t nad, uint32_t address, uint16_t length, uint8_t& rloader_state,
                                std::vector < uint8_t >& resp) const {
    return read_memory(nad, address, length, rloader_state, resp, MemoryType::Ram);
}

int CMlxLoaderCommand::execute_ram(uint8_t nad, uint32_t address, uint8_t& rloader_state) const {
    if (auto ret = check_address_range(address, ZERO, MemoryType::Ram, MemoryOperation::execute); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_EXECUTE_RAM};
    // cppcheck-suppress knownConditionTrueFalse
    if (auto ret = set_adr_length(snd, address, ZERO, MemoryType::Ram, MemoryOperation::execute); ret < 0) {
        return ret;
    }

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    std::optional < uint8_t > loader_state;
    std::optional < uint16_t > rcv_block_size;
    std::optional < uint16_t > opp_time;
    if (auto ret = this->parse_status_response(rcv, loader_state, rcv_block_size, opp_time); ret < 0) {
        return ret;
    }

    rloader_state = loader_state.value_or(0xFFu);
    return SUCCESS;
}

int CMlxLoaderCommand::exist_table(uint8_t nad,
                                   uint8_t table,
                                   uint8_t& rloader_state,
                                   uint16_t& rtable_length) const {
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_EXIST_TABLE};
    std::back_inserter(snd) = table;

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }
    constexpr uint8_t EXIST_TABLE_EXP_RSP_LENGTH = 4;
    if (rcv.size() < EXIST_TABLE_EXP_RSP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    constexpr uint8_t EXIST_TABLE_RSP_IDX_STATUS = 1;
    constexpr uint8_t EXIST_TABLE_RSP_IDX_LENGTH = 2;
    rloader_state = rcv[EXIST_TABLE_RSP_IDX_STATUS];
    rtable_length = unpack_uint16(&rcv[EXIST_TABLE_RSP_IDX_LENGTH]);

    return SUCCESS;
}

int CMlxLoaderCommand::write_table(uint8_t nad, uint8_t table, const std::vector < uint8_t >& data,
                                   uint32_t delay) const {
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_WRITE_TABLE};
    std::back_inserter(snd) = table;
    std::back_inserter(snd) = 0xFF;
    std::back_inserter(snd) = static_cast < uint8_t > ((data.size() >> 8U) & MASK_0XFF);
    std::back_inserter(snd) = static_cast < uint8_t > (data.size() & MASK_0XFF);

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    std::optional < uint8_t > loader_state;
    std::optional < uint16_t > block_size;
    std::optional < uint16_t > opp_time;
    if (auto ret = this->parse_status_response(rcv, loader_state, block_size, opp_time); ret < 0) {
        return ret;
    }

    if (opp_time.value_or(ZERO) == ZERO) {
        opp_time = delay;
    }

    if (!block_size.has_value()) {
        set_last_error(ERR_MLX_LOADER_VALUE_EXPECTED);
        return FAILURE;
    }

    if (data.size() > block_size.value()) {
        set_last_error(ERR_MLX_LOADER_TOO_MUCH_DATA);
        return FAILURE;
    }

    return this->write_data(nad, data, opp_time.value());
}

int CMlxLoaderCommand::read_table(uint8_t nad,
                                  uint8_t table,
                                  uint16_t length,
                                  uint8_t& rloader_state,
                                  std::vector < uint8_t >& resp) const {
    constexpr uint16_t MAX_LENGTH_READ_TABLE = 4093;
    if (length > MAX_LENGTH_READ_TABLE) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }
    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_READ_TABLE};
    std::back_inserter(snd) = table;
    std::back_inserter(snd) = 0xFF;
    std::back_inserter(snd) = static_cast < uint8_t > ((length >> 8U) & MASK_0XFF);
    std::back_inserter(snd) = static_cast < uint8_t > (length & MASK_0XFF);

    std::vector < uint8_t > rcv;
    if (auto ret = send_and_verify(nad, snd, rcv); ret < 0) {
        return ret;
    }

    constexpr uint8_t EXPECTED_RESP_LENGTH = 3U;
    if (rcv.size() < EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    constexpr uint8_t IDX_STATUS_BYTE = 1U;
    constexpr uint8_t IDX_START_DATA = 2U;
    rloader_state = rcv[IDX_STATUS_BYTE];
    std::copy(rcv.begin() + IDX_START_DATA, rcv.end(), std::back_inserter(resp));

    return SUCCESS;
}

uint16_t CMlxLoaderCommand::unpack_uint16(const uint8_t* data) const {
    return (static_cast < uint16_t > (data[ZERO]) << 8) | static_cast < uint16_t > (data[ONE]);
}

int CMlxLoaderCommand::set_adr_length(std::vector < uint8_t > &snd,
                                      uint32_t address,
                                      uint32_t length,
                                      MemoryType memory_type,
                                      MemoryOperation memory_operation) const {
    if ((memory_type == MemoryType::Flash) && (memory_operation != MemoryOperation::erase) && (length == ZERO)) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    std::back_inserter(snd) = static_cast < uint8_t > ((address >> 8U) & MASK_0XFF);
    std::back_inserter(snd) = static_cast < uint8_t > (address & MASK_0XFF);

    if (memory_operation == MemoryOperation::read || memory_operation == MemoryOperation::write) {
        std::back_inserter(snd) = static_cast < uint8_t > ((length >> 8U) & MASK_0XFF);
        std::back_inserter(snd) = static_cast < uint8_t > (length & MASK_0XFF);
    } else if (memory_operation == MemoryOperation::erase) {
        if (memory_type == MemoryType::Flash) {
            std::back_inserter(snd) = (((length >> 8U) & MASK_0X0F) | ((address >> 12U) & MASK_0XF0));
            std::back_inserter(snd) = static_cast < uint8_t > (length & MASK_0XFF);
        } else {
            set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
            return FAILURE;
        }
    } else if (!(memory_type == MemoryType::Ram && memory_operation == MemoryOperation::execute)) {
        set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
        return FAILURE;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::send_and_verify(const uint8_t nad,
                                       const std::vector < uint8_t >& data,
                                       std::vector < uint8_t >& rcv,
                                       uint16_t delay,
                                       bool direct_response) const {
    if (this->transport_layer() == nullptr) {
        set_last_error(ERR_MLX_LOADER_TL_OBJECT_EXPECTED);
        return FAILURE;
    }

    if (auto ret = this->transport_layer()->ld_send_message(nad, data.data(), data.size(), direct_response); ret < 0) {
        return ret;
    }

    if (delay > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }

    if (!direct_response) {
        return SUCCESS;
    }

    uint8_t * read_response {};
    int ret {};
    if (ret = this->transport_layer()->ld_receive_message(nad, &read_response); ret > 0) {
        rcv.assign(read_response, read_response + ret);
        ret = this->check_for_error_resp(SID_DATA_DUMP, rcv);
    }

    if (read_response != nullptr) {
        delete[] read_response;
    }

    return ret;
}

int CMlxLoaderCommand::check_address_range(uint32_t address,
                                           uint32_t length,
                                           MemoryType memory,
                                           MemoryOperation operation) const {
    uint32_t MAX_ADDR {};
    uint32_t MAX_LENGTH {};

    if (memory == MemoryType::Flash) {
        if (operation == MemoryOperation::read) {
            MAX_ADDR = MASK_0xFFFFF;
            MAX_LENGTH = MASK_0XFFFF;
        } else {
            MAX_ADDR = MASK_0xFFFFF;
            MAX_LENGTH = MASK_0x0FFF;
        }
    } else if (memory == MemoryType::Eeprom) {
        MAX_ADDR = MASK_0XFFFF;
        MAX_LENGTH = MASK_0x0FFD;
    } else if (memory == MemoryType::Ram) {
        MAX_ADDR = MASK_0XFFFF;
        MAX_LENGTH = MASK_0x0FFD;
    } else {
        set_last_error(ERR_MLX_LOADER_WRONG_MEMORY_TYP);
        return FAILURE;
    }

    if (address > MAX_ADDR) {
        set_last_error(ERR_MLX_LOADER_ADDR_INCORRECT);
        return FAILURE;
    }

    if (length > MAX_LENGTH) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::check_for_error_resp(uint8_t sid, const std::vector < uint8_t >& data) const {
    int retval = FAILURE;

    if (data[IDX_RSID] == RSID_ERROR) {
        /* slave reported an error, find out which one and report */
        std::optional < uint8_t > loader_state;
        std::optional < uint16_t > block_size;
        std::optional < uint16_t > opp_time;
        retval = this->parse_status_response(data, loader_state, block_size, opp_time);
    } else if (data[IDX_RSID] == (sid + 0x40)) {
        retval = SUCCESS;
    } else {
        set_last_error(ERR_MLX_LOADER_INV_RSID);
    }

    return retval;
}

int CMlxLoaderCommand::parse_status_response(const std::vector < uint8_t >& data,
                                             std::optional < uint8_t >& loader_state,
                                             std::optional < uint16_t >& size,
                                             std::optional < uint16_t >& time) const {
    int retval = FAILURE;
    constexpr uint8_t IDX_LOADER_STATE = 1;
    constexpr uint8_t IDX_START_DATA = 2;
    constexpr uint8_t IDX_SIZE = 2;
    constexpr uint8_t IDX_TIME = 4;
    constexpr uint8_t MASK_ERROR_BIT = 0x80;
    constexpr uint8_t MASK_LOADER_STATE = 0x07;
    switch (data.size()) {
        case 2:
            loader_state = data[IDX_LOADER_STATE];
            retval = SUCCESS;
            break;
        case 3:
            /* loader state consists of 3 bits for MULAN3 devices
             * loader state consists of 2 bits for MULAN2 and MelexCM devices
             */
            loader_state = data[IDX_LOADER_STATE] & MASK_LOADER_STATE;
            if ((data[IDX_LOADER_STATE] & MASK_ERROR_BIT) != 0) {
                set_last_error_mlx_loader_chip(data[IDX_START_DATA]);
            } else {
                retval = SUCCESS;
            }
            break;
        case 6:
            loader_state = data[IDX_LOADER_STATE];
            size = unpack_uint16(&data.at(IDX_SIZE));
            time = unpack_uint16(&data.at(IDX_TIME));
            retval = SUCCESS;
            break;
        default:
            /* Incorrect status response length */
            set_last_error(ERR_MLX_LOADER_INV_RESP_LEN);
            break;
    }

    return retval;
}

uint8_t CMlxLoaderCommand::add_command_parity(uint8_t command) const {
    uint8_t parity_0 = 1 & ((command >> 0) ^ (command >> 1) ^ (command >> 2) ^ (command >> 4));
    uint8_t parity_1 = 1 & ((command >> 1) ^ (command >> 3) ^ (command >> 4) ^ (command >> 5) ^ 1);
    return command | (parity_0 << 6) | (parity_1 << 7);
}
