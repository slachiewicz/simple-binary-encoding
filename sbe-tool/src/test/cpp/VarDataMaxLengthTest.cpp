/*
 * Copyright 2026 Real Logic Limited.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "var_data_max_length/DefaultMax.h"
#include "var_data_max_length/SchemaMax.h"
#include "WireBuffer.h"

using namespace var::data::max::length;
using ::testing::HasSubstr;

// The data always fits in the buffer, so only the maxValue of the length type can reject it.
static WireBuffer message(const std::uint8_t length)
{
    WireBuffer buffer;
    buffer.u32(1).u8(length).bytes(std::string(length, 'x'));
    return buffer;
}

template<typename Action>
static void expectLengthTooLong(Action action)
{
    try
    {
        action();
        FAIL() << "no exception";
    }
    catch (const std::runtime_error &e)
    {
        EXPECT_THAT(e.what(), HasSubstr("E109"));
    }
}

template<typename Codec>
static void shouldRejectOnlyLengthsAbove(const std::uint8_t maxLength)
{
    WireBuffer tooLong = message(static_cast<std::uint8_t>(maxLength + 1));
    char dst[256];
    Codec codec;
    auto decode = [&](WireBuffer &buffer) -> Codec &
    {
        return codec.wrapForDecode(buffer.data(), 0, Codec::sbeBlockLength(), 0, buffer.size());
    };

    expectLengthTooLong([&] { (void)decode(tooLong).getPayload(dst, sizeof(dst)); });
    expectLengthTooLong([&] { (void)decode(tooLong).payload(); });
    expectLengthTooLong([&] { (void)decode(tooLong).skipPayload(); });
    expectLengthTooLong([&] { (void)decode(tooLong).getPayloadAsString(); });
#ifdef SBE_USE_STRING_VIEW
    expectLengthTooLong([&] { (void)decode(tooLong).getPayloadAsStringView(); });
#endif

    WireBuffer longest = message(maxLength);
    EXPECT_EQ(decode(longest).getPayload(dst, sizeof(dst)), maxLength);
    EXPECT_NE(decode(longest).payload(), nullptr);
    EXPECT_EQ(decode(longest).skipPayload(), maxLength);
    EXPECT_EQ(decode(longest).getPayloadAsString().size(), maxLength);

    std::vector<char> buffer(512);
    codec.wrapForEncode(buffer.data(), 0, buffer.size());
    expectLengthTooLong([&] { codec.putPayload(dst, static_cast<std::uint8_t>(maxLength + 1)); });
    codec.putPayload(dst, maxLength);
    EXPECT_EQ(codec.encodedLength(), 5u + maxLength);
}

TEST(VarDataMaxLengthTest, shouldUseMaxValueOfPrimitiveType)
{
    shouldRejectOnlyLengthsAbove<DefaultMax>(254);
}

TEST(VarDataMaxLengthTest, shouldUseMaxValueOfSchema)
{
    shouldRejectOnlyLengthsAbove<SchemaMax>(10);
}
