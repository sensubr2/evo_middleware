/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2008-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/memory.h>
#include <sii/source_string.h>
#include <sii/js.h>
#include <sii/jsutil.h>
#include <sii/jsparser.h>
#include "sii_jsparser.h"

#define jsFScanner_MINOR_INITIAL 0

/* Identifier minor states: */
sii_enum(jsFScanner_IDENTIFIER) {
    jsFScanner_IDENTIFIER_INITIAL = 0,
    jsFScanner_IDENTIFIER_ESCAPE0,
    jsFScanner_IDENTIFIER_UNICODEESCAPE1,
    jsFScanner_IDENTIFIER_UNICODEESCAPE2,
    jsFScanner_IDENTIFIER_UNICODEESCAPE3,
    jsFScanner_IDENTIFIER_UNICODEESCAPE,
    jsFScanner_IDENTIFIER_ENUMS
};

/* NumericLiteral minor states: */
sii_enum(jsFScanner_NUMERICLITERAL) {
    jsFScanner_NUMERICLITERAL_INTPART = 0,
    jsFScanner_NUMERICLITERAL_ZERO,
    jsFScanner_NUMERICLITERAL_OCTDIGIT,
    jsFScanner_NUMERICLITERAL_HEXDIGIT,
    jsFScanner_NUMERICLITERAL_FIRSTDOT,
    jsFScanner_NUMERICLITERAL_DOT,
    jsFScanner_NUMERICLITERAL_FLOATPART,
    jsFScanner_NUMERICLITERAL_EXP,
    jsFScanner_NUMERICLITERAL_EXPPART,
    jsFScanner_NUMERICLITERAL_ENUMS
};

/* StringLitera minor states: */
sii_enum(jsFScanner_STRINGLITERAL) {
    jsFScanner_STRINGLITERAL_INITIAL = 0,
    jsFScanner_STRINGLITERAL_TERMINAL,
    jsFScanner_STRINGLITERAL_BACKSLASH0,
    jsFScanner_STRINGLITERAL_LTSEQ_CR,
    jsFScanner_STRINGLITERAL_NULLCHAR,
    jsFScanner_STRINGLITERAL_UNICODEESCAPE1,
    jsFScanner_STRINGLITERAL_UNICODEESCAPE2,
    jsFScanner_STRINGLITERAL_UNICODEESCAPE3,
    jsFScanner_STRINGLITERAL_UNICODEESCAPE,
    jsFScanner_STRINGLITERAL_HEXESCAPE1,
    jsFScanner_STRINGLITERAL_HEXESCAPE,
    jsFScanner_STRINGLITERAL_OCTALESCAPE1,
    jsFScanner_STRINGLITERAL_OCTALESCAPE2,
    jsFScanner_STRINGLITERAL_OCTALESCAPE,
    jsFScanner_STRINGLITERAL_ENUMS
};

/* MultiLineComment minor states */
sii_enum(jsFScanner_MULTILINECOMMENT) {
    jsFScanner_MULTILINECOMMENT_INITIAL = 0,
    jsFScanner_MULTILINECOMMENT_ASTERISK,
    jsFScanner_MULTILINECOMMENT_ASTERISKSLASH,
    jsFScanner_MULTILINECOMMENT_ENUMS
};

/* RegExpLiteral minor states */
sii_enum(jsFScanner_REGEXPLITERAL) {
    jsFScanner_REGEXPLITERAL_INITIAL = 0,
    jsFScanner_REGEXPLITERAL_BACKSLASH0,
    jsFScanner_REGEXPLITERAL_SLASH,
    jsFScanner_REGEXPLITERAL_FLAG,
    jsFScanner_REGEXPLITERAL_ENUMS
};

