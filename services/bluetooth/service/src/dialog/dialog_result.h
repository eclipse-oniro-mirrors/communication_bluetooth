/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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
 */

#ifndef DIALOG_RESULT_H
#define DIALOG_RESULT_H

#include <thread>
#include <mutex>
#include <condition_variable>
#include <string>

namespace OHOS {
namespace bluetooth {
class DialogResult {
public:
    DialogResult();
    ~DialogResult();

    /**
     * @brief Handle bluetooth switch dialog result.
     *
     * @param isAsync Indicate Async function flag.
     * @return Returns <b>BT_ERR_DIALOG_FOR_USER_CONFIRM</b> if sync func or the dialog result is accepted;
     *         returns <b>BT_ERR_DIALOG_FOR_USER_NOT_RESPOND</b> if the user does not respond;
               returns <b>BT_ERR_DIALOG_FOR_USER_REFUSE</b> if the user refuse the action.
     * @since 20
     */
    int32_t HandleBluetoothSwitchDialogResult(bool isAsync);

    /**
     * @brief Handle bluetooth cancel pair dialog result.
     *
     * @return Returns <b>BT_ERR_DIALOG_FOR_USER_CONFIRM</b> if the dialog result is accepted;
     *         returns <b>BT_ERR_DIALOG_FOR_USER_NOT_RESPOND</b> if the user does not respond;
               returns <b>BT_ERR_DIALOG_FOR_USER_REFUSE</b> if the user refuse the action.
     * @since 26
     */
    int32_t HandleCancelPairDialogResult(void);

    /**
     * @brief Notify bluetooth switch dialog result.
     *
     * @param dialogType The type of bluetooth dialog.
     * @param dialogResult The result of bluetooth dailog.
     * @since 20
     */
    void NotifyBluetoothSwitchDialogResult(uint32_t dialogType, bool dialogResult);

    /**
     * @brief Notify cancel paired dialog result.
     *
     * @param dialogType The type of bluetooth dialog.
     * @param dialogResult The result of bluetooth dailog.
     * @since 26
     */
    void NotifyCancelPairDialogResult(uint32_t dialogType, bool dialogResult);

    /**
     * @brief Wait for bluetooth switch dialog result.
     *
     * @since 20
     */
    void WaitAdapterManagerDialogResultComplete(void);

    /**
     * @brief Wait for cancel pair dialog result.
     *
     * @since 26
     */
    void WaitCancelPairDialogResultComplete(void);

    /**
     * @brief Begin a cancel pair dialog session.
     *
     * @param address The paired device address.
     * @return Returns true if the session starts; false if another session is in progress.
     * @since 26
     */
    bool BeginCancelPairDialog(const std::string &address);

    /**
     * @brief End the current cancel pair dialog session.
     *
     * @since 26
     */
    void EndCancelPairDialog(void);

    /**
     * @brief Abort the current cancel pair dialog session when the device is
     *        unpaired by another path.
     *
     * @param address The paired device address.
     * @param result The result to return to the waiting caller.
     * @since 26
     */
    void AbortCancelPairDialog(const std::string &address, int32_t result);

    bool GetIsDialogResultReceived(void);
    void IsDialogResultReceived(bool isDialogResult);
    bool GetDialogResult(void);
    void SetDialogResult(bool dialogResult);

private:
    std::mutex getDialogResultMutex_ {};
    std::condition_variable getDialogResultConditionVariable_ {};
    bool isDialogResult_ = false;
    bool dialogResult_ = false;

    std::mutex cancelPairDialogMutex_ {};
    std::condition_variable cancelPairDialogConditionVariable_ {};
    bool isCancelPairDialogResultReceived_ = false;
    bool cancelPairDialogResult_ = false;
    bool cancelPairDialogInProgress_ = false;
    std::string pendingCancelPairAddress_ {};
    int32_t abortResult_ = 0;
    bool abortResultValid_ = false;

    static constexpr int32_t DIALOG_RESULT_DELAY_MS = 10000;
    static constexpr int32_t CANCEL_PAIR_DIALOG_RESULT_DELAY_MS = 30000;
};
} // namespace bluetooth
} // namespace OHOS
#endif // DIALOG_RESULT_GET_H