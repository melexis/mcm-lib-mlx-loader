/**
 * @file
 * @brief Module for managing progress tracking.
 * @internal
 *
 * @copyright (C) 2021-2024 Melexis N.V.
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
 */

#pragma once
#include <cstdint>
#include <atomic>
#include <string>

/**
 * @brief Interface for managing progress tracking.
 *
 * This interface defines the methods required to track and manage the progress
 * of an ongoing operation, including setting and retrieving the total progress,
 * current progress, and step information.
 */
class IMlxProgress {
 public:
    /**
     * @brief Default constructor.
     */
    IMlxProgress() = default;

    /**
     * @brief Virtual destructor.
     */
    virtual ~IMlxProgress() = default;

    /**
     * @brief Set the total amount of progress.
     *
     * @param total The total progress value.
     */
    virtual void setTotalProgress(uint32_t total) = 0;

    /**
     * @brief Set the current progress value.
     *
     * @param current The current progress value.
     */
    virtual void setCurrentProgress(uint32_t current) = 0;

    /**
     * @brief Set information about the current step.
     *
     * @param info A c-string describing the current step.
     */
    virtual void setStepInfo(const char* info) = 0;

    /**
     * @brief Get the total amount of progress.
     *
     * @return The total progress value.
     */
    virtual uint32_t getTotalProgress(void) = 0;

    /**
     * @brief Get the current progress value.
     *
     * @return The current progress value.
     */
    virtual uint32_t getCurrentProgress(void) = 0;

    /**
     * @brief Get information about the current step.
     *
     * @return A c-string describing the current step.
     */
    virtual const char* getStepInfo(void) = 0;
};

/**
 * @brief Concrete implementation of the IMlxProgress interface using atomic variables.
 *
 * This class provides a thread-safe implementation of the progress tracking interface
 * by using atomic variables to store the total progress, current progress, and step information.
 */
class MlxProgress: public IMlxProgress {
 public:
    /**
     * @brief Default constructor.
     */
    MlxProgress() = default;

    /**
     * @brief Virtual destructor.
     */
    virtual ~MlxProgress() override = default;

    /**
     * @brief Set the total amount of progress.
     *
     * This method sets the total progress value in a thread-safe manner.
     *
     * @param total The total progress value.
     */
    void setTotalProgress(uint32_t total) override {
        atomicTotalProgress.store(total);
    }

    /**
     * @brief Set the current progress value.
     *
     * This method sets the current progress value in a thread-safe manner.
     *
     * @param current The current progress value.
     */
    void setCurrentProgress(uint32_t current) override {
        atomicCurrentProgress.store(current);
    }

    /**
     * @brief Set information about the current step.
     *
     * This method sets the current step information in a thread-safe manner.
     *
     * @param info A c-string describing the current step.
     */
    void setStepInfo(const char* info) override {
        atomicStepInfo.store(info);
    }

    /**
     * @brief Get the total amount of progress.
     *
     * This method retrieves the total progress value in a thread-safe manner.
     *
     * @return The total progress value.
     */
    uint32_t getTotalProgress(void) override {
        return atomicTotalProgress.load();
    }

    /**
     * @brief Get the current progress value.
     *
     * This method retrieves the current progress value in a thread-safe manner.
     *
     * @return The current progress value.
     */
    uint32_t getCurrentProgress(void) override {
        return atomicCurrentProgress.load();
    }

    /**
     * @brief Get information about the current step.
     *
     * This method retrieves the current step information in a thread-safe manner.
     *
     * @return A c-string describing the current step.
     */
    const char* getStepInfo(void) override {
        return atomicStepInfo.load();
    }

 private:
    /**
     * @brief Atomic variable to store the current progress value.
     *
     * This atomic variable tracks the current progress of an ongoing operation.
     */
    std::atomic < uint32_t > atomicCurrentProgress {0};

    /**
     * @brief Atomic variable to store the total progress value.
     *
     * This atomic variable holds the total progress value for an ongoing operation.
     */
    std::atomic < uint32_t > atomicTotalProgress {0};

    /**
     * @brief Atomic variable to store the step information.
     *
     * This atomic variable is used to store and retrieve the current step information
     * as a const char*.
     */
    std::atomic < const char* > atomicStepInfo {""};
};