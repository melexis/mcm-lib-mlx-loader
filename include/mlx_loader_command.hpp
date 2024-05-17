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
 * @details declarations of the Melexis loader command class.
 */

#ifndef MLX_LOADER_COMMAND_HPP_
#define MLX_LOADER_COMMAND_HPP_

#include <stdbool.h>
#include <cstdint>
#include <memory>
#include <vector>
#include <optional>
#include "mlx_loader_transport_layer.hpp"

class CMlxLoaderCommand {
 public:
    enum class LoaderPlatform {
        unknown,
        mulan2,
        mulan3,
        mlx812xy,
        camcu,
    };

    enum class MemoryType {
        Flash,
        Eeprom,
        Ram
    };
    enum class MemoryOperation {
        read,
        write,
        erase,
        execute
    };
    /** constructor */
    explicit CMlxLoaderCommand(std::shared_ptr < CMlxLoaderTransportLayer > transport_obj);

    /** destructor */
    virtual ~CMlxLoaderCommand() = default;

    /** request the chip to enter into programming mode
     *
     * @param[in]   nad            slave node address.
     * @param[in]   delay          delay to wait for operation to finish (in msec).
     * @param[in]   skip_response  skip enter programming mode response.
     * @param[out]  rplatform       type of platform used by the slave.
     * @param[out]  rextra          extra platform specific information provided by IC.
     * @retval   0  operation was successful, value is current slave loader state.
     * @retval  -1  otherwise.
     */
    int enter_prog_mode(uint8_t nad
                        , uint16_t delay
                        , bool skip_response
                        , LoaderPlatform& rplatform
                        , std::vector < uint8_t >& rextra) const;  // NOLINT(runtime/references)

    /** request the chip to restart
     *
     * @param[in]  nad        slave node address.
     * @param[in]  new_state  the loader state expected after restart.
     * @retval   0  operation was successful.
     * @retval  -1  otherwise.
     */
    int restart(uint8_t nad, uint8_t new_state) const;

    /** request the chip to restart
     *
     * @param[in]  nad    slave node address.
     * @param[in]  delay  delay to wait for operation to finish (in msec).
     * @param[out] rloader_state  current slave loader state.
     * @retval  >=0  operation was successful, value is current slave loader state.
     * @retval  -1   otherwise.
     */
    int exit_prog_mode(uint8_t nad
                       , uint16_t delay
                       , std::optional < uint8_t >& rloader_state) const;  // NOLINT(runtime/references)

