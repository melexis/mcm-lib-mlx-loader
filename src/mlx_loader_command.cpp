/**
 * @file
 * @brief Melexis loader command class
 * @internal
 *
 * @copyright (C) 2023-2024 Melexis N.V.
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
 * @details implementations of the Melexis loader command class.
 */
#include <string.h>
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>
#include <utility>
#include <array>
#include <vector>
#include <algorithm>
#include <iostream>
#include <iomanip>

#include "./error_handler.h"

#include "mlx_loader_command.hpp"

CMlxLoaderCommand::CMlxLoaderCommand(std::shared_ptr < CMlxLoaderTransportLayer > transport_obj) :
    tl_obj(std::move(transport_obj)) {
    this->has_write_data_lin_direct_response = false;
    this->has_write_data_fast_direct_response = false;
}

int CMlxLoaderCommand::enter_prog_mode(uint8_t nad,
                                       uint16_t delay,
                                       bool skip_response,
                                       loader_platform_t * platform,
                                       uint8_t ** extra) {
    uint8_t epm_data[6] = {};
    epm_data[0] = SID_READ_BY_ID;
    epm_data[1] = 0x33;
    epm_data[2] = 0x13;
    epm_data[3] = 0x00;
    epm_data[4] = 0xFE;
    epm_data[5] = 0xCA;

    int retval = this->transport_layer()->ld_send_message(nad, epm_data, sizeof(epm_data), true);

    if (retval >= 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));

        if (skip_response) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            if (platform != nullptr) {
                *platform = CMlxLoaderCommand::unknown;
            }
            retval = 0;
        } else {
            uint8_t * epm_response = nullptr;

            retval = this->transport_layer()->ld_receive_message(nad, &epm_response);

            if (retval >= 0) {
                size_t epm_resp_len = retval;
                retval = this->check_for_error_resp(SID_DATA_DUMP, epm_response, epm_resp_len);

                if (retval >= 0) {
                    if (epm_resp_len == 6) {
                        /* Incorrect enter programming mode response length */
                        set_last_error(ERR_MLX_LOADER_INV_RESP_LEN);
                        retval = -1;
                    }
                }
            }

            if (retval >= 0) {
                uint8_t loader_state = epm_response[5];  // @nio code smell, was really 6 bytes received?

                if (platform != nullptr) {
                    *platform = CMlxLoaderCommand::unknown;
                    if (loader_state < 4) {
                        /* mulan1/2/melexcm report platform version, assume mulan2 when verion is `>=v4.x.x` */
                        if (epm_response[1] >= 4) {
                            *platform = CMlxLoaderCommand::mulan2;
                        }
                    } else if (loader_state == 4) {
                        *platform = CMlxLoaderCommand::mulan3;
                    } else if (loader_state == 5) {
                        *platform = CMlxLoaderCommand::camcu;
                    } else if (loader_state == 6) {
                        *platform = CMlxLoaderCommand::mlx812xy;
                    } else {
                        /* empty */
                    }
                }

                if (extra != nullptr) {
                    uint8_t * message = nullptr;
                    message = new(std::nothrow) uint8_t[retval - 1] {};
                    if (message != nullptr) {
                        memcpy(&message[0], &epm_response[1], retval - 1);  // @nio code smell, what if retval == 0
                        *extra = message;
                    }
                }

                retval = loader_state;
            }

            if (epm_response != nullptr) {
                delete[] epm_response;
            }
        }
    }

    return retval;
}

int CMlxLoaderCommand::restart(uint8_t nad, uint8_t new_state) {
    uint8_t restart_data[3] = {};
    restart_data[0] = SID_DATA_DUMP;
    restart_data[1] = CMD_RESTART;
    restart_data[2] = new_state;

    int retval = this->transport_layer()->ld_send_message(nad, restart_data, sizeof(restart_data), false);

    if (retval >= 0) {
        retval = this->transport_layer()->switch_physical_layer(CMlxLoaderTransportLayer::lin);
    }

    return retval;
}

