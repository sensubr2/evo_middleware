#include <stdint.h>
#include <stddef.h>

#include "stub_defs.h"

NEW_STUB_TYPE_SPEC(STRING, 0, {"%s", NULL});
NEW_STUB_TYPE_SPEC(int, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(uint8_t, 0, {"%c", NULL});
NEW_STUB_TYPE_SPEC(uint16_t, 0, {"%hd", NULL});
NEW_STUB_TYPE_SPEC(uint32_t, 0, {"%d", NULL});
NEW_STUB_TYPE_SPEC(bool, 0, {"%d", NULL});


