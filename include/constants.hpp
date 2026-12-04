/**
 * @file
 * @brief Common constants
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
 * @details declarations of Common constants.
 */

#pragma once

namespace mlx {
    enum class LoaderPlatform {
        unknown,
        mulan2,
        mulan3,
        mlx812xy,
        camcu
    };

    enum class loader_pl_t {
        lin,
        fast
    };
}  // namespace mlx
namespace constants {
    static constexpr auto FAILURE = -1;
    static constexpr auto SUCCESS = 0;

    static constexpr uint8_t ZERO = 0U;
    static constexpr uint8_t ONE = 1u;

    static constexpr uint8_t MASK_0XFF = 0xFFU;
    static constexpr uint8_t MASK_0X0F = 0x0FU;
    static constexpr uint8_t MASK_0XF0 = 0xF0U;
    static constexpr uint16_t MASK_0XFFFF = 0xFFFFU;
    static constexpr uint16_t MASK_0x0FFD = 0x0FFDU;
    static constexpr uint16_t MASK_0x0FFF = 0x0FFFU;
    static constexpr uint32_t MASK_0xFFFFF = 0x000FFFFFU;
};  // namespace constants
