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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>

#include "accesstoken_kit.h"
#include "accesstoken_kit_mock.h"
#include "file_access_framework_errno.h"
#include "hilog_wrapper.h"
#include "ipc_skeleton.h"
#include "sync_folder_access_n_exporter.h"
#include "tokenid_kit.h"
#include "tokenid_kit_mock.h"

namespace OHOS::FileManagement::CloudDiskService {
using namespace std;
using namespace testing;
using namespace testing::ext;
using namespace OHOS::FileAccessFwk;
using namespace OHOS::Security::AccessToken;

class SyncFolderAccessNExporterTest : public testing::Test {
public:
    static inline shared_ptr<AccesstokenMock> accesstokenMock_ = nullptr;
    static inline shared_ptr<TokenIdKitMock> tokenIdKitMock_ = nullptr;

    static void SetUpTestCase(void) {}
    static void TearDownTestCase() {}

    void SetUp()
    {
        accesstokenMock_ = make_shared<AccesstokenMock>();
        AccesstokenMock::fileAccessAccesstokenMock = accesstokenMock_;
        tokenIdKitMock_ = make_shared<TokenIdKitMock>();
        TokenIdKitMock::tokenIdKitMock = tokenIdKitMock_;
    }

    void TearDown()
    {
        accesstokenMock_ = nullptr;
        AccesstokenMock::fileAccessAccesstokenMock = nullptr;
        tokenIdKitMock_ = nullptr;
        TokenIdKitMock::tokenIdKitMock = nullptr;
    }
};

/**
 * @tc.number: user_file_service_sync_folder_access_constructor_001
 * @tc.name: Constructor_PermissionDenied_VerifyFailed
 * @tc.desc: Test Constructor for E_PERMISSION(201) when VerifyAccessToken returns denied.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SyncFolderAccessNExporterTest, Constructor_PermissionDenied_VerifyFailed_001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-begin Constructor_PermissionDenied_VerifyFailed_001";
    try {
        EXPECT_CALL(*accesstokenMock_, GetTokenTypeFlag(_)).WillOnce(Return(TOKEN_NATIVE));
        EXPECT_CALL(*accesstokenMock_, VerifyAccessToken(_, _)).WillOnce(Return(-1));

        napi_env env = nullptr;
        napi_callback_info cbinfo = nullptr;
        auto result = SyncFolderAccessNExporter::Constructor(env, cbinfo);
        EXPECT_EQ(result, nullptr);
    } catch (...) {
        GTEST_LOG_(ERROR) << "SyncFolderAccessNExporterTest occurs an exception.";
    }
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-end Constructor_PermissionDenied_VerifyFailed_001";
}

/**
 * @tc.number: user_file_service_sync_folder_access_constructor_002
 * @tc.name: Constructor_PermissionDenied_UnsupportedType
 * @tc.desc: Test Constructor for E_PERMISSION(201) when caller token type is unsupported.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SyncFolderAccessNExporterTest, Constructor_PermissionDenied_UnsupportedType_002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-begin Constructor_PermissionDenied_UnsupportedType_002";
    try {
        EXPECT_CALL(*accesstokenMock_, GetTokenTypeFlag(_)).WillOnce(Return(TOKEN_TYPE_BUTT));

        napi_env env = nullptr;
        napi_callback_info cbinfo = nullptr;
        auto result = SyncFolderAccessNExporter::Constructor(env, cbinfo);
        EXPECT_EQ(result, nullptr);
    } catch (...) {
        GTEST_LOG_(ERROR) << "SyncFolderAccessNExporterTest occurs an exception.";
    }
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-end Constructor_PermissionDenied_UnsupportedType_002";
}

/**
 * @tc.number: user_file_service_sync_folder_access_constructor_003
 * @tc.name: Constructor_NotSystemApp
 * @tc.desc: Test Constructor for E_PERMISSION_SYS(202) when caller is TOKEN_HAP but not system app.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 1
 */
HWTEST_F(SyncFolderAccessNExporterTest, Constructor_NotSystemApp_003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-begin Constructor_NotSystemApp_003";
    try {
        EXPECT_CALL(*accesstokenMock_, GetTokenTypeFlag(_)).WillOnce(Return(TOKEN_HAP));
        EXPECT_CALL(*accesstokenMock_, VerifyAccessToken(_, _)).WillOnce(Return(0));
        EXPECT_CALL(*tokenIdKitMock_, IsSystemAppByFullTokenID(_)).WillOnce(Return(false));

        napi_env env = nullptr;
        napi_callback_info cbinfo = nullptr;
        auto result = SyncFolderAccessNExporter::Constructor(env, cbinfo);
        EXPECT_EQ(result, nullptr);
    } catch (...) {
        GTEST_LOG_(ERROR) << "SyncFolderAccessNExporterTest occurs an exception.";
    }
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-end Constructor_NotSystemApp_003";
}

/**
 * @tc.number: user_file_service_sync_folder_access_constructor_004
 * @tc.name: Constructor_PermissionGranted_Native
 * @tc.desc: Test Constructor permission check passes for TOKEN_NATIVE with granted permission.
 *           IsSystemAppByFullTokenID should NOT be called for TOKEN_NATIVE.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 2
 */
HWTEST_F(SyncFolderAccessNExporterTest, Constructor_PermissionGranted_Native_004, TestSize.Level2)
{
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-begin Constructor_PermissionGranted_Native_004";
    try {
        EXPECT_CALL(*accesstokenMock_, GetTokenTypeFlag(_)).WillOnce(Return(TOKEN_NATIVE));
        EXPECT_CALL(*accesstokenMock_,
            VerifyAccessToken(_, StrEq("ohos.permission.ACCESS_CLOUD_DISK_INFO"))).WillOnce(Return(0));

        napi_env env = nullptr;
        napi_callback_info cbinfo = nullptr;
        auto result = SyncFolderAccessNExporter::Constructor(env, cbinfo);
        EXPECT_EQ(result, nullptr);
    } catch (...) {
        GTEST_LOG_(ERROR) << "SyncFolderAccessNExporterTest occurs an exception.";
    }
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-end Constructor_PermissionGranted_Native_004";
}

/**
 * @tc.number: user_file_service_sync_folder_access_constructor_005
 * @tc.name: Constructor_PermissionGranted_SystemApp
 * @tc.desc: Test Constructor permission check passes for TOKEN_HAP system app with granted permission.
 * @tc.size: MEDIUM
 * @tc.type: FUNC
 * @tc.level Level 2
 */
HWTEST_F(SyncFolderAccessNExporterTest, Constructor_PermissionGranted_SystemApp_005, TestSize.Level2)
{
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-begin Constructor_PermissionGranted_SystemApp_005";
    try {
        EXPECT_CALL(*accesstokenMock_, GetTokenTypeFlag(_)).WillOnce(Return(TOKEN_HAP));
        EXPECT_CALL(*accesstokenMock_, VerifyAccessToken(_, _)).WillOnce(Return(0));
        EXPECT_CALL(*tokenIdKitMock_, IsSystemAppByFullTokenID(_)).WillOnce(Return(true));

        napi_env env = nullptr;
        napi_callback_info cbinfo = nullptr;
        auto result = SyncFolderAccessNExporter::Constructor(env, cbinfo);
        EXPECT_EQ(result, nullptr);
    } catch (...) {
        GTEST_LOG_(ERROR) << "SyncFolderAccessNExporterTest occurs an exception.";
    }
    GTEST_LOG_(INFO) << "SyncFolderAccessNExporterTest-end Constructor_PermissionGranted_SystemApp_005";
}
} // namespace OHOS::FileManagement::CloudDiskService
