/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JSRE_H
#define SII_JSRE_H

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

/* Compile time options */
#define FJSRE_OPTION_FLAG_NONE      0x0000
#define FJSRE_OPTION_FLAG_CASELESS  0x0001 /* /.../i */
#define FJSRE_OPTION_FLAG_MULTILINE 0x0002 /* /.../m */
#define FJSRE_OPTION_FLAG_ANCHORED  0x0014 /* /.../y (sticky flag; Firefox extention) */

/* Compile time error codes */
#define FJSRE_COMPILE_ERROR_NONE                                         0
#define FJSRE_COMPILE_ERROR_UNKNOWN_OPTION                               1
#define FJSRE_COMPILE_ERROR_FAILED_TO_GET_MEMORY                         2
#define FJSRE_COMPILE_ERROR_ESCAPE_AT_END_OF_PATTERN                     3
#define FJSRE_COMPILE_ERROR_NUMBER_OUT_OF_ORDER_IN_DIGITS_QUANTIFIER     4
#define FJSRE_COMPILE_ERROR_NUMBER_TOO_BIG_IN_DIGITS_QUANTIFIER          5
#define FJSRE_COMPILE_ERROR_MISSING_TERMINATING_FOR_CHARACTER_CLASS      6
#define FJSRE_COMPILE_ERROR_RANGE_OUT_OF_ORDER_IN_CHARACTER_CLASS        7
#define FJSRE_COMPILE_ERROR_NOTHING_TO_QUANTIFY                          8
#define FJSRE_COMPILE_ERROR_UNRECOGNIZED_CHARACTER_AFTER_OPEN_GROUP      9
#define FJSRE_COMPILE_ERROR_MISSING_CLOSE_GROUP                         10
#define FJSRE_COMPILE_ERROR_UNMATCHED_CLOSE_GROUP                       11
#define FJSRE_COMPILE_ERROR_REGULAR_EXPRESSION_TOO_BIG                  12

/* Exec time return code */
#define FJSRE_EXEC_MATCHED                      ( 1)
#define FJSRE_EXEC_NOT_MATCHED                  ( 0)
#define FJSRE_EXEC_ERROR_TO_GET_MEMORY          (-1)
#define FJSRE_EXEC_ERROR_LIMIT_OF_CALLING_MATCH (-2)
#define FJSRE_EXEC_ERROR_LIMIT_OF_CALLING_DEPTH (-3)


typedef struct FJSRE_ FJSRE;

typedef void (*FJSRE_DeleteProc)(FJSRE *self);
typedef sii_int (*FJSRE_ExecProc)(FJSRE *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_offset);
typedef sii_int (*FJSRE_MaxOffsetsProc)(FJSRE *self);
typedef sii_bool (*FJSRE_MatchedOffsetProc)(FJSRE *self, sii_int in_index, sii_int *out_head, sii_int *out_tail);

struct FJSREVTable_ {
    FJSRE_DeleteProc fDeleteProc;
    FJSRE_ExecProc fExecProc;
    FJSRE_MaxOffsetsProc fMaxOffsetsProc;
    FJSRE_MatchedOffsetProc fMatchedOffsetProc;
};
typedef struct FJSREVTable_ FJSREVTable;

struct FJSRE_ {
    SII_ROM FJSREVTable *fVTable;
    FBag *fBag;
};

#define FJSRE_Delete_(self) (*(self)->fVTable->fDeleteProc)(self)
#define FJSRE_Exec_(self, subject, chars, offset) (*(self)->fVTable->fExecProc)(self, subject, chars, offset)
#define FJSRE_MaxOffsets_(self) (*(self)->fVTable->fMaxOffsetsProc)(self)
#define FJSRE_MatchedOffset_(self, index, head, tail) (*(self)->fVTable->fMatchedOffsetProc)(self, index, head, tail)

FJSRE *FJSRE_New(FBag *in_bag, sii_wchar *in_pattern, sii_int in_chars, sii_int in_options, sii_int *out_errorcode, sii_int *out_erroroffset);

#ifdef SII_CONFIG_DEBUG
void FJSRE_Delete(FJSRE *self);
sii_int FJSRE_Exec(FJSRE *self, sii_wchar *in_subject, sii_int in_chars, sii_int in_offset);
sii_int FJSRE_MaxOffsets(FJSRE *self);
sii_bool FJSRE_MatchedOffset(FJSRE *self, sii_int in_index, sii_int *out_head, sii_int *out_tail);
#else
#define FJSRE_Delete(self) FJSRE_Delete_(self)
#define FJSRE_Exec(self, subject, chars, offset) FJSRE_Exec_(self, subject, chars, offset)
#define FJSRE_MaxOffsets(self) FJSRE_MaxOffsets_(self)
#define FJSRE_MatchedOffset(self, index, head, tail) FJSRE_MatchedOffset_(self, index, head, tail)
#endif

SII_END_C_LINKAGE

#endif