static sii_int jsFScanner_ParseInitial(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState1(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState2(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState3(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState4(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState5(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState6(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState7(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState8(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState9(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState10(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState11(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState12(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState13(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState14(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState15(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState16(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState17(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState18(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState19(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState20(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState21(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState22(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState23(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState24(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState25(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState26(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState27(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState28(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState29(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState30(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState31(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState32(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState33(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState34(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState35(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState36(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState37(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState38(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState39(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState40(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState41(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState42(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState43(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState44(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState45(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState46(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState47(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState48(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState49(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState50(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState51(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState52(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState53(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState54(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState55(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState56(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState57(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState58(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState59(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState60(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState61(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState62(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState63(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState64(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState65(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState66(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState67(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState68(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState69(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState70(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState71(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState72(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState73(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState74(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState75(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState76(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState77(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState78(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState79(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState80(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState81(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState82(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState83(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState84(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState85(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState86(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState87(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState88(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState89(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState90(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState91(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState92(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState93(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState94(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState95(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState96(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState97(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState98(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState99(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState100(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState101(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState102(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState103(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState104(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState105(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState106(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState107(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState108(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState109(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState110(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState111(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState112(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState113(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState114(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState115(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState116(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState117(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState118(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState119(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState120(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState121(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState122(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState123(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState124(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState125(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState126(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState127(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState128(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState129(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState130(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState131(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState132(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState133(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState134(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState135(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState136(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState137(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState138(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState139(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState140(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState141(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState142(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState143(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState144(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState145(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState146(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState147(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState148(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState149(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState150(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState151(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState152(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState153(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState154(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState155(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState156(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState157(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState158(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState159(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState160(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState161(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState162(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState163(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState164(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState165(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState166(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState167(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState168(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState169(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState170(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState171(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState172(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState173(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState174(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState175(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState176(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseState177(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseIdentifier(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseNumericLiteral(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseDoubleStringLiteral(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseSingleStringLiteral(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseWhiteSpace(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseSlash0(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseSingleComment(jsFScanner *self, sii_int);
static sii_int jsFScanner_ParseMultiComment(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLt(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLtBang(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLtBangMinus(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLtLt(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLtEq(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseLtLtEq(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseHtmlComment(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseRegExp(jsFScanner *self, sii_int in_nextch);
static sii_int jsFScanner_ParseEnd(jsFScanner *self, sii_int in_nextch);

static void jsFScanner_PushChar(jsFScanner *self, sii_int in_ch);
static sii_bool jsFScanner_ExtendBuffer(jsFScanner *self);
static sii_int jsFScanner_CallStateProc(jsFScanner *self, sii_int in_nextch);

/* scanner utility */
#define jsFScanner_ResetBuffer(self) ((self)->fCurrentLength = 0)
#define jsFScanner_IsEOF(c) ((c) == jsFScanner_EOF)
#define jsFScanner_IsNullChar(c) ((c) == 0)
#define jsFScanner_IsDigit(c) ((c) & ~(0x7f) ? sii_false : sii_uc_isdigit_latin1((c)))
#define jsFScanner_IsHexDigit(c) ((c) & ~(0x7f) ? sii_false : sii_uc_isxdigit_latin1((c)))
#define jsFScanner_IsOctDigit(c) ((c) & ~(0x7f) ? sii_false : ((c) >= '0' && (c) <= '7'))
#define jsFScanner_CharToLong8(c) (c >= '0' && c <= '7' ? c - '0' : 0)
#define jsFScanner_CharToLong16(c) (c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'z' ? c - 'a' + 10 : (c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 0)))
#define jsFScanner_AppendEscaped8(self, c) ((self)->fEscapedChar = (((self)->fEscapedChar) << 3) | jsFScanner_CharToLong8(c))
#define jsFScanner_AppendEscaped16(self, c) ((self)->fEscapedChar = (((self)->fEscapedChar) << 4) | jsFScanner_CharToLong16(c))

/* scanner state */
#define jsFScanner_AddFollowingToken(self, token) (self)->fFollowingToken[(self)->fFollowingTokenCount++] = (token)
#define jsFScanner_GetFollowingToken(self) (self)->fFollowingToken[--(self)->fFollowingTokenCount]
#define jsFScanner_NewLine(self) self->fLinePos = 0, (self)->fLineNumber++; 
#define jsFScanner_SetStateProc(self, p) ((self)->fStateProc = (p))
#define jsFScanner_SetMinorState(self, s) ((self)->fMinorState = (s))
#define jsFScanner_InitEscapedChar(self) ((self)->fEscapedChar = 0, (self)->fEscapeStart = (self)->fCurrentLength)
#define jsFScanner_BackToEscapeStart(self) ((self)->fCurrentLength = (self)->fEscapeStart)


sii_int
jsFScanner_Initialize(jsFScanner *self, jsFParser *in_parser)
{
    self->fBuffer = sii_memory_alloc(sii_sizeof(*self->fBuffer) * jsFScanner_INIT_BUFSIZE);
    if (!self->fBuffer)
        return SII_E_NOMEM;
    self->fBufferSize = jsFScanner_INIT_BUFSIZE;
    self->fCurrentLength = 0;

    self->fParser = in_parser;
    jsFScanner_SetStateProc(self, jsFScanner_ParseInitial);
    jsFScanner_SetMinorState(self, jsFScanner_MINOR_INITIAL);
    self->fLineNumber = 0;
    self->fLinePos = 0;
    self->fEscapedChar = 0;
    self->fPrevToken = 0;

    self->fSeparatedByLineTerminator = sii_false;
    self->fPrevSeparatedByLineTerminator = sii_false;
    self->fFollowingTokenCount = 0;

#ifdef SII_JS_PARSER_PRESERVE_PREVCHAR
    self->fPrevChar = jsFScanner_EOF; /* Suppress uninitialized value warning. */
#endif

    return SII_E_OK;
}

void
jsFScanner_Finalize(jsFScanner *self)
{
    sii_memory_free(self->fBuffer);
}

static sii_bool
jsFScanner_ExtendBuffer(jsFScanner *self)
{
    sii_wchar *p;

    SII_ASSERT(self->fCurrentLength == self->fBufferSize - 1 || self->fCurrentLength == self->fBufferSize);
    p = sii_memory_realloc(self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize * 2);
    if (!p)
        return sii_false;
    self->fBuffer = p;
    self->fBufferSize *= 2;

    return sii_true;
}

static void
jsFScanner_PushChar(jsFScanner *self, sii_int in_ch)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);

    self->fBuffer[self->fCurrentLength] = sii_reinterpret_cast(sii_wchar, in_ch);
    self->fCurrentLength++;
}

static sii_bool
jsFScanner_PrepareTokenIdentifier(jsFScanner *self)
{
    jsFCellString *token_str;

    if (self->fCurrentLength == 1 && self->fBuffer[0] < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
        token_str = jsFState_StockOneCharString(self->fParser->fState, self->fBuffer[0]);
    } else {
        token_str = jsFState_NewCellFixedStringSS(self->fParser->fState, self->fBuffer, self->fCurrentLength);
        if (!token_str) {
            return sii_false;
        }
    }
    jsFScanner_ResetBuffer(self);
    jsFParser_SetStringToLVal(self->fParser, token_str);

    return sii_true;
}

static sii_bool
jsFScanner_PrepareTokenString(jsFScanner *self)
{
    jsFCellString *token_str;

    if (self->fCurrentLength == 1 && self->fBuffer[0] < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
        token_str = jsFState_StockOneCharString(self->fParser->fState, self->fBuffer[0]);
    } else {
        token_str = jsFState_NewCellStringSS(self->fParser->fState, self->fBuffer, self->fCurrentLength);
        if (!token_str) {
            return sii_false;
        }
    }
    jsFScanner_ResetBuffer(self);
    jsFParser_SetStringToLVal(self->fParser, token_str);

    return sii_true;
}

sii_bool
jsFScanner_IsValidRegExpLiteral(jsFScanner *self, sii_bool *out_retry)
{
    FJSRE *re;
    sii_int errorcode;

    *out_retry = sii_false;
    re = FJSRE_New(jsFGlobalState_Bag(jsFState_GlobalState(self->fParser->fState)), self->fBuffer, self->fCurrentLength, FJSRE_OPTION_FLAG_NONE, &errorcode, sii_nil);
    if (!re) {
        if (errorcode == FJSRE_COMPILE_ERROR_MISSING_TERMINATING_FOR_CHARACTER_CLASS) {
            *out_retry = sii_true;
            return sii_false;
        }
        return sii_false;
    }

    FJSRE_Delete(re);
    return sii_true;
}

static sii_bool
jsFScanner_PrepareTokenRegExp(jsFScanner *self, sii_bool *out_valid)
{
    jsFCellString *token_pat, *token_flg;
    jsFCellObject *obj;
    sii_int flg_start;

    *out_valid = sii_true;
    token_pat = jsFState_NewCellStringSS(self->fParser->fState, self->fBuffer, self->fRegExpPatternLength - 1);
    if (!token_pat) {
        return sii_false;
    }

    token_flg = jsFState_StockIdent(self->fParser->fState, SII_VCID_JSID_empty_string);
    if (self->fCurrentLength > self->fRegExpPatternLength) {
        flg_start = self->fRegExpPatternLength;
        token_flg = jsFState_NewCellStringSS(self->fParser->fState, &self->fBuffer[flg_start], self->fCurrentLength - flg_start);
        if (!token_flg) {
            return sii_false;
        }
    }

    jsFScanner_ResetBuffer(self);

    obj = jsFState_NewCellRegExpObject(self->fParser->fState, token_pat, token_flg);
    if (!obj)
        return sii_false;
    if (!sii_down_cast(jsFCellRegExpObject *, obj)->fRegExp) {
        *out_valid = sii_false;
        return sii_true;
    }

    jsFParser_SetRegExpObjectToLVal(self->fParser, obj);

    return sii_true;
}

static void
jsFScanner_PrepareTokenNumberFloat(jsFScanner *self)
{
    sii_bool neg;
    sii_int ret;
    sii_double num;

    SII_ASSERT(self->fCurrentLength > 0);
    ret = jsutil_parseFloat(self->fBuffer, self->fCurrentLength, &neg, &num);
    SII_ASSERT(!neg && ret == 0);
    jsFScanner_ResetBuffer(self);
    jsFParser_SetDoubleToLVal(self->fParser, num);
}

static void
jsFScanner_PrepareTokenNumberInteger(jsFScanner *self)
{
    sii_bool neg;
    sii_int ret;
    sii_double num;

    SII_ASSERT(self->fCurrentLength > 0);
    ret = jsutil_parseInt(self->fBuffer, self->fCurrentLength, 0, &neg, &num);
    if (ret)
        ret = jsutil_parseInt(self->fBuffer, self->fCurrentLength, 10, &neg, &num);
    SII_ASSERT(!neg && ret == 0);
    jsFScanner_ResetBuffer(self);
    jsFParser_SetDoubleToLVal(self->fParser, num);
}

sii_bool
jsFScanner_GetBufferedToken(jsFScanner *self, sii_int *out_token)
{
    if (self->fFollowingTokenCount > 0) {
        *out_token = jsFScanner_GetFollowingToken(self);
        return sii_true;
    }
    return sii_false;
}

sii_bool
jsFScanner_InsertSemi(jsFScanner *self, sii_int in_token)
{
    SII_ASSERT(in_token == self->fPrevToken);

    if (self->fPrevSeparatedByLineTerminator || in_token == jsFParser_SYM_RBRACE || in_token == 0) {
        jsFScanner_AddFollowingToken(self, in_token);
        jsFScanner_AddFollowingToken(self, jsFParser_SYM_SEMI);
        return sii_true;
    }

    /* Reject */
    return sii_false;
}

void
jsFScanner_ForceInsertSemi(jsFScanner *self, sii_int in_token)
{
    SII_ASSERT(in_token == self->fPrevToken);

    jsFScanner_AddFollowingToken(self, in_token);
    jsFScanner_AddFollowingToken(self, jsFParser_SYM_SEMI);
}

sii_bool
jsFScanner_StartRegExp(jsFScanner *self)
{
    sii_int ret;

    jsFScanner_SetStateProc(self, jsFScanner_ParseRegExp);
    jsFScanner_SetMinorState(self, jsFScanner_REGEXPLITERAL_INITIAL);
    jsFScanner_ResetBuffer(self);
    self->fRegExpPatternLength = 0;

    ret = jsFScanner_CallStateProc(self, self->fRegExpFirstChar);
    SII_ASSERT(ret != jsFParser_TOKEN_REGEXPLITERAL);
    if (ret == jsFScanner_ACTION_REJECT) {
        jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_InvalidRegExp);
        return sii_false;
    }

    return sii_true;
}

static sii_int
jsFScanner_CallStateProc(jsFScanner *self, sii_int in_nextch)
{
    sii_int ret;

    ret = (*self->fStateProc)(self, in_nextch);

    switch (ret) {
    case jsFScanner_ACTION_PROCEED:
        jsFScanner_PushChar(self, sii_reinterpret_cast(sii_wchar, in_nextch));
        break;
    case jsFScanner_ACTION_PROCEED_IGNORE:
    case jsFScanner_ACTION_ACCEPT_IGNORE:
    case jsFScanner_ACTION_REJECT:
    case jsFScanner_ACTION_FATAL:
        break;
    default:
        /* ACCEPT */
        jsFScanner_ResetBuffer(self);
#ifdef SII_CONFIG_JS_DEBUG
		self->fAcceptedTokenLineNumber = self->fTokenStartLineNumber;
		self->fAcceptedTokenLinePos = self->fTokenStartLinePos;
#endif
        self->fPrevSeparatedByLineTerminator = self->fSeparatedByLineTerminator;
        self->fSeparatedByLineTerminator = sii_false;
        self->fPrevToken = ret;
        break;
    }

    return ret;
}

sii_bool
jsFScanner_EnsureBufferCapacity(jsFScanner *self)
{
    /* ensure we can put at least 2chars (escaped char + nextch) */
    if (self->fCurrentLength >= self->fBufferSize - 1) {
        if (!jsFScanner_ExtendBuffer(self)) {
            /* no memory */
            return sii_false;
        }
    }
    return sii_true;
}

sii_bool
jsFScanner_ScanChar(jsFScanner *self, sii_int in_nextch, sii_int *out_token, sii_bool *out_reject)
{
    sii_int ret, ret_i;

    *out_reject = sii_false;
    self->fLinePos++;
    ret = jsFScanner_CallStateProc(self, in_nextch);

    if (ret == jsFScanner_ACTION_PROCEED || ret == jsFScanner_ACTION_PROCEED_IGNORE) {
        return sii_true;
    } else if (ret == jsFScanner_ACTION_REJECT) {
        *out_reject = sii_true;
        return sii_true;
    } else if (ret == jsFScanner_ACTION_FATAL) {
        return sii_false;
    }

    jsFScanner_SetStateProc(self, jsFScanner_ParseInitial);
    if (ret != jsFScanner_ACTION_ACCEPT_IGNORE) {
        /* ACCEPT */
        /* OP_SLASHEQ is accepted as soon as it appeared. */
        if (ret == jsFParser_TOKEN_OP_SLASHEQ) {
            *out_token = ret;
            return sii_true;
        }
    }

    /* Call ParseInitial */
    ret_i = jsFScanner_CallStateProc(self, in_nextch);
    SII_ASSERT(ret_i == jsFScanner_ACTION_PROCEED || ret_i == jsFScanner_ACTION_PROCEED_IGNORE || ret_i == jsFScanner_ACTION_REJECT);
    if (ret_i == jsFScanner_ACTION_REJECT) {
        *out_reject = sii_true;
        return sii_true;
    }

    if (ret != jsFScanner_ACTION_ACCEPT_IGNORE) {
        /* ACCEPT */
        *out_token = ret;
        return sii_true;
    }

    SII_ASSERT(ret == jsFScanner_ACTION_ACCEPT_IGNORE);
    return sii_true;
}


/*
  State methods
  Describe ONLY state changes!
 */

/* state: STATE0 */
/* return value: ACTION_PROCEED, ACTION_PROCEED_IGNORE or ACTION_REJECT */
static sii_int
jsFScanner_ParseInitial(jsFScanner *self, sii_int in_nextch)
{

	self->fTokenStartLineNumber= self->fLineNumber;
	self->fTokenStartLinePos= self->fLinePos;

	
	if ((in_nextch != 0x0D) && (in_nextch != 0x0A))
		self->fStateLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_NONE;
	
    switch (in_nextch) {
    case '!':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState1);
        return jsFScanner_ACTION_PROCEED;
    case '%':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState4);
        return jsFScanner_ACTION_PROCEED;
    case '&':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState6);
        return jsFScanner_ACTION_PROCEED;
    case ')':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState9);
        return jsFScanner_ACTION_PROCEED;
    case '(':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState10);
        return jsFScanner_ACTION_PROCEED;
    case '+':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState11);
        return jsFScanner_ACTION_PROCEED;
    case '*':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState14);
        return jsFScanner_ACTION_PROCEED;
    case '-':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState16);
        return jsFScanner_ACTION_PROCEED;
    case ',':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState19);
        return jsFScanner_ACTION_PROCEED;
    case ';':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState20);
        return jsFScanner_ACTION_PROCEED;
    case ':':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState21);
        return jsFScanner_ACTION_PROCEED;
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState22);
        return jsFScanner_ACTION_PROCEED;
    case '?':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState25);
        return jsFScanner_ACTION_PROCEED;
    case '>':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState26);
        return jsFScanner_ACTION_PROCEED;
    case '[':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState32);
        return jsFScanner_ACTION_PROCEED;
    case ']':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState33);
        return jsFScanner_ACTION_PROCEED;
    case '^':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState34);
        return jsFScanner_ACTION_PROCEED;
    case 'c':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState36);
        return jsFScanner_ACTION_PROCEED;
    case 'b':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState52);
        return jsFScanner_ACTION_PROCEED;
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState57);
        return jsFScanner_ACTION_PROCEED;
    case 'd':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState66);
        return jsFScanner_ACTION_PROCEED;
    case 'f':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState88);
        return jsFScanner_ACTION_PROCEED;
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState108);
        return jsFScanner_ACTION_PROCEED;
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState124);
        return jsFScanner_ACTION_PROCEED;
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState130);
        return jsFScanner_ACTION_PROCEED;
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState136);
        return jsFScanner_ACTION_PROCEED;
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState142);
        return jsFScanner_ACTION_PROCEED;
    case 'w':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState158);
        return jsFScanner_ACTION_PROCEED;
    case 'v':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState166);
        return jsFScanner_ACTION_PROCEED;
    case '{':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState172);
        return jsFScanner_ACTION_PROCEED;
    case '}':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState173);
        return jsFScanner_ACTION_PROCEED;
    case '|':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState174);
        return jsFScanner_ACTION_PROCEED;
    case '~':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState177);
        return jsFScanner_ACTION_PROCEED;
    case '\'':
        jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseSingleStringLiteral);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '\"':
        jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseDoubleStringLiteral);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '/':
        jsFScanner_SetStateProc(self, jsFScanner_ParseSlash0);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '<':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLt);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '$':
    case '_':
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    case '\\':
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '0':
        jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_ZERO);
        jsFScanner_SetStateProc(self, jsFScanner_ParseNumericLiteral);
        return jsFScanner_ACTION_PROCEED;
    case '.':
        jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_FIRSTDOT);
        jsFScanner_SetStateProc(self, jsFScanner_ParseNumericLiteral);
        return jsFScanner_ACTION_PROCEED;
    default:
        if (jsFScanner_IsDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_INTPART);
            jsFScanner_SetStateProc(self, jsFScanner_ParseNumericLiteral);
            return jsFScanner_ACTION_PROCEED;
        } else if (jsutil_is_LineTerminator(in_nextch)) {
            /* whitespace containing LT */
			if (!((self->fStateLineTerminator == jsFScanner_LINE_TERMINATOR_STATE_CR) && (in_nextch == 0x0A)))				
			{									
				jsFScanner_NewLine(self);
            self->fSeparatedByLineTerminator = sii_true;
            jsFScanner_SetMinorState(self, jsFScanner_MINOR_INITIAL);
            jsFScanner_SetStateProc(self, jsFScanner_ParseWhiteSpace);
				self->fSeparatedByLineTerminator = sii_true;  

			}      

			switch (in_nextch)
			{
				case 0x0A:	self->fStateLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_LF;
							break;
				case 0x0D:  self->fStateLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_CR;
							break;
				default:   	self->fStateLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_NONE;
							break;
			}

            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else if (jsutil_is_WhiteSpace(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_MINOR_INITIAL);
            jsFScanner_SetStateProc(self, jsFScanner_ParseWhiteSpace);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else if (jsutil_is_IdentifierStart(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
            jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
            return jsFScanner_ACTION_PROCEED;
        } else if (jsFScanner_IsNullChar(in_nextch)) {
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else if (jsFScanner_IsEOF(in_nextch)) {
            jsFScanner_SetStateProc(self, jsFScanner_ParseEnd);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    }

    if (self->fPrevToken == jsFParser_TOKEN_OP_SLASH) {
        /* This char is possibly first char of RegExpLiteral (first char is already saved at ParseSlash0) */
        return jsFScanner_ACTION_PROCEED;
    }

    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_IlligalCharacter);
    return jsFScanner_ACTION_REJECT;
}

/* state: STATE1 */
/* matching: ! at 0 */
/* matching: != at 0 */
/* matching: !== at 0 */
static sii_int
jsFScanner_ParseState1(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState2);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_BANG;}
}

/* state: STATE2 */
/* matching: != at 1 */
/* matching: !== at 1 */
static sii_int
jsFScanner_ParseState2(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState3);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_BANGEQ;}
}

/* state: STATE3 */
/* matching: !== at 2 */
static sii_int
jsFScanner_ParseState3(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_BANGEQEQ;}
}

/* state: STATE4 */
/* matching: % at 0 */
/* matching: %= at 0 */
static sii_int
jsFScanner_ParseState4(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState5);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_PERCENT;}
}

/* state: STATE5 */
/* matching: %= at 1 */
static sii_int
jsFScanner_ParseState5(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_PERCENTEQ;}
}

/* state: STATE6 */
/* matching: & at 0 */
/* matching: && at 0 */
/* matching: &= at 0 */
static sii_int
jsFScanner_ParseState6(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '&':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState7);
        return jsFScanner_ACTION_PROCEED;
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState8);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_AMP;}
}

/* state: STATE7 */
/* matching: && at 1 */
static sii_int
jsFScanner_ParseState7(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_AMPAMP;}
}

/* state: STATE8 */
/* matching: &= at 1 */
static sii_int
jsFScanner_ParseState8(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_AMPEQ;}
}

/* state: STATE9 */
/* matching: ) at 0 */
static sii_int
jsFScanner_ParseState9(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_RPAREN;}
}

/* state: STATE10 */
/* matching: ( at 0 */
static sii_int
jsFScanner_ParseState10(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_LPAREN;}
}

/* state: STATE11 */
/* matching: ++ at 0 */
/* matching: + at 0 */
/* matching: += at 0 */
static sii_int
jsFScanner_ParseState11(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '+':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState12);
        return jsFScanner_ACTION_PROCEED;
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState13);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_PLUS;}
}

/* state: STATE12 */
/* matching: ++ at 1 */
static sii_int
jsFScanner_ParseState12(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {if (self->fSeparatedByLineTerminator) {return jsFParser_TOKEN_OP_LINETERMINATOR_PLUSPLUS;} else {return jsFParser_TOKEN_OP_PLUSPLUS;}}
}

/* state: STATE13 */
/* matching: += at 1 */
static sii_int
jsFScanner_ParseState13(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_PLUSEQ;}
}

/* state: STATE14 */
/* matching: * at 0 */
/* matching: *= at 0 */
static sii_int
jsFScanner_ParseState14(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState15);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_STAR;}
}

/* state: STATE15 */
/* matching: *= at 1 */
static sii_int
jsFScanner_ParseState15(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_STAREQ;}
}

/* state: STATE16 */
/* matching: -- at 0 */
/* matching: - at 0 */
/* matching: -= at 0 */
static sii_int
jsFScanner_ParseState16(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '-':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState17);
        return jsFScanner_ACTION_PROCEED;
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState18);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_MINUS;}
}

/* state: STATE17 */
/* matching: -- at 1 */
static sii_int
jsFScanner_ParseState17(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {if (self->fSeparatedByLineTerminator) {return jsFParser_TOKEN_OP_LINETERMINATOR_MINUSMINUS;} else {return jsFParser_TOKEN_OP_MINUSMINUS;}}
}

/* state: STATE18 */
/* matching: -= at 1 */
static sii_int
jsFScanner_ParseState18(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_MINUSEQ;}
}

/* state: STATE19 */
/* matching: , at 0 */
static sii_int
jsFScanner_ParseState19(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_COMMA;}
}

/* state: STATE20 */
/* matching: ; at 0 */
static sii_int
jsFScanner_ParseState20(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_SEMI;}
}

/* state: STATE21 */
/* matching: : at 0 */
static sii_int
jsFScanner_ParseState21(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_COLON;}
}

/* state: STATE22 */
/* matching: == at 0 */
/* matching: === at 0 */
/* matching: = at 0 */
static sii_int
jsFScanner_ParseState22(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState23);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_EQ;}
}

/* state: STATE23 */
/* matching: == at 1 */
/* matching: === at 1 */
static sii_int
jsFScanner_ParseState23(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState24);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_EQEQ;}
}

/* state: STATE24 */
/* matching: === at 2 */
static sii_int
jsFScanner_ParseState24(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_EQEQEQ;}
}

/* state: STATE25 */
/* matching: ? at 0 */
static sii_int
jsFScanner_ParseState25(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_QUESTION;}
}

/* state: STATE26 */
/* matching: > at 0 */
/* matching: >= at 0 */
/* matching: >> at 0 */
/* matching: >>> at 0 */
/* matching: >>= at 0 */
/* matching: >>>= at 0 */
static sii_int
jsFScanner_ParseState26(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState27);
        return jsFScanner_ACTION_PROCEED;
    case '>':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState28);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_GT;}
}

/* state: STATE27 */
/* matching: >= at 1 */
static sii_int
jsFScanner_ParseState27(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_GTEQ;}
}

/* state: STATE28 */
/* matching: >> at 1 */
/* matching: >>> at 1 */
/* matching: >>= at 1 */
/* matching: >>>= at 1 */
static sii_int
jsFScanner_ParseState28(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState29);
        return jsFScanner_ACTION_PROCEED;
    case '>':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState30);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_GTGT;}
}

/* state: STATE29 */
/* matching: >>= at 2 */
static sii_int
jsFScanner_ParseState29(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_GTGTEQ;}
}

/* state: STATE30 */
/* matching: >>> at 2 */
/* matching: >>>= at 2 */
static sii_int
jsFScanner_ParseState30(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState31);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_GTGTGT;}
}

/* state: STATE31 */
/* matching: >>>= at 3 */
static sii_int
jsFScanner_ParseState31(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_GTGTGTEQ;}
}

/* state: STATE32 */
/* matching: [ at 0 */
static sii_int
jsFScanner_ParseState32(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_LBRACKET;}
}

/* state: STATE33 */
/* matching: ] at 0 */
static sii_int
jsFScanner_ParseState33(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_RBRACKET;}
}

/* state: STATE34 */
/* matching: ^ at 0 */
/* matching: ^= at 0 */
static sii_int
jsFScanner_ParseState34(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState35);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_HAT;}
}

/* state: STATE35 */
/* matching: ^= at 1 */
static sii_int
jsFScanner_ParseState35(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_HATEQ;}
}

/* state: STATE36 */
/* matching: catch at 0 */
/* matching: continue at 0 */
/* matching: case at 0 */
/* matching: const at 0 */
static sii_int
jsFScanner_ParseState36(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState37);
        return jsFScanner_ACTION_PROCEED;
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState43);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE37 */
/* matching: catch at 1 */
/* matching: case at 1 */
static sii_int
jsFScanner_ParseState37(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState38);
        return jsFScanner_ACTION_PROCEED;
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState40);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE38 */
/* matching: case at 2 */
static sii_int
jsFScanner_ParseState38(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState39);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE39 */
/* matching: case at 3 */
static sii_int
jsFScanner_ParseState39(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_CASE;}
    }
}

/* state: STATE40 */
/* matching: catch at 2 */
static sii_int
jsFScanner_ParseState40(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'c':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState41);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE41 */
/* matching: catch at 3 */
static sii_int
jsFScanner_ParseState41(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'h':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState42);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE42 */
/* matching: catch at 4 */
static sii_int
jsFScanner_ParseState42(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_CATCH;}
    }
}

/* state: STATE43 */
/* matching: continue at 1 */
/* matching: const at 1 */
static sii_int
jsFScanner_ParseState43(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState44);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE44 */
/* matching: continue at 2 */
/* matching: const at 2 */
static sii_int
jsFScanner_ParseState44(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState45);
        return jsFScanner_ACTION_PROCEED;
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState47);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE45 */
/* matching: const at 3 */
static sii_int
jsFScanner_ParseState45(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState46);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE46 */
/* matching: const at 4 */
static sii_int
jsFScanner_ParseState46(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_VAR; /* TASK:78668 Treat 'const' as 'var' */}
    }
}

/* state: STATE47 */
/* matching: continue at 3 */
static sii_int
jsFScanner_ParseState47(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState48);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE48 */
/* matching: continue at 4 */
static sii_int
jsFScanner_ParseState48(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState49);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE49 */
/* matching: continue at 5 */
static sii_int
jsFScanner_ParseState49(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState50);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE50 */
/* matching: continue at 6 */
static sii_int
jsFScanner_ParseState50(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState51);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE51 */
/* matching: continue at 7 */
static sii_int
jsFScanner_ParseState51(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_CONTINUE;}
    }
}

/* state: STATE52 */
/* matching: break at 0 */
static sii_int
jsFScanner_ParseState52(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState53);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE53 */
/* matching: break at 1 */
static sii_int
jsFScanner_ParseState53(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState54);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE54 */
/* matching: break at 2 */
static sii_int
jsFScanner_ParseState54(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState55);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE55 */
/* matching: break at 3 */
static sii_int
jsFScanner_ParseState55(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'k':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState56);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE56 */
/* matching: break at 4 */
static sii_int
jsFScanner_ParseState56(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_BREAK;}
    }
}

/* state: STATE57 */
/* matching: else at 0 */
/* matching: export at 0 */
static sii_int
jsFScanner_ParseState57(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'x':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState58);
        return jsFScanner_ACTION_PROCEED;
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState63);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE58 */
/* matching: export at 1 */
static sii_int
jsFScanner_ParseState58(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'p':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState59);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE59 */
/* matching: export at 2 */
static sii_int
jsFScanner_ParseState59(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState60);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE60 */
/* matching: export at 3 */
static sii_int
jsFScanner_ParseState60(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState61);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE61 */
/* matching: export at 4 */
static sii_int
jsFScanner_ParseState61(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState62);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE62 */
/* matching: export at 5 */
static sii_int
jsFScanner_ParseState62(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_EXPORT;}
    }
}

/* state: STATE63 */
/* matching: else at 1 */
static sii_int
jsFScanner_ParseState63(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState64);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE64 */
/* matching: else at 2 */
static sii_int
jsFScanner_ParseState64(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState65);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE65 */
/* matching: else at 3 */
static sii_int
jsFScanner_ParseState65(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_ELSE;}
    }
}

/* state: STATE66 */
/* matching: delete at 0 */
/* matching: do at 0 */
/* matching: default at 0 */
/* matching: debugger at 0 */
/* matching: double at 0 */
static sii_int
jsFScanner_ParseState66(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState67);
        return jsFScanner_ACTION_PROCEED;
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState83);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE67 */
/* matching: delete at 1 */
/* matching: default at 1 */
/* matching: debugger at 1 */
static sii_int
jsFScanner_ParseState67(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'b':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState68);
        return jsFScanner_ACTION_PROCEED;
    case 'f':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState74);
        return jsFScanner_ACTION_PROCEED;
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState79);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE68 */
/* matching: debugger at 2 */
static sii_int
jsFScanner_ParseState68(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState69);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE69 */
/* matching: debugger at 3 */
static sii_int
jsFScanner_ParseState69(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'g':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState70);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE70 */
/* matching: debugger at 4 */
static sii_int
jsFScanner_ParseState70(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'g':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState71);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE71 */
/* matching: debugger at 5 */
static sii_int
jsFScanner_ParseState71(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState72);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE72 */
/* matching: debugger at 6 */
static sii_int
jsFScanner_ParseState72(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState73);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE73 */
/* matching: debugger at 7 */
static sii_int
jsFScanner_ParseState73(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_DEBUGGER;}
    }
}

/* state: STATE74 */
/* matching: default at 2 */
static sii_int
jsFScanner_ParseState74(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState75);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE75 */
/* matching: default at 3 */
static sii_int
jsFScanner_ParseState75(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState76);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE76 */
/* matching: default at 4 */
static sii_int
jsFScanner_ParseState76(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState77);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE77 */
/* matching: default at 5 */
static sii_int
jsFScanner_ParseState77(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState78);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE78 */
/* matching: default at 6 */
static sii_int
jsFScanner_ParseState78(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_DEFAULT;}
    }
}

/* state: STATE79 */
/* matching: delete at 2 */
static sii_int
jsFScanner_ParseState79(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState80);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE80 */
/* matching: delete at 3 */
static sii_int
jsFScanner_ParseState80(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState81);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE81 */
/* matching: delete at 4 */
static sii_int
jsFScanner_ParseState81(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState82);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE82 */
/* matching: delete at 5 */
static sii_int
jsFScanner_ParseState82(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_DELETE;}
    }
}

/* state: STATE83 */
/* matching: do at 1 */
/* matching: double at 1 */
static sii_int
jsFScanner_ParseState83(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState84);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_DO;}
    }
}

/* state: STATE84 */
/* matching: double at 2 */
static sii_int
jsFScanner_ParseState84(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'b':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState85);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE85 */
/* matching: double at 3 */
static sii_int
jsFScanner_ParseState85(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState86);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE86 */
/* matching: double at 4 */
static sii_int
jsFScanner_ParseState86(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState87);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE87 */
/* matching: double at 5 */
static sii_int
jsFScanner_ParseState87(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_DOUBLE;}
    }
}

/* state: STATE88 */
/* matching: finally at 0 */
/* matching: function at 0 */
/* matching: for at 0 */
/* matching: false at 0 */
static sii_int
jsFScanner_ParseState88(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState89);
        return jsFScanner_ACTION_PROCEED;
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState93);
        return jsFScanner_ACTION_PROCEED;
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState99);
        return jsFScanner_ACTION_PROCEED;
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState101);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE89 */
/* matching: false at 1 */
static sii_int
jsFScanner_ParseState89(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState90);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE90 */
/* matching: false at 2 */
static sii_int
jsFScanner_ParseState90(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState91);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE91 */
/* matching: false at 3 */
static sii_int
jsFScanner_ParseState91(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState92);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE92 */
/* matching: false at 4 */
static sii_int
jsFScanner_ParseState92(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_FALSE;}
    }
}

/* state: STATE93 */
/* matching: finally at 1 */
static sii_int
jsFScanner_ParseState93(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState94);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE94 */
/* matching: finally at 2 */
static sii_int
jsFScanner_ParseState94(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState95);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE95 */
/* matching: finally at 3 */
static sii_int
jsFScanner_ParseState95(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState96);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE96 */
/* matching: finally at 4 */
static sii_int
jsFScanner_ParseState96(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState97);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE97 */
/* matching: finally at 5 */
static sii_int
jsFScanner_ParseState97(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'y':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState98);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE98 */
/* matching: finally at 6 */
static sii_int
jsFScanner_ParseState98(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_FINALLY;}
    }
}

/* state: STATE99 */
/* matching: for at 1 */
static sii_int
jsFScanner_ParseState99(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState100);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE100 */
/* matching: for at 2 */
static sii_int
jsFScanner_ParseState100(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_FOR;}
    }
}

/* state: STATE101 */
/* matching: function at 1 */
static sii_int
jsFScanner_ParseState101(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState102);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE102 */
/* matching: function at 2 */
static sii_int
jsFScanner_ParseState102(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'c':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState103);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE103 */
/* matching: function at 3 */
static sii_int
jsFScanner_ParseState103(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState104);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE104 */
/* matching: function at 4 */
static sii_int
jsFScanner_ParseState104(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState105);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE105 */
/* matching: function at 5 */
static sii_int
jsFScanner_ParseState105(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState106);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE106 */
/* matching: function at 6 */
static sii_int
jsFScanner_ParseState106(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState107);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE107 */
/* matching: function at 7 */
static sii_int
jsFScanner_ParseState107(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_FUNCTION;}
    }
}

/* state: STATE108 */
/* matching: instanceof at 0 */
/* matching: if at 0 */
/* matching: import at 0 */
/* matching: in at 0 */
static sii_int
jsFScanner_ParseState108(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'f':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState109);
        return jsFScanner_ACTION_PROCEED;
    case 'm':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState110);
        return jsFScanner_ACTION_PROCEED;
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState115);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE109 */
/* matching: if at 1 */
static sii_int
jsFScanner_ParseState109(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_IF;}
    }
}

/* state: STATE110 */
/* matching: import at 1 */
static sii_int
jsFScanner_ParseState110(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'p':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState111);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE111 */
/* matching: import at 2 */
static sii_int
jsFScanner_ParseState111(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState112);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE112 */
/* matching: import at 3 */
static sii_int
jsFScanner_ParseState112(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState113);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE113 */
/* matching: import at 4 */
static sii_int
jsFScanner_ParseState113(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState114);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE114 */
/* matching: import at 5 */
static sii_int
jsFScanner_ParseState114(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_IMPORT;}
    }
}

/* state: STATE115 */
/* matching: instanceof at 1 */
/* matching: in at 1 */
static sii_int
jsFScanner_ParseState115(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState116);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_OP_IN;}
    }
}

/* state: STATE116 */
/* matching: instanceof at 2 */
static sii_int
jsFScanner_ParseState116(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState117);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE117 */
/* matching: instanceof at 3 */
static sii_int
jsFScanner_ParseState117(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState118);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE118 */
/* matching: instanceof at 4 */
static sii_int
jsFScanner_ParseState118(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState119);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE119 */
/* matching: instanceof at 5 */
static sii_int
jsFScanner_ParseState119(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'c':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState120);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE120 */
/* matching: instanceof at 6 */
static sii_int
jsFScanner_ParseState120(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState121);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE121 */
/* matching: instanceof at 7 */
static sii_int
jsFScanner_ParseState121(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState122);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE122 */
/* matching: instanceof at 8 */
static sii_int
jsFScanner_ParseState122(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'f':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState123);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE123 */
/* matching: instanceof at 9 */
static sii_int
jsFScanner_ParseState123(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_INSTANCEOF;}
    }
}

/* state: STATE124 */
/* matching: new at 0 */
/* matching: null at 0 */
static sii_int
jsFScanner_ParseState124(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState125);
        return jsFScanner_ACTION_PROCEED;
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState127);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE125 */
/* matching: new at 1 */
static sii_int
jsFScanner_ParseState125(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'w':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState126);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE126 */
/* matching: new at 2 */
static sii_int
jsFScanner_ParseState126(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_NEW;}
    }
}

/* state: STATE127 */
/* matching: null at 1 */
static sii_int
jsFScanner_ParseState127(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState128);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE128 */
/* matching: null at 2 */
static sii_int
jsFScanner_ParseState128(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState129);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE129 */
/* matching: null at 3 */
static sii_int
jsFScanner_ParseState129(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_NULL;}
    }
}

/* state: STATE130 */
/* matching: switch at 0 */
static sii_int
jsFScanner_ParseState130(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'w':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState131);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE131 */
/* matching: switch at 1 */
static sii_int
jsFScanner_ParseState131(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState132);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE132 */
/* matching: switch at 2 */
static sii_int
jsFScanner_ParseState132(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState133);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE133 */
/* matching: switch at 3 */
static sii_int
jsFScanner_ParseState133(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'c':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState134);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE134 */
/* matching: switch at 4 */
static sii_int
jsFScanner_ParseState134(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'h':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState135);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE135 */
/* matching: switch at 5 */
static sii_int
jsFScanner_ParseState135(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_SWITCH;}
    }
}

/* state: STATE136 */
/* matching: return at 0 */
static sii_int
jsFScanner_ParseState136(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState137);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE137 */
/* matching: return at 1 */
static sii_int
jsFScanner_ParseState137(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState138);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE138 */
/* matching: return at 2 */
static sii_int
jsFScanner_ParseState138(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState139);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE139 */
/* matching: return at 3 */
static sii_int
jsFScanner_ParseState139(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState140);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE140 */
/* matching: return at 4 */
static sii_int
jsFScanner_ParseState140(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'n':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState141);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE141 */
/* matching: return at 5 */
static sii_int
jsFScanner_ParseState141(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_RETURN;}
    }
}

/* state: STATE142 */
/* matching: this at 0 */
/* matching: typeof at 0 */
/* matching: throw at 0 */
/* matching: try at 0 */
/* matching: true at 0 */
static sii_int
jsFScanner_ParseState142(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'h':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState143);
        return jsFScanner_ACTION_PROCEED;
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState149);
        return jsFScanner_ACTION_PROCEED;
    case 'y':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState153);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE143 */
/* matching: this at 1 */
/* matching: throw at 1 */
static sii_int
jsFScanner_ParseState143(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState144);
        return jsFScanner_ACTION_PROCEED;
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState146);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE144 */
/* matching: this at 2 */
static sii_int
jsFScanner_ParseState144(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 's':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState145);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE145 */
/* matching: this at 3 */
static sii_int
jsFScanner_ParseState145(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_THIS;}
    }
}

/* state: STATE146 */
/* matching: throw at 2 */
static sii_int
jsFScanner_ParseState146(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState147);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE147 */
/* matching: throw at 3 */
static sii_int
jsFScanner_ParseState147(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'w':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState148);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE148 */
/* matching: throw at 4 */
static sii_int
jsFScanner_ParseState148(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_THROW;}
    }
}

/* state: STATE149 */
/* matching: try at 1 */
/* matching: true at 1 */
static sii_int
jsFScanner_ParseState149(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'y':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState150);
        return jsFScanner_ACTION_PROCEED;
    case 'u':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState151);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE150 */
/* matching: try at 2 */
static sii_int
jsFScanner_ParseState150(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_TRY;}
    }
}

/* state: STATE151 */
/* matching: true at 2 */
static sii_int
jsFScanner_ParseState151(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState152);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE152 */
/* matching: true at 3 */
static sii_int
jsFScanner_ParseState152(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_TRUE;}
    }
}

/* state: STATE153 */
/* matching: typeof at 1 */
static sii_int
jsFScanner_ParseState153(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'p':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState154);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE154 */
/* matching: typeof at 2 */
static sii_int
jsFScanner_ParseState154(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState155);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE155 */
/* matching: typeof at 3 */
static sii_int
jsFScanner_ParseState155(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState156);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE156 */
/* matching: typeof at 4 */
static sii_int
jsFScanner_ParseState156(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'f':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState157);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE157 */
/* matching: typeof at 5 */
static sii_int
jsFScanner_ParseState157(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_TYPEOF;}
    }
}

/* state: STATE158 */
/* matching: while at 0 */
/* matching: with at 0 */
static sii_int
jsFScanner_ParseState158(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState159);
        return jsFScanner_ACTION_PROCEED;
    case 'h':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState162);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE159 */
/* matching: with at 1 */
static sii_int
jsFScanner_ParseState159(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 't':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState160);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE160 */
/* matching: with at 2 */
static sii_int
jsFScanner_ParseState160(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'h':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState161);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE161 */
/* matching: with at 3 */
static sii_int
jsFScanner_ParseState161(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_WITH;}
    }
}

/* state: STATE162 */
/* matching: while at 1 */
static sii_int
jsFScanner_ParseState162(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState163);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE163 */
/* matching: while at 2 */
static sii_int
jsFScanner_ParseState163(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'l':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState164);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE164 */
/* matching: while at 3 */
static sii_int
jsFScanner_ParseState164(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'e':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState165);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE165 */
/* matching: while at 4 */
static sii_int
jsFScanner_ParseState165(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_WHILE;}
    }
}

/* state: STATE166 */
/* matching: var at 0 */
/* matching: void at 0 */
static sii_int
jsFScanner_ParseState166(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'a':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState167);
        return jsFScanner_ACTION_PROCEED;
    case 'o':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState169);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE167 */
/* matching: var at 1 */
static sii_int
jsFScanner_ParseState167(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'r':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState168);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE168 */
/* matching: var at 2 */
static sii_int
jsFScanner_ParseState168(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_VAR;}
    }
}

/* state: STATE169 */
/* matching: void at 1 */
static sii_int
jsFScanner_ParseState169(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'i':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState170);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE170 */
/* matching: void at 2 */
static sii_int
jsFScanner_ParseState170(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case 'd':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState171);
        return jsFScanner_ACTION_PROCEED;
    }

    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        /* ACCEPT */
        if (!jsFScanner_PrepareTokenIdentifier(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_IDENTIFIER;
    }
}

/* state: STATE171 */
/* matching: void at 3 */
static sii_int
jsFScanner_ParseState171(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    if (in_nextch == '\\') {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_IdentifierPart(in_nextch)) {
        jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseIdentifier);
        return jsFScanner_ACTION_PROCEED;
    } else {
        {return jsFParser_TOKEN_VOID;}
    }
}

/* state: STATE172 */
/* matching: { at 0 */
static sii_int
jsFScanner_ParseState172(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_LBRACE;}
}

/* state: STATE173 */
/* matching: } at 0 */
static sii_int
jsFScanner_ParseState173(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_SYM_RBRACE;}
}

/* state: STATE174 */
/* matching: | at 0 */
/* matching: || at 0 */
/* matching: |= at 0 */
static sii_int
jsFScanner_ParseState174(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState175);
        return jsFScanner_ACTION_PROCEED;
    case '|':
        jsFScanner_SetStateProc(self, jsFScanner_ParseState176);
        return jsFScanner_ACTION_PROCEED;
    }

    {return jsFParser_TOKEN_OP_BAR;}
}

/* state: STATE175 */
/* matching: |= at 1 */
static sii_int
jsFScanner_ParseState175(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_BAREQ;}
}

/* state: STATE176 */
/* matching: || at 1 */
static sii_int
jsFScanner_ParseState176(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_BARBAR;}
}

/* state: STATE177 */
/* matching: ~ at 0 */
static sii_int
jsFScanner_ParseState177(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */


    {return jsFParser_TOKEN_OP_TILDE;}
}


/* IDENTIFIER */

static sii_int
jsFScanner_ParseIdentifier(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (self->fMinorState) {
    case jsFScanner_IDENTIFIER_INITIAL:
        switch (in_nextch) {
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_ESCAPE0);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_IDENTIFIER_ESCAPE0:
        switch (in_nextch) {
        case 'u':
            jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_UNICODEESCAPE1);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        default:
            jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_IlligalCharacter);
            return jsFScanner_ACTION_REJECT;
        }
        break;
    case jsFScanner_IDENTIFIER_UNICODEESCAPE1:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            self->fEscapedChar = jsFScanner_CharToLong16(in_nextch);
            jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_UNICODEESCAPE2);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_IDENTIFIER_UNICODEESCAPE2:
    case jsFScanner_IDENTIFIER_UNICODEESCAPE3:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_AppendEscaped16(self, in_nextch);
            self->fMinorState++;
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_IDENTIFIER_UNICODEESCAPE:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_AppendEscaped16(self, in_nextch);
            if (self->fCurrentLength == 0) {
                if (!jsutil_is_IdentifierStart(self->fEscapedChar)) {
                    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_IlligalCharacter);
                    return jsFScanner_ACTION_REJECT;
                }
            } else {
                if (!jsutil_is_IdentifierPart(self->fEscapedChar)) {
                    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_IlligalCharacter);
                    return jsFScanner_ACTION_REJECT;
                }
            }
            jsFScanner_PushChar(self, self->fEscapedChar);
            jsFScanner_SetMinorState(self, jsFScanner_IDENTIFIER_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    }

    if (jsutil_is_IdentifierPart(in_nextch)) {
        return jsFScanner_ACTION_PROCEED;
    }

    if (!jsFScanner_PrepareTokenIdentifier(self))
        return jsFScanner_ACTION_FATAL;
    return jsFParser_TOKEN_IDENTIFIER;
}


/* NUMERICLITERAL */

static sii_int
jsFScanner_ParseNumericLiteral(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (self->fMinorState) {
    case jsFScanner_NUMERICLITERAL_INTPART:
        if (jsFScanner_IsDigit(in_nextch)) {
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == '.') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_DOT);
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == 'e' || in_nextch == 'E') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_EXP);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberInteger(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_ZERO:
        if (in_nextch == 'x' || in_nextch == 'X') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_HEXDIGIT);
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == '.') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_DOT);
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == 'e' || in_nextch == 'E') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_EXP);
            return jsFScanner_ACTION_PROCEED;
        } else if (jsFScanner_IsOctDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_OCTDIGIT);
            return jsFScanner_ACTION_PROCEED;
        } else if (jsFScanner_IsDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_INTPART);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberInteger(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_OCTDIGIT:
        if (jsFScanner_IsOctDigit(in_nextch)) {
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberInteger(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_HEXDIGIT:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            return jsFScanner_ACTION_PROCEED;
        } else {
            if(self->fCurrentLength <= 2) break;
            jsFScanner_PrepareTokenNumberInteger(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_FIRSTDOT:
        if (jsFScanner_IsDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_FLOATPART);
            return jsFScanner_ACTION_PROCEED;
        } else {
            return jsFParser_SYM_DOT;
        }
        break;
    case jsFScanner_NUMERICLITERAL_DOT:
        if (jsFScanner_IsDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_FLOATPART);
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == 'e' || in_nextch == 'E') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_EXP);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberFloat(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_FLOATPART:
        if (jsFScanner_IsDigit(in_nextch)) {
            return jsFScanner_ACTION_PROCEED;
        } else if (in_nextch == 'e' || in_nextch == 'E') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_EXP);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberFloat(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    case jsFScanner_NUMERICLITERAL_EXP:
        if (jsFScanner_IsDigit(in_nextch) || in_nextch == '+' || in_nextch == '-') {
            jsFScanner_SetMinorState(self, jsFScanner_NUMERICLITERAL_EXPPART);
            return jsFScanner_ACTION_PROCEED;
        }
        break;
    case jsFScanner_NUMERICLITERAL_EXPPART:
        if (jsFScanner_IsDigit(in_nextch)) {
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_PrepareTokenNumberFloat(self);
            return jsFParser_TOKEN_NUMERICLITERAL;
        }
        break;
    default:
        break;
    }

    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedToken);
    return jsFScanner_ACTION_REJECT;
}

