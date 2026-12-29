package var_data_max_length

import (
	"bytes"
	"strings"
	"testing"
)

func wire(length int) *bytes.Reader {
	return bytes.NewReader(append([]byte{1, 0, 0, 0, byte(length)}, strings.Repeat("x", 300)...))
}

func TestDecodeRejectsLengthAboveDefaultMaxValue(t *testing.T) {
	var msg DefaultMax
	if err := msg.Decode(NewSbeGoMarshaller(), wire(254), 0, 4, false); err != nil || len(msg.Payload) != 254 {
		t.Errorf("length 254: decoded %d bytes, error %v", len(msg.Payload), err)
	}
	if err := msg.Decode(NewSbeGoMarshaller(), wire(255), 0, 4, false); err == nil {
		t.Error("length 255 was decoded")
	}
}

func TestDecodeRejectsLengthAboveSchemaMaxValue(t *testing.T) {
	var msg SchemaMax
	if err := msg.Decode(NewSbeGoMarshaller(), wire(10), 0, 4, false); err != nil || len(msg.Payload) != 10 {
		t.Errorf("length 10: decoded %d bytes, error %v", len(msg.Payload), err)
	}
	if err := msg.Decode(NewSbeGoMarshaller(), wire(11), 0, 4, false); err == nil {
		t.Error("length 11 was decoded")
	}
}

func TestEncodeRejectsLengthAboveMaxValue(t *testing.T) {
	encode := func(length int, encodeMessage func(payload []uint8, buffer *bytes.Buffer) error) error {
		return encodeMessage(make([]uint8, length), new(bytes.Buffer))
	}
	defaultMax := func(payload []uint8, buffer *bytes.Buffer) error {
		return (&DefaultMax{Payload: payload}).Encode(NewSbeGoMarshaller(), buffer, false)
	}
	schemaMax := func(payload []uint8, buffer *bytes.Buffer) error {
		return (&SchemaMax{Payload: payload}).Encode(NewSbeGoMarshaller(), buffer, false)
	}

	if err := encode(254, defaultMax); err != nil {
		t.Errorf("length 254: %v", err)
	}
	if err := encode(255, defaultMax); err == nil {
		t.Error("length 255 was encoded")
	}
	if err := encode(10, schemaMax); err != nil {
		t.Errorf("length 10: %v", err)
	}
	if err := encode(11, schemaMax); err == nil {
		t.Error("length 11 was encoded")
	}
}
