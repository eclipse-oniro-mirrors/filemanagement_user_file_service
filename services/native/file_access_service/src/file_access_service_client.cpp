/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#include "file_access_service_client.h"

#include "bundle_constants.h"
#include "user_access_tracer.h"
#include "file_access_framework_errno.h"
#include "file_access_service_ipc_interface_code.h"
#include "hilog_wrapper.h"
#include "hitrace_meter.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"

namespace OHOS {
namespace FileAccessFwk {
constexpr int LOAD_SA_TIMEOUT_MS = 5000;
const std::string UID_TAG = "uid:";

FileAccessServiceClient::ProxyState* FileAccessServiceClient::GetProxyState()
{
    static ProxyState* state = new (std::nothrow) ProxyState();
    return state;
}

sptr<IFileAccessServiceBase> FileAccessServiceClient::GetInstance()
{
    HILOG_INFO("Getinstance");
    ProxyState* state = GetProxyState();
    if (state == nullptr) {
        HILOG_ERROR("proxy state is nullptr");
        return nullptr;
    }
    std::unique_lock<std::mutex> lock(state->mutex);
    if (state->proxy != nullptr) {
        return state->proxy;
    }

    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgr == nullptr) {
        HILOG_ERROR("Samgr is nullptr");
        return nullptr;
    }
    sptr<ServiceProxyLoadCallback> loadCallback(new ServiceProxyLoadCallback());
    if (loadCallback == nullptr) {
        HILOG_ERROR("loadCallback is nullptr");
        return nullptr;
    }
    int32_t ret = samgr->LoadSystemAbility(FILE_ACCESS_SERVICE_ID, loadCallback);
    if (ret != ERR_OK) {
        HILOG_ERROR("Failed to Load systemAbility, systemAbilityId:%{public}d, ret code:%{public}d",
            FILE_ACCESS_SERVICE_ID, ret);
        return nullptr;
    }

    auto waitStatus = loadCallback->proxyConVar_.wait_for(
        lock, std::chrono::milliseconds(LOAD_SA_TIMEOUT_MS),
        [loadCallback]() { return loadCallback->isLoadSuccess_.load(); });
    if (!waitStatus) {
        HILOG_ERROR("Load FileAccessService SA timeout");
        return nullptr;
    }
    return state->proxy;
}

void FileAccessServiceClient::ServiceProxyLoadCallback::OnLoadSystemAbilitySuccess(
    int32_t systemAbilityId,
    const sptr<IRemoteObject> &remoteObject)
{
    HILOG_INFO("Load FileAccessService SA success,systemAbilityId:%{public}d, remoteObj result:%{private}s",
        systemAbilityId, (remoteObject == nullptr ? "false" : "true"));
    if (systemAbilityId != FILE_ACCESS_SERVICE_ID || remoteObject == nullptr) {
        isLoadSuccess_.store(false);
        proxyConVar_.notify_one();
        return;
    }
    sptr<IFileAccessServiceBase> proxy = iface_cast<IFileAccessServiceBase>(remoteObject);
    if (!proxy) {
        HILOG_ERROR("Failed to get remote object");
        isLoadSuccess_.store(false);
        proxyConVar_.notify_one();
        return;
    }
    auto remoteObj = proxy->AsObject();
    if (!remoteObj) {
        HILOG_ERROR("Failed to get remote object");
        isLoadSuccess_.store(false);
        proxyConVar_.notify_one();
        return;
    }

    ProxyState* state = GetProxyState();
    if (state == nullptr) {
        HILOG_ERROR("proxy state is nullptr");
        isLoadSuccess_.store(false);
        proxyConVar_.notify_one();
        return;
    }
    std::unique_lock<std::mutex> lock(state->mutex);
    int32_t generation = state->generation + 1;
    auto callback = [generation](const wptr<IRemoteObject> &obj) {
        FileAccessServiceClient::InvaildInstance(generation);
        HILOG_ERROR("service died");
    };
    sptr<ProxyDeathRecipient> deathRecipient = sptr(new (std::nothrow) ProxyDeathRecipient(callback));
    if (deathRecipient == nullptr || !remoteObj->AddDeathRecipient(deathRecipient)) {
        HILOG_ERROR("failed to create or add death recipient");
        isLoadSuccess_.store(false);
        proxyConVar_.notify_one();
        return;
    }
    state->generation = generation;
    state->proxy = proxy;
    isLoadSuccess_.store(true);
    proxyConVar_.notify_one();
}

void FileAccessServiceClient::ServiceProxyLoadCallback::OnLoadSystemAbilityFail(int32_t systemAbilityId)
{
    HILOG_INFO("Load FileAccessService SA failed,systemAbilityId:%{public}d", systemAbilityId);
    isLoadSuccess_.store(false);
    proxyConVar_.notify_one();
}

void FileAccessServiceClient::InvaildInstance(int32_t generation)
{
    HILOG_INFO("invalid instance, generation:%{public}d", generation);
    ProxyState* state = GetProxyState();
    if (state == nullptr) {
        HILOG_ERROR("proxy state is nullptr");
        return;
    }
    std::unique_lock<std::mutex> lock(state->mutex);
    if (generation != state->generation) {
        HILOG_INFO("stale death notification ignored, notify generation:%{public}d, current generation:%{public}d",
            generation, state->generation);
        return;
    }
    state->proxy = nullptr;
}
} // namespace FileAccessFwk
} // namespace OHOS
