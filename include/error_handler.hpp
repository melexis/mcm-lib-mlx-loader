/**
 * @file
 * @brief MumClient Error Handler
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
 * @details declarations of the MumClient Error Handler.
 */

#ifndef ERROR_HANDLER_HPP_
#define ERROR_HANDLER_HPP_

#define ERR_UNKNOWN -0x1
#define ERR_INV_POINTER -0x2
#define ERR_BUFF_ALLOC_FAILED -0x3
#define ERR_INV_DATA_LENGTH -0x4
#define ERR_VALUE_OUT_OF_RANGE -0x5

#define ERR_NETW_HOST -0x1000
#define ERR_NETW_WSA -0x1001
#define ERR_NETW_CONNECT_FAILED -0x1002
#define ERR_NETW_SET_OPT_FAILED -0x1003

#define ERR_COMM_NOT_EXPECTED -0x5000
#define ERR_COMM_TIMEOUT -0x5001
#define ERR_COMM_TX -0x5002
#define ERR_COMM_RX -0x5003
#define ERR_COMM_INVALID_CRC -0x5004
#define ERR_COMM_INCORRECT_COMMAND -0x5005
#define ERR_COMM_INCORRECT_SUBCOMMAND -0x5006
#define ERR_COMM_INV_VERSION -0x5007
#define ERR_COMM_NOT_SUPPORTED -0x5008

#define ERR_BTL_FILE_NOT_FOUND -0x7000
#define ERR_BTL_FILE_NOT_LOADED -0x7001
#define ERR_BTL_CHIP_NOT_SUPPORTED -0x7002
#define ERR_BTL_MISSING_DATA -0x7003
#define ERR_BTL_VERIFICATION_FAILED -0x7004
#define ERR_BTL_MEMORY_ACTION_NOT_SUPPORTED -0x7005
#define ERR_BTL_PHY_UNKNOWN -0x7006
#define ERR_BTL_PHY_NOT_AVAILABLE -0x7007
#define ERR_BTL_CHIP_NO_SUPPORT_PROTOCOL -0x7008

#define ERR_MLX_LOADER_INV_RESP_LEN -0x8000
#define ERR_MLX_LOADER_INV_RSID -0x8001
#define ERR_MLX_LOADER_ADDR_INCORRECT -0x8002
#define ERR_MLX_LOADER_LENGTH_INCORRECT -0x8003
#define ERR_MLX_LOADER_RESPONSE_LENGTH_INCORRECT -0x8004
#define ERR_MLX_LOADER_CRC_NOT_FINISHED  -0x8005
#define ERR_MLX_LOADER_CRC_LENGTH  -0x8006
#define ERR_MLX_LOADER_TOO_MUCH_DATA -0x8007
#define ERR_MLX_LOADER_WRITE_DATA_SIZE -0x8008
#define ERR_MLX_LOADER_WRONG_MEMORY_TYP -0x8009
#define ERR_MLX_LOADER_VALUE_EXPECTED  -0x800A

#define ERR_MLX_LOADER_ADDRESS_ALIGNMENT -0x800B
#define ERR_MLX_LOADER_PARAM_INCORRECT -0x800C
#define ERR_MLX_LOADER_UNKOWN_PLTF -0x800D
#define ERR_MLX_LOADER_OBJECT_EXPECTED -0x800E
#define ERR_MLX_LOADER_BLOCK_WRITE -0x800F
#define ERR_MLX_LOADER_OPERATION_OUTSIDE_MEM -0x8010
#define ERR_MLX_LOADER_CMD_OBJECT_EXPECTED -0x8011
#define ERR_MLX_LOADER_TL_OBJECT_EXPECTED -0x8012
#define ERR_MLX_LOADER_COM_OBJECT_EXPECTED -0x8013
#define ERR_MLX_LOADER_NEEDS_FULL_MEMORY_CONTENT -0x8014
#define ERR_MLX_LOADER_LDR_HEX_FILE_MISSING -0x8015
#define ERR_MLX_LOADER_LDR_INVALID_START_ADDR -0x8016
#define ERR_MLX_LOADER_LDR_INVALID_STATE  -0x8017
#define ERR_MLX_LOADER_PROGRESS_OBJECT_EXPECTED -0x8018

#define ERR_MDNS_FAILED_TO_GET_NETWORK_ADAPTER_ADDR -0x8100
#define ERR_MDNS_FAILED_TO_OPEN_SOCKET -0x8101
#define ERR_MDNS_FUNCTION_ALREADY_RUNNING -0x8102
#define ERR_MDNS_FAILED_INIT_WINSOCK -0x8103
#define ERR_GET_HOST_NAME -0x8104

#define ERR_MLBU_UNEXPECTED_RESPONSE_PTR -0x8200
#define ERR_MLBU_UNEXPECTED_RESPONSE_LENGTH -0x8201
#define ERR_MLBU_INV_SRC_DATA_POINTER -0x8202
#define ERR_MLBU_INV_SRC_DATA_LENGTH -0x8203
#define ERR_MLBU_INV_SLV_ADDR -0x8204
#define ERR_MLBU_INV_BUS_STATUS -0x8205
#define ERR_MLBU_INV_DST_DATA_LENGTH -0x8206
#define ERR_MLBU_INV_DST_DATA_POINTER -0x8207

#define ERR_MLBU_UNEXPECTED_MELIBU_VERSION -0x8208
#define ERR_MLBU_UNEXPECTED_MELIBU_BAUDRATE -0x8209
#define ERR_MLBU_INV_FUNCTION_TYP -0x820A
#define ERR_MLBU_INV_FRAME_TYP -0x820B



/* -0x9000..-0x97FF reserved for MUM reported errors */
#define ERR_MUM_REPORTED -0x9000
/* -0x9800..-0x98FF reserved for communication layer reported errors */
#define ERR_COMM_LAYER_REPORTED -0x9800
/* -0x9900..-0x99FF reserved for MLX loader chip reported errors */
#define ERR_MLX_LOADER_CHIP_REPORTED -0x9900


/** Set last error
 *
 * @args[in]  code     the error code.
 * @args[in]  message  message as to be reported for this error code.
 * @returns  unique error code as can be provided to the library user.
 */
int set_last_error(int code, const char * message);

/** Set last error
 *
 * @args[in]  code  the error code.
 * @returns  unique error code as can be provided to the library user.
 */
int set_last_error(int code);

/** Set last error to correspond to a MUM reported error
 *
 * @args[in]  code  the error code as reported by the MUM.
 * @returns  unique error code as can be provided to the library user.
 */
int set_last_error_mum(int code);

/** Set last error to correspond to a communication layer reported error
 *
 * @args[in]  code  the error code as reported by the communication layer.
 * @returns  unique error code as can be provided to the library user.
 */
int set_last_error_comm(int code);

/** Set last error to correspond to a melexis loader chip reported error
 *
 * @args[in]  code  the error code as reported by the chip.
 * @returns  unique error code as can be provided to the library user.
 */
int set_last_error_mlx_loader_chip(int code);

/** Get the last reported error code
 *
 * @returns  the last known error code.
 */
int get_last_error(void);

/** Get the last reported error message
 *
 * @returns  the last known error message.
 */
const char * format_last_error(void);

#endif  // ERROR_HANDLER_HPP_
