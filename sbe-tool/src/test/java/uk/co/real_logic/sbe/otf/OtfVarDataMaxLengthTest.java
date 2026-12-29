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
package uk.co.real_logic.sbe.otf;

import org.agrona.DirectBuffer;
import org.agrona.concurrent.UnsafeBuffer;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import uk.co.real_logic.sbe.Tests;
import uk.co.real_logic.sbe.ir.Ir;
import uk.co.real_logic.sbe.ir.Token;
import uk.co.real_logic.sbe.xml.IrGenerator;
import uk.co.real_logic.sbe.xml.ParserOptions;

import java.io.InputStream;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static uk.co.real_logic.sbe.xml.XmlSchemaParser.parse;

class OtfVarDataMaxLengthTest
{
    private static final int BLOCK_LENGTH = 4;

    @ParameterizedTest
    @CsvSource({ "1,254", "2,10" })
    void shouldRejectVarDataLengthAboveMaxValue(final int templateId, final int maxLength) throws Exception
    {
        final Ir ir;
        try (InputStream in = Tests.getLocalResource("var-data-max-length-schema.xml"))
        {
            ir = new IrGenerator().generate(parse(in, ParserOptions.builder().stopOnError(true).build()));
        }

        final List<Token> tokens = ir.getMessage(templateId);
        final UnsafeBuffer buffer = new UnsafeBuffer(new byte[512]);
        final int[] decodedLength = { -1 };
        final TokenListener listener = new AbstractTokenListener()
        {
            public void onVarData(
                final Token fieldToken,
                final DirectBuffer buffer,
                final int bufferIndex,
                final int length,
                final Token typeToken)
            {
                decodedLength[0] = length;
            }
        };

        buffer.putByte(BLOCK_LENGTH, (byte)maxLength);
        OtfMessageDecoder.decode(buffer, 0, 0, BLOCK_LENGTH, tokens, listener);
        assertEquals(maxLength, decodedLength[0]);

        buffer.putByte(BLOCK_LENGTH, (byte)(maxLength + 1));
        assertThrows(
            IndexOutOfBoundsException.class,
            () -> OtfMessageDecoder.decode(buffer, 0, 0, BLOCK_LENGTH, tokens, listener));
        assertEquals(maxLength, decodedLength[0]);
    }
}
