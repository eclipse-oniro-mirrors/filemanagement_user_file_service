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
#ifndef TEST_UNITTEST_MOCK_TOKENID_KIT_MOCK_H
#define TEST_UNITTEST_MOCK_TOKENID_KIT_MOCK_H

#include <cstdint>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "tokenid_kit.h"

namespace OHOS {
namespace FileAccessFwk {
class TokenIdKitMockBase {
public:
    virtual ~TokenIdKitMockBase() = default;
    virtual bool IsSystemAppByFullTokenID(uint64_t fullTokenId) = 0;
    static inline std::shared_ptr<TokenIdKitMockBase> tokenIdKitMock = nullptr;
};
class TokenIdKitMock : public TokenIdKitMockBase {
public:
    MOCK_METHOD1(IsSystemAppByFullTokenID, bool(uint64_t fullTokenId));
};
} // namespace FileAccessFwk
} // namespace OHOS
#endif // TEST_UNITTEST_MOCK_TOKENID_KIT_MOCK_H
