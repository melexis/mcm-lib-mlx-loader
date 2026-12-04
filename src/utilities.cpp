/**
 * @file
 * @brief Common utility function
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
 * @details declarations of Common utility function.
 */

#include <algorithm>
#include <string>
#include <iostream>
#include <vector>

#include "utilities.hpp"
#include "mlx_loader_err.hpp"
#include "constants.hpp"

namespace utilities {
    int load_hex_file(const std::string& pathname, intelhex::hex_data& rhex_file) {
#ifdef ESP_PLATFORM
        (void)pathname;
        (void)rhex_file;
        set_last_error(ERR_BTL_FILE_NOT_FOUND);
        return constants::FAILURE;
#else
        struct stat buffer;
        if ((stat(pathname.c_str(), &buffer) == 0) && (S_ISREG(buffer.st_mode))) {
            rhex_file.clear();
            rhex_file.load(pathname);
            rhex_file.compact();
        } else {
            set_last_error(ERR_BTL_FILE_NOT_FOUND);
            return constants::FAILURE;
        }
        return constants::SUCCESS;
#endif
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
                                                      size_t length) {
        constexpr uint8_t FILL_PATTERN = 0xFF;
#ifdef ESP_PLATFORM
        std::vector < uint8_t > content(length, FILL_PATTERN);
        if ((hex_data.container() != nullptr) && (length > 0u)) {
            intelhex_setFillPattern(FILL_PATTERN);
            (void)intelhex_getFilled(hex_data.container(), start_addr, content.data(), length);
        }
        return content;
#else
        std::vector < uint8_t > content(length);
        std::generate(content.begin(), content.end(), [&, index = 0]() mutable {
            uint32_t addr = start_addr + index;
            if (hex_data.is_set(addr)) {
                ++index;
                return hex_data.get(addr);
            } else {
                ++index;
                return FILL_PATTERN;
            }
        });
        return content;
#endif
    }
};  // namespace utilities
