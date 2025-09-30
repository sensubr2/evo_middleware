/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_REGEXP_H
#define SII_REGEXP_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif

SII_BEGIN_C_LINKAGE

/* config */
#define SII_CONFIG_REGEXP_USE_SFRE
/*#define SII_CONFIG_REGEXP_SUPPORT_SURROGATE_PAIR*/

/* Compile-time error codes */
#define FRegExp_ERR_C00  0 /* no error */
#define FRegExp_ERR_C01  1 /* \ at end of pattern */
#define FRegExp_ERR_C02  2 /* \c at end of pattern */
#define FRegExp_ERR_C03  3 /* unrecognized character follows \ */
#define FRegExp_ERR_C04  4 /* numbers out of order in {} quantifier */
#define FRegExp_ERR_C05  5 /* number too big in {} quantifier */
#define FRegExp_ERR_C06  6 /* missing terminating ] for character class */
#define FRegExp_ERR_C07  7 /* range out of order in character class */
#define FRegExp_ERR_C08  8 /* nothing to repeat */
#define FRegExp_ERR_C09  9 /* internal error: unexpected repeat */
#define FRegExp_ERR_C10 10 /* unrecognized character after (? */
#define FRegExp_ERR_C11 11 /* missing ) */
#define FRegExp_ERR_C12 12 /* internal error: miscounted caputering parentheses */
#define FRegExp_ERR_C13 13 /* regular expression is too large */
#define FRegExp_ERR_C14 14 /* failed to get memory */
#define FRegExp_ERR_C15 15 /* unmatched parentheses */
#define FRegExp_ERR_C16 16 /* internal error: code overflow */
#define FRegExp_ERR_C17 17 /* hit bracket limit */
#define FRegExp_ERR_C18 18 /* hit recursion limit */
#define FRegExp_ERR_C19 19 /* internal error: overran compiling workspace */
#define FRegExp_ERR_C20 20 /* unknown option bit(s) set */
#define FRegExp_ERR_C98 98 /* out of scope (gave up compiling) */
#define FRegExp_ERR_C99 99 /* (unknown) */

/* Compile-time and exec-time options */
#define FRegExp_FLAG_NONE       0x0000
#define FRegExp_FLAG_CASELESS   0x0001 /* /.../i (Only compile-time) */
#define FRegExp_FLAG_MULTILINE  0x0002 /* /.../m (Only compile-time) */
#define FRegExp_FLAG_DOTALL     0x0004 /* /.../s (Only compile-time) */
#define FRegExp_FLAG_EXTENDED   0x0008 /* /.../x (Only compile-time) */
#define FRegExp_FLAG_ANCHORED   0x0010 /* /.../y (sticky flag; Firefox3 extention) */

/* Exec-time error code */
#define FRegExp_ERR_E_NOMATCH         ( 0)
#define FRegExp_ERR_E_UNKNOWN_OPCODE  (-1)
#define FRegExp_ERR_E_NOMEMORY        (-2)
#define FRegExp_ERR_E_MATCHLIMIT      (-3)
#define FRegExp_ERR_E_INTERNAL        (-4)
#define FRegExp_ERR_E_RECURSIONLIMIT  (-5)


typedef struct FRegExpVTable_ FRegExpVTable;
typedef struct FRegExp_ FRegExp;

typedef void (*FRegExp_DeleteProc)(FRegExp *self);
typedef sii_int (*FRegExp_ExecProc)(FRegExp *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options);
typedef sii_int (*FRegExp_MaxOffsetsProc)(FRegExp *self);
typedef sii_bool (*FRegExp_MatchedOffsetProc)(FRegExp *self, sii_int in_index, sii_int *out_start, sii_int *out_end);
#ifdef SII_CONFIG_DEBUG
typedef sii_bool (*FRegExp_DebugDumpCodeProc)(FRegExp *self);
#endif

struct FRegExpVTable_ {
    FRegExp_DeleteProc fDeleteProc;
    FRegExp_ExecProc fExecProc;
    FRegExp_MaxOffsetsProc fMaxOffsetsProc;
    FRegExp_MatchedOffsetProc fMatchedOffsetProc;
#ifdef SII_CONFIG_DEBUG
    FRegExp_DebugDumpCodeProc fDebugDumpCodeProc;
#endif
};

struct FRegExp_ {
    SII_ROM FRegExpVTable *fVTable;
    FBag *fBag;
};


