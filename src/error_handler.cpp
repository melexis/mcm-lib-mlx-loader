/**
 * @file
 * @brief Errors class
 * @internal
 *
 * @copyright (C) 2021-2026 Melexis N.V.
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
 * @details implementations of the errors class.
 */

#include <map>
#include <string>

#include "error_handler.hpp"

std::map < int, const char * > error_code_map = {
    {ERR_UNKNOWN, "Unknown error message"},
    {ERR_INV_POINTER, "Invalid pointer provided"},
    {ERR_BUFF_ALLOC_FAILED, "Buffer allocation failed"},
    {ERR_INV_DATA_LENGTH, "Provided data has unexpected length"},
    {ERR_VALUE_OUT_OF_RANGE, "Provided value is out of allowed range"},
    {ERR_NETW_CONNECT_FAILED, "Connecting to MUM failed"},
    {ERR_NETW_SET_OPT_FAILED, "Failed setting socket options"},
    {ERR_COMM_NOT_EXPECTED, "Unexpected response from MUM"},
    {ERR_COMM_TIMEOUT, "Timeout while waiting for MUM response"},
    {ERR_COMM_TX, "Failure while sending data to MUM"},
    {ERR_COMM_RX, "Failure while receiving data from MUM"},
    {ERR_COMM_INVALID_CRC, "Invalid checksum found in MUM response"},
    {ERR_COMM_INCORRECT_COMMAND, "Incorrect command in MUM response"},
    {ERR_COMM_INCORRECT_SUBCOMMAND, "Incorrect subcommand in MUM response"},
    {ERR_COMM_INV_VERSION, "Unable to recognize MUM version"},
    {ERR_COMM_NOT_SUPPORTED, "Connected MUM does not support this request, please try upgrading it"},
    {ERR_BTL_FILE_NOT_FOUND, "File not found"},
    {ERR_BTL_FILE_NOT_LOADED, "File not loaded"},
    {ERR_BTL_CHIP_NOT_SUPPORTED, "Chip is currently not supported"},
    {ERR_BTL_MISSING_DATA, "Missing data in file for operation requested"},
    {ERR_BTL_VERIFICATION_FAILED, "Verification failed"},
    {ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED, "Requested memory action is not supported for the connected chip"},
    {ERR_BTL_PHY_UNKNOWN, "Requested physical layer is not supported"},
    {ERR_BTL_PHY_NOT_AVAILABLE, "Requested physical layer is not available for usage"},
    {ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL, "Chip does not supported current selected protocol"},

    {ERR_MLX_LOADER_INV_RESP_LEN, "Melexis loader received an unexpected response length"},
    {ERR_MLX_LOADER_INV_RSID, "Melexis loader received an unexpected RSID"},
    {ERR_MLX_LOADER_ADDR_INCORRECT, "Incorrect address provided"},
    {ERR_MLX_LOADER_LENGTH_INCORRECT, "Incorrect length provided"},
    {ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT, "Incorrect response length"},
    {ERR_MLX_LOADER_CRC_NOT_FINISHED, "Crc calculation was not finished yet"},
    {ERR_MLX_LOADER_CRC_LENGTH, "Chip reported an incorrect crc calculation length"},
    {ERR_MLX_LOADER_TOO_MUCH_DATA, "Too much data provided"},
    {ERR_MLX_LOADER_WRITE_DATA_SIZE, "Size of the data to be written does not match"},
    {ERR_MLX_LOADER_WRONG_MEMORY_TYP, "Wrong memory type provided"},
    {ERR_MLX_LOADER_VALUE_EXPECTED, "Value expected"},
    {ERR_MLX_LOADER_ADDRESS_ALIGNMENT, "Address or length does not match block size"},
    {ERR_MLX_LOADER_PARAM_INCORRECT, "Function parameter incorrect"},
    {ERR_MLX_LOADER_UNKOWN_PLTF, "Platform could not be auto detected or platform is not yet supported"},
    {ERR_MLX_LOADER_OBJECT_EXPECTED, "Loader object has not been initialised"},
    {ERR_MLX_LOADER_BLOCK_WRITE, "Memory can only be written in blocks"},
    {ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM, "Memory operation request outside of memory boundaries"},
    {ERR_MLX_LOADER_CMD_OBJECT_EXPECTED, "Command object has not been initialised"},
    {ERR_MLX_LOADER_TL_OBJECT_EXPECTED, "Transport layer object has not been initialised"},
    {ERR_MLX_LOADER_COM_OBJECT_EXPECTED, "Communication object has not been initialised"},
    {ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT, "Hex file needs to contain full memory content"},
    {ERR_MLX_LOADER_LDR_HEX_FILE_MISSING, "Loader hex file is missing"},
    {ERR_MLX_LOADER_LDR_INVALID_START_ADDR, "Loader Hex file does not have valid start address"},
    {ERR_MLX_LOADER_LDR_INVALID_STATE, "Chip did not enter expected loader state"},
    {ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED, "Progress tracking object has not been initialised"},

    {ERR_MDNS_FAILED_TO_GET_NETWORK_ADAPTER_ADDR, "Failed to get network adapter addresses"},
    {ERR_MDNS_FAILED_TO_OPEN_SOCKET, "Failed to open any client sockets"},
    {ERR_MDNS_FUNCTION_ALREADY_RUNNING, "Function already running"},
    {ERR_MDNS_FAILED_INIT_WINSOCK, "Failed to initialize WinSock"},
    {ERR_GET_HOST_NAME, "Failed get host name"},

    {ERR_MLBU_UNEXPECTED_RESPONSE_PTR, "Unexpected response pointer"},
    {ERR_MLBU_UNEXPECTED_RESPONSE_LENGTH, "Unexpected response length"},
    {ERR_MLBU_INV_SRC_DATA_POINTER, "Invalid source data pointer"},
    {ERR_MLBU_INV_SRC_DATA_LENGTH, "Invalid source data length"},
    {ERR_MLBU_INV_SLV_ADDR, "Invalid slave address"},
    {ERR_MLBU_INV_BUS_STATUS, "Invalid bus status"},
    {ERR_MLBU_INV_DST_DATA_LENGTH, "Invalid destination data length"},
    {ERR_MLBU_INV_DST_DATA_POINTER, "Invalid destination data pointer"},
    {ERR_MLBU_UNEXPECTED_MELIBU_VERSION, "Unexpected Melibu version"},
    {ERR_MLBU_UNEXPECTED_MELIBU_BAUDRATE, "Unexpected Melibu baudrate"},
    {ERR_MLBU_INV_FUNCTION_TYP, "Invalid function type"},
    {ERR_MLBU_INV_FRAME_TYP, "Invalid frame type"}
};

