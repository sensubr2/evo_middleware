/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SII_CLIB_CTYPE_H
#define SII_CLIB_CTYPE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

/* isxxx */

#define SII_AC_ISCTYPE_DIGIT 0x0001
#define SII_AC_ISCTYPE_UPPER 0x0002
#define SII_AC_ISCTYPE_LOWER 0x0004
#define SII_AC_ISCTYPE_PUNCT 0x0008
#define SII_AC_ISCTYPE_XDIGIT 0x0010
#define SII_AC_ISCTYPE_SPACE 0x0020
#define SII_AC_ISCTYPE_CNTRL_LOW 0x0040
#define SII_AC_ISCTYPE_ASCII_SP 0x0080
#define SII_AC_ISCTYPE_TAB 0x0100
#define SII_AC_ISCTYPE_NONASCII 0x0200

#define SII_AC_ISCTYPE_ALPHA (SII_AC_ISCTYPE_UPPER | SII_AC_ISCTYPE_LOWER)
#define SII_AC_ISCTYPE_ALNUM (SII_AC_ISCTYPE_ALPHA | SII_AC_ISCTYPE_DIGIT)
#define SII_AC_ISCTYPE_GRAPH (SII_AC_ISCTYPE_ALNUM | SII_AC_ISCTYPE_PUNCT)
#define SII_AC_ISCTYPE_PRINT (SII_AC_ISCTYPE_GRAPH | SII_AC_ISCTYPE_ASCII_SP)
#define SII_AC_ISCTYPE_BLANK (SII_AC_ISCTYPE_TAB | SII_AC_ISCTYPE_ASCII_SP)
#define SII_AC_ISCTYPE_CNTRL (SII_AC_ISCTYPE_CNTRL_LOW | SII_AC_ISCTYPE_NONASCII)
#define SII_AC_ISCTYPE_WHITE (SII_AC_ISCTYPE_CNTRL_LOW | SII_AC_ISCTYPE_ASCII_SP)

extern SII_ROM sii_half cSiiAcIsCTypeTable[256];

#define sii_ac_isctype(c,type) (cSiiAcIsCTypeTable[(c)] & (type))

#define sii_ac_isdigit(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_DIGIT))
#define sii_ac_isupper(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_UPPER))
#define sii_ac_islower(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_LOWER))
#define sii_ac_ispunct(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_PUNCT))
#define sii_ac_isxdigit(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_XDIGIT))
#define sii_ac_isspace(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_SPACE))
#define sii_ac_isalpha(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_ALPHA))
#define sii_ac_isalnum(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_ALNUM))
#define sii_ac_isgraph(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_GRAPH))
#define sii_ac_isprint(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_PRINT))
#define sii_ac_isblank(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_BLANK))
#define sii_ac_iscntrl(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_CNTRL))
#define sii_ac_iswhite(c) (sii_ac_isctype((c),SII_AC_ISCTYPE_WHITE))

typedef sii_bool (*sii_ac_ctype_proc)(sii_int in_c);

sii_bool (sii_ac_isdigit)(sii_int in_c);
sii_bool (sii_ac_isupper)(sii_int in_c);
sii_bool (sii_ac_islower)(sii_int in_c);
sii_bool (sii_ac_ispunct)(sii_int in_c);
sii_bool (sii_ac_isxdigit)(sii_int in_c);
sii_bool (sii_ac_isspace)(sii_int in_c);
sii_bool (sii_ac_isalpha)(sii_int in_c);
sii_bool (sii_ac_isalnum)(sii_int in_c);
sii_bool (sii_ac_isgraph)(sii_int in_c);
sii_bool (sii_ac_isprint)(sii_int in_c);
sii_bool (sii_ac_isblank)(sii_int in_c);
sii_bool (sii_ac_iscntrl)(sii_int in_c);
sii_bool (sii_ac_iswhite)(sii_int in_c);

/* toxxx */

extern SII_ROM sii_char cSiiAcToUpperTable[256];
extern SII_ROM sii_char cSiiAcToLowerTable[256];

#define sii_ac_toupper(c) sii_reint_cast(sii_int, cSiiAcToUpperTable[(c)])
#define sii_ac_tolower(c) sii_reint_cast(sii_int, cSiiAcToLowerTable[(c)])

SII_END_C_LINKAGE

#endif