#ifdef SII_CONFIG_REGEXP_USE_SFRE
FRegExp *FRegExp_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);
#define FRegExp_Delete_(self) (*(self)->fVTable->fDeleteProc)(self)
#define FRegExp_Exec_(self, subject, chars, start_offset, options) (*(self)->fVTable->fExecProc)(self, subject, chars, start_offset, options)
#define FRegExp_MaxOffsets_(self) (*(self)->fVTable->fMaxOffsetsProc)(self)
#define FRegExp_MatchedOffset_(self, index, start, end) (*(self)->fVTable->fMatchedOffsetProc)(self, index, start, end)
#else
#define FRegExp_New_(bag, pattern, chars, options, errorcode, erroroffset) FPCRE_New(bag, pattern, chars, options, errorcode, erroroffset)
#define FRegExp_Delete_(self) FPCRE_Delete(self)
#define FRegExp_Exec_(self, subject, chars, start_offset, options) FPCRE_Exec(self, subject, chars, start_offset, options)
#define FRegExp_MaxOffsets_(self) FPCRE_MaxOffsets(self)
#define FRegExp_MatchedOffset_(self, index, start, end) FPCRE_MatchedOffset(self, index, start, end)
#endif

#ifdef SII_CONFIG_DEBUG
#ifndef SII_CONFIG_REGEXP_USE_SFRE
FRegExp *FRegExp_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);
#endif
void FRegExp_Delete(FRegExp *self);
sii_int FRegExp_Exec(FRegExp *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options);
sii_int FRegExp_MaxOffsets(FRegExp *self);
sii_bool FRegExp_MatchedOffset(FRegExp *self, sii_int in_index, sii_int *out_start, sii_int *out_end);
sii_bool FRegExp_DebugDumpCode(FRegExp *self);
#else
#ifndef SII_CONFIG_REGEXP_USE_SFRE
#define FRegExp_New(bag, pattern, chars, options, errorcode, erroroffset) FRegExp_New_(bag, pattern, chars, options, errorcode, erroroffset)
#endif
#define FRegExp_Delete(self) FRegExp_Delete_(self)
#define FRegExp_Exec(self, subject, chars, start_offset, options) FRegExp_Exec_(self, subject, chars, start_offset, options)
#define FRegExp_MaxOffsets(self) FRegExp_MaxOffsets_(self)
#define FRegExp_MatchedOffset(self, index, start, end) FRegExp_MatchedOffset_(self, index, start, end)
#endif

#ifdef SII_CONFIG_DEBUG
#ifdef SII_CONFIG_REGEXP_USE_SFRE
#define FRegExp_DebugDumpCode(self) (*(self)->fVTable->fDebugDumpCodeProc)(self)
#else
#define FRegExp_DebugDumpCode(self) FPCRE_DebugDumpCode(self)
#endif
#endif


/* pcre ( Perl-Compatible Regular Expressions ) engine */

FRegExp *FPCRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);
void FPCRE_Delete(FRegExp *self_);
sii_int FPCRE_Exec(FRegExp *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options);
sii_bool FPCRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_start, sii_int *out_end);
sii_int FPCRE_MaxOffsets(FRegExp *self_);
#ifdef SII_CONFIG_DEBUG
sii_bool FPCRE_DebugDumpCode(FRegExp *self_);
#endif


/* sfre engine */

FRegExp *FSFRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);
void FSFRE_Delete(FRegExp *self_);
sii_int FSFRE_Exec(FRegExp *self_, sii_wchar *in_subject, sii_int in_chars, sii_int in_start_offset, sii_int in_options);
sii_bool FSFRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_start, sii_int *out_end);
sii_int FSFRE_MaxOffsets(FRegExp *self_);
#ifdef SII_CONFIG_DEBUG
sii_bool FSFRE_DebugDumpCode(FRegExp *self_);
#endif


/* ktre ( K.Thompson's Regular Expressions ) engine */
/*      Note; It does not support surrogate pair currently. */
/*      Note; It was obsoleted by introduction of sfre. */

FRegExp *FKTRE_New(FBag *in_bag, sii_wchar *in_rgx_pat, sii_int in_rgx_size, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);
void FKTRE_Delete(FRegExp *self_);
sii_int FKTRE_Exec(FRegExp *self_, sii_wchar *in_subject, sii_int in_subject_size, sii_int in_start_offset, sii_int in_options);
sii_bool FKTRE_MatchedOffset(FRegExp *self_, sii_int in_index, sii_int *out_headoffset, sii_int *out_lastoffset);
sii_int FKTRE_MaxOffsets(FRegExp *self_);
#ifdef SII_CONFIG_DEBUG
sii_bool FKTRE_DebugDumpCode(FRegExp *self_);
#endif

SII_END_C_LINKAGE

#endif
