/*
	jsparse.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSPARSE_H
#define SLIM_JSPARSE_H

SLIM_BEGIN_C_LINKAGE

#define TJSTTABLE_HASH_MAX 128

struct TJSParseTransTable_ {
	slim_byte fState;
	slim_byte fSymbol;
	slim_byte fNextState;
	slim_byte fNextHash;
};
typedef struct TJSParseTransTable_ TJSParseTransTable;

/* token type */

#define JS_RTYPE_STATEMENT			0x00000001
#define JS_RTYPE_EXPRESSION			0x00000002
/* #define JS_RTYPE_UNARYOPERATOR		0x00000004*/
#define JS_RTYPE_BINARYOPERATOR		0x00000008
#define JS_RTYPE_PREOPERATOR		0x00000010
#define JS_RTYPE_POSTOPERATOR		0x00000020
#define JS_RTYPE_COMMENT			0x00000040
#define JS_RTYPE_LEFTPARE			0x00000080
#define JS_RTYPE_RIGHTPARE			0x00000100
#define JS_RTYPE_MIDDLEPARE			0x00000200
#define JS_RTYPE_NEEDTERMPARE		0x00000400
#define JS_RTYPE_ASSIGN				0x00000800
#define JS_RTYPE_PREASSIGN			0x00001000
#define JS_RTYPE_CONSTANT			0x00002000
#define JS_RTYPE_OPERAND			0x00004000

#define JS_RTYPE_UNARYOPERATOR	(JS_RTYPE_PREOPERATOR | JS_RTYPE_POSTOPERATOR)
#define JS_RTYPE_OPERATOR	(JS_RTYPE_BINARYOPERATOR | JS_RTYPE_UNARYOPERATOR)
#define JS_RTYPE_EXPRPART	(JS_RTYPE_EXPRESSION | JS_RTYPE_OPERATOR | JS_RTYPE_LEFTPARE | JS_RTYPE_RIGHTPARE | JS_RTYPE_MIDDLEPARE)
#define JS_RTYPE_TERMSTART	(JS_RTYPE_EXPRESSION | JS_RTYPE_PREOPERATOR | JS_RTYPE_LEFTPARE)
#define JS_RTYPE_TERMEND	(JS_RTYPE_EXPRESSION | JS_RTYPE_POSTOPERATOR | JS_RTYPE_RIGHTPARE)
#define JS_RTYPE_NEEDTERM	(JS_RTYPE_BINARYOPERATOR | JS_RTYPE_PREOPERATOR | JS_RTYPE_NEEDTERMPARE)

/* structures for TJSFunction */

#define TJSCode_IsBinaryOperator(tp) (cSlim_JSOPRTR_Precedence[tp][2] & JS_RTYPE_BINARYOPERATOR)
#define TJSCode_IsUnaryOperator(tp) (cSlim_JSOPRTR_Precedence[tp][2] & JS_RTYPE_UNARYOPERATOR)
#define TJSCode_IsPreOperator(tp) (cSlim_JSOPRTR_Precedence[tp][2] & JS_RTYPE_PREOPERATOR)
#define TJSCode_IsPostOperator(tp) (cSlim_JSOPRTR_Precedence[tp][2] & JS_RTYPE_POSTOPERATOR)
#define TJSCode_IsAssign(tp) (cSlim_JSOPRTR_Precedence[tp][2] & (JS_RTYPE_PREASSIGN | JS_RTYPE_ASSIGN))
#define TJSCode_IsConstant(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_CONSTANT)

extern SLIM_ROM slim_int cSlim_JSOPRTR_Precedence[][3];

struct TJSCodeLinearArray_ {
	TLinearArray fBase;
};

#define TJSCodeLinearArray_VisitAt(self, index, visit) (TLinearArray_VisitAt(&(self)->fBase, (index), (visit)))

struct TJSCodeArray_ {
	TSpecFastArray fBase;
	slim_int fNest; /* The nest level of switch statements. */
	slim_int fInhibitConsOptLen;
};

#define TJSCodeArray_VisitAt(self,index,visit) ((TJSCode*)TSpecFastArray_VisitAt(&(self)->fBase,(index),(visit)))

/* TJSFunction */

#define JS_FUNCTION_FLAG_ARRAY_OPTIMIZED 0x00000001
#define JS_FUNCTION_FLAG_LINEARARRAY 0x00000002
#define JS_FUNCTION_FLAG_DONTUSEHASH	0x00000004
#define JS_FUNCTION_FLAG_USE_WITH		0x00000008
#define JS_FUNCTION_FLAG_USE_CATCH		0x00000010
#define JS_FUNCTION_FLAG_HIDE_SOURCE	0x00000020 /* for function.toString() */
#define JS_FUNCTION_FLAG_USE_LAST_VALUE	0x00000040 /* for eval */
#define JS_FUNCTION_FLAG_INHIBIT_RETURN	0x00000080 /* for global, eval */
#define JS_FUNCTION_FLAG_BINARY			0x00000100 /* input is binary */
#define JS_FUNCTION_FLAG_GC_NOLOCK		0x00000200
#define JS_FUNCTION_FLAG_HAS_OBJ		0x00000400

#define TJSFunction_Delete(self) TJSFunction_Use(self, -1);
#define TJSFunction_ArgUnlock(self) {js_handle_unlock((js_handle)(self));}
#define TJSFunction_LocalUnlock(self) {js_handle_unlock((js_handle)(self));}
#define TJSFunction_FunctionUnlock(self) {js_handle_unlock((js_handle)(self));}
#define TJSFunction_ArgUnlocate(self) {js_handle_unlocate((js_handle)(self));}
#define TJSFunction_LocalUnlocate(self) {js_handle_unlocate((js_handle)(self));}
#define TJSFunction_FunctionUnlocate(self) {js_handle_unlocate((js_handle)(self));}

#define TJSFunction_VisitAt(self, index, visit) (SLIM_ASSERT((visit)->fLength > 0), \
	(((visit)->fLinear) ? \
	 (TJSCodeLinearArray_VisitAt((TJSCodeLinearArray *)((visit)->fArray), (index), &(visit)->u.LinearArrayVisit)) : \
	 (TJSCodeArray_VisitAt((TJSCodeArray *)((visit)->fArray), (index), &(visit)->u.ArrayVisit)) \
	))

#ifdef JS_CONFIG_CONSOLE

#define TJSString_FormatTJSToken(buf, cookie, vp) TJSString_FormatTJSCode(buf, cookie, slim_nil, vp)

#else /* JS_CONFIG_CONSOLE */

#define TJSFunction_Display(classe,func) {}
#define TJSString_FormatTJSCode(self, inout_cookie, in_function, in_v) (slim_true)
#define TJSString_FormatTJSToken(buf, cookie, vp) (slim_true)

#endif /* JS_CONFIG_CONSOLE */

SLIM_END_C_LINKAGE

#endif /* SLIM_JSPARSE_H */
