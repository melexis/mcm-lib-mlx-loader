/**
 * @file
 * @brief Melexis loader transport layer class
 * @internal
 *
 * @copyright (C) 2023-2026 Melexis N.V.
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
 * @details declarations of the Melexis loader transport layer class.
 */

#ifndef MLX_LOADER_TRANSPORT_LAYER_HPP_
#define MLX_LOADER_TRANSPORT_LAYER_HPP_

#include <cstdint>
#include <memory>
#include <utility>
#include "fast_protocol.hpp"
#include "lin_protocol.hpp"
#include "constants.hpp"

class CMlxLoaderTransportLayer {
 public:
    /** constructor */
    CMlxLoaderTransportLayer(std::shared_ptr < CLinProtocol > lin_obj, std::shared_ptr < CFastProtocol > fast_obj);
    explicit CMlxLoaderTransportLayer(std::shared_ptr < CLinProtocol > (lin_obj)) :
        CMlxLoaderTransportLayer(std::move(lin_obj), nullptr) { }

    /** destructor */
    ~CMlxLoaderTransportLayer() = default;

    /** set lin baudrate
     *
     * @param[in]  value  new baudrate to configure.
     * @retval   0  operation was successful.
     * @retval  -1  otherwise.
     */
    int set_lin_baudrate(uint16_t value);

    /** set fast baudrate
     *
     * @param[in]  value  new baudrate to configure.
     * @retval   0  operation was successful.
     * @retval  -1  otherwise.
     */
    int set_fast_baudrate(uint32_t value);

    /** get the currently set lin baudrate
     *
     * @retval  currently set lin baudrate
     */
    uint16_t get_lin_baudrate() const;

    /** get the currently set fast baudrate
     *
     * @retval  currently set fast baudrate
     */
    uint32_t get_fast_baudrate() const;

    /** switch the currently used physical layer
     *
     * @param[in]  new_pl  new physical layer to enable.
     * @retval   0  operation was successful.
     * @retval  -1  otherwise.
     */
    int switch_physical_layer(mlx::loader_pl_t new_pl);

    /** send a master diagnostic request frame to a slave
     *
     * The call packs the information specified by data into one or multiple diagnostic
     * frames. The frames are transmitted to the slave node with the address NAD.
     *
     * The value of the service identifier (SID) shall be the first byte in the data area.
     * Length of data must be in the range of 1 to 4095 bytes. The length shall also include
     * the SID value, i.e. message length plus one.
     *
     * @param[in]  nad              lin slave node address to send the message to.
     * @param[in]  data             data to be transferred (1..4095 bytes).
     * @param[in]  data_length      length of the data buffer.
     * @param[in]  expect_response  whether or not a response is expected from the slave.
     * @retval   0  operation was successful.
     * @retval  <0  otherwise.
     */
    int ld_send_message(uint8_t nad, const uint8_t * data, size_t data_length, bool expect_response);

    /** receive a diagnostic slave response frame from the slave
     *
     * Receive a slave response frame from a slave node.
     * RSID will be the first byte in the data area.
     * Length will be in the range of 1 to 4095 bytes. RSID is included in the length.
     *
     * @param[in]   nad        lin slave node address to send the message to.
     * @param[out]  resp_data  the received data bytes.
     * @retval  >=0  operation was successful, value is resp_data length.
     * @retval  <0   otherwise.
     */
    int ld_receive_message(uint8_t nad, uint8_t ** resp_data);

    mlx::loader_pl_t get_current_physical_layer() const;

    /** getter for the FAST physical layer object
     *
     * @returns currently used FAST physical layer object.
     */
    CFastProtocol * fast_phy(void) const {
        if (this->fast_prot_obj) {
            return this->fast_prot_obj.get();
        }
        return nullptr;
    }

    /** getter for the LIN physical layer object
     *
     * @returns currently used LIN physical layer object.
     */
    CLinProtocol * lin_phy(void) const {
        if (this->lin_prot_obj) {
            return this->lin_prot_obj.get();
        }
        return nullptr;
    }

 private:
    std::shared_ptr < CFastProtocol > fast_prot_obj {};
    std::shared_ptr < CLinProtocol > lin_prot_obj {};

    uint16_t lin_baud {};
    uint16_t lin_delay_seg {};

    mlx::loader_pl_t current_pl {};
};

#endif  // MLX_LOADER_TRANSPORT_LAYER_HPP_