    /** request the current status of the device in programming mode
     *
     * @param[in]   nad  slave node address.
     * @param[out]  loader_state  Programming SW status byte.
     * @param[out]  block_size  BLK1/0: Size of the next block allowed
     * @param[out]  opp_time   TIM1/0: Time in ms which is needed to complete this operaধon
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int status(uint8_t nad
               , std::optional < uint8_t >& rloader_state
               , std::optional < uint16_t >& rblock_size
               , std::optional < uint16_t >& ropp_time) const;  // NOLINT(runtime/references)

    /** request to send an unlocking key to the device which enables some programming functions
     *
     * @param[in]   nad  slave node address.
     * @param[in]   unlock_key  the unlocking key to be send
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int set_key(uint8_t nad
                , const std::vector < uint8_t >& unlock_key) const;

    /** Request the chip to switch to the melexis fast protocol
     *
     * @param[in]      nad  slave node address.
     * @param[in,out]  rfast_baud  the fast baudrate to be requested /
     *                           real fast baudrate applied by the device (in bps) (in bps)
     * @param[out]     rstatus current slave loader state.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int switch_to_fast_protocol(uint8_t nad
                                , uint32_t& rfast_baud
                                , uint8_t& rstatus) const;  // NOLINT(runtime/references)

    /** Request the chip to switch to the standard lin protocol
     *
     * @param[in]      nad  slave node address.
     * @param[in]      slow_baud  lin baudrate to be requested (in bps).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int switch_to_slow_protocol(uint8_t nad
                                , uint16_t slow_baud) const;

    /** Request the chip to erase a part of the flash
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start erasing from (should be aligned on flash page/sector boundary which is
     *                          depending on the target device) (20-bits) [0x00000 .. 0xFFFFF].
     * @param[in]      length  length of the memory to be erased (12-bits) [0x000 .. 0xFFF].
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @param[out]     rloader_state  current slave loader state.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int erase_flash(uint8_t nad
                    , uint32_t address
                    , uint16_t length
                    , uint16_t delay
                    , uint8_t& loader_state) const;  // NOLINT(runtime/references)

    /** Request the chip to erase the entire flash
     *
     * @param[in]      nad  slave node address.
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @param[out]     rloader_state  current slave loader state.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int erase_entire_flash(uint8_t nad
                           , uint16_t delay
                           , uint8_t& rloader_state) const;  // NOLINT(runtime/references)

    /** Request the chip to write a certain area of the flash
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start writing from (20-bits) [0x00000 .. 0xFFFFF].
     * @param[in]      data  data to be written.
     * @param[in]      block  size to respect when writing data (in nr of bytes).
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int write_flash(uint8_t nad
                    , uint32_t address
                    , const std::vector < uint8_t >& data  // NOLINT(runtime/references)
                    , uint32_t block
                    , uint16_t delay) const;

    /** Write data to the chip
     *
     * @param[in]      nad  slave node address.
     * @param[in]      data  data to be written to the chip.
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int write_data(uint8_t nad
                   , const std::vector < uint8_t >& data
                   , uint16_t delay) const;

    /** Request the chip to read a certain area of the flash
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start reading from (20-bits) [0x00000 .. 0xFFFFF].
     * @param[in]      length  length of the memory to be read (in # bytes) (16-bits) [0 .. 4093].
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     resp  the read data.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int read_flash(const uint8_t nad
                   , uint32_t address
                   , uint16_t length
                   , uint8_t& rloader_state  // NOLINT(runtime/references)
                   , std::vector < uint8_t >& resp) const;  // NOLINT(runtime/references)

    /** Request the chip to calculate and send back the crc for a certain area of the flash
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start calculating from (20-bits) [0x00000 .. 0xFFFFF].
     * @param[in]      length  length of the memory to be used (in # bytes) (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @param[out]     rcrc_value  the crc for a certain area of the flash.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int read_flash_crc(uint8_t nad
                       , uint32_t address
                       , uint16_t length
                       , uint16_t delay
                       , uint16_t& rcrc_value) const;  // NOLINT(runtime/references)

    /** Request the chip to write a certain area of the eeprom/nvram
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start writing from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      data  data to be written.
     * @param[in]      block  size to respect when writing data (in nr of bytes).
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int write_eeprom(uint8_t nad
                     , uint32_t address
                     , const std::vector < uint8_t >& data
                     , uint32_t block
                     , uint16_t delay) const;

    /** Request the chip to read a certain area of the eeprom/nvram
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start reading from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      length  length of the memory to be read (in # bytes) (16-bits) [0 .. 4093].
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     resp  the read data.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int read_eeprom(uint8_t nad
                    , uint32_t address
                    , uint16_t length
                    , uint8_t& rloader_state  // NOLINT(runtime/references)
                    , std::vector < uint8_t >& resp) const;  // NOLINT(runtime/references)

    /** Request the chip to write a certain area of the ram
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start writing from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      data  data to be written.
     * @param[in]      block  size to respect when writing data (in nr of bytes).
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int write_ram(uint8_t nad
                  , uint32_t address
                  , const std::vector < uint8_t >& data
                  , uint32_t block
                  , uint16_t delay) const;

    /** Request the chip to read a certain area of the ram
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start reading from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      length  length of the memory to be read (in # bytes) (16-bits) [0 .. 4093].
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     resp  the read data.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int read_ram(uint8_t nad
                 , uint32_t address
                 , uint16_t length
                 , uint8_t& rloader_state
                 , std::vector < uint8_t >& resp) const;  // NOLINT(runtime/references)

    /** Request the chip to sets the programm counter to a specific address
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  set the programm counter address (16-bits) [0x0000 .. 0xFFFF].
     * @param[out]     rloader_state  the current loader state.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int execute_ram(uint8_t nad
                    , uint32_t address
                    , uint8_t& rloader_state) const;  // NOLINT(runtime/references)

    /** This message checks if the table number TAB (8 bits) exists and returns its size.
     *
     * @param[in]      nad  slave node address.
     * @param[in]      table  table number TAB within data byte D2. Please note that only 8 tables are supported.
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     rtable_length  the size of the requested table
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int exist_table(uint8_t nad
                    , uint8_t table
                    , uint8_t& rloader_state   // NOLINT(runtime/references)
                    , uint16_t& rtable_length) const;   // NOLINT(runtime/references)

    /** Request the chip to write a table
     *
     * @param[in]      nad  slave node address.
     * @param[in]      table  table number to check [0..7].
     * @param[in]      data  table data to be written.
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int write_table(uint8_t nad
                    , uint8_t table
                    , const std::vector < uint8_t >& data
                    , uint32_t delay = 0) const;

    /** Request the chip to read a table
     *
     * @param[in]      nad  slave node address.
     * @param[in]      table  table number to check [0..7].
     * @param[in]      length  maximum length of the data to be read.
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     resp  the read data.
     * @retval  >=0  operation was successful
     * @retval  -1   otherwise.
     */
    int read_table(uint8_t nad
                   , uint8_t table
                   , uint16_t length
                   , uint8_t& rloader_state  // NOLINT(runtime/references)
                   , std::vector < uint8_t >& resp) const;  // NOLINT(runtime/references)

