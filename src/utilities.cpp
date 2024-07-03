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

#include <algorithm>

#include "utilities.hpp"
#include "./error_handler.hpp"
#include "constants.hpp"

namespace utilities {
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

    void printVectorDiff(const std::vector < uint8_t >& v1, const std::vector < uint8_t >& v2) {
        if (v1.size() != v2.size()) {
            std::cerr << "Error: Vectors are not of the same length." << std::endl;
            return;
        }

        bool differences_found = false;
        auto it1 = v1.begin();
        auto it2 = v2.begin();

        std::ios_base::fmtflags original_flags = std::cout.flags();
        while (it1 != v1.end() && it2 != v2.end()) {
            if (*it1 != *it2) {
                differences_found = true;
                std::cout << "Difference at position: " << std::distance(v1.begin(), it1) << std::endl;
                std::cout << "Vector 1: 0x" << std::hex << std::setw(2) << std::setfill('0')
                          << static_cast < int > (*it1) << std::endl;
                std::cout << "Vector 2: 0x" << std::hex << std::setw(2) << std::setfill('0')
                          << static_cast < int > (*it2) << std::endl;
            }
            ++it1;
            ++it2;
        }
        std::cout.flags(original_flags);

        if (!differences_found) {
            std::cout << "No differences found." << std::endl;
        }
    }

    std::vector < uint8_t > generateVectorFromHexData(intelhex::hex_data& hex_data,
                                                      uint32_t start_addr,
                                                      size_t length,
                                                      uint16_t fill_pattern) {
        std::vector < uint8_t > content(length);
        std::generate(content.begin(), content.end(), [&, index = 0]() mutable {
            if (hex_data.is_set(start_addr + index)) {
                return hex_data.get(start_addr + index++);
            } else {
                ++index;
                if ((start_addr + index - 1) % 2) {
                    // uneven address
                    return static_cast < uint8_t > (fill_pattern >> 8);
                } else {
                    // even address
                    return static_cast < uint8_t > (fill_pattern & 0xFF);
                }
            }
        });
        return content;
    }
};  // namespace utilities
