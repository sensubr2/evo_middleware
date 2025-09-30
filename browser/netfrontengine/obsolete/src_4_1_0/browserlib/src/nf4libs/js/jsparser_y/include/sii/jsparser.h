/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JSPARSER_H
#define SII_JSPARSER_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_JS_H
#include <sii/js.h>
#endif
#ifndef SII_SOURCE_STRING_H
#include <sii/source_string.h>
#endif
#ifndef SII_VOCAB_JSPARSERID_H
#include <sii/vocab_jsparserid.h>
#endif

SII_BEGIN_C_LINKAGE

#ifndef SII_CONFIG_DEBUG
#define jsFParser_MAX_PROGRESS_CHARS (4096)
#define jsFScanner_INIT_BUFSIZE (512)
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFParser_FUNCTION_SOURCECODE_BUFSIZE (128)
#endif
#else
#define jsFParser_MAX_PROGRESS_CHARS (1)
#define jsFScanner_INIT_BUFSIZE (1)
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
#define jsFParser_FUNCTION_SOURCECODE_BUFSIZE (1)
#endif
#endif

typedef struct jsFScanner_ jsFScanner;
typedef sii_int (*jsFScanner_StateProc)(jsFScanner *self, sii_int in_nextch);
struct jsFScanner_ {
    FSourceString fSourceStringObject;
    jsFParser *fParser;

    /* States and value */
    jsFScanner_StateProc fStateProc;
    sii_int fMinorState;
    sii_int fLineNumber;
    sii_int fLinePos;

    /* Token buffer */
    sii_wchar *fBuffer;
    sii_int fEscapeStart;
    sii_int fCurrentLength;
    sii_int fBufferSize;
    sii_int fEscapedChar;
    sii_wchar fRegExpFirstChar;
    sii_int fRegExpPatternLength;

    /* Automatic semicolon insertion */
    sii_bool fSeparatedByLineTerminator;
    sii_bool fPrevSeparatedByLineTerminator;
    sii_int fPrevToken;
    sii_int fFollowingToken[2];
    sii_int fFollowingTokenCount;
};

#define jsFScanner_EOF (-1)

sii_int jsFScanner_Initialize(jsFScanner *self, jsFParser *in_parser);
void jsFScanner_Finalize(jsFScanner *self);
sii_bool jsFScanner_GetBufferedToken(jsFScanner *self, sii_int *out_token);
sii_bool jsFScanner_EnsureBufferCapacity(jsFScanner *self);
sii_bool jsFScanner_ScanChar(jsFScanner *self, sii_int in_nextch, sii_int *out_token, sii_bool *out_reject);
sii_bool jsFScanner_InsertSemi(jsFScanner *self, sii_int in_token);
sii_bool jsFScanner_StartRegExp(jsFScanner *self);
void jsFScanner_ForceInsertSemi(jsFScanner *self, sii_int in_token);

/* Return values of state process functions */
sii_enum(jsFScanner_ACTION) {
    jsFScanner_ACTION_REJECT = -1,
    jsFScanner_ACTION_PROCEED = -2,
    jsFScanner_ACTION_PROCEED_IGNORE = -3,
    jsFScanner_ACTION_ACCEPT_IGNORE = -4,
    jsFScanner_ACTION_FATAL = -5,
    jsFScanner_ACTION_ENUMS
};

/*           */
/* jsFParser */
/*           */

/* Future Reserved Words */
sii_enum(jsFParser_TOKEN) {
    jsFParser_TOKEN_ABSTRACT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_ENUM = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_INT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_SHORT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_BOOLEAN = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_EXPORT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_INTERFACE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_STATIC = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_BYTE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_EXTENDS = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_LONG = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_SUPER = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_CHAR = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_FINAL = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_NATIVE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_SYNCHRONIZED = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_CLASS = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_FLOAT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_PACKAGE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_THROWS = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_CONST = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_GOTO = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_PRIVATE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_TRANSIENT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_DEBUGGER = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_IMPLEMENTS = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_PROTECTED = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_VOLATILE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_DOUBLE = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_IMPORT = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_PUBLIC = jsFScanner_ACTION_REJECT,
    jsFParser_TOKEN_ENUMS
};

/* Progress */
sii_enum(jsFParser_POLL) {
    jsFParser_POLL_FATAL_ERROR = 0,
    jsFParser_POLL_SCANNER_ERROR,
    jsFParser_POLL_PARSER_ERROR,
    jsFParser_POLL_DONE,
    jsFParser_POLL_CONTINUE,
    jsFParser_POLL_ENUMS
};

struct jsFParser_ {
    jsFState *fState;
    jsFProgram *fProgram;
    jsFScanner fScannerObject;
    sii_bool fMemoryError;

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    /* For Function.prototype.toString() */
    sii_int fPrevChar;
    sii_int fFunctionNestCount;
    FStringBuilder fFunctionSourceCodeBuilder;
    sii_wchar *fFunctionSourceCodeBuffer;
    sii_int fFunctionSourceCodeBufferCurrentLength;
#endif

    /* variable length */
    void *fParserY;
};

jsFParser_POLL jsFParser_Progress(jsFParser *self);
void jsFParser_Parse(jsFParser *self);
void jsFParser_SetDoubleToLVal(jsFParser *self, sii_double in_dbl);
void jsFParser_SetStringToLVal(jsFParser *self, FString *in_str);
void jsFParser_SetRegExpObjectToLVal(jsFParser *self, jsFCellObject *in_reobj);
#define jsFParser_GetLineNumber(self) ((self)->fScannerObject.fLineNumber)
#define jsFParser_GetLinePos(self) ((self)->fScannerObject.fLinePos)
#define jsFParser_SyntaxTree(self) (jsFProgram_SyntaxTree(sii_reint_cast(jsFParser *, self)->fProgram))

SII_END_C_LINKAGE

#endif