int CMlxLoaderCommand::exit_prog_mode(uint8_t nad, uint16_t delay) {
    uint8_t exit_data[2] = {};
    uint8_t * exit_response = nullptr;
    exit_data[0] = SID_DATA_DUMP;
    exit_data[1] = CMD_EXIT;

    int retval = this->transport_layer()->ld_send_message(nad, exit_data, sizeof(exit_data), false);

    if (retval >= 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        retval = this->transport_layer()->ld_receive_message(nad, &exit_response);
    }

    if (retval >= 0) {
        uint8_t loader_state = 0;
        size_t exit_resp_len = retval;
        retval = this->check_for_error_resp(SID_DATA_DUMP, exit_response, exit_resp_len);

        if (retval >= 0) {
            retval = this->parse_status_response(exit_response, exit_resp_len, &loader_state, nullptr, nullptr);
        }

        if (retval >= 0) {
            retval = loader_state;
        }
    }

    if (exit_response != nullptr) {
        delete[] exit_response;
    }

    return retval;
}

int CMlxLoaderCommand::status(uint8_t nad, uint8_t* loader_state, uint16_t* block_size, uint16_t* opp_time) {
    static constexpr uint8_t STATUS_REQ_LENGTH = 2;

    std::array < uint8_t, STATUS_REQ_LENGTH > status_req_data = {SID_DATA_DUMP, CMD_STATUS};
    if ( this->transport_layer()->ld_send_message(nad, status_req_data.data(), status_req_data.size(), true) < 0) {
        return FAILURE;
    }

    uint8_t * status_response = nullptr;
    int len {};
    if ( this->transport_layer()->ld_receive_message(nad, &status_response) < 0 ) {
        ;
        return FAILURE;
    }

    if (this->check_for_error_resp(SID_DATA_DUMP, status_response, len) == FAILURE) {
        if (status_response != nullptr)
            delete[] status_response;
        return FAILURE;
    }

    int retval = this->parse_status_response(status_response, len, loader_state, block_size, opp_time);

    delete[] status_response;

    return retval;
}

int CMlxLoaderCommand::set_key(uint8_t nad, const std::vector < uint8_t >& unlock_key) {
    static constexpr uint8_t UNLOCK_KEY_LENGTH = 8U;
    static constexpr uint8_t UNLOCK_REQ_LENGTH = 10U;

    if (unlock_key.size() > UNLOCK_KEY_LENGTH) {
        return FAILURE;
    }

    std::array < uint8_t, UNLOCK_REQ_LENGTH > setkey_req_data = {SID_DATA_DUMP, CMD_SET_KEY};

    std::copy(unlock_key.begin(), unlock_key.end(), setkey_req_data.begin() + setkey_req_data.size());

    return this->transport_layer()->ld_send_message(nad, setkey_req_data.data(), setkey_req_data.size(), true);
}

int CMlxLoaderCommand::switch_to_fast_protocol(uint8_t nad, uint32_t& fast_baud, uint8_t& status) {
    static constexpr uint8_t FST_PRT_REQ_LENGTH = 3;
    static constexpr uint8_t FST_PRT_RSP_LENGTH = 3;

    /* @note static constexpr uint8_t FST_PRT_REQ_IDX_BAUDRATE = 2; */
    /* @note static constexpr uint8_t FST_PRT_RSP_IDX_RSID     = 0;  */
    static constexpr uint8_t FST_PRT_RSP_IDX_STATUS   = 1;
    static constexpr uint8_t FST_PRT_RSP_IDX_BAUDRATE = 2;

    uint8_t baud = static_cast < uint8_t > (fast_baud / 1000);
    std::array < uint8_t, FST_PRT_REQ_LENGTH > fastprot_req_data = {SID_DATA_DUMP, CMD_FAST_PROT, baud};

    if ( this->transport_layer()->ld_send_message(nad, fastprot_req_data.data(), fastprot_req_data.size(), true) < 0) {
        return FAILURE;
    }

    uint8_t * fast_response {};
    int len {};
    if ((len = this->transport_layer()->ld_receive_message(nad, &fast_response)) < 0 ) {
        return FAILURE;
    }

    if ( this->check_for_error_resp(SID_DATA_DUMP, fast_response, len) == FAILURE ) {
        if (fast_response != nullptr)
            delete[] fast_response;
        return FAILURE;
    }

    if ( len != FST_PRT_RSP_LENGTH ) {
        delete[] fast_response;
        return FAILURE;
    }

    tl_obj->switch_physical_layer(CMlxLoaderTransportLayer::fast);
    tl_obj->set_fast_baudrate(fast_response[FST_PRT_RSP_IDX_BAUDRATE] * 1000);

    fast_baud = fast_response[FST_PRT_RSP_IDX_BAUDRATE] * 1000;
    status = fast_response[FST_PRT_RSP_IDX_STATUS];

    delete[] fast_response;

    return SUCCESS;
}

