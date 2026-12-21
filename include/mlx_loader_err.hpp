/**
 * @file
 * @brief Melexis loader error code definitions.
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
 * @details Definitions of the Melexis loader error codes.
 * @{
 */
#pragma once

#include "lin_err.h"
#include "fast_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Melexis loader error code enum */
typedef enum mlxldr_err_e {
    MLXLDR_OK = 0,                                           /**< operation was successful */
    ERR_UNKNOWN = -0x1,                                      /**< unknown error */
    ERR_INV_POINTER = -0x2,                                  /**< invalid pointer provided */
    ERR_BUFF_ALLOC_FAILED = -0x3,                            /**< buffer allocation failed */
    ERR_INV_DATA_LENGTH = -0x4,                              /**< provided data has unexpected length */
    ERR_VALUE_OUT_OF_RANGE = -0x5,                           /**< provided value is out of allowed range */

    ERR_BTL_FILE_NOT_FOUND = -0x7000,                        /**< file not found */
    ERR_BTL_FILE_NOT_LOADED = -0x7001,                       /**< file not loaded */
    ERR_BTL_CHIP_NOT_SUPPORTED = -0x7002,                    /**< chip is currently not supported */
    ERR_BTL_MISSING_DATA = -0x7003,                          /**< missing data in file for operation requested */
    ERR_BTL_VERIFICATION_FAILED = -0x7004,                   /**< verification failed */
    ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED = -0x7005,           /**< requested memory action is not supported */
    ERR_BTL_PHY_UNKNOWN = -0x7006,                           /**< requested physical layer is not supported */
    ERR_BTL_PHY_NOT_AVAILABLE = -0x7007,                     /**< requested physical layer is not available */
    ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL = -0x7008,              /**< chip does not support current selected protocol */
    ERR_BTL_VSUP_LOW = -0x7009,                              /**< supply voltage too low */

    ERR_MLX_LOADER_INV_RESP_LEN = -0x8000,                   /**< unexpected response length */
    ERR_MLX_LOADER_INV_RSID = -0x8001,                       /**< unexpected RSID */
    ERR_MLX_LOADER_ADDR_INCORRECT = -0x8002,                 /**< incorrect address provided */
    ERR_MLX_LOADER_LENGTH_INCORRECT = -0x8003,               /**< incorrect length provided */
    ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT = -0x8004,      /**< incorrect response length */
    ERR_MLX_LOADER_CRC_NOT_FINISHED = -0x8005,               /**< CRC calculation was not finished yet */
    ERR_MLX_LOADER_CRC_LENGTH = -0x8006,                     /**< chip reported an incorrect CRC calculation length */
    ERR_MLX_LOADER_TOO_MUCH_DATA = -0x8007,                  /**< too much data provided */
    ERR_MLX_LOADER_WRITE_DATA_SIZE = -0x8008,                /**< size of data to be written does not match */
    ERR_MLX_LOADER_WRONG_MEMORY_TYP = -0x8009,               /**< wrong memory type provided */
    ERR_MLX_LOADER_VALUE_EXPECTED = -0x800A,                 /**< value expected */
    ERR_MLX_LOADER_ADDRESS_ALIGNMENT = -0x800B,              /**< address or length does not match block size */
    ERR_MLX_LOADER_PARAM_INCORRECT = -0x800C,                /**< function parameter incorrect */
    ERR_MLX_LOADER_UNKOWN_PLTF = -0x800D,                    /**< platform could not be detected or is not supported */
    ERR_MLX_LOADER_OBJECT_EXPECTED = -0x800E,                /**< loader object has not been initialised */
    ERR_MLX_LOADER_BLOCK_WRITE = -0x800F,                    /**< memory can only be written in blocks */
    ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM = -0x8010,          /**< memory operation outside of memory boundaries */
    ERR_MLX_LOADER_CMD_OBJECT_EXPECTED = -0x8011,            /**< command object has not been initialised */
    ERR_MLX_LOADER_TL_OBJECT_EXPECTED = -0x8012,             /**< transport layer object has not been initialised */
    ERR_MLX_LOADER_COM_OBJECT_EXPECTED = -0x8013,            /**< communication object has not been initialised */
    ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT = -0x8014,      /**< hex file needs to contain full memory content */
    ERR_MLX_LOADER_LDR_HEX_FILE_MISSING = -0x8015,           /**< loader hex file is missing */
    ERR_MLX_LOADER_LDR_INVALID_START_ADDR = -0x8016,         /**< loader hex file does not have valid start address */
    ERR_MLX_LOADER_LDR_INVALID_STATE = -0x8017,              /**< chip did not enter expected loader state */
    ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED = -0x8018,       /**< progress tracking object has not been initialised */

    /* -0x9700..-0x97FF reserved for LIN transport layer reported errors */
    ERR_MLX_LOADER_LIN_TL_ERROR = -0x9700,                   /**< LIN communication error */
    /* -0x9800..-0x98FF reserved for FAST transport layer reported errors */
    ERR_MLX_LOADER_FAST_TL_ERROR = -0x9800,                  /**< FAST communication error */
    /* -0x9900..-0x99FF reserved for MLX loader chip reported errors */
    ERR_MLX_LOADER_CHIP_REPORTED = -0x9900                   /**< chip reported error */
} mlxldr_err_t;                                              /**< Melexis loader error code type */

/** Encode a LIN transport layer error into a Melexis loader error code
 *
 * @param[in]  code  the LIN error code.
 * @returns  unique error code as can be provided to the library user.
 */
static inline int mlxldr_err_lin_tl(lin_err_t code) {
    int offset = (code < 0) ? -code : code;
    return ERR_MLX_LOADER_LIN_TL_ERROR - (offset & 0xFF);
}

/** Encode a FAST transport layer error into a Melexis loader error code
 *
 * @param[in]  code  the FAST error code.
 * @returns  unique error code as can be provided to the library user.
 */
static inline int mlxldr_err_fast_tl(fast_err_t code) {
    int offset = (code < 0) ? -code : code;
    return ERR_MLX_LOADER_FAST_TL_ERROR - (offset & 0xFF);
}

/** Encode a Melexis loader chip error into a Melexis loader error code
 *
 * @param[in]  code  the error code byte as reported by the chip.
 * @returns  unique error code as can be provided to the library user.
 */
static inline int mlxldr_err_chip(int code) {
    return ERR_MLX_LOADER_CHIP_REPORTED - (code & 0xFF);
}

/** Convert a Melexis loader error code into a human readable message
 *
 * @param[in]  code  Melexis loader error code to translate.
 * @returns  A constant string describing the error.
 *           Returns "Unknown error" if the code is unrecognized.
 */
const char *mlxldr_err_to_string(int code);

/** @} */

#ifdef __cplusplus
}
#endif