/* STRINGLITERAL */

static sii_int
jsFScanner_ParseDoubleStringLiteral(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

 restart:
    switch (self->fMinorState) {
    case jsFScanner_STRINGLITERAL_INITIAL:
        switch (in_nextch) {
        case '\"':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_TERMINAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_BACKSLASH0);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_STRINGLITERAL_TERMINAL:
        if (!jsFScanner_PrepareTokenString(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_STRINGLITERAL;
        break;
    case jsFScanner_STRINGLITERAL_BACKSLASH0:
        switch (in_nextch) {
        case '\'':
        case '\"':
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED;
        case 'u':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_UNICODEESCAPE1);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED;
        case 'x':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_HEXESCAPE1);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED;
        case '0':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_NULLCHAR);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'b':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x08); /* \u0008 */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 't':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x09); /* \u0009 */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'n':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0A); /* \u000A */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'v':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0B); /* \u000B */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'f':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0C); /* \u000C */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'r':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0D); /* \u000D */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        default:
            if (in_nextch == 0x0d) { /* <CR> */
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_LTSEQ_CR);
                jsFScanner_NewLine(self);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else if (jsutil_is_LineTerminator(in_nextch)) {
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
                jsFScanner_NewLine(self);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else if (jsFScanner_IsOctDigit(in_nextch)) {
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_OCTALESCAPE1);
                self->fEscapedChar = jsFScanner_CharToLong8(in_nextch);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else {
                if (jsFScanner_IsEOF(in_nextch)) {
                    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput);
                    return jsFScanner_ACTION_REJECT;
                }
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
                return jsFScanner_ACTION_PROCEED;
            }
            break;
        }
        break;
    case jsFScanner_STRINGLITERAL_LTSEQ_CR:
        if (in_nextch == 0x0a) { /* <LF> */
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            /* [lookahead not in <LF>] */
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_NULLCHAR:
        if (jsFScanner_IsOctDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_OCTALESCAPE1);
            goto restart;
        } else {
            /* [lookahead not in DecimalDigit] */
            jsFScanner_PushChar(self, 0);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE1:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            self->fEscapedChar = jsFScanner_CharToLong16(in_nextch);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_UNICODEESCAPE2);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE2:
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE3:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_AppendEscaped16(self, in_nextch);
            self->fMinorState++;
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_BackToEscapeStart(self);
            jsFScanner_AppendEscaped16(self, in_nextch);
            jsFScanner_PushChar(self, self->fEscapedChar);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_STRINGLITERAL_HEXESCAPE1:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            self->fEscapedChar = jsFScanner_CharToLong16(in_nextch);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_HEXESCAPE);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_HEXESCAPE:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_BackToEscapeStart(self);
            jsFScanner_AppendEscaped16(self, in_nextch);
            jsFScanner_PushChar(self, self->fEscapedChar);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED;
        }
        break;
    case jsFScanner_STRINGLITERAL_OCTALESCAPE1:
    case jsFScanner_STRINGLITERAL_OCTALESCAPE2:
        if (jsFScanner_IsOctDigit(in_nextch)) {
            jsFScanner_AppendEscaped8(self, in_nextch);
            self->fMinorState++;
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, self->fEscapedChar);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_OCTALESCAPE:
        jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
        jsFScanner_PushChar(self, self->fEscapedChar);
        goto restart;
    default:
        SII_ASSERT(sii_false);
        break;
    }

    if (jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch)) {
        jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput);
        return jsFScanner_ACTION_REJECT;
    }

    return jsFScanner_ACTION_PROCEED;
}

