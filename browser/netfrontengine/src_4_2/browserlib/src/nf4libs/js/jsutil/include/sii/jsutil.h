/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JSUTIL_H
#define SII_JSUTIL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_JS_BASE_H
#include <sii/js_base.h>
#endif
#ifndef SII_JS_MATH_H
#include <sii/jsmath.h>
#endif

SII_BEGIN_C_LINKAGE

/* ECMA262 3rd Character Type */

#define jsutil_CTYPE_WHITE_SPACE                    0x01
#define jsutil_CTYPE_LINE_TERMINATOR                0x02
#define jsutil_CTYPE_STR_WHITE_SPACE_CHAR           (jsutil_CTYPE_WHITE_SPACE|jsutil_CTYPE_LINE_TERMINATOR)
#define jsutil_CTYPE_RESERVED_URI_SET               0x04
#define jsutil_CTYPE_RESERVED_URI_COMPONENT_SET     0x00
#define jsutil_CTYPE_UNESCAPED_URI_SET              0x08
#define jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET    0x10
#define jsutil_CTYPE_UNESCAPED_CHAR                 0x20
#define jsutil_CTYPE_IDENTIFIER_START               0x40
#define jsutil_CTYPE_IDENTIFIER_PART                0x80

extern SII_ROM sii_byte cJsutil_ASCIICTypeTable[128];
#define jsutil_is_ctype(c, ctype) (sii_bool)(cJsutil_ASCIICTypeTable[(c)] & (ctype))

#define jsutil_is_ascii_WhiteSpace(c) jsutil_is_ctype((c), jsutil_CTYPE_WHITE_SPACE)
#define jsutil_is_ascii_LineTerminator(c) jsutil_is_ctype((c), jsutil_CTYPE_LINE_TERMINATOR)
#define jsutil_is_ascii_StrWhiteSpaceChar(c) jsutil_is_ctype((c), jsutil_CTYPE_STR_WHITE_SPACE_CHAR)
#define jsutil_is_nonascii_LineTerminator(c) (sii_bool)((c) == 0x2028 || (c) == 0x2029)
sii_bool jsutil_is_nonascii_WhiteSpace(sii_int in_c);
#define jsutil_is_nonascii_StrWhiteSpaceChar(c) (jsutil_is_nonascii_LineTerminator(c) ? sii_true : jsutil_is_nonascii_WhiteSpace(c))
#define jsutil_is_WhiteSpace(c) ((c) & ~(0x7f) ? jsutil_is_nonascii_WhiteSpace(c) : jsutil_is_ascii_WhiteSpace(c))
#define jsutil_is_LineTerminator(c) ((c) & ~(0x7f) ? jsutil_is_nonascii_LineTerminator(c) : jsutil_is_ascii_LineTerminator(c))
#define jsutil_is_StrWhiteSpaceChar(c) ((c) & ~(0x7f) ? jsutil_is_nonascii_StrWhiteSpaceChar(c) : jsutil_is_ascii_StrWhiteSpaceChar(c))
#define jsutil_is_ascii_IdentifierStart(c) jsutil_is_ctype((c), jsutil_CTYPE_IDENTIFIER_START)
sii_bool jsutil_is_nonascii_IdentifierStart(sii_int in_c);
#define jsutil_is_IdentifierStart(c) ((c) & ~(0x7f) ? jsutil_is_nonascii_IdentifierStart(c) : jsutil_is_ascii_IdentifierStart(c))
#define jsutil_is_ascii_IdentifierPart(c) jsutil_is_ctype((c), jsutil_CTYPE_IDENTIFIER_PART)
sii_bool jsutil_is_nonascii_IdentifierPart(sii_int in_c);
#define jsutil_is_IdentifierPart(c) ((c) & ~(0x7f) ? jsutil_is_nonascii_IdentifierPart(c) : jsutil_is_ascii_IdentifierPart(c))


/* ECMA262 3rd Substring Operations */

typedef void (*jsutil_trim_xxx_proc)(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_left_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_right_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_WhiteSpace(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_left_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_right_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_LineTerminator(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_left_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_right_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars);
void jsutil_trim_StrWhiteSpaceChar(sii_wchar **inout_s, sii_int *inout_chars);


/* ECMA262 3rd "String to Doble" and "Double to String" */

#define jsutil_parseFloat_(s, chars, neg, dbl) (jsutil_parseFloatX((s), (chars), sii_false, (neg), (dbl)))
#define jsutil_parseJSONNumber_(s, chars, neg, dbl) (jsutil_parseFloatX((s), (chars), sii_true, (neg), (dbl)))

#ifndef SII_CONFIG_DEBUG
#define jsutil_parseFloat(s, chars, neg, dbl) (jsutil_parseFloat_((s), (chars), (neg), (dbl)))
#define jsutil_parseJSONNumber(s, chars, neg, dbl) (jsutil_parseJSONNumber_((s), (chars), (neg), (dbl)))
#else
sii_int jsutil_parseFloat(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl);
sii_int jsutil_parseJSONNumber(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl);
#endif

sii_int jsutil_parseFloatX(sii_wchar *in_s, sii_int in_chars, sii_bool in_json, sii_bool *out_neg, sii_double *out_dbl);
sii_int jsutil_parseNumber(sii_wchar *in_s, sii_int in_chars, sii_bool *out_neg, sii_double *out_dbl);
sii_int jsutil_parseInt(sii_wchar *in_s, sii_int in_chars, sii_int in_radix, sii_bool *out_neg, sii_double *out_dbl);
sii_int jsutil_finite_toString(sii_double in_dbl, sii_int in_radix, sii_char *out_s);
sii_int jsutil_finite_toFixed(sii_double in_dbl, sii_int in_frac, sii_char *out_s);
sii_int jsutil_finite_toExponential(sii_double in_dbl, sii_int in_frac, sii_char *out_s);
sii_int jsutil_finite_toPrecision(sii_double in_dbl, sii_int in_prec, sii_char *out_s);


/* ECMA262 3rd computation of Number.MIN_VALUE */

sii_double jsutil_compute_Number_MIN_VALUE(void);


/* Integer pseudo random number generator */

#define jsutil_RANDOM_MAX 0x7fffffff

struct jsutil_random_state_ {
    sii_word fX, fY, fZ, fW;
};
typedef struct jsutil_random_state_ jsutil_random_state;

sii_bool jsutil_random_initialize(jsutil_random_state *self, sii_int in_seed);
void jsutil_random_finalize(jsutil_random_state *self);
sii_int jsutil_random(jsutil_random_state *self);

SII_END_C_LINKAGE

#endif
