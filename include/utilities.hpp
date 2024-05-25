/**
 * @file
 * @brief Common utility function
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
 * @details declarations of Common utility function.
 */
#ifndef UTILITIES_HPP_
#define UTILITIES_HPP_

#include <sys/stat.h>
#include <intelhex.h>
#include <string>
#include "./error_handler.h"
#include "constants.hpp"

namespace utilities {
    /** Read an intelhex file
     *
     * @param[in]  pathname  full path to the hex file.
     * @param[out]  rhex_file  container for data read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int load_hex_file(const std::string& pathname, intelhex::hex_data& rhex_file) {
        struct stat buffer;
        if (stat(pathname.c_str(), &buffer) == 0) {
            rhex_file.clear();
            rhex_file.load(pathname);
            rhex_file.compact();
        } else {
            set_last_error(ERR_BTL_FILE_NOT_FOUND);
            return constants::FAILURE;
        }
        return constants::SUCCESS;
    }
};  // namespace utilities

#endif  // UTILITIES_HPP_