static sii_int
jsFScanner_ParseSingleStringLiteral(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

 restart:
    switch (self->fMinorState) {
    case jsFScanner_STRINGLITERAL_INITIAL:
        switch (in_nextch) {
        case '\'':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_TERMINAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_BACKSLASH0);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_STRINGLITERAL_TERMINAL:
        if (!jsFScanner_PrepareTokenString(self))
            return jsFScanner_ACTION_FATAL;
        return jsFParser_TOKEN_STRINGLITERAL;
        break;
    case jsFScanner_STRINGLITERAL_BACKSLASH0:
        switch (in_nextch) {
        case '\'':
        case '\"':
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED;
        case 'u':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_UNICODEESCAPE1);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED;
        case 'x':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_HEXESCAPE1);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED;
        case '0':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_NULLCHAR);
            jsFScanner_InitEscapedChar(self);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'b':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x08); /* \u0008 */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 't':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x09); /* \u0009 */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'n':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0A); /* \u000A */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'v':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0B); /* \u000B */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'f':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0C); /* \u000C */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case 'r':
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, 0x0D); /* \u000D */
            return jsFScanner_ACTION_PROCEED_IGNORE;
        default:
            if (in_nextch == 0x0d) { /* <CR> */
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_LTSEQ_CR);
                jsFScanner_NewLine(self);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else if (jsutil_is_LineTerminator(in_nextch)) {
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
                jsFScanner_NewLine(self);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else if (jsFScanner_IsOctDigit(in_nextch)) {
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_OCTALESCAPE1);
                self->fEscapedChar = jsFScanner_CharToLong8(in_nextch);
                return jsFScanner_ACTION_PROCEED_IGNORE;
            } else {
                if (jsFScanner_IsEOF(in_nextch)) {
                    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput);
                    return jsFScanner_ACTION_REJECT;
                }
                jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
                return jsFScanner_ACTION_PROCEED;
            }
            break;
        }
        break;
    case jsFScanner_STRINGLITERAL_LTSEQ_CR:
        if (in_nextch == 0x0a) { /* <LF> */
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            /* [lookahead not in <LF>] */
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_NULLCHAR:
        if (jsFScanner_IsOctDigit(in_nextch)) {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_OCTALESCAPE1);
            goto restart;
        } else {
            /* [lookahead not in DecimalDigit] */
            jsFScanner_PushChar(self, 0);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE1:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            self->fEscapedChar = jsFScanner_CharToLong16(in_nextch);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_UNICODEESCAPE2);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE2:
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE3:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_AppendEscaped16(self, in_nextch);
            self->fMinorState++;
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_UNICODEESCAPE:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_BackToEscapeStart(self);
            jsFScanner_AppendEscaped16(self, in_nextch);
            jsFScanner_PushChar(self, self->fEscapedChar);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_STRINGLITERAL_HEXESCAPE1:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            self->fEscapedChar = jsFScanner_CharToLong16(in_nextch);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_HEXESCAPE);
            return jsFScanner_ACTION_PROCEED;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_HEXESCAPE:
        if (jsFScanner_IsHexDigit(in_nextch)) {
            jsFScanner_BackToEscapeStart(self);
            jsFScanner_AppendEscaped16(self, in_nextch);
            jsFScanner_PushChar(self, self->fEscapedChar);
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            return jsFScanner_ACTION_PROCEED;
        }
        break;
    case jsFScanner_STRINGLITERAL_OCTALESCAPE1:
    case jsFScanner_STRINGLITERAL_OCTALESCAPE2:
        if (jsFScanner_IsOctDigit(in_nextch)) {
            jsFScanner_AppendEscaped8(self, in_nextch);
            self->fMinorState++;
            return jsFScanner_ACTION_PROCEED_IGNORE;
        } else {
            jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
            jsFScanner_PushChar(self, self->fEscapedChar);
            goto restart;
        }
        break;
    case jsFScanner_STRINGLITERAL_OCTALESCAPE:
        jsFScanner_SetMinorState(self, jsFScanner_STRINGLITERAL_INITIAL);
        jsFScanner_PushChar(self, self->fEscapedChar);
        goto restart;
    default:
        SII_ASSERT(sii_false);
        break;
    }

    if (jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch)) {
        jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput);
        return jsFScanner_ACTION_REJECT;
    }

    return jsFScanner_ACTION_PROCEED;
}

