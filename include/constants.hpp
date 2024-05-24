/**
 * @file
 * @brief Common constants
 * @internal
 *
 * @copyright (C) 2024 Melexis N.V.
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
 * @details declarations of Common constants.
 */

#ifndef CONSTANTS_HPP_
#define CONSTANTS_HPP_

namespace mlx {
    enum class LoaderPlatform {
        unknown,
        mulan2,
        mulan3,
        mlx812xy,
        camcu,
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

#endif  // CONSTANTS_HPP_
