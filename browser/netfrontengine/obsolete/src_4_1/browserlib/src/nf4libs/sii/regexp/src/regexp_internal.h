/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/regexp.h>

#ifndef SII_REGEXP_INTERNAL_H
#define SII_REGEXP_INTERNAL_H

SII_BEGIN_C_LINKAGE

/* The following defines handle UTF-16 character for sii_wchar pointer.
These are used for a pattern and subject string. */

#ifdef SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR
/* Advance a pointer */
#define FRegExp_WCHAR_FORWARD(p) \
{\
    (p) += (*(p) < 0xd800 || *(p) > 0xdbff) ? 1 : 2;\
}
/* Advance a pointer, and get a character. */
#define FRegExp_WCHAR_FORWARD_GET(c, p) \
{\
    (c) = *(p);\
    (p) += ((c) < 0xd800 || (c) > 0xdbff) ? 1 : 2;\
    (c) = *(p);\
    if (0xd800 <= (c) && (c) <= 0xdbff) {\
        (c) = (((c) - 0xd7c0) << 10) + (*((p) + 1) & 0x03ff);\
    }\
}
/* Back a pointer. */
#define FRegExp_WCHAR_BACKWARD(p) \
{\
    (p)--;\
    if (0xdc00 <= *(p) && *(p) <= 0xdfff) {\
        (p)--;\
    }\
}
/* Back a pointer, and get a character. */
#define FRegExp_WCHAR_BACKWARD_GET(c, p) \
{\
    (c) = *(--(p));\
    if (0xdc00 <= (c) && (c) <= 0xdfff) {\
        (c) = ((*(--(p)) - 0xd7c0) << 10) + ((c) & 0x03ff);\
    }\
}
/* Back a pointer, get a character, and advance a pointer. */
#define FRegExp_WCHAR_BACKWARD_GET_FORWARD(c, p) \
{\
    (c) = *((p) - 1);\
    if (0xdc00 <= (c) && (c) <= 0xdfff) {\
        (c) = ((*((p) - 2) - 0xd7c0) << 10) + ((c) & 0x03ff);\
    }\
}
/* Get a character. */
#define FRegExp_WCHAR_GET(c, p) \
{\
    (c) = *(p);\
    if (0xd800 <= (c) && (c) <= 0xdbff) {\
        (c) = (((c) - 0xd7c0) << 10) + (*((p) + 1) & 0x03ff);\
    }\
}
/* Get a character, and advancing a pointer. */
#define FRegExp_WCHAR_GET_FORWARD(c, p) \
{\
    (c) = *((p)++);\
    if (0xd800 <= (c) && (c) <= 0xdbff) {\
        (c) = (((c) - 0xd7c0) << 10) + (*((p)++) & 0x03ff);\
    }\
}
#else
/* Advance a pointer */
#define FRegExp_WCHAR_FORWARD(p) {(p)++;}
/* Advance a pointer, and get a character. */
#define FRegExp_WCHAR_FORWARD_GET(c, p) {(c) = *(++(p));}
/* Back a pointer. */
#define FRegExp_WCHAR_BACKWARD(p) {(p)--;}
/* Back a pointer, and get a character. */
#define FRegExp_WCHAR_BACKWARD_GET(c, p) {(c) = *(--(p));}
/* Back a pointer, get a character, and advance a pointer. */
#define FRegExp_WCHAR_BACKWARD_GET_FORWARD(c, p) {(c) = *((p) - 1);}
/* Get a character. */
#define FRegExp_WCHAR_GET(c, p) {(c) = *(p);}
/* Get a character, and advancing a pointer. */
#define FRegExp_WCHAR_GET_FORWARD(c, p) {(c) = *((p)++);}
#endif


/* Internal shared data tables. These are tables that are used by more than one
of the exported public functions. They have to be "external" in the C sense,
but are not part of the public API. */

extern SII_ROM sii_byte cFRegExp_ASCIITableUpper[128];
extern SII_ROM sii_byte cFRegExp_ASCIITableFlip[128];
extern SII_ROM sii_byte cFRegExp_ASCIITableDigitBits[16];
extern SII_ROM sii_byte cFRegExp_ASCIITableXDigitBits[16];
extern SII_ROM sii_byte cFRegExp_ASCIITableWordBits[16];
extern SII_ROM sii_byte cFRegExp_ASCIITableWhitespaceBits[16];
extern SII_ROM sii_byte cFRegExp_ASCIITableMetaBits[16];


/* Internal shared functions. These are functions that are used by more than
one of the exported public functions. They have to be "external" in the C
sense, but are not part of the public API. */

sii_int regexp_non_ascii_upper(sii_int in_c);
sii_bool regexp_is_non_ascii_whitespace(sii_int in_c);
sii_int regexp_is_newline(sii_wchar *in_ptr, sii_wchar *in_endptr);
sii_int regexp_was_newline(sii_wchar *in_ptr, sii_wchar *in_startptr);


/* Convenience macros */

#define FRegExp_SET_BITMAP(b, c)    (b)[(c) >> 3] |= (1 << ((c) & 7))
#define FRegExp_HIT_BITMAP(b, c)    (sii_bool)((b)[(c) >> 3] & (1 << ((c) & 7)))

#define FRegExp_IS_DIGIT(c)         (sii_bool)((c) < 128 && FRegExp_HIT_BITMAP(cFRegExp_ASCIITableDigitBits, (c)))
#define FRegExp_IS_XDIGIT(c)        (sii_bool)((c) < 128 && FRegExp_HIT_BITMAP(cFRegExp_ASCIITableXDigitBits, (c)))
#define FRegExp_IS_WORD(c)          (sii_bool)((c) < 128 && FRegExp_HIT_BITMAP(cFRegExp_ASCIITableWordBits, (c)))
#define FRegExp_IS_META(c)          (sii_bool)((c) < 128 && FRegExp_HIT_BITMAP(cFRegExp_ASCIITableMetaBits, (c)))
#define FRegExp_IS_WHITESPACE(c)    (sii_bool)((c) < 128 ? FRegExp_HIT_BITMAP(cFRegExp_ASCIITableWhitespaceBits, (c)) : regexp_is_non_ascii_whitespace(c))


SII_END_C_LINKAGE

#endif
