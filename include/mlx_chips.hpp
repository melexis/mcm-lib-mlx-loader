/**
 * @file
 * @brief C++ wrapper for mlx_chip on ESP-IDF.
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
 */
#pragma once

#include <cstdint>
#include <string>

#include "mlx_chip.h"

using MlxChip = mlx_chip_t;
using Flash = mlx_flash_t;
using FlashCs = mlx_flash_cs_t;
using NvMemory = mlx_nv_memory_t;
using LinLoader = mlx_lin_loader_t;

inline const MlxChip *get_mulan2_chip(const std::string &identifier) {
    return mlxchip_get_mulan2_chip(identifier.c_str());
}

inline const MlxChip *get_mulan3_chip(const std::string &identifier) {
    return mlxchip_get_mulan3_chip(identifier.c_str());
}

inline const MlxChip *get_812xy_chip(const std::string &identifier) {
    return mlxchip_get_812xy_chip(identifier.c_str());
}

inline const MlxChip *get_camcu_chip(uint16_t project_id) {
    return mlxchip_get_camcu_chip(project_id);
}

inline const MlxChip *get_ganymede_chip(uint16_t project_id) {
    return mlxchip_get_ganymede_chip(project_id);
}