static sii_int
jsFScanner_ParseWhiteSpace(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */
    else if (jsFScanner_IsEOF(in_nextch))
        return jsFScanner_ACTION_ACCEPT_IGNORE;

    if (jsutil_is_LineTerminator(in_nextch)) {
        /* whitespace containing LT */

 		if (!((self->fStateLineTerminator == jsFScanner_LINE_TERMINATOR_STATE_CR) && (in_nextch == 0x0A)))
 		{
 			jsFScanner_NewLine(self);
 		}		
 	
 		switch (in_nextch)
 		{
 		case 0x0A : self->fSeparatedByLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_LF;
 			break;
 		case 0x0D : self->fSeparatedByLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_CR;
 			break;					
 		default: self->fSeparatedByLineTerminator = jsFScanner_LINE_TERMINATOR_STATE_NONE;
 			break;
 			
 		}

        return jsFScanner_ACTION_PROCEED_IGNORE;
    } else if (jsutil_is_WhiteSpace(in_nextch)) {
        return jsFScanner_ACTION_PROCEED_IGNORE;
    }

    /* 7.9.1 Rules of Automatic Semicolon Insertion */
    if (self->fSeparatedByLineTerminator) {
        switch (self->fPrevToken) {
        case jsFParser_TOKEN_CONTINUE:
        case jsFParser_TOKEN_BREAK:
        case jsFParser_TOKEN_RETURN:
        case jsFParser_TOKEN_THROW:
            return jsFParser_SYM_SEMI;
        }
    }
    return jsFScanner_ACTION_ACCEPT_IGNORE;
}

