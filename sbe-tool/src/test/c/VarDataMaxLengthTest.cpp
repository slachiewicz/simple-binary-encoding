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
#include <cerrno>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "var_data_max_length/defaultMax.h"
#include "var_data_max_length/schemaMax.h"
#include "WireBuffer.h"

// The data always fits in the buffer, so only the maxValue of the length type can reject it.
static WireBuffer message(const std::uint8_t length)
{
    WireBuffer buffer;
    buffer.u32(1).u8(length).bytes(std::string(length, 'x'));
    return buffer;
}

TEST(CVarDataMaxLengthTest, shouldUseMaxValueOfPrimitiveType)
{
    WireBuffer tooLong = message(255);
    WireBuffer longest = message(254);
    char dst[256] = {};
    var_data_max_length_defaultMax codec;
    auto decode = [&](WireBuffer &buffer)
    {
        EXPECT_NE(var_data_max_length_defaultMax_wrap_for_decode(&codec, buffer.data(), 0, 4, 0, buffer.size()), nullptr);
        errno = 0;
        return &codec;
    };

    EXPECT_EQ(var_data_max_length_defaultMax_payload(decode(tooLong)), nullptr);
    EXPECT_EQ(errno, E109);
    EXPECT_EQ(var_data_max_length_defaultMax_get_payload(decode(tooLong), dst, sizeof(dst)), 0u);
    EXPECT_EQ(errno, E109);
    EXPECT_EQ(var_data_max_length_defaultMax_get_payload_as_string_view(decode(tooLong)).data, nullptr);
    EXPECT_EQ(errno, E109);

    EXPECT_NE(var_data_max_length_defaultMax_payload(decode(longest)), nullptr);
    EXPECT_EQ(var_data_max_length_defaultMax_get_payload(decode(longest), dst, sizeof(dst)), 254u);
    EXPECT_EQ(var_data_max_length_defaultMax_get_payload_as_string_view(decode(longest)).length, 254u);

    std::vector<char> buffer(512);
    ASSERT_NE(var_data_max_length_defaultMax_wrap_for_encode(&codec, buffer.data(), 0, buffer.size()), nullptr);
    errno = 0;
    EXPECT_EQ(var_data_max_length_defaultMax_put_payload(&codec, dst, 255), nullptr);
    EXPECT_EQ(errno, E109);
    ASSERT_NE(var_data_max_length_defaultMax_put_payload(&codec, dst, 254), nullptr);
    EXPECT_EQ(var_data_max_length_defaultMax_encoded_length(&codec), 259u);
}

TEST(CVarDataMaxLengthTest, shouldUseMaxValueOfSchema)
{
    WireBuffer tooLong = message(11);
    WireBuffer longest = message(10);
    char dst[256] = {};
    var_data_max_length_schemaMax codec;
    auto decode = [&](WireBuffer &buffer)
    {
        EXPECT_NE(var_data_max_length_schemaMax_wrap_for_decode(&codec, buffer.data(), 0, 4, 0, buffer.size()), nullptr);
        errno = 0;
        return &codec;
    };

    EXPECT_EQ(var_data_max_length_schemaMax_payload(decode(tooLong)), nullptr);
    EXPECT_EQ(errno, E109);
    EXPECT_EQ(var_data_max_length_schemaMax_get_payload(decode(tooLong), dst, sizeof(dst)), 0u);
    EXPECT_EQ(errno, E109);
    EXPECT_EQ(var_data_max_length_schemaMax_get_payload_as_string_view(decode(tooLong)).data, nullptr);
    EXPECT_EQ(errno, E109);

    EXPECT_NE(var_data_max_length_schemaMax_payload(decode(longest)), nullptr);
    EXPECT_EQ(var_data_max_length_schemaMax_get_payload(decode(longest), dst, sizeof(dst)), 10u);
    EXPECT_EQ(var_data_max_length_schemaMax_get_payload_as_string_view(decode(longest)).length, 10u);

    std::vector<char> buffer(512);
    ASSERT_NE(var_data_max_length_schemaMax_wrap_for_encode(&codec, buffer.data(), 0, buffer.size()), nullptr);
    errno = 0;
    EXPECT_EQ(var_data_max_length_schemaMax_put_payload(&codec, dst, 11), nullptr);
    EXPECT_EQ(errno, E109);
    ASSERT_NE(var_data_max_length_schemaMax_put_payload(&codec, dst, 10), nullptr);
    EXPECT_EQ(var_data_max_length_schemaMax_encoded_length(&codec), 15u);
}