int CMlxLoaderCommand::switch_to_slow_protocol(uint8_t nad, uint32_t slow_baud) {
    static constexpr uint8_t SLOW_PRT_REQ_LENGTH = 3;

    uint8_t baud = static_cast < uint8_t > (slow_baud / 1000);
    std::array < uint8_t, SLOW_PRT_REQ_LENGTH > slowprot_req_data = {SID_DATA_DUMP, CMD_SLOW_PROT, baud};

    int retval =
        this->transport_layer()->ld_send_message(nad, slowprot_req_data.data(), slowprot_req_data.size(), true);
    if (retval < 0) {
        return FAILURE;
    }

    tl_obj->switch_physical_layer(CMlxLoaderTransportLayer::lin);
    tl_obj->set_lin_baudrate(slow_baud);

    return SUCCESS;
}

int CMlxLoaderCommand::erase_flash(uint8_t nad,
                                   uint32_t address,
                                   uint16_t length,
                                   uint16_t delay,
                                   uint8_t& loader_state) {
    if (address > 0xFFFFF) {
        set_last_error(ERR_MLX_LOADER_ADDR_INCORRECT);
        return FAILURE;
    }

    if (length > 0xFFF) {
        set_last_error(ERR_MLX_LOADER_LENGTH_INCORRECT);
        return FAILURE;
    }

    std::vector < uint8_t > eraseflash_req_data = {SID_DATA_DUMP, CMD_ERASE_FLASH};

    eraseflash_req_data.push_back(static_cast < uint8_t > ((address >> 8) & 0xFF) );
    eraseflash_req_data.push_back(static_cast < uint8_t > (address & 0xFF) );

    eraseflash_req_data.push_back(static_cast < uint8_t > (((length >> 8) & 0x0F) | ((address >> 12) & 0xF0)) );
    eraseflash_req_data.push_back(static_cast < uint8_t > (length & 0xFF) );

    int retval =
        this->transport_layer()->ld_send_message(nad, eraseflash_req_data.data(), eraseflash_req_data.size(), true);
    if (retval < 0) {
        return FAILURE;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(delay));

    uint8_t * eraseflash_response {};
    int len {};
    if ( (len = this->transport_layer()->ld_receive_message(nad, &eraseflash_response)) < 0 ) {
        return FAILURE;
    }

    retval = this->check_for_error_resp(SID_DATA_DUMP, eraseflash_response, len);
    if (retval == SUCCESS) {
        retval = this->parse_status_response(eraseflash_response, len, &loader_state, nullptr, nullptr);
    }

    delete[] eraseflash_response;

    return SUCCESS;
}

int CMlxLoaderCommand::erase_entire_flash(uint8_t nad, uint16_t delay, uint8_t& loader_state) {
    std::vector < uint8_t > eraseflash_req_data =
    {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_ERASE_ENTIRE_FLASH, 0x00};
    if ( this->transport_layer()->ld_send_message(nad,
                                                  eraseflash_req_data.data(),
                                                  eraseflash_req_data.size(),
                                                  true) < 0) {
        return FAILURE;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(delay));

    uint8_t * eraseflash_response {};
    int len {};
    if( (len = this->transport_layer()->ld_receive_message(nad, &eraseflash_response)) < 0) {
        return FAILURE;
    }

    int retval = this->check_for_error_resp(SID_DATA_DUMP, eraseflash_response, len);
    if (retval == SUCCESS) {
        retval = this->parse_status_response(eraseflash_response, len, &loader_state, nullptr, nullptr);
    }

    delete[] eraseflash_response;

    return SUCCESS;
}