/* SLASH0 */

static sii_int
jsFScanner_ParseSlash0(jsFScanner *self, sii_int in_nextch)
{
    switch (in_nextch) {
    case '/':
        jsFScanner_SetStateProc(self, jsFScanner_ParseSingleComment);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '*':
        jsFScanner_SetMinorState(self, jsFScanner_MULTILINECOMMENT_INITIAL);
        jsFScanner_SetStateProc(self, jsFScanner_ParseMultiComment);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '=':
        self->fRegExpFirstChar = sii_reint_cast(sii_wchar, in_nextch);
        return jsFParser_TOKEN_OP_SLASHEQ;
    default:
        /* OP_DIV or RegExp */
        SII_ASSERT(!jsFScanner_IsEOF(in_nextch));
        self->fRegExpFirstChar = sii_reint_cast(sii_wchar, in_nextch);
        return jsFParser_TOKEN_OP_SLASH;
    }
}


static sii_int
jsFScanner_ParseSingleComment(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch) || jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch))
        return jsFScanner_ACTION_ACCEPT_IGNORE; /* skip null character */

    return jsFScanner_ACTION_PROCEED_IGNORE;
}

/* MultiLineComment */

static sii_int
jsFScanner_ParseMultiComment(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch))
        return jsFScanner_ACTION_PROCEED_IGNORE; /* skip null character */

    switch (self->fMinorState) {
    case jsFScanner_MULTILINECOMMENT_INITIAL:
        if (in_nextch == '*') {
            jsFScanner_SetMinorState(self, jsFScanner_MULTILINECOMMENT_ASTERISK);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        }
        break;
    case jsFScanner_MULTILINECOMMENT_ASTERISK:
        switch (in_nextch) {
        case '/':
            jsFScanner_SetMinorState(self, jsFScanner_MULTILINECOMMENT_ASTERISKSLASH);
            return jsFScanner_ACTION_PROCEED_IGNORE;
        case '*':
            break;
        default:
            jsFScanner_SetMinorState(self, jsFScanner_MULTILINECOMMENT_INITIAL);
        }
        break;
    case jsFScanner_MULTILINECOMMENT_ASTERISKSLASH:
        /* ACCEPT */
        return jsFScanner_ACTION_ACCEPT_IGNORE;
    }

    if (jsutil_is_LineTerminator(in_nextch)) {
        jsFScanner_NewLine(self);
    } else if (jsFScanner_IsEOF(in_nextch)) {
        jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedEndOfInput);
        return jsFScanner_ACTION_REJECT;
    }

    return jsFScanner_ACTION_PROCEED_IGNORE;
}

