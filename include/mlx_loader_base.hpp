/**
 * @file
 * @brief Melexis loader base class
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
 * @details declarations of the Melexis loader base class.
 */

#ifndef MLX_LOADER_BASE_HPP_
#define MLX_LOADER_BASE_HPP_

#include <cstdint>
#include <memory>
#include <utility>
#include "mlx_loader_command.hpp"

class CMlxLoaderBase {
 public:
    /** constructor */
    explicit CMlxLoaderBase(std::shared_ptr < CMlxLoaderCommand > command_obj) :
        prot_keys(nullptr), prot_keys_len(0), cmd_obj(std::move(command_obj)) { }

    /** destructor */
    ~CMlxLoaderBase() = default;

    /** setup the bootloader
     *
     * @param[in]  nad                  slave node address to setup the bootloader for.
     * @param[in]  enter_prog_resp      enter programming mode extra info received from slave.
     * @param[in]  enter_prog_resp_len  length of the `enter_prog_resp`.
     * @param[in]  prot_key             value of the protection key to be used. Nullptr if no key to be used.
     * @param[in]  prot_key_len         length of the `prot_key`.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int setup(uint8_t nad,
                      uint8_t * enter_prog_resp,
                      size_t enter_prog_resp_len,
                      std::shared_ptr < uint32_t * > prot_keys,
                      size_t prot_keys_len) = 0;

    /** teardown the bootloader
     *
     * @param[in]  nad  slave node address to setup the bootloader for.
     * @retval  0   operation was successful.
     * @retval  -1  otherwise.
     */
    virtual int teardown(uint8_t nad);

    /** getter for the loader command object
     *
     * @returns currently used loader command object.
     */
    CMlxLoaderCommand * command(void) const {
        return this->cmd_obj.get();
    }

 protected:
    std::shared_ptr < uint32_t * > prot_keys {};
    size_t prot_keys_len {};

 private:
    std::shared_ptr < CMlxLoaderCommand > cmd_obj {};
};

#endif  // MLX_LOADER_BASE_HPP_
