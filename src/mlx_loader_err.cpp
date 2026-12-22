/**
 * @file
 * @brief Melexis loader error code module.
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
 * @details Implementations of the Melexis loader error code module.
 */
#include <cstddef>
#include <cstdio>

#include "mlx_loader_err.hpp"

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

static const struct {
    int code;
    const char *name;
} mlxldr_error_codes_dict[] = {
    {MLXLDR_OK, "operation was successful"},
    {ERR_UNKNOWN, "Unknown error message"},
    {ERR_INV_POINTER, "Invalid pointer provided"},
    {ERR_BUFF_ALLOC_FAILED, "Buffer allocation failed"},
    {ERR_INV_DATA_LENGTH, "Provided data has unexpected length"},
    {ERR_VALUE_OUT_OF_RANGE, "Provided value is out of allowed range"},

    {ERR_BTL_FILE_NOT_FOUND, "File not found"},
    {ERR_BTL_FILE_NOT_LOADED, "File not loaded"},
    {ERR_BTL_CHIP_NOT_SUPPORTED, "Chip is currently not supported"},
    {ERR_BTL_MISSING_DATA, "Missing data in file for operation requested"},
    {ERR_BTL_VERIFICATION_FAILED, "Verification failed"},
    {ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED, "Requested memory action is not supported for the connected chip"},
    {ERR_BTL_PHY_UNKNOWN, "Requested physical layer is not supported"},
    {ERR_BTL_PHY_NOT_AVAILABLE, "Requested physical layer is not available for usage"},
    {ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL, "Chip does not supported current selected protocol"},
    {ERR_BTL_VSUP_LOW, "Supply voltage too low"},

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
    {ERR_MLX_LOADER_LIN_TL_ERROR, "LIN communication error"},
    {ERR_MLX_LOADER_FAST_TL_ERROR, "FAST communication error"},
    {ERR_MLX_LOADER_CHIP_REPORTED, "Chip reported errors"},
};

static const struct {
    int code;
    const char *name;
} mlxldr_mlx16_error_codes_dict[] = {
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

static const struct {
    int code;
    const char *name;
} mlxldr_mlx4_error_codes_dict[] = {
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

static const char *lookup_error_name(int code) {
    for (size_t i = 0; i < ARRAY_SIZE(mlxldr_error_codes_dict); ++i) {
        if (mlxldr_error_codes_dict[i].code == code) {
            return mlxldr_error_codes_dict[i].name;
        }
    }
    return "Unknown error";
}

static const char *lookup_mlx16_error_name(int code) {
    for (size_t i = 0; i < ARRAY_SIZE(mlxldr_mlx16_error_codes_dict); ++i) {
        if (mlxldr_mlx16_error_codes_dict[i].code == code) {
            return mlxldr_mlx16_error_codes_dict[i].name;
        }
    }
    return "Unknown error";
}

static const char *lookup_mlx4_error_name(int code) {
    for (size_t i = 0; i < ARRAY_SIZE(mlxldr_mlx4_error_codes_dict); ++i) {
        if (mlxldr_mlx4_error_codes_dict[i].code == code) {
            return mlxldr_mlx4_error_codes_dict[i].name;
        }
    }
    return "Unknown error";
}

extern "C" const char *mlxldr_err_to_string(int code) {
    static char err_buf[160];

    if ((code <= ERR_MLX_LOADER_LIN_TL_ERROR) && (code >= (ERR_MLX_LOADER_LIN_TL_ERROR - 0xFF))) {
        lin_err_t lin_err = static_cast<lin_err_t>(code - ERR_MLX_LOADER_LIN_TL_ERROR);
        (void)snprintf(err_buf, sizeof(err_buf), "%s: %s",
                       lookup_error_name(ERR_MLX_LOADER_LIN_TL_ERROR),
                       lin_err_to_string(lin_err));
        return err_buf;
    }

    if ((code <= ERR_MLX_LOADER_FAST_TL_ERROR) && (code >= (ERR_MLX_LOADER_FAST_TL_ERROR - 0xFF))) {
        fast_err_t fast_err = static_cast<fast_err_t>(code - ERR_MLX_LOADER_FAST_TL_ERROR);
        (void)snprintf(err_buf, sizeof(err_buf), "%s: %s",
                       lookup_error_name(ERR_MLX_LOADER_FAST_TL_ERROR),
                       fast_err_to_string(fast_err));
        return err_buf;
    }

    if ((code <= ERR_MLX_LOADER_CHIP_REPORTED) && (code >= (ERR_MLX_LOADER_CHIP_REPORTED - 0xFF))) {
        int chip_err = ERR_MLX_LOADER_CHIP_REPORTED - code;
        int mlx16_error = (chip_err >> 4) & 0xF;
        int mlx4_error = chip_err & 0xF;
        (void)snprintf(err_buf, sizeof(err_buf), "%s: MLX16 - %s; MLX4 - %s",
                       lookup_error_name(ERR_MLX_LOADER_CHIP_REPORTED),
                       lookup_mlx16_error_name(mlx16_error),
                       lookup_mlx4_error_name(mlx4_error));
        return err_buf;
    }

    return lookup_error_name(code);
}
