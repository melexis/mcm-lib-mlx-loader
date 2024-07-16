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
#include <string>
#include <iomanip>
#include <vector>
#include <cstdint>
#include <atomic>

#include "intelhex.h"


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

    /**
     * @brief Atomic variable to store the current progress number.
     *
     * This atomic variable tracks the current progress of an ongoing operation.
     */
    extern std::atomic < uint32_t > atomicCurrentProgress;

    /**
     * @brief Atomic variable to store the total progress.
     *
     * This atomic variable holds the total progress value for an ongoing operation.
     */
    extern std::atomic < uint32_t > atomicTotalProgress;

    /**
     * @brief Atomic variable to store the step information.
     *
     * This atomic variable is used to store and retrieve the current step information c-string.
     */
    extern std::atomic < const char* > atomicStepInfo;
};  // namespace utilities

#endif  // UTILITIES_HPP_