int CMlxLoaderCommand::write_flash(uint8_t nad,
                                   uint32_t address,
                                   const std::vector < uint8_t >& data,
                                   uint32_t block,
                                   uint16_t delay) {
    if (address > 0xFFFFF) {
        set_last_error(ERR_MLX_LOADER_ADDR_INCORRECT);
    }

    auto end_address = address + data.size();

    std::cout << "Request flash write from 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase <<
        address << "to 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase << end_address <<
        std::endl;

    auto current_address = address;
    auto current_array_pos = 0;

    while (current_address < end_address) {
        auto block_size = end_address - current_address;
        if ((block > 0) && (block_size > block)) {
            block_size = block;
        }
        std::vector < uint8_t > cmd_data = {SID_DATA_DUMP};
        cmd_data.push_back(static_cast < uint8_t >
                           (add_command_parity(CMD_WRITE_FLASH) | ((current_address >> 16) & 0xF)));
        cmd_data.push_back(static_cast < uint8_t > ((current_address >> 8) & 0xFF));
        cmd_data.push_back(static_cast < uint8_t > (current_address & 0xFF));
        cmd_data.push_back(static_cast < uint8_t > ((block_size >> 8) & 0xFF));
        cmd_data.push_back(static_cast < uint8_t > (block_size & 0xFF));

        if ( this->transport_layer()->ld_send_message(nad, cmd_data.data(), cmd_data.size(), true) < 0) {
            return FAILURE;
        }

        uint8_t * writeflash_response {};
        int len {};
        if ( (len = this->transport_layer()->ld_receive_message(nad, &writeflash_response)) < 0) {
            ;
            return FAILURE;
        }

        if ( this->check_for_error_resp(SID_DATA_DUMP, writeflash_response, len) == FAILURE ) {
            if (writeflash_response != nullptr)
                delete[] writeflash_response;
            return FAILURE;
        }

        uint16_t received_block_size {}, opp_time {};
        this->parse_status_response(writeflash_response, len, nullptr, &received_block_size, &opp_time);

        delete[] writeflash_response;

        if (opp_time == 0) {
            opp_time = delay;
        }

        this->write_data(nad,
                         std::vector < uint8_t >
                         (data.begin() + current_array_pos, data.begin() + current_array_pos + received_block_size),
                         opp_time);

        current_address += received_block_size;
        current_array_pos += received_block_size;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::write_data(uint8_t nad, const std::vector < uint8_t >& data, uint16_t delay) {
    bool direct_response = false;
    if (((has_write_data_lin_direct_response) &&
         (this->transport_layer()->get_current_physical_layer() == CMlxLoaderTransportLayer::lin)) ||
        ((has_write_data_fast_direct_response) &&
         (this->transport_layer()->get_current_physical_layer() == CMlxLoaderTransportLayer::fast))) {
        direct_response = true;
    }

    std::vector < uint8_t > wr_cmd_data {SID_DATA_DUMP, CMD_WRITE_DATA};
    wr_cmd_data.insert(wr_cmd_data.end(), data.begin(), data.end());

    if ( this->transport_layer()->ld_send_message(nad, wr_cmd_data.data(), wr_cmd_data.size(), direct_response) < 0) {
        return FAILURE;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(delay));

    if (direct_response) {
        uint8_t * wr_resp_data {};
        int len {};
        if ((len = this->transport_layer()->ld_receive_message(nad, &wr_resp_data)) < 0) {
            return FAILURE;
        }

        if ( this->check_for_error_resp(SID_DATA_DUMP, wr_resp_data, len) == FAILURE ) {
            if (wr_resp_data != nullptr)
                delete[] wr_resp_data;
            return FAILURE;
        }

        delete[] wr_resp_data;
    } else {
        uint8_t loader_state {};
        this->status(nad, &loader_state, nullptr, nullptr);
    }

    return SUCCESS;
}

int CMlxLoaderCommand::read_flash(const uint8_t nad,
                                  uint32_t address,
                                  uint16_t length,
                                  uint8_t& loader_state,
                                  std::vector < uint8_t >& resp) {
    std::cout << "Request flash read at 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase <<
        address << " length: " << length << std::endl;

    static constexpr uint8_t SUB_CMD_READ_FLASH = 0x00;

    if ( check_address_range(address, length, MemoryType::Flash ) == FAILURE) {
        return FAILURE;
    }

    std::vector < uint8_t >
    snd = {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_READ_FLASH_OR_CRC, SUB_CMD_READ_FLASH};

    std::vector < uint8_t > rcv;
    if( send_and_verify(nad, snd, rcv) == FAILURE) {
        return FAILURE;
    }

    snd = std::vector < uint8_t > {SID_DATA_DUMP};
    snd.push_back(static_cast < uint8_t > (add_command_parity(CMD_READ_FLASH_OR_CRC | ((address >> 16) & 0xF))));
    snd.push_back(static_cast < uint8_t > ((address >> 8) & 0xFF));
    snd.push_back(static_cast < uint8_t > (address & 0xFF));
    snd.push_back(static_cast < uint8_t > ((length >> 8) & 0xFF));
    snd.push_back(static_cast < uint8_t > (length & 0xFF));

    rcv.clear();
    if( send_and_verify(nad, snd, rcv) == FAILURE) {
        return FAILURE;
    }

    static constexpr uint8_t EXPECTED_RESP_LENGTH = 3;
    if (rcv.size() < EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
    }

    static constexpr uint8_t IDX_STATUS_BYTE = 1;
    static constexpr uint8_t IDX_START_DATA = 2;
    loader_state = rcv[IDX_STATUS_BYTE];
    std::copy(rcv.begin() + IDX_START_DATA, rcv.end(), std::back_inserter(resp));

    return SUCCESS;
}

int CMlxLoaderCommand::read_flash_crc(uint8_t nad,
                                      uint32_t address,
                                      uint16_t length,
                                      uint16_t delay,
                                      uint16_t& crc_value ) {
    std::cout << "Request flash crc read at 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase <<
        address << " length: " << length << std::endl;

    static constexpr uint8_t SUB_CMD_READ_CRC = 0x01;
    static constexpr uint8_t IDX_CRC_VALUE = 2;
    static constexpr uint8_t IDX_CRC_LENGTH = 4;

    if ( check_address_range(address, length, MemoryType::Flash ) == FAILURE) {
        return FAILURE;
    }

    std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_PROT_EXT, PROT_EXT_CMD_READ_FLASH_OR_CRC, SUB_CMD_READ_CRC};

    std::vector < uint8_t > rcv;
    if( send_and_verify(nad, snd, rcv) == FAILURE) {
        return FAILURE;
    }

    snd = std::vector < uint8_t > {SID_DATA_DUMP};
    snd.push_back(static_cast < uint8_t > (add_command_parity(CMD_READ_FLASH_OR_CRC | ((address >> 16) & 0xF))));
    snd.push_back(static_cast < uint8_t > ((address >> 8) & 0xFF));
    snd.push_back(static_cast < uint8_t > (address & 0xFF));
    snd.push_back(static_cast < uint8_t > ((length >> 8) & 0x0F));
    snd.push_back(static_cast < uint8_t > (length & 0xFF));

    rcv.clear();
    if( send_and_verify(nad, snd, rcv) == FAILURE) {
        return FAILURE;
    }

    static constexpr uint8_t EXPECTED_RESP_LENGTH = 6;
    if (rcv.size() != EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
        return FAILURE;
    }

    static constexpr uint8_t IDX_D1_READY = 1;
    static constexpr uint8_t CRC_WAS_CALCULATED = 0xFF;
    if (rcv[IDX_D1_READY] != CRC_WAS_CALCULATED) {
        set_last_error(ERR_MLX_LOADER_CRC_NOT_FINISHED);
        return FAILURE;
    }

    uint16_t crc_length {};

    memcpy(&crc_value, &rcv[IDX_CRC_VALUE], sizeof(uint16_t));
    memcpy(&crc_length, &rcv[IDX_CRC_LENGTH], sizeof(uint16_t));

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
                                    uint16_t delay) {
    std::cout << "Request eeprom write at 0x" << std::setw(5) << std::setfill('0') << std::hex << std::uppercase <<
        address << " length: " << data.size() << std::endl;

    if ( check_address_range(address, 0, MemoryType::Eeprom ) == FAILURE) {
        return FAILURE;
    }

    auto end_address = address + data.size();
    auto current_address = address;
    auto current_array_pos = 0;

    while (current_address < end_address) {
        auto block_size = end_address - current_address;
        if ((block > 0) && (block_size > block)) {
            block_size = block;
        }
        std::vector < uint8_t > snd = {SID_DATA_DUMP, CMD_WRITE_EEPROM};
        snd.push_back(static_cast < uint8_t > ((current_address >> 8) & 0xFF));
        snd.push_back(static_cast < uint8_t > (current_address & 0xFF));
        snd.push_back(static_cast < uint8_t > ((block_size >> 8) & 0xFF));
        snd.push_back(static_cast < uint8_t > (block_size & 0xFF));

        std::vector < uint8_t > rcv;
        if( send_and_verify(nad, snd, rcv) == FAILURE) {
            return FAILURE;
        }

        uint16_t received_block_size {}, opp_time {};
        if ( this->parse_status_response(rcv, nullptr, &received_block_size, &opp_time) == FAILURE) {
            return FAILURE;
        }

        if (opp_time == 0) {
            opp_time = delay;
        }

        this->write_data(nad,
                         std::vector < uint8_t >
                         (data.begin() + current_array_pos, data.begin() + current_array_pos + received_block_size),
                         opp_time);

        current_address += received_block_size;
        current_array_pos += received_block_size;
    }

    return SUCCESS;
}

int CMlxLoaderCommand::read_eeprom( uint8_t nad, uint32_t address, uint16_t length, uint8_t& loader_state,
                                    std::vector < uint8_t >& resp) {
    if ( check_address_range(address, length, MemoryType::Eeprom ) == FAILURE) {
        return FAILURE;
    }

    std::vector < uint8_t >
    snd = {SID_DATA_DUMP, CMD_READ_EEPROM};
    snd.push_back(static_cast < uint8_t > ((address >> 8) & 0xFF));
    snd.push_back(static_cast < uint8_t > (address & 0xFF));
    snd.push_back(static_cast < uint8_t > ((length >> 8) & 0x0F));
    snd.push_back(static_cast < uint8_t > (length & 0xFF));

    std::vector < uint8_t > rcv;
    if( send_and_verify(nad, snd, rcv) == FAILURE) {
        return FAILURE;
    }

    static constexpr uint8_t EXPECTED_RESP_LENGTH = 3;
    if (rcv.size() < EXPECTED_RESP_LENGTH) {
        set_last_error(ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT);
    }

    static constexpr uint8_t IDX_STATUS_BYTE = 1;
    static constexpr uint8_t IDX_START_DATA = 2;
    loader_state = rcv[IDX_STATUS_BYTE];
    std::copy(rcv.begin() + IDX_START_DATA, rcv.end(), std::back_inserter(resp));

    return SUCCESS;
}

int CMlxLoaderCommand::send_and_verify(const uint8_t nad,
                                       const std::vector < uint8_t >& data,
                                       std::vector < uint8_t > rcv) {
    if ( this->transport_layer()->ld_send_message(nad, data.data(), data.size(), true) < 0) {
        return FAILURE;
    }

    uint8_t * read_response {};
    int len {};
    if ( (len = this->transport_layer()->ld_receive_message(nad, &read_response)) < 0 ) {
        return FAILURE;
    }
    rcv.assign(read_response, read_response + len);
    delete[] read_response;

    if ( this->check_for_error_resp(SID_DATA_DUMP, rcv) == FAILURE ) {
        return FAILURE;
    }
    return SUCCESS;
}

int CMlxLoaderCommand::check_address_range(uint32_t address, uint16_t length, MemoryType memory ) {

    uint32_t MAX_ADDR {};
    uint32_t MAX_LENGTH {};

    if (memory == MemoryType::Flash) {
        MAX_ADDR = 0xFFFFF;
        MAX_LENGTH = 0xFFF;
    } else if (memory == MemoryType::Eeprom) {
        MAX_ADDR = 0xFFFF;
        MAX_LENGTH = 4093;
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

int CMlxLoaderCommand::check_for_error_resp(uint8_t sid, std::vector < uint8_t >& data) {
    int retval = -1;

    if (data[0] == RSID_ERROR) {
        /* slave reported an error, find out which one and report */
        retval = this->parse_status_response(data, nullptr, nullptr, nullptr);
    } else if (data[0] == (sid + 0x40)) {
        retval = 0;
    } else {
        set_last_error(ERR_MLX_LOADER_INV_RSID);
    }

    return retval;
}

int CMlxLoaderCommand::parse_status_response(std::vector < uint8_t >& data,
                                             uint8_t * loader_state,
                                             uint16_t * size,
                                             uint16_t * time) {
    int retval = -1;

    switch (data.size()) {
        case 2:
            if (loader_state != nullptr) {
                *loader_state = data[1];
            }
            retval = 0;
            break;
        case 3:
            /* loader state consists of 3 bits for MULAN3 devices
             * loader state consists of 2 bits for MULAN2 and MelexCM devices
             */
            if (loader_state != nullptr) {
                *loader_state = data[1] & 0x7;
            }
            if ((data[1] & 0x80) != 0) {
                set_last_error_mlx_loader_mlx16((data[2] >> 4) & 0xF);
                set_last_error_mlx_loader_mlx4(data[2] & 0xF);
            } else {
                retval = 0;
            }
            break;
        case 6:
            if (loader_state != nullptr) {
                *loader_state = data[1];
            }
            if (size != nullptr) {
                *size = *reinterpret_cast < uint16_t * > (&data[2]);
            }
            if (time != nullptr) {
                *time = *reinterpret_cast < uint16_t * > (&data[4]);
            }
            retval = 0;
            break;
        default:
            /* Incorrect status response length */
            set_last_error(ERR_MLX_LOADER_INV_RESP_LEN);
            break;
    }

    return retval;
}

int CMlxLoaderCommand::check_for_error_resp(uint8_t sid, uint8_t * data, size_t data_length) {
    int retval = -1;

    if (data != nullptr) {
        if (data[0] == RSID_ERROR) {
            /* slave reported an error, find out which one and report */
            retval = this->parse_status_response(data, data_length, nullptr, nullptr, nullptr);
        } else if (data[0] == (sid + 0x40)) {
            retval = 0;
        } else {
            set_last_error(ERR_MLX_LOADER_INV_RSID);
        }
    } else {
        set_last_error(ERR_INV_POINTER);
    }

    return retval;
}

int CMlxLoaderCommand::parse_status_response(uint8_t * data,
                                             size_t data_length,
                                             uint8_t * loader_state,
                                             uint16_t * size,
                                             uint16_t * time) {
    int retval = -1;

    if (data != nullptr) {
        switch (data_length) {
            case 2:
                if (loader_state != nullptr) {
                    *loader_state = data[1];
                }
                retval = 0;
                break;
            case 3:
                /* loader state consists of 3 bits for MULAN3 devices
                 * loader state consists of 2 bits for MULAN2 and MelexCM devices
                 */
                if (loader_state != nullptr) {
                    *loader_state = data[1] & 0x7;
                }
                if ((data[1] & 0x80) != 0) {
                    set_last_error_mlx_loader_mlx16((data[2] >> 4) & 0xF);
                    set_last_error_mlx_loader_mlx4(data[2] & 0xF);
                } else {
                    retval = 0;
                }
                break;
            case 6:
                if (loader_state != nullptr) {
                    *loader_state = data[1];
                }
                if (size != nullptr) {
                    *size = *reinterpret_cast < uint16_t * > (&data[2]);
                }
                if (time != nullptr) {
                    *time = *reinterpret_cast < uint16_t * > (&data[4]);
                }
                retval = 0;
                break;
            default:
                /* Incorrect status response length */
                set_last_error(ERR_MLX_LOADER_INV_RESP_LEN);
                break;
        }
    } else {
        set_last_error(ERR_INV_POINTER);
    }

    return retval;
}

uint8_t CMlxLoaderCommand::add_command_parity(uint8_t command) {
    uint8_t parity_0 = 1 & ((command >> 0) ^ (command >> 1) ^ (command >> 2) ^ (command >> 4));
    uint8_t parity_1 = 1 & ((command >> 1) ^ (command >> 3) ^ (command >> 4) ^ (command >> 5) ^ 1);
    return command | (parity_0 << 6) | (parity_1 << 7);
}

//problem with x86_64-w64-mingw32-g++-posix read_flash_crc.push_back(CMlxLoaderCommand::SID_DATA_DUMP)
