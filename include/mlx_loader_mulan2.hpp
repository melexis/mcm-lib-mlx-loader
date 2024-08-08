/**
 * @file
 * @brief Melexis loader mulan2 class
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
 * @details declarations of the Melexis loader mulan2 class.
 */

#ifndef MLX_LOADER_MULAN2_HPP_
#define MLX_LOADER_MULAN2_HPP_

#include <memory>
#include <vector>
#include <string>
#include <cstdint>

#include "mlx_loader_mulan_base.hpp"

class CMlxLoaderMulan2: public CMlxLoaderMulanBase {
 public:
    /** constructor */
    explicit CMlxLoaderMulan2(std::shared_ptr < CMlxLoaderCommand > command_obj,
                              std::shared_ptr < IMlxProgress > mlx_progress_obj);

    /** function to get the mulan2 or mulan3 chip description class
     *
     * @param[in]  identifier detected MULAN2 platform or detected MULAN3 chip
     * @returns   mulan chip description class
     */
    const MlxChip * get_mulan_chip(const std::string& identifier) const final;

    /** function to get the platform specific delay time for the function read_flash_crc
     *
     * @returns  flash crc calculation time [msec].
     */
    uint32_t get_read_flash_crc_delay() const final;

    /** Upload a new application to the flash memory of a chip
     *
     * @param[in]  nad  slave node address to program.
     * @param[in]  hex_data  application hex data to be programmed.
     * @param[in]  ldr_hex  the loader hex to be programmed.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int write_flash(uint8_t nad,
                    intelhex::hex_data& hex_data,
                    const intelhex::hex_data* ldr_hex = nullptr) const final;

 protected:
    static constexpr uint16_t FLASH_CRC_CALC_TIME = 250;
    static constexpr uint16_t TIME_ENTER_PROG = 65;
    static constexpr uint16_t TIME_RESTART = 65;
    static constexpr uint16_t ADR_VECTOR_START = 0xBF00;
    static constexpr uint16_t ADR_DISABLE_USER_PRG = 0xBF66;
    static constexpr uint16_t ADR_ENABLE_USER_PRG = 0xBF66;

 private:
    /**
     * @brief Retrieves a pointer to the current IMlxProgress object.
     *
     * This method returns a raw pointer to the IMlxProgress object managed by
     * the `mlx_progress_obj` shared pointer. If the shared pointer is null,
     * it returns `nullptr`.
     *
     * @return A pointer to the IMlxProgress object, or `nullptr` if none is set.
     */
    IMlxProgress* mlx_progress(void) const {
        if (this->mlx_progress_obj) {
            return this->mlx_progress_obj.get();
        }
        return nullptr;
    }

    /**
     * @brief Shared pointer to an IMlxProgress instance.
     *
     * This shared pointer manages the lifecycle of an IMlxProgress instance.
     * It ensures that the progress tracking object is shared and properly
     * cleaned up when no longer in use.
     */
    std::shared_ptr < IMlxProgress > mlx_progress_obj {};
};

#endif  // MLX_LOADER_MULAN2_HPP_
