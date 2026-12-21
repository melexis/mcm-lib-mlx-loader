/**
 * @file
 * @brief Melexis LIN/FAST bootloader C interface definitions.
 * @internal
 *
 * @copyright (C) 2026 Melexis N.V.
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
 * @details C wrapper definitions for the Melexis LIN/FAST loader module.
 * @{
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#include "intelhex.h"
#include "mlx_loader_err.hpp"

#ifdef __cplusplus
extern "C" {
#endif

/** Melexis loader memory types enum */
typedef enum mlxldr_memory_e {
    MLXLDR_MEM_NVRAM = 0,               /**< non volatile memory */
    MLXLDR_MEM_FLASH = 1,               /**< flash memory */
    MLXLDR_MEM_INVALID = 255            /**< invalid memory */
} mlxldr_memory_t;                      /**< Melexis loader memory type */

/** Melexis loader action types enum */
typedef enum mlxldr_action_e {
    MLXLDR_ACT_PROGRAM = 0,             /**< program memory */
    MLXLDR_ACT_VERIFY = 1,              /**< verify memory */
    MLXLDR_ACT_VERIFY_CRC = 2,          /**< verify memory by CRC */
    MLXLDR_ACT_INVALID = 255            /**< invalid action */
} mlxldr_action_t;                      /**< Melexis loader action type */

/** Melexis loader platform types enum */
typedef enum mlxldr_platform_e {
    MLXLDR_PLTF_AUTO = 0,               /**< automatic platform detection */
    MLXLDR_PLTF_MULAN2 = 1,             /**< Mulan2 platform */
    MLXLDR_PLTF_MULAN3 = 2,             /**< Mulan3 platform */
    MLXLDR_PLTF_CAMCU = 3,              /**< CAMCU platform */
    MLXLDR_PLTF_812XY = 4               /**< MLX812xy platform */
} mlxldr_platform_t;                    /**< Melexis loader platform type */

/** Initialize the Melexis loader module */
void mlxldr_init(void);

/** Enable the Melexis loader interface
 *
 * @returns  error code representing the result of the action.
 */
esp_err_t mlxldr_enable(void);

/** Disable the Melexis loader interface
 *
 * @returns  error code representing the result of the action.
 */
esp_err_t mlxldr_disable(void);

/** Detect which chip is connected and read its project specific info
 *
 * @param[in]  nad               LIN slave node address.
 * @param[in]  lin_baudrate      LIN baudrate to use [bps].
 * @param[out] project_info      buffer to store project specific info words reported by the chip.
 * @param[in]  project_info_len  length of the project_info buffer [nr of uint16_t words].
 * @returns  >=0 number of uint16_t words read, or <0 error code.
 */
int mlxldr_readChipInfo(uint8_t nad,
                        uint16_t lin_baudrate,
                        uint16_t *project_info,
                        size_t project_info_len);

/** Perform a full programming/verification action to the connected chip
 *
 * @param[in]  nad             LIN slave node address.
 * @param[in]  lin_baudrate    LIN baudrate to be used during bootloader operations [bps].
 * @param[in]  fast_protocol   true to switch to FAST protocol after entering programming mode.
 * @param[in]  fast_baudrate   FAST baudrate to be used during bootloader operations [bps].
 * @param[in]  unlock_key      optional flash protection key bytes (NULL if not used).
 * @param[in]  unlock_key_len  length of unlock_key in bytes (0 if not used).
 * @param[in]  platform        target hardware platform (or MLXLDR_PLTF_AUTO for auto-detection).
 * @param[in]  memory          memory type to perform action on.
 * @param[in]  action          action type to perform.
 * @param[in]  ihex            intel hex container to perform action with.
 * @param[in]  ldr_ihex        optional loader intel hex container (for Mulan2 flash programming, NULL if not used).
 * @returns  0 on success, or <0 error code.
 */
int mlxldr_doAction(uint8_t nad,
                    uint16_t lin_baudrate,
                    bool fast_protocol,
                    uint32_t fast_baudrate,
                    const uint8_t *unlock_key,
                    size_t unlock_key_len,
                    mlxldr_platform_t platform,
                    mlxldr_memory_t memory,
                    mlxldr_action_t action,
                    ihexContainer_t *ihex,
                    ihexContainer_t *ldr_ihex);

/** Library callout to en/disable the chip power
 *
 * @param[in]  enable  whether to enable the chip power.
 */
void mlxldr_chipPower(bool enable);

/** Library callout to check whether the chip is powered
 *
 * @retval  true  chip is currently powered.
 * @retval  false  otherwise.
 */
bool mlxldr_chipPowered(void);

/** Library callout to get the input supply voltage level (voltage before power switch)
 *
 * @returns  input supply voltage level in mV.
 */
int32_t mlxldr_getVSupply(void);

/** @} */

#ifdef __cplusplus
}
#endif