    /** getter for the loader transport layer object
     *
     * @returns currently used loader transport layer object.
     */
    CMlxLoaderTransportLayer * transport_layer(void) const {
        return this->tl_obj.get();
    }

 private:
    /** converts bigendian to uint16 little endian
     * @param[in]      data  pointer to rcv data
     * @retval         little endian uint16_t value
     */
    uint16_t unpack_uint16(const uint8_t* data) const;

    /** Request the chip to read a certain area of the specific memory
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start reading from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      length  length of the memory to be read (in # bytes) (16-bits) [0 .. 4093].
     * @param[out]     rloader_state  the current loader state.
     * @param[out]     resp  the read data.
     * @param[in]      memorytyp memory typ flash, eeprom or ram
     * @retval  >=0    operation was successful
     * @retval  -1     otherwise.
     */
    int read_memory(uint8_t nad
                    , uint32_t address
                    , uint16_t length
                    , uint8_t& rloader_state
                    , std::vector < uint8_t >& resp
                    , MemoryType memorytyp) const;

    /** Request the chip to write a certain area of the specific memory
     *
     * @param[in]      nad  slave node address.
     * @param[in]      address  address to start writing from (16-bits) [0x0000 .. 0xFFFF].
     * @param[in]      data  data to be written.
     * @param[in]      block  size to respect when writing data (in nr of bytes).
     * @param[in]      delay  delay to wait for operation to finish (in msec).
     * @param[in]      memorytyp memory typ flash, eeprom or ram
     * @retval  >=0    operation was successful
     * @retval  -1     otherwise.
     */
    int write_memory(uint8_t nad
                     , uint32_t address
                     , const std::vector < uint8_t >& data
                     , uint32_t block
                     , uint16_t delay
                     , MemoryType memorytyp) const;

    /** checks whether the specified address and length are valid for the memory type
     * @param[in]  nad    slave node address.
     * @param[in]  data   data to be sent
     * @param[in]  rcv    Buffer for data to be received
     * @param[in]  delay  delay to wait for operation to finish (in msec).
     * @param[in]  direct_response  direct response expected
     */
    int send_and_verify(const uint8_t nad
                        , const std::vector < uint8_t >& data
                        , std::vector < uint8_t >& rcv
                        , uint16_t delay = 0u
                        , bool direct_response = true) const;

    /** checks whether the specified address and length are valid for the memory type
     * @param[in]  address  the address that must be in the valid memory area
     * @param[in]  length   the length, which must not be greater than the available memory area
     * @param[in]  memory   typ of the memory (eeprom or flash)
     */
    int check_address_range(uint32_t address, uint16_t length, MemoryType memory) const;

    /** Inserts the address and the length into the send data.
     * @param[in out]  snd  send data.
     * @param[in]  address  16 bit address Value to be appended to the send data
     * @param[in]  size     length to be appended to the send data
     */
    int set_adr_length(std::vector < uint8_t >& snd  // NOLINT(runtime/references)
                       , uint32_t address
                       , uint16_t size
                       , MemoryType memory_type
                       , MemoryOperation memory_operation) const;

