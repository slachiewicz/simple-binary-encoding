package otf

import (
	"github.com/real-logic/simple-binary-encoding/otf"
	"github.com/stretchr/testify/assert"
	"strings"
	"testing"
)

//go:generate java --add-opens java.base/jdk.internal.misc=ALL-UNNAMED -Dsbe.output.dir=. -Dsbe.generate.stubs=false -Dsbe.generate.ir=true -jar ../../../${SBE_JAR} ../../../../sbe-tool/src/test/resources/var-data-max-length-schema.xml

const VarDataMaxLengthSchemaFilename = "var-data-max-length-schema.sbeir"

func TestRejectsVarDataLengthAboveMaxValue(t *testing.T) {
	assert := assert.New(t)

	ir := otf.NewIrDecoder()
	assert.GreaterOrEqual(ir.DecodeFile(VarDataMaxLengthSchemaFilename), 0)

	for templateId, maxLength := range map[int32]int{1: 254, 2: 10} {
		tokens := ir.MessageByID(templateId)
		assert.NotEmpty(tokens)

		buffer := append([]byte{1, 0, 0, 0, byte(maxLength)}, strings.Repeat("x", 300)...)
		assert.Equal(5+maxLength, otf.Decode(buffer, 0, 4, tokens, &TestListener{}))

		buffer[4]++
		assert.PanicsWithValue("length too long for length type", func() {
			otf.Decode(buffer, 0, 4, tokens, &TestListener{})
		})
	}
}