/* LT */

static sii_int
jsFScanner_ParseLt(jsFScanner *self, sii_int in_nextch)
{
    switch (in_nextch) {
    case '!':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLtBang);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLtEq);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    case '<':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLtLt);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    default:
        return jsFParser_TOKEN_OP_LT;
    }
}

static sii_int
jsFScanner_ParseLtBang(jsFScanner *self, sii_int in_nextch)
{
    switch (in_nextch) {
    case '-':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLtBangMinus);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    default:
        jsFScanner_AddFollowingToken(self, jsFParser_TOKEN_OP_BANG);
        return jsFParser_TOKEN_OP_LT;
    }
}

static sii_int
jsFScanner_ParseLtBangMinus(jsFScanner *self, sii_int in_nextch)
{
    switch (in_nextch) {
    case '-':
        jsFScanner_SetStateProc(self, jsFScanner_ParseHtmlComment);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    default:
        jsFScanner_AddFollowingToken(self, jsFParser_TOKEN_OP_MINUS);
        jsFScanner_AddFollowingToken(self, jsFParser_TOKEN_OP_BANG);
        return jsFParser_TOKEN_OP_LT;
    }
}

static sii_int
jsFScanner_ParseLtLt(jsFScanner *self, sii_int in_nextch)
{
    switch (in_nextch) {
    case '=':
        jsFScanner_SetStateProc(self, jsFScanner_ParseLtLtEq);
        return jsFScanner_ACTION_PROCEED_IGNORE;
    default:
        return jsFParser_TOKEN_OP_LTLT;
    }
}

