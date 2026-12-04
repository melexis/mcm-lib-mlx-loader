/**
 * @file
 * @brief Module for managing progress tracking.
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
 */

#pragma once
#include <mutex>

/**
 * @brief Interface for managing progress tracking.
 *
 * This interface defines the methods required to track and manage the progress
 * of an ongoing operation, including setting and retrieving the total progress,
 * current progress, and step information.
 */
class IMlxProgress {
 public:
    /** Default constructor. */
    IMlxProgress() = default;

    /** Virtual destructor. */
    virtual ~IMlxProgress() = default;

    /** Reset the progress indicators. */
    virtual void reset(void) = 0;

    /** Update the progress indicators.
     *
     * @args  current  current step.
     * @args  total  total number of steps needed.
     * @args  info  string describing current step.
     * @args  range_min  step percentage minimum value.
     * @args  range_max  step percentage maximum value.
     */
    virtual void update(int current,
                        int total = -1,
                        const char * info = nullptr,
                        int8_t range_min = -1,
                        int8_t range_max = -1) = 0;

    /** Get the progress indicators.
     *
     * @args  progress  current action progress indication [%].
     * @args  info  string describing current step.
     */
    virtual void get(int8_t * progress, const char ** info) = 0;
};

/** Implementation of the IMlxProgress interface.
 *
 * This class provides a thread-safe implementation of the progress tracking interface
 * by using atomic variables to store the total progress, current progress, and step information.
 */
class MlxProgress: public IMlxProgress {
 public:
    /** Constructor. */
    MlxProgress() {
        this->reset();
    }

    /** Destructor. */
    ~MlxProgress() override = default;

    /** Reset the progress indicators. */
    void reset(void) override {
        this->update(0, 0, "", 0, 100);
    }

    /** Update the progress indicators.
     *
     * @args  current  current step.
     * @args  total  total number of steps needed.
     * @args  info  string describing current step.
     * @args  range_min  step percentage minimum value.
     * @args  range_max  step percentage maximum value.
     */
    void update(int current, int total, const char * info, int8_t range_min, int8_t range_max) override {
        progress_mtx.lock();
        this->current_progress = current;
        if (total >= 0) {
            this->total_progress = total;
        }
        if (info != nullptr) {
            this->step_info = info;
        }
        if (range_min >= 0) {
            this->range_min = range_min;
        }
        if (range_max >= 0) {
            this->range_max = range_max;
        }
        progress_mtx.unlock();
    }

    /** Get the progress indicators.
     *
     * @args  progress  current action progress indication [%].
     * @args  info  string describing current step.
     */
    void get(int8_t * progress, const char ** info) override {
        progress_mtx.lock();
        if (progress != nullptr) {
            if (this->total_progress > 0) {
                double percentage = static_cast < double > (this->current_progress) / this->total_progress;
                if ((this->range_max - this->range_min) > 0) {
                    *progress = static_cast < char > (this->range_min +
                                                      ((this->range_max - this->range_min) * percentage));
                } else {
                    *progress = static_cast < char > (percentage);
                }
            } else {
                *progress = -1;
            }
        }
        if (info != nullptr) {
            *info = this->step_info;
        }
        progress_mtx.unlock();
    }

 private:
    std::mutex progress_mtx;
    uint32_t current_progress {};
    uint32_t total_progress {};
    const char* step_info {};
    int8_t range_min {};
    int8_t range_max {};
};