std::map < int, const char * > mum_error_code_map = {
    {0, "MUM reported operation was successful"},
    {1, "MUM reported error: operation failed"},
    {0x10, "MUM reported error: an unknown command was received"},
    {0x11, "MUM reported error: an invalid object was detected"},
    {0x12, "MUM reported error: an invalid data length was provided"},
    {0x13, "MUM reported error: invalid data was provided"},
    {0x14, "MUM reported error: request is not supported"},
};

std::map < int, const char * > comm_error_code_map = {
    {0, "operation was successful"},
    {1, "collision was detected"},
    {2, "stopbit error was detected"},
    {3, "timeout occurred during receiving"},
    {4, "checksum error was detected"},
    {5, "bus driving error"},
    {10, "incorrect response frame id was received"},
    {11, "internal server error occurred during handling"},
    {12, "unknown error"},
    {0x81u, "tl error: an unexpected response was received (cf in sf)"},
    {0x82u, "tl error: an invalid nad was received"},
    {0x83u, "tl error: an invalid pci was received"},
    {0x84u, "tl error: an invalid frame counter was received"},
    {0x85u, "tl error: invalid data length"},
    {0x86u, "tl error: internal error"},
    {0x87u, "tl error: unknown error"},
};

std::map < int, const char * > mlx_loader_mlx16_error_code_map = {
    {0x0, "Request exceeds page size"},
    {0x1, "Table does not exist"},
    {0x2, "To many data frames received"},
    {0x3, "Frame counter error"},
    {0x4, "Unable to enter fast protocol mode"},
    {0x5, "Writing to flash/eeprom failed"},
    {0x6, "Out of bounds error"},
    {0x7, "Start address not page aligned"},
    {0xB, "Invalid PCI byte"},
    {0xC, "Too many continuous frames"},
    {0xD, "Incorrect operation"},
    {0xE, "Not in programming mode"},
    {0xF, "No error"},
};

std::map < int, const char * > mlx_loader_mlx4_error_code_map = {
    {0x0, "No error"},
    {0x1, "Bus short state has been detected"},
    {0x2, "LIN task crashed"},
    {0x3, "Parity error in ID field received"},
    {0x4, "Checksum error in received message"},
    {0x5, "Data collision during transmit cycle"},
    {0x6, "Stop or start bit error while receiving data"},
    {0x7, "Stop bit error on the ID field"},
    {0x8, "Sync field timing error"},
    {0x9, "Message received but buffer is full"},
    {0xA, "Short detected on LIN bus"},
    {0xB, "Response timeout"},
    {0xC, "Break in frame"},
    {0xF, "Wakeup pulse while entering in sleep state"},
};

const char unknown_err_message[] = "No error known";

typedef struct error_data_s {
    int last_error;
    const char * error_string;
    std::string var_error_msg;
} error_data_t;

error_data_t error_data = {
    .last_error = 0,
    .error_string = unknown_err_message,
    .var_error_msg = unknown_err_message
};

int set_last_error(int code, const char * message) {
    error_data.last_error = code;
    error_data.error_string = message;
    return error_data.last_error;
}

int set_last_error(int code) {
    const char * message = unknown_err_message;
    if (error_code_map.count(code)) {
        message = error_code_map[code];
    }
    return set_last_error(code, message);
}

int set_last_error_mum(int code) {
    const char * message = unknown_err_message;
    if (mum_error_code_map.count(code)) {
        message = mum_error_code_map[code];
    }
    return set_last_error(ERR_MUM_REPORTED - code, message);
}

int set_last_error_comm(int code) {
    const char * message = unknown_err_message;
    if (comm_error_code_map.count(code)) {
        message = comm_error_code_map[code];
    }
    return set_last_error(ERR_COMM_LAYER_REPORTED - code, message);
}

int set_last_error_mlx_loader_chip(int code) {
    int mlx16_error = (code >> 4) & 0xF;
    int mlx4_error = code & 0xF;
    error_data.var_error_msg = "Chip reported errors: MLX16 - ";

    if (mlx_loader_mlx16_error_code_map.count(mlx16_error)) {
        error_data.var_error_msg.append(mlx_loader_mlx16_error_code_map[mlx16_error]);
    } else {
        error_data.var_error_msg.append("Unknown error");
    }

    error_data.var_error_msg.append("; MLX4 - ");
    if (mlx_loader_mlx4_error_code_map.count(mlx4_error)) {
        error_data.var_error_msg.append(mlx_loader_mlx4_error_code_map[mlx4_error]);
    } else {
        error_data.var_error_msg.append("Unknown error");
    }

    return set_last_error(ERR_MLX_LOADER_CHIP_REPORTED - code, error_data.var_error_msg.c_str());
}

int get_last_error(void) {
    return error_data.last_error;
}

const char * format_last_error(void) {
    return error_data.error_string;
}
