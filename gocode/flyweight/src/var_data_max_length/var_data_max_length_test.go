package var_data_max_length

import (
	"strings"
	"testing"
)

const lengthTooLong = "length too long for length type [E109]"

// decoder has the var data accessors that both generated messages share.
type decoder interface {
	SkipPayload() uint64
	Payload() string
	GetPayload(dst []byte) int
	PayloadBytes() []byte
	GetPayloadAsString() string
}

func message(length int) []byte {
	return append([]byte{1, 0, 0, 0, byte(length)}, strings.Repeat("x", 300)...)
}

func panicValue(f func()) (value interface{}) {
	defer func() { value = recover() }()
	f()
	return nil
}

func checkDecoder(t *testing.T, maxLength int, wrap func(buffer []byte) decoder) {
	accessors := map[string]func(d decoder) int{
		"SkipPayload":        func(d decoder) int { return int(d.SkipPayload()) },
		"Payload":            func(d decoder) int { return len(d.Payload()) },
		"GetPayload":         func(d decoder) int { return d.GetPayload(make([]byte, 300)) },
		"PayloadBytes":       func(d decoder) int { return len(d.PayloadBytes()) },
		"GetPayloadAsString": func(d decoder) int { return len(d.GetPayloadAsString()) },
	}
	for name, accessor := range accessors {
		if n := accessor(wrap(message(maxLength))); n != maxLength {
			t.Errorf("%s returned length %d, want %d", name, n, maxLength)
		}
		if v := panicValue(func() { accessor(wrap(message(maxLength + 1))) }); v != lengthTooLong {
			t.Errorf("%s with length %d: panic value %v", name, maxLength+1, v)
		}
	}
}

func TestDecodeRejectsLengthAboveDefaultMaxValue(t *testing.T) {
	checkDecoder(t, 254, func(buffer []byte) decoder {
		return new(DefaultMax).WrapForDecode(buffer, 0, 4, 0, uint64(len(buffer)))
	})
}

func TestDecodeRejectsLengthAboveSchemaMaxValue(t *testing.T) {
	checkDecoder(t, 10, func(buffer []byte) decoder {
		return new(SchemaMax).WrapForDecode(buffer, 0, 4, 0, uint64(len(buffer)))
	})
}

func TestPutPayloadLenRejectsLengthAboveMaxValue(t *testing.T) {
	buffer := make([]byte, 512)
	src := strings.Repeat("x", 300)

	defaultMax := new(DefaultMax).WrapForEncode(buffer, 0, uint64(len(buffer)))
	if v := panicValue(func() { defaultMax.PutPayloadLen(src, 255) }); v != lengthTooLong {
		t.Errorf("length 255: panic value %v", v)
	}
	if v := panicValue(func() { defaultMax.PutPayloadLen(src, 254) }); v != nil {
		t.Errorf("length 254: panic value %v", v)
	}

	schemaMax := new(SchemaMax).WrapForEncode(buffer, 0, uint64(len(buffer)))
	if v := panicValue(func() { schemaMax.PutPayloadLen(src, 11) }); v != lengthTooLong {
		t.Errorf("length 11: panic value %v", v)
	}
	if v := panicValue(func() { schemaMax.PutPayloadLen(src, 10) }); v != nil {
		t.Errorf("length 10: panic value %v", v)
	}
}