    /** returns the CMlxLoaderTransportLayer object
     *      @retval  std::shared_ptr < CMlxLoaderTransportLayer >
     */
    std::shared_ptr < CMlxLoaderTransportLayer > tl_obj {};

    bool has_write_data_lin_direct_response {};
    bool has_write_data_fast_direct_response {};

    /** check if the correct rsid is received
     *
     * @param[in]  sid          transmitted sid.
     * @param[in]  data         data received from slave.
     * @param[in]  data_length  length of the data buffer.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    int check_for_error_resp(uint8_t sid, const std::vector < uint8_t >& data) const;

    /** parse a status response message
     *
     * @param[in]   data          received status message bytes.
     * @param[in]   data_length   length of the data buffer.
     * @param[out]  loader_state  current slave loader state.
     * @param[out]  size          size of the next block allowed (in # bytes).
     * @param[out]  time          time in ms which is needed to complete this operation.
     * @retval   0  operation was successful.
     * @retval  -1  otherwise.
     */
    int parse_status_response(const std::vector < uint8_t >& data
                              , std::optional < uint8_t >& loader_state
                              , std::optional < uint16_t >& size
                              , std::optional < uint16_t >& time) const;  // NOLINT(runtime/references)

    /** add parity bits to the loader command
     *
     * @param[in]  command  command to add parity bits too.
     * @returns  command including parity bits.
     */
    uint8_t add_command_parity(uint8_t command) const;

    static constexpr uint8_t SID_READ_BY_ID = 0xB2u;
    static constexpr uint8_t SID_DATA_DUMP = 0xB4u;
    static constexpr uint8_t RSID_ERROR = 0x7Fu;

    /* normal commands */
    static constexpr uint8_t CMD_RESTART = 0xC1u;
    static constexpr uint8_t CMD_EXIT = 0x42u;
    static constexpr uint8_t CMD_STATUS = 0x80u;
    static constexpr uint8_t CMD_SET_KEY = 0x14u;
    static constexpr uint8_t CMD_FAST_PROT = 0x03u;
    static constexpr uint8_t CMD_SLOW_PROT = 0xC4u;
    static constexpr uint8_t CMD_ERASE_FLASH = 0x55u;
    static constexpr uint8_t CMD_PROT_EXT = 0xD6u;
    static constexpr uint8_t CMD_WRITE_FLASH = 0x20u;
    static constexpr uint8_t CMD_WRITE_EEPROM = 0x47u;
    static constexpr uint8_t CMD_READ_EEPROM = 0x08u;
    static constexpr uint8_t CMD_ERASE_EEPROM = 0x49u;

    static constexpr uint8_t CMD_WRITE_RAM = 0x0Du;
    static constexpr uint8_t CMD_READ_RAM = 0x8Eu;
    static constexpr uint8_t CMD_EXECUTE_RAM = 0xCFu;
    static constexpr uint8_t CMD_EXIST_TABLE = 0x50u;
    static constexpr uint8_t CMD_WRITE_TABLE = 0x11u;
    static constexpr uint8_t CMD_READ_TABLE = 0x92u;

    static constexpr uint8_t CMD_WRITE_DATA = 0xD3u;
    static constexpr uint8_t CMD_READ_FLASH_OR_CRC = 0x30u;

    /* protocol extension commands */
    static constexpr uint8_t PROT_EXT_CMD_READ_FLASH_OR_CRC = 0x00u;
    static constexpr uint8_t PROT_EXT_CMD_ERASE_ENTIRE_FLASH = 0xF0u;

    static constexpr auto FAILURE = -1;
    static constexpr auto SUCCESS = 0;

    static constexpr uint8_t IDX_RSID = 0;

    static constexpr uint8_t ZERO = 0U;
    static constexpr uint8_t ONE = 1U;

    static constexpr uint8_t MASK_0XFF = 0xFFU;
    static constexpr uint8_t MASK_0X0F = 0x0FU;
    static constexpr uint8_t MASK_0XF0 = 0xF0U;
    static constexpr uint16_t MASK_0XFFFF = 0xFFFFU;
    static constexpr uint16_t MASK_0x0FFD = 0x0FFD;
    static constexpr uint16_t MASK_0x0FFF = 0x0FFF;
    static constexpr uint32_t MASK_0xFFFFF = 0x000FFFFF;
};

#endif  // MLX_LOADER_COMMAND_HPP_
