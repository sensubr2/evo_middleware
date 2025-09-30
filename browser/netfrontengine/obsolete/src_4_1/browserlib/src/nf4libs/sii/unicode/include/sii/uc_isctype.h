/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SII_CTYPE_H
#define SII_CTYPE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

#define SII_UC_ISUPPER 0x0001
#define SII_UC_ISLOWER 0x0002
#define SII_UC_ISDIGIT 0x0004
#define SII_UC_ISXDIGIT 0x0008
#define SII_UC_ISSPACE 0x0010
#define SII_UC_ISCNTRL 0x0020
#define SII_UC_ISGRAPH 0x0040
#define SII_UC_ISPUNCT 0x0080
#define SII_UC_ISSYMBOL 0x0100
#define SII_UC_ISASCII_TAB 0x0200
#define SII_UC_ISASCII_SPACE 0x0400
#define SII_UC_ISNO_BREAK_SPACE 0x0800

#define SII_UC_ISALPHA (SII_UC_ISUPPER | SII_UC_ISLOWER)
#define SII_UC_ISALNUM (SII_UC_ISALPHA | SII_UC_ISDIGIT)
#define SII_UC_ISPOSIX_PUNCT (SII_UC_ISPUNCT | SII_UC_ISSYMBOL)
#define SII_UC_ISBLANK (SII_UC_ISASCII_TAB | SII_UC_ISASCII_SPACE | SII_UC_ISNO_BREAK_SPACE)
#define SII_UC_ISPRINT (SII_UC_ISGRAPH | SII_UC_ISASCII_SPACE | SII_UC_ISNO_BREAK_SPACE)
#define SII_UC_ISWHITE (SII_UC_ISCNTRL | SII_UC_ISASCII_SPACE | SII_UC_ISNO_BREAK_SPACE)

extern SII_ROM sii_half cSiiUcIsCtypeLatin1Table[256];

#define sii_uc_isctype_latin1(c,type) (cSiiUcIsCtypeLatin1Table[(c)] & (type))

#define sii_uc_isupper_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISUPPER))
#define sii_uc_islower_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISLOWER))
#define sii_uc_isdigit_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISDIGIT))
#define sii_uc_isxdigit_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISXDIGIT))
#define sii_uc_isspace_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISSPACE))
#define sii_uc_iscntrl_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISCNTRL))
#define sii_uc_isgraph_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISGRAPH))
#define sii_uc_ispunct_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISPUNCT))
#define sii_uc_isalpha_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISALPHA))
#define sii_uc_isalnum_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISALNUM))
#define sii_uc_isblank_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISBLANK))
#define sii_uc_isprint_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISPRINT))
#define sii_uc_iswhite_latin1(c) (sii_uc_isctype_latin1((c),SII_UC_ISWHITE))

sii_bool sii_uc_isctype(sii_int in_c, sii_int in_ctype);

#define sii_uc_isupper(c) (sii_uc_isctype((c),SII_UC_ISUPPER))
#define sii_uc_islower(c) (sii_uc_isctype((c),SII_UC_ISLOWER))
#define sii_uc_isdigit(c) (sii_uc_isctype((c),SII_UC_ISDIGIT))
#define sii_uc_isxdigit(c) (sii_uc_isctype((c),SII_UC_ISXDIGIT))
#define sii_uc_isspace(c) (sii_uc_isctype((c),SII_UC_ISSPACE))
#define sii_uc_iscntrl(c) (sii_uc_isctype((c),SII_UC_ISCNTRL))
#define sii_uc_isgraph(c) (sii_uc_isctype((c),SII_UC_ISGRAPH))
#define sii_uc_ispunct(c) (sii_uc_isctype((c),SII_UC_ISPUNCT))
#define sii_uc_isalpha(c) (sii_uc_isctype((c),SII_UC_ISALPHA))
#define sii_uc_isalnum(c) (sii_uc_isctype((c),SII_UC_ISALNUM))
#define sii_uc_isblank(c) (sii_uc_isctype((c),SII_UC_ISBLANK))
#define sii_uc_isprint(c) (sii_uc_isctype((c),SII_UC_ISPRINT))
#define sii_uc_iswhite(c) (sii_uc_isctype((c),SII_UC_ISWHITE))


SII_END_C_LINKAGE

#endif
