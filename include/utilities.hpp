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

#ifndef UTILITIES_HPP_
#define UTILITIES_HPP_

#include <sys/stat.h>
#include <string>
#include <iomanip>
#include <vector>
#include <cstdint>
#include <atomic>

#include "intelhex_wrapper.hpp"


namespace utilities {
    /** Read an intelhex file
     *
     * @param[in]  pathname  full path to the hex file.
     * @param[out]  rhex_file  container for data read.
     * @retval  >=0  operation was successful.
     * @retval  -1  otherwise.
     */
    int load_hex_file(const std::string& pathname, intelhex::hex_data& rhex_file);

    /** Compares two vectors of uint8_t and prints the differences.
     *
     * @param[in]  v1 The first vector to compare.
     * @param[in]  v2 The second vector to compare.
     * @retval  void
     */
    void printVectorDiff(const std::vector < uint8_t >& v1, const std::vector < uint8_t >& v2);

    /**
     * @brief Generates a vector from Intel HEX data with fill pattern.
     *
     * @param hex_data The Intel HEX data from which the vector will be generated.
     * @param start_addr The starting address from which to read the data.
     * @param length The length of the vector to be generated in bytes.
     *
     * @return std::vector<uint8_t> A vector containing the generated data.
     *
     * @details This function creates a vector of the specified length from the Intel HEX data.
     * For each address, it checks if data is present (using hex_data.is_set()).
     * If data is present, it is copied into the vector.
     * If no data is present, the fill pattern 0xFF is used.
     */
    std::vector < uint8_t > generateVectorFromHexData(intelhex::hex_data& hex_data,
                                                      uint32_t start_addr,
                                                      size_t length);
};  // namespace utilities

#endif  // UTILITIES_HPP_