static sii_int
jsFScanner_ParseLtEq(jsFScanner *self, sii_int in_nextch)
{
    return jsFParser_TOKEN_OP_LTEQ;
}

static sii_int
jsFScanner_ParseLtLtEq(jsFScanner *self, sii_int in_nextch)
{
    return jsFParser_TOKEN_OP_LTLTEQ;
}

/* HTML comment */

static sii_int
jsFScanner_ParseHtmlComment(jsFScanner *self, sii_int in_nextch)
{
    if (jsFScanner_IsNullChar(in_nextch) || jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch))
        return jsFScanner_ACTION_ACCEPT_IGNORE; /* skip null character */

    return jsFScanner_ACTION_PROCEED_IGNORE;
}

static sii_int
jsFScanner_ParseRegExp(jsFScanner *self, sii_int in_nextch)
{
    sii_bool retry, valid;

    switch (self->fMinorState) {
    case jsFScanner_REGEXPLITERAL_INITIAL:
        switch (in_nextch) {
        case '\\':
            jsFScanner_SetMinorState(self, jsFScanner_REGEXPLITERAL_BACKSLASH0);
            break;
        case '/':
            if (jsFScanner_IsValidRegExpLiteral(self, &retry)) {
                jsFScanner_SetMinorState(self, jsFScanner_REGEXPLITERAL_SLASH);
            } else {
                if (retry) {
                    return jsFScanner_ACTION_PROCEED;
                } else {
                    jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_InvalidRegExp);
                    return jsFScanner_ACTION_REJECT;
                }
            }
            break;
        default:
            if (jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch)) {
                jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnterminatedRegExpLiteral);
                return jsFScanner_ACTION_REJECT;
            }
            break;
        }
        break;
    case jsFScanner_REGEXPLITERAL_BACKSLASH0:
        jsFScanner_SetMinorState(self, jsFScanner_REGEXPLITERAL_INITIAL);
        if (jsFScanner_IsEOF(in_nextch) || jsutil_is_LineTerminator(in_nextch)) {
            jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_UnterminatedRegExpLiteral);
            return jsFScanner_ACTION_REJECT;
        }
        break;
    case jsFScanner_REGEXPLITERAL_SLASH:
        self->fRegExpPatternLength = self->fCurrentLength;
        if (!jsutil_is_IdentifierPart(in_nextch)) {
            if (!jsFScanner_PrepareTokenRegExp(self, &valid))
                return jsFScanner_ACTION_FATAL;
            if (!valid) {
                jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_InvalidRegExp);
                return jsFScanner_ACTION_REJECT;
            }
            return jsFParser_TOKEN_REGEXPLITERAL;
        }
        jsFScanner_SetMinorState(self, jsFScanner_REGEXPLITERAL_FLAG);
        break;
    case jsFScanner_REGEXPLITERAL_FLAG:
        if (!jsutil_is_IdentifierPart(in_nextch)) {
            if (!jsFScanner_PrepareTokenRegExp(self, &valid))
                return jsFScanner_ACTION_FATAL;
            if (!valid) {
                jsFParser_SetErrorMessage(self->fParser, SII_VCID_JSERRMSGID_SyntaxError_IlligalCharacter);
                return jsFScanner_ACTION_REJECT;
            }
            return jsFParser_TOKEN_REGEXPLITERAL;
        }
    }

    return jsFScanner_ACTION_PROCEED;
}

static sii_int
jsFScanner_ParseEnd(jsFScanner *self, sii_int in_nextch)
{
    /* Emit null character (for bison) */
    return 0;
}
