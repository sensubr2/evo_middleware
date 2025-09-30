/*
	jsparse.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

extern SLIM_ROM TJSParseTransTable g_js_ttable[];

#define JSPARSE_TTABLE_HASH(st, sm) ((st ^ sm) & (TJSTTABLE_HASH_MAX - 1))

#define JSCODEARRAY_MAX_ALOG (24)
#define JSCODEARRAY_MAX_ADDR (1 << JSCODEARRAY_MAX_ALOG)
#define JSCODEARRAY_MAX_NEST (1 << 8)

#define TJSCodeArray_GetItem(self,index,item) (TSpecFastArray_GetItem(&(self)->fBase,(index),(item)))
#define TJSCodeArray_BeginVisit(self,index,visit) (TSpecFastArray_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSCodeArray_EndVisit(self,visit) (TSpecFastArray_EndVisit(&(self)->fBase,(visit)))
#define TJSCodeArray_InitializeX(self) (TSpecFastArray_Initialize(&(self)->fBase,sizeof(TJSCode)))
#define TJSCodeArray_Finalize(self) {TSpecFastArray_Finalize(&(self)->fBase);}
#define TJSCodeArray_MakeEmpty(self) {TSpecFastArray_MakeEmpty(&(self)->fBase);}
#define TJSCodeArray_IsEmpty(self) (TSpecFastArray_IsEmpty(&(self)->fBase))
#define TJSCodeArray_Length(self) (TSpecFastArray_Length(&(self)->fBase))
static slim_int TJSCodeArray_Append(TJSCodeArray *self, TJSCode *in_item);
#define TJSCodeArray_AppendX(self,item) (TSpecFastArray_Append(&(self)->fBase,(item)))
#define TJSCodeArray_RemoveLast(self) (TSpecFastArray_RemoveLast(&(self)->fBase))
#define TJSCodeArray_SetItem(self,index,item) (TSpecFastArray_SetItem(&(self)->fBase,(index),(item)))
#define TJSCodeArray_LockItem(self,index) ((TJSCode*)TSpecFastArray_LockItem(&(self)->fBase,(index)))
#define TJSCodeArray_UnlockItem(self,index) (TSpecFastArray_UnlockItem(&(self)->fBase,(index)))
#define TJSCodeArray_LocateItem(self,index) ((TJSCode*)TSpecFastArray_LocateItem(&(self)->fBase,(index)))
#define TJSCodeArray_UnlocateItem(self,index) (TSpecFastArray_UnlocateItem(&(self)->fBase,(index)))
#define TJSCodeArray_Move(dst, src) {slim_memcpy(dst, src, sizeof(TJSCodeArray));}

#define TJSCodeArray_Nest(self) ((self)->fNest)
#define TJSCodeArray_OffsetAddr(self) ((self)->fNest << JSCODEARRAY_MAX_ALOG)
#define TJSCodeArray_Addr(self) (TJSCodeArray_OffsetAddr(self) + TJSCodeArray_Length(self))

struct TJSLabel_ {
	slim_int fAddr;
};
typedef struct TJSLabel_ TJSLabel;

struct TJSLabelArray_ {
	TSpecArray fBase;
};
typedef struct TJSLabelArray_ TJSLabelArray;

#define TJSLabelArray_Initialize(self) (TSpecArray_Initialize(&(self)->fBase,sizeof(TJSLabel)))
#define TJSLabelArray_Finalize(self) {TSpecArray_Finalize(&(self)->fBase);}
#define TJSLabelArray_MakeEmpty(self) {TSpecArray_MakeEmpty(&(self)->fBase);}
#define TJSLabelArray_IsEmpty(self) (TSpecArray_IsEmpty(&(self)->fBase))
#define TJSLabelArray_Length(self) (TSpecArray_Length(&(self)->fBase))
#define TJSLabelArray_Append(self,item) (TSpecArray_Append(&(self)->fBase,(item)))
#define TJSLabelArray_RemoveLast(self) (TSpecArray_RemoveLast(&(self)->fBase))
#define TJSLabelArray_GetItem(self,index,item) (TSpecArray_GetItem(&(self)->fBase,(index),(item)))
#define TJSLabelArray_SetItem(self,index,item) (TSpecArray_SetItem(&(self)->fBase,(index),(item)))
#define TJSLabelArray_LockItem(self,index) ((TJSLabel*)TSpecArray_LockItem(&(self)->fBase,(index)))
#define TJSLabelArray_UnlockItem(self,index) (TSpecArray_UnlockItem(&(self)->fBase,(index)))
#define TJSLabelArray_LocateItem(self,index) ((TJSLabel*)TSpecArray_LocateItem(&(self)->fBase,(index)))
#define TJSLabelArray_UnlocateItem(self,index) (TSpecArray_UnlocateItem(&(self)->fBase,(index)))

#define TJSLabelArray_BeginVisit(self,index,visit) (TSpecArray_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSLabelArray_EndVisit(self,visit) (TSpecArray_EndVisit(&(self)->fBase,(visit)))
#define TJSLabelArray_VisitAt(self,index,visit) ((TJSLabel*)TSpecArray_VisitAt(&(self)->fBase,(index),(visit)))

/* for TJSParse.fExprState */
#define	JS_PSTATE_NORMAL		0x00000000
#define	JS_PSTATE_IGNORECOMMA	0x00000001	/* f(x, y, z) */
#define	JS_PSTATE_NOCOMMA		0x00000002	/* var x, y, z */
#define JS_PSTATE_NOIN			0x00000004
#define JS_PSTATE_ENDOFEXPR		0x00000008

/* for TJSParseState.fLRState */
enum {
	JS_LRS_ERROR = 0,
	JS_LRS_STATEMENT_0,
	JS_LRS_STATEMENTLIST_0,
	JS_LRS_STATEMENTLIST_SL_1,
	JS_LRS_BLOCK_1,
	JS_LRS_VARIABLESTATEMENT_1,
	JS_LRS_VDL_VDL_2,
	JS_LRS_EXPRESSIONSTATEMENT_0,
	JS_LRS_LABELLEDSTATEMENT_2,
	JS_LRS_IFSTATEMENT_1,
	JS_LRS_IFSTATEMENT_2,
	JS_LRS_IFSTATEMENT_3,
	JS_LRS_IFSTATEMENT_4,
	JS_LRS_IFSTATEMENT_6,
	JS_LRS_DOSTATEMENT_1,
	JS_LRS_DOSTATEMENT_2,
	JS_LRS_DOSTATEMENT_3,
	JS_LRS_DOSTATEMENT_4,
	JS_LRS_DOSTATEMENT_5,
	JS_LRS_WHILESTATEMENT_1,
	JS_LRS_WHILESTATEMENT_2,
	JS_LRS_WHILESTATEMENT_3,
	JS_LRS_WHILESTATEMENT_4,
	JS_LRS_WITHSTATEMENT_1,
	JS_LRS_WITHSTATEMENT_2,
	JS_LRS_WITHSTATEMENT_3,
	JS_LRS_WITHSTATEMENT_4,
	JS_LRS_TRYSTATEMENT_1,
	JS_LRS_TRYSTATEMENT_2,
	JS_LRS_TRYSTATEMENT_3,
	JS_LRS_TRYSTATEMENT_4,
	JS_LRS_TRYSTATEMENT_5,
	JS_LRS_TRYSTATEMENT_6,
	JS_LRS_TRYSTATEMENT_7,
	JS_LRS_TRYSTATEMENT_8,
	JS_LRS_TRYSTATEMENT_9,
	JS_LRS_TRYSTATEMENT_10,
	JS_LRS_TRYSTATEMENT_12,
	JS_LRS_TRYSTATEMENT_13,
	JS_LRS_TRYSTATEMENT_14,
	JS_LRS_FORSTATEMENT_1,
	JS_LRS_FORSTATEMENT_2,
	JS_LRS_FORSTATEMENT_3,
	JS_LRS_FORSTATEMENT_5A,
	JS_LRS_FORSTATEMENT_6,
	JS_LRS_FORSTATEMENT_7,
	JS_LRS_FORSTATEMENT_8,
	JS_LRS_FORSTATEMENT_9,
	JS_LRS_FORSTATEMENT_10,
	JS_LRS_FORSTATEMENT_11,
	JS_LRS_THROWSTATEMENT_1,
	JS_LRS_FORINSTATEMENT_6,
	JS_LRS_FORINSTATEMENT_6A,
	JS_LRS_FORINSTATEMENT_7,
	JS_LRS_FORINSTATEMENT_8,
	JS_LRS_FORINSTATEMENT_9,
	JS_LRS_SWITCHSTATEMENT_1,
	JS_LRS_SWITCHSTATEMENT_2,
	JS_LRS_SWITCHSTATEMENT_3,
	JS_LRS_SWITCHSTATEMENT_4,
	JS_LRS_CCS_0,
	JS_LRS_CB_1,
	JS_LRS_CB_3,
	JS_LRS_CC_1,
	JS_LRS_CC_2,
	JS_LRS_DC_1,
	JS_LRS_FUNCTIONSTATEMENT_1,
	JS_LRS_STATEMENTLIST_S_1R,		/* R represents 'reduction' */
	JS_LRS_STATEMENTLIST_SL_2R,
	JS_LRS_BLOCK_2R,
	JS_LRS_BLOCK_3R,
	JS_LRS_VARIABLESTATEMENT_2R,
	JS_LRS_VARIABLESTATEMENT_3R,
	JS_LRS_VDL_VD_1R,
	JS_LRS_VDL_VDL_3R,
	JS_LRS_VD_1R,
	JS_LRS_EMPTYSTATEMENT_1R,
	JS_LRS_EXPRESSIONSTATEMENT_1R,
	JS_LRS_EXPRESSIONSTATEMENT_2R,
	JS_LRS_LABELLEDSTATEMENT_3R,
	JS_LRS_IFSTATEMENT_5R,
	JS_LRS_IFSTATEMENT_7R,
	JS_LRS_DOSTATEMENT_6R,
	JS_LRS_DOSTATEMENT_7R,
	JS_LRS_WHILESTATEMENT_5R,
	JS_LRS_CONTINUESTATEMENT_1R,
	JS_LRS_CONTINUESTATEMENT_2R,
	JS_LRS_CONTINUESTATEMENT_3R,
	JS_LRS_BREAKSTATEMENT_1R,
	JS_LRS_BREAKSTATEMENT_2R,
	JS_LRS_BREAKSTATEMENT_3R,
	JS_LRS_RETURNSTATEMENT_1R,
	JS_LRS_RETURNSTATEMENT_2R,
	JS_LRS_RETURNSTATEMENT_3R,
	JS_LRS_WITHSTATEMENT_5R,
	JS_LRS_TRYSTATEMENT_11R,
	JS_LRS_TRYSTATEMENT_15R,
	JS_LRS_THROWSTATEMENT_2R,
	JS_LRS_THROWSTATEMENT_3R,
	JS_LRS_FORSTATEMENT_4R,
	JS_LRS_FORSTATEMENT_5R,
	JS_LRS_FORSTATEMENT_12R,
	JS_LRS_FORINSTATEMENT_10R,
	JS_LRS_CB_5R,
	JS_LRS_CC_3R,
	JS_LRS_CC_4R,
	JS_LRS_DC_2R,
	JS_LRS_DC_3R,
	JS_LRSS
};

#define JS_LRS_REDUCTION JS_LRS_STATEMENTLIST_S_1R

/* The structures for parsing */

struct TJSParse_ {
	TJSFunction	fFunction;	/* The parsed function */
	TJSLexArray	*fLexArray;
	TArrayVisit fVisit;
	slim_int	fLen;	/* rest length */
	slim_int fCurrentLine;
	slim_bool	fFlagLT;
	slim_int	fExprState;
	TJSClass *fClass;
	TJSToken *fLastToken;
};
typedef struct TJSParse_ TJSParse;

#define TJSParse_CheckError(self) (TJSLexArray_CheckError((self)->fLexArray))
#define TJSParse_GetError(self) (TJSLexArray_Error((self)->fLexArray))
#define TJSParse_CheckEnableAutoSemicolon(self) (TJSThread_CheckEnableAutoSemicolon((self)->fLexArray->fThread))

/* TJSParseState::fStateFlag */
#define JS_PSTATE_FLAG_CODEARRAY_VALID 0x00000001

struct TJSParseState_ {
	slim_int	fLRState;
	slim_int	fSymbol;
	TJSToken fVal;
	slim_int	fLabel1;
	slim_int	fLabel2;
	slim_int fDefaultLine; /* for debug only */
	TJSCodeArray	fCode;
	slim_int	fLen1;
	slim_int	fLen2;
	slim_int fStateFlag;
};
typedef struct TJSParseState_ TJSParseState;

struct TJSParseStack_ {
	TJSSpecStack fBase;
};
typedef struct TJSParseStack_ TJSParseStack;

#define TJSParseStack_Initialize(self) (TJSSpecStack_Initialize(&(self)->fBase, sizeof(TJSParseState)))
#define TJSParseStack_Finalize(self) {TJSSpecStack_Finalize(&(self)->fBase);}
#define TJSParseStack_Length(self) (TJSSpecStack_Length(&(self)->fBase))
#define TJSParseStack_Append(self, item) (TJSSpecStack_Append(&(self)->fBase, (item)))
#define TJSParseStack_RemoveLast(self) (TJSSpecStack_RemoveLast(&(self)->fBase))
#define TJSParseStack_LockItem(self, i) (TJSSpecStack_LockItem(&(self)->fBase, (i)))
#define TJSParseStack_UnlockItem(self, i) (TJSSpecStack_UnlockItem(&(self)->fBase, (i)))
#define TJSParseStack_LocateItem(self, i) (TJSSpecStack_LocateItem(&(self)->fBase, (i)))
#define TJSParseStack_UnlocateItem(self, i) (TJSSpecStack_UnlocateItem(&(self)->fBase, (i)))

#define TJSParseStack_BeginVisit(self,index,visit) (TJSSpecStack_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSParseStack_EndVisit(self,visit) (TJSSpecStack_EndVisit(&(self)->fBase,(visit)))
#define TJSParseStack_VisitAt(self,index,visit) (TJSSpecStack_VisitAt(&(self)->fBase,(index),(visit)))

#define TJSParseStack_Push(self, item) ((TJSParseState *)TJSSpecStack_Push(&(self)->fBase, item))
#define TJSParseStack_Pop(self) ((TJSParseState *)TJSSpecStack_Pop(&(self)->fBase))
#define TJSParseStack_PeekTop(self) ((TJSParseState *)TJSSpecStack_PeekTop(&(self)->fBase))

#ifdef JS_CONFIG_CONSOLE
static void TJSParseStack_Display(TJSClass *in_class, TJSParseStack *in_stack);
#else
#define TJSParseStack_Display(classe,stack) {}
#endif /* JS_CONFIG_CONSOLE */

#define TJSToken_IsExprPart(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_EXPRPART)
#define TJSToken_IsTermStart(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_TERMSTART)
#define TJSToken_IsTermEnd(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_TERMEND)
#define TJSToken_IsRightPare(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_RIGHTPARE)
#define TJSToken_IsLeftPare(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_LEFTPARE)
#define TJSToken_IsMiddlePare(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_MIDDLEPARE)
#define TJSToken_IsNeedTerm(vp) (!vp || cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_NEEDTERM)
#define TJSToken_IsAssign(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_ASSIGN)
#define TJSToken_IsPropertyName(vp) ((vp)->uBase.fType == JS_PRM_ID || (vp)->uBase.fType == JS_PRM_LID || (vp)->uBase.fType == JS_PRM_DID || \
									 (vp)->uBase.fType == JS_PRM_STRING || (vp)->uBase.fType == JS_PRM_INT || (vp)->uBase.fType == JS_PRM_DOUBLE)
#define TJSToken_IsConstant(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_CONSTANT)
#define TJSToken_IsBinaryOperator(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & JS_RTYPE_BINARYOPERATOR)
#define TJSToken_IsBinaryAssign(vp) (TJSToken_IsBinaryOperator(vp) && TJSToken_IsAssign(vp))
#define TJSToken_IsID(self) ((self)->uBase.fType == JS_PRM_ID)
#define TJSToken_ShallowCopy(dst, src) (*((TJSToken*)(dst)) = *((TJSToken*)(src)))

struct TJSTokenStack_ {
	TJSSpecStack fBase;
};
typedef struct TJSTokenStack_ TJSTokenStack;

#define TJSTokenStack_Initialize(self) (TJSSpecStack_Initialize(&(self)->fBase, sizeof(TJSToken)))
#define TJSTokenStack_Finalize(self) {TJSSpecStack_Finalize(&(self)->fBase);}
#define TJSTokenStack_Length(self) (TJSSpecStack_Length(&(self)->fBase))
#define TJSTokenStack_LocateItem(self, index) ((TJSToken *)TJSSpecStack_LocateItem(&(self)->fBase, index))
#define TJSTokenStack_UnlocateItem(self, index) (TJSSpecStack_UnlocateItem(&(self)->fBase, index))
#define TJSTokenStack_Push(self, item) ((TJSToken *)TJSSpecStack_Push(&(self)->fBase, item))
#define TJSTokenStack_Pop(self) ((TJSToken *)TJSSpecStack_Pop(&(self)->fBase))

static slim_bool
TJSTokenStack_CheckNew(TJSTokenStack *self)
{
	slim_int l;
	slim_bool b;

	l = TJSTokenStack_Length(self);
	if (l < 2)
		return slim_false;
	b = (TJSTokenStack_LocateItem(self, l - 2)->uBase.fType == JS_RSRV_NEW);
	TJSTokenStack_UnlocateItem(self, l - 2);
	return b;
}

static slim_bool TJSParse_Initialize(TJSParse *self, TJSFunction in_function,
	TJSLexArray *in_lex, TJSClass *in_class);
static void TJSParse_Finalize(TJSParse *self, TJSLexArray *in_lex);
static slim_bool TJSParse_StatementList_Prepare(TJSParse *in_parse, TJSParseState *in_state, TJSParseStack *in_stack);
static slim_int TJSParse_StatementList_Progress(TJSParse *in_parse, TJSLexArray *in_array, TJSParseState *in_state, TJSParseStack *in_stack, slim_bool in_blocking);
static js_ctype TJSParse_FormalParameterList(TJSParse *in_parse, TJSIDList *in_param);

static js_ctype TJSParse_ArrayLiteral(TJSParse *in_parse, TJSCodeArray *in_carray);
static js_ctype TJSParse_ObjectLiteral(TJSParse *in_parse, TJSCodeArray *in_carray);

#define TJSCodeLinearArray_InitWithMargin(self, item_size, cap) (TLinearArray_InitWithMargin(&(self)->fBase, (item_size), (cap)))
#define TJSCodeLinearArray_SetLength(self, len) (TLinearArray_SetLength(&(self)->fBase, (len)))
#define TJSCodeLinearArray_GetItem(self, index, item) (TLinearArray_GetItem(&(self)->fBase, (index), (item)))
#define TJSCodeLinearArray_BeginVisit(self, index, visit) (TLinearArray_BeginVisit(&(self)->fBase, (index), (visit)))
#define TJSCodeLinearArray_EndVisit(self, visit) (TLinearArray_EndVisit(&(self)->fBase, (visit)))
#define TJSCodeLinearArray_Length(self) (TLinearArray_Length(&(self)->fBase))
#define TJSCodeLinearArray_LocateBuffer(self) (TLinearArray_LocateBuffer(&(self)->fBase))
#define TJSCodeLinearArray_UnlocateBuffer(self) (TLinearArray_UnlocateBuffer(&(self)->fBase))
#define TJSCodeLinearArray_Finalize(self) (TLinearArray_Finalize(&(self)->fBase))
#define TJSCodeLinearArray_Move(dst, src) (slim_memcpy((dst), (src), sizeof(TJSCodeLinearArray)))

static void
TJSCodeLinearArray_FinalizeItem(TJSCodeLinearArray *self, slim_int in_func_flag)
{
	TJSCode *codes;
	slim_int i, len;

	len = TJSCodeLinearArray_Length(self);
	codes = TJSCodeLinearArray_LocateBuffer(self);
	for(i = 0; i < len; i++)
		TJSCode_Delete(&codes[i], in_func_flag);
	TJSCodeLinearArray_UnlocateBuffer(self);
	TJSCodeLinearArray_Finalize(self);
}

struct iTJSFunction_ {
	slim_int fFuncFlag;
	TFixedString	fFuncName;
	slim_int		fCodeType;
	TJSIDList		fArg;	/*	arguments of the function */
	TJSIDList		fLocal;	/*	local variables */
	TJSFunctionList	fFunction;	/*	handles of functions defined in the function */
	union {	/*	the parsed function body */
		TJSCodeArray	CodeArray;
		TJSCodeLinearArray	CodeLinearArray;
	} u;
	TJSLabelArray	fLabel;	/*	labels in the function */
	slim_int	fRef;	/*	reference counter */
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	TJSString fText;
	slim_offlen fOfflen;
#endif
};
typedef struct iTJSFunction_ iTJSFunction;

#define TJSFunction_Lock(self) ((iTJSFunction *)js_handle_lock((js_handle)(self)))
#define TJSFunction_Unlock(self) (js_handle_unlock((js_handle)(self)))
#define TJSFunction_Locate(self) ((iTJSFunction *)js_handle_locate((js_handle)(self)))
#define TJSFunction_Unlocate(self) (js_handle_unlocate((js_handle)(self)))

static slim_bool TJSFunction_OptimizeLocalVariable(TJSFunction self, TJSClass *in_class);

/* reduction table */

struct TJSParseReduction_ {
	slim_int fSymbol;
	slim_int fInst;
	slim_int fFlag;
};
typedef struct TJSParseReduction_ TJSParseReduction;

SLIM_ROM TJSParseReduction cSlim_JSParse_ReductionTable[] =
{
	{-1, -1, 0},	/*JS_LRS_STATEMENTLIST_S_1R*/
	{-1, -1, 0},	/*JS_LRS_STATEMENTLIST_SL_2R*/
	{-1, -1, 0},	/*JS_LRS_BLOCK_2R*/
	{JS_OPRTR_LEFTOBJECTPARE, -1, 0},	/*JS_LRS_BLOCK_3R*/
	{JS_RSRV_VAR, -1, 0},	/*JS_LRS_VARIABLESTATEMENT_2R*/
	{JS_RSRV_VAR, -1, 0},	/*JS_LRS_VARIABLESTATEMENT_3R*/
	{-1, -1, 0},	/*JS_LRS_VDL_VD_1R*/
	{-1, -1, 0},	/*JS_LRS_VDL_VDL_3R*/
	{-1, -1, 0},	/*JS_LRS_VD_1R*/
	{JS_OPRTR_SEMICOLON, -1, 0},	/*JS_LRS_EMPTYSTATEMENT_1R*/
	{JS_SYM_EXPRESSION, -1, 0},	/*JS_LRS_EXPRESSIONSTATEMENT_1R*/
	{JS_SYM_EXPRESSION, -1, 0},	/*JS_LRS_EXPRESSIONSTATEMENT_2R*/
	{JS_SYM_LABEL, -1, 0},	/*JS_LRS_LABELLEDSTATEMENT_3R*/
	{JS_RSRV_IF, -1, 0},	/*JS_LRS_IFSTATEMENT_5R*/
	{JS_RSRV_IF, -1, 0},	/*JS_LRS_IFSTATEMENT_7R*/
	{JS_RSRV_DO, JS_INST_JT, 0},	/*JS_LRS_DOSTATEMENT_6R*/
	{JS_RSRV_DO, JS_INST_JT, 0},	/*JS_LRS_DOSTATEMENT_7R*/
	{JS_RSRV_WHILE, JS_INST_J, 0},	/*JS_LRS_WHILESTATEMENT_5R*/
	{JS_RSRV_CONTINUE, JS_INST_J, 0},	/*JS_LRS_CONTINUESTATEMENT_1R*/
	{JS_RSRV_CONTINUE, JS_INST_J, 0},	/*JS_LRS_CONTINUESTATEMENT_2R*/
	{JS_RSRV_CONTINUE, JS_INST_J, 0},	/*JS_LRS_CONTINUESTATEMENT_3R*/
	{JS_RSRV_BREAK, JS_INST_J, 0},	/*JS_LRS_BREAKSTATEMENT_1R*/
	{JS_RSRV_BREAK, JS_INST_J, 0},	/*JS_LRS_BREAKSTATEMENT_2R*/
	{JS_RSRV_BREAK, JS_INST_J, 0},	/*JS_LRS_BREAKSTATEMENT_3R*/
	{JS_RSRV_RETURN, JS_RSRV_RETURN, 0},	/*JS_LRS_RETURNSTATEMENT_1R*/
	{JS_RSRV_RETURN, JS_RSRV_RETURN, 0},	/*JS_LRS_RETURNSTATEMENT_2R*/
	{JS_RSRV_RETURN, JS_RSRV_RETURN, 0},	/*JS_LRS_RETURNSTATEMENT_3R*/
	{JS_RSRV_WITH, JS_INST_POPWITH, 0},	/*JS_LRS_WITHSTATEMENT_5R*/
	{JS_RSRV_TRY, JS_INST_POPFINALLY, 0},	/*JS_LRS_TRYSTATEMENT_11R*/
	{JS_RSRV_TRY, JS_INST_POPFINALLY, 0},	/*JS_LRS_TRYSTATEMENT_15R*/
	{JS_RSRV_THROW, JS_RSRV_THROW, 0},	/*JS_LRS_THROWSTATEMENT_2R*/
	{JS_RSRV_THROW, JS_RSRV_THROW, 0},	/*JS_LRS_THROWSTATEMENT_3R*/
	{-1, -1, 0},	/*JS_LRS_FORSTATEMENT_4R*/
	{-1, -1, 0},	/*JS_LRS_FORSTATEMENT_5R*/
	{JS_RSRV_FOR, JS_INST_J, 0},	/*JS_LRS_FORSTATEMENT_12R*/
	{JS_INST_FORIN, JS_INST_J, 0},	/*JS_LRS_FORINSTATEMENT_10R*/
	{JS_RSRV_SWITCH, JS_INST_J, 0},	/*JS_LRS_CB_5R*/
	{-1, -1, 0},	/*JS_LRS_CC_3R*/
	{-1, -1, 0},	/*JS_LRS_CC_4R*/
	{-1, -1, 0},	/*JS_LRS_DC_2R*/
	{-1, -1, 0}		/*JS_LRS_DC_3R*/
};

/* Operators */

/* The associativity of operators whose precedences are same for each other. */
#define JS_AS_L		1
#define JS_AS_R		-1

SLIM_ROM slim_int cSlim_JSOPRTR_Precedence[][3] =
{
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* NaN */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* +Infinity */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* -Infinity */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* double */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* int */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* -0 */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* undefined */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* null */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* boolean */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_CONSTANT}, /* string */
	{   0,	0		,	0}, /* newed string */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION | JS_RTYPE_OPERAND}, /* object */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* dot id */
	{   0,	0		,	0 }, /* delay object */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* cfunc */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* func */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* id */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* left id */
	{	0,	0		,	0 }, /* rsrv */
	{  14,	JS_AS_L	,	JS_RTYPE_STATEMENT }, /* atsemi */
	{   0,	0		,	0 }, /* lineterm */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION},	/* false */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{  -1,	JS_AS_L	,	JS_RTYPE_STATEMENT | JS_RTYPE_EXPRESSION },	/* function */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	5,	JS_AS_L	,	JS_RTYPE_STATEMENT | JS_RTYPE_BINARYOPERATOR },	/* in */
	{	5,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* instanceof */
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR },	/* new */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION},	/* null */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION },	/* this */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION},	/* true */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR },	/* typeof */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION},	/* undefined */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR },	/* void */
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	0,	0		,	JS_RTYPE_STATEMENT },
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR },	/* ! */
	{	6,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* != */
	{	6,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* !== */
	{	2,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* % */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN },	/* %= */
	{	7,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR },	/* & */
	{  10,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* && */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN },	/* &= */
	{  15,	JS_AS_L	,	JS_RTYPE_LEFTPARE | JS_RTYPE_NEEDTERMPARE },	/* ( */
	{  15,	JS_AS_L	,	JS_RTYPE_RIGHTPARE },	/* ) */
	{	2,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR },	/* * */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN },	/* *= */
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR }, /* + */
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR | JS_RTYPE_PREASSIGN }, /* ++ */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* += */
	{  14,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR },	/* , */
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR }, /* - */
	{	1,	JS_AS_R	,	JS_RTYPE_PREOPERATOR | JS_RTYPE_PREASSIGN }, /* -- */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* -= */
	{	0,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR }, /* . */
	{	2,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR }, /* / */
	{	0,	0		,	JS_RTYPE_COMMENT },	/* // */
	{	0,	0		,	JS_RTYPE_COMMENT },	/* /* */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* /= */
	{  12,	JS_AS_R ,	JS_RTYPE_BINARYOPERATOR },	/* : */
	{   0,	0		,	JS_RTYPE_STATEMENT },	/* ; */
	{	5,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* < */
	{	0,	0		,	JS_RTYPE_COMMENT },	/* <!-- */
	{	4,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* << */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* <<= */
	{	5,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* <= */
	{  13,	JS_AS_R ,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* = */
	{	6,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* == */
	{	6,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* === */
	{	5,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* > */
	{	5,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* >= */
	{	4,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* >> */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* >>= */
	{	4,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* >>> */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* >>>= */
	{  12,	JS_AS_R ,	JS_RTYPE_BINARYOPERATOR }, /* ? */
	{  15,	JS_AS_L ,	JS_RTYPE_LEFTPARE },	/* [, Array literal */
	{  15,	JS_AS_L ,	JS_RTYPE_RIGHTPARE },	/* ] */
	{	8,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* ^ */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* ^= */
	{  15,	JS_AS_L	,	JS_RTYPE_LEFTPARE},	/* {, Object literal */
	{	9,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* | */
	{  13,	JS_AS_R	,	JS_RTYPE_BINARYOPERATOR | JS_RTYPE_ASSIGN }, /* |= */
	{  11,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR }, /* || */
	{  15,	JS_AS_L	,	JS_RTYPE_RIGHTPARE },	/* } */
	{	1,	JS_AS_R ,	JS_RTYPE_PREOPERATOR }, /* ~ */
	{	3,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR }, /* + */
	{	1,	JS_AS_R	,	JS_RTYPE_POSTOPERATOR | JS_RTYPE_ASSIGN }, /* ++ */
	{	3,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR }, /* - */
	{	1,	JS_AS_R	,	JS_RTYPE_POSTOPERATOR | JS_RTYPE_ASSIGN }, /* -- */
	{	0,	JS_AS_L	,	JS_RTYPE_BINARYOPERATOR }, /* a.b =  */
	{   0,	JS_AS_L	,	JS_RTYPE_MIDDLEPARE }, /* f(, funccall */
	{  15,	JS_AS_L	,	JS_RTYPE_MIDDLEPARE }, /* f(, stack */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* funccall */
	{   0,	JS_AS_L	,	JS_RTYPE_MIDDLEPARE | JS_RTYPE_NEEDTERMPARE}, /* obj[, subscript */
	{  15,	JS_AS_L	,	JS_RTYPE_MIDDLEPARE | JS_RTYPE_NEEDTERMPARE}, /* obj[, stack */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* [ */
	{   0,	0		,	JS_RTYPE_STATEMENT }, /* { */
	{  -1,	JS_AS_L	,	JS_RTYPE_EXPRESSION }, /* nontermnal */
	{  14,	JS_AS_L ,	JS_RTYPE_BINARYOPERATOR } /* .=2 */
};

static slim_int
TJSToken_CmpPriority(TJSToken *in_v1, TJSToken *in_v2)
{
	slim_int type1, type2, p1, p2;

	if (in_v1 == slim_nil)
		return -1; /* The stack is empty. */
	if (in_v2 == slim_nil)
		return 1; /* The end of a source code. */

	type1 = in_v1->uBase.fType;
	type2 = in_v2->uBase.fType;

	SLIM_ASSERT(type1 != JS_PRM_LINETERM && type2 != JS_PRM_LINETERM);

	/* Exceptions of operator's precedences */
	/* '? a = b ' => '? (a = b) ' */
	if (type1 == JS_OPRTR_CONDITIONAL && TJSToken_IsBinaryAssign(in_v2))
		return JS_AS_R;
	/* 'a = b : ' => '(a = b) : ' */
	if (TJSToken_IsBinaryAssign(in_v1) && type2 == JS_OPRTR_COLON)
		return JS_AS_L;
	/* ': a = b ' => ': (a = b) ' */
	if (type1 == JS_OPRTR_COLON && TJSToken_IsBinaryAssign(in_v2))
		return JS_AS_R;
	/* ': a : c' => ': a) : c' */
	if (type1 == JS_OPRTR_COLON && type2 == JS_OPRTR_COLON)
		return JS_AS_L;

	p1 = cSlim_JSOPRTR_Precedence[type1][0];
	p2 = cSlim_JSOPRTR_Precedence[type2][0];

	if (p1 != p2)
		return p2 - p1;

	return cSlim_JSOPRTR_Precedence[in_v1->uBase.fType][1]; /* Don't change in_v1 to in_v2. */
}

static void
TJSIDList_Tidy(TJSIDList *self)
{
	TListVisit visit;
	TFixedString *s;

	if (TJSIDList_BeginVisit(self, slim_pix_nil, &visit)) {
		s = TJSIDList_VisitFirst(self, &visit);
		while(s) {
			TFixedString_Delete(*s);
			s = TJSIDList_VisitNext(self, &visit);
		}
		TJSIDList_EndVisit(self, &visit);
	}
}

static void
TJSFunctionList_Tidy(TJSFunctionList *self)
{
	TListVisit visit;
	TJSFunction *pfunc;

	if (TJSFunctionList_BeginVisit(self, slim_pix_nil, &visit)) {
		pfunc = TJSFunctionList_VisitFirst(self, &visit);
		while(pfunc) {
			TJSFunction_Delete(*pfunc);
			pfunc = TJSFunctionList_VisitNext(self, &visit);
		}
		TJSFunctionList_EndVisit(self, &visit);
	}
}

void
TJSCode_Delete(TJSCode *in_item, slim_int in_func_flag)
{
	switch(in_item->uBase.fType) {
	case JS_PRM_STRING:
		TJSString_Delete(in_item->uString.fString);
		break;
	case JS_PRM_ID:
	case JS_PRM_LID:
	case JS_PRM_DID:
	case JS_RSRV_VAR:
		TFixedString_Delete(in_item->uID.fID);
		break;
	case JS_PRM_OBJECT:
		if ( !(in_func_flag & JS_FUNCTION_FLAG_GC_NOLOCK) ) {
			TJSObject_GCUnlock(in_item->uObject.fClass, in_item->uObject.fObject);
		}
		break;
	case JS_RSRV_CATCH:
		TFixedString_Delete(in_item->uID.fID);
		break;
	}
}

static slim_bool
TJSCodeArray_Initialize(TJSCodeArray *self, slim_int in_nest)
{
	slim_bool b;
	if (in_nest >= JSCODEARRAY_MAX_NEST)
		return slim_false;
	self->fNest = in_nest;
	self->fInhibitConsOptLen = 0;
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSCodeArray_InitializeX(self);
	SLIM_FROM_POP();
	return b;
}

static void
TJSCodeArray_DeleteItem(TJSCodeArray *self, slim_int in_s, slim_int in_e, slim_int in_func_flag)
{
	TArrayVisit visit;
	slim_int i, len;

	len = TJSCodeArray_BeginVisit(self, in_s, &visit);
	SLIM_ASSERT(in_e <= len);
	for(i = in_s; i < in_e; i++) {
		TJSCode_Delete(TJSCodeArray_VisitAt(self, i, &visit), in_func_flag);
	}
	if (len > 0)
		TJSCodeArray_EndVisit(self, &visit);
}

static void
TJSCodeArray_FinalizeItem(TJSCodeArray *self, slim_int in_func_flag)
{
	TJSCodeArray_DeleteItem(self, 0, TJSCodeArray_Length(self), in_func_flag);
	TJSCodeArray_Finalize(self);
}

static slim_int
TJSCodeArray_Append(TJSCodeArray *self, TJSCode *in_item)
{
	if (TJSCodeArray_Length(self) >= JSCODEARRAY_MAX_ADDR)
		return -1;
	return TJSCodeArray_AppendX(self, in_item);
}

/* for debug infomation */
static slim_int
TJSParse_AppendVar(TJSParse *self, TJSCodeArray *in_array, TFixedString in_id)
{
	TJSCode code;
	slim_int i;

	code.uID.fType = JS_RSRV_VAR;
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_id != slim_nil);
#endif
	code.uID.fID = FixedString_NewFS(in_id);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!code.uID.fID)
		return -1;
#endif
	TJSCode_SetTokenOfflen(&code, self->fLastToken, 0, self->fCurrentLine);
	i = TJSCodeArray_Append(in_array, &code);
	if (i < 0)
		TFixedString_Delete(code.uID.fID);
	return i;
}

static slim_int
TJSParse_AppendFor(TJSParse *self, TJSCodeArray *in_array)
{
	TJSCode code;

	code.uID.fType = JS_RSRV_FOR;
	TJSCode_SetTokenOfflen(&code, self->fLastToken, 0, self->fCurrentLine);
	return TJSCodeArray_Append(in_array, &code);
}

static slim_int
TJSCodeArray_Concat(TJSFunction in_function, TJSCodeArray *in_a1, TJSCodeArray *in_a2,
					slim_int in_label_st, slim_int in_label_ed)
{
	TArrayVisit visit;
	slim_int diff, i, l, len;
	TJSLabel *ilabel;
	iTJSFunction *ifunc;

	diff = TJSCodeArray_Addr(in_a1) - TJSCodeArray_OffsetAddr(in_a2);

	ifunc = TJSFunction_Locate(in_function);
	for(i = in_label_st; i < in_label_ed; i++) {
		ilabel = TJSLabelArray_LocateItem(&ifunc->fLabel, i);
		if ((ilabel->fAddr >> JSCODEARRAY_MAX_ALOG) == TJSCodeArray_Nest(in_a2))
			ilabel->fAddr += diff;
		TJSLabelArray_UnlocateItem(&ifunc->fLabel, i);
	}
	TJSFunction_Unlocate(in_function);

	l = 0;
	len = TJSCodeArray_BeginVisit(in_a2, 0, &visit);
	for(i = 0; i < len; i++) {
		l = TJSCodeArray_Append(in_a1, TJSCodeArray_VisitAt(in_a2, i, &visit));
		if (l == -1)
			break;
	}
	if (len > 0)
		TJSCodeArray_EndVisit(in_a2, &visit);
	if (l != -1) {
		return TJSCodeArray_Length(in_a1);
	}
	ifunc = TJSFunction_Lock(in_function);
	TJSCodeArray_DeleteItem(in_a2, i, TJSCodeArray_Length(in_a2), ifunc->fFuncFlag);
	TJSFunction_Unlock(in_function);
	TJSCodeArray_MakeEmpty(in_a2);
	return -1;
}

static slim_int
TJSCodeArray_IsLeftExpr(TJSCodeArray *in_carray, slim_bool in_assign)
{
	TJSCode *codep;
	slim_int len, type;

	if (TJSCodeArray_IsEmpty(in_carray))
		return -1;
	len = TJSCodeArray_Length(in_carray);
	codep = TJSCodeArray_LocateItem(in_carray, len - 1);
	if (codep->uBase.fType == JS_OPRTR_DOT) {
		if (!(codep->uIntpair.fInt3 & SLIM_JSCODE_FLAG_RVALUE))
			codep->uBase.fType = JS_OPRTR_DOTREF;
	} else if (codep->uBase.fType == JS_PRM_ID) {
		if (!(codep->uID.fIDFlag & SLIM_JSCODE_FLAG_RVALUE))
			codep->uBase.fType = JS_PRM_LID;
	}
	type = (!in_assign ||
		codep->uBase.fType == JS_OPRTR_DOTREF || codep->uBase.fType == JS_PRM_LID) ? codep->uBase.fType : -1;
	TJSCodeArray_UnlocateItem(in_carray, len - 1);
	return type;
}

static void
TJSCodeArray_SetRightValue(TJSCodeArray *in_carray)
{
	TJSCode *codep;
	slim_int len;

	if (TJSCodeArray_IsEmpty(in_carray))
		return;
	len = TJSCodeArray_Length(in_carray);
	codep = TJSCodeArray_LocateItem(in_carray, len - 1);
	if (codep->uBase.fType == JS_OPRTR_DOT) {
		codep->uIntpair.fInt3 |= SLIM_JSCODE_FLAG_RVALUE;
	} else if (codep->uBase.fType == JS_PRM_ID) {
		codep->uID.fIDFlag |= SLIM_JSCODE_FLAG_RVALUE;
	}
	TJSCodeArray_UnlocateItem(in_carray, len - 1);
	in_carray->fInhibitConsOptLen = len;
}

static void
TJSLabelArray_FinalizeItem(TJSLabelArray *self)
{
	TJSLabelArray_Finalize(self);
}

static TJSFunction
JSFunction_New(TJSOpaqueContainerList *in_container, TJSString in_source, slim_int in_type, slim_int in_func_flag)
{
	TJSFunction func;
	iTJSFunction *ifunc;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);

/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	func = (TJSFunction)js_handle_alloc(sizeof(iTJSFunction));
/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	if (!func)
		goto memory_error1;
	ifunc = TJSFunction_Lock(func);
	ifunc->fFuncFlag = (in_func_flag & (JS_FUNCTION_FLAG_HIDE_SOURCE|JS_FUNCTION_FLAG_BINARY|JS_FUNCTION_FLAG_USE_LAST_VALUE|JS_FUNCTION_FLAG_INHIBIT_RETURN));
	SLIM_ASSERT(ifunc->fFuncFlag == in_func_flag);
	ifunc->fFuncName = slim_nil;
	ifunc->fCodeType = in_type;
	if (!TJSCodeArray_Initialize(&ifunc->u.CodeArray, 0))
		goto memory_error5;
	if (!TJSLabelArray_Initialize(&ifunc->fLabel))
		goto memory_error6;
	TJSIDList_Initialize(&ifunc->fArg, in_container);
	TJSIDList_Initialize(&ifunc->fLocal, in_container);
	TJSFunctionList_Initialize(&ifunc->fFunction, in_container);
	ifunc->fRef = 1;
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	SLIM_ASSERT(in_source);
	ifunc->fText = in_source;
	ifunc->fOfflen.off = 0;
	ifunc->fOfflen.len = 0;
#endif
	TJSFunction_Unlock(func);
	SLIM_FROM_POP();
	return func;

memory_error6:
	TJSCodeArray_Finalize(&ifunc->u.CodeArray);
memory_error5:
	TJSFunction_Unlock(func);
	js_handle_free((js_handle)func);
memory_error1:
	SLIM_FROM_POP();
	return slim_nil;
}

TJSFunction
JSFunction_NewSS(TJSThread in_thrd, slim_char *in_args_s, slim_int in_args_len, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_type, slim_int in_func_flag)
{
	TJSLexArray array;
	TJSParse parse;
	TJSFunction self;
	TJSClass *classe;
	TJSString source;
	TJSParseState s;
	TJSParseStack stack;

	classe = TJSThread_JSClass(in_thrd);

#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	source = JSString_NewSS(in_s, in_l);
	if (!source) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_nil;
	}
#else
	source = slim_nil;
#endif
	self = JSFunction_New(&classe->fFunctionContainer, source, in_type, in_func_flag);
	if (!self) {
		if (source) {
			TJSString_Delete(source);
		}
		TJSThread_SetMemoryError(in_thrd);
		return slim_nil;
	}
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	TJSFunction_SetSourceOfflen(self, 0, in_l);
#endif

	/* arguments */
	if (in_args_len > 0) {
		if (!TJSLexArray_InitializeSS(in_thrd, &array, in_args_s, in_args_len, in_line, TJSThread_CharSet(in_thrd))) {
			TJSFunction_Delete(self);
			return slim_nil;
		}
		if (TJSParse_Initialize(&parse, self, &array, classe)) {
			TJSParse_FormalParameterList(&parse, &TJSFunction_Lock(self)->fArg);
			TJSFunction_Unlock(self);
			TJSParse_Finalize(&parse, &array);
		}
		TJSLexArray_Finalize(&array);
		if (TJSThread_CheckError(in_thrd)) {
			TJSFunction_Delete(self);
			return slim_nil;
		}
	}
	/* function body */
	if (!TJSLexArray_InitializeSS(in_thrd, &array, in_s, in_l, in_line, TJSThread_CharSet(in_thrd))) {
		TJSFunction_Delete(self);
		return slim_nil;
	}
	if (TJSParse_Initialize(&parse, self, &array, classe)) {
		if (!TJSParse_StatementList_Prepare(&parse, &s, &stack)) {
			TJSParse_Finalize(&parse, &array);
			TJSFunction_Delete(self);
			return slim_nil;
		}
		TJSParse_StatementList_Progress(&parse, &array, &s, &stack, slim_true);
		TJSParseStack_Finalize(&stack);
		TJSParse_Finalize(&parse, &array);
		TJSFunction_Display(classe, self);
	}
	TJSLexArray_Finalize(&array);
	if (TJSThread_CheckError(in_thrd)) {
		TJSFunction_Delete(self);
		return slim_nil;
	}
	return self;
}

void
TJSFunction_GCMark(TJSFunction in_function)
{
	iTJSFunction *ifunc;
	TListVisit list_visit;
	TJSFunction *pfunc;
	slim_int i, len;
	TJSFunctionCodeVisit visit;
	TJSCode *item;
	
	ifunc = TJSFunction_Lock(in_function);
	if (ifunc->fFuncFlag & JS_FUNCTION_FLAG_HAS_OBJ) {
		len = TJSFunction_BeginVisit(in_function, 0, &visit);
		for (i = 0; i < len; i++) {
			item = TJSFunction_VisitAt(in_function, i, &visit);
			if (item->uBase.fType == JS_PRM_OBJECT) {
				TJSObject_SetGCGray(item->uObject.fClass, item->uObject.fObject);
			}
		}
		TJSFunction_EndVisit(in_function, &visit);
	}
	
	if (TJSFunctionList_BeginVisit(&ifunc->fFunction, slim_pix_nil, &list_visit)) {
		pfunc = TJSFunctionList_VisitFirst(&ifunc->fFunction, &list_visit);
		while (pfunc) {
			TJSFunction_GCMark(*pfunc);
			pfunc = TJSFunctionList_VisitNext(&ifunc->fFunction, &list_visit);
		}
		TJSFunctionList_EndVisit(&ifunc->fFunction, &list_visit);
	}
	TJSFunction_Unlock(in_function);
}

void
TJSFunction_SetGCFlag(TJSFunction self)
{
	iTJSFunction *ifunc;
	TJSFunction *pfunc;
	TListVisit list_visit;
	slim_int i, len;
	TJSFunctionCodeVisit visit;
	TJSCode *item;

	ifunc = TJSFunction_Lock(self);
	ifunc->fFuncFlag |= JS_FUNCTION_FLAG_GC_NOLOCK;

	len = TJSFunction_BeginVisit(self, 0, &visit);
	for (i = 0; i < len; i++) {
		item = TJSFunction_VisitAt(self, i, &visit);
		if (item->uBase.fType == JS_PRM_OBJECT) {
			ifunc->fFuncFlag |= JS_FUNCTION_FLAG_HAS_OBJ;
			TJSObject_GCUnlock(item->uObject.fClass, item->uObject.fObject);
		}
	}
	TJSFunction_EndVisit(self, &visit);

	if (TJSFunctionList_BeginVisit(&ifunc->fFunction, slim_pix_nil, &list_visit)) {
		pfunc = TJSFunctionList_VisitFirst(&ifunc->fFunction, &list_visit);
		while (pfunc) {
			TJSFunction_SetGCFlag(*pfunc);
			pfunc = TJSFunctionList_VisitNext(&ifunc->fFunction, &list_visit);
		}
		TJSFunctionList_EndVisit(&ifunc->fFunction, &list_visit);
	}
	TJSFunction_Unlock(self);
}

static void
TJSFunction_Remove(TJSFunction self)
{
	iTJSFunction *iself;
	if (!self)
		return;
	iself = TJSFunction_Lock(self);
	if (iself->fFuncName)
		TFixedString_Delete(iself->fFuncName);
	TJSIDList_Tidy(&iself->fArg);
	TJSIDList_Tidy(&iself->fLocal);
	TJSFunctionList_Tidy(&iself->fFunction);
	TJSIDList_Finalize(&iself->fArg);
	TJSIDList_Finalize(&iself->fLocal);
	TJSFunctionList_Finalize(&iself->fFunction);

	if (iself->fFuncFlag & JS_FUNCTION_FLAG_LINEARARRAY)
		TJSCodeLinearArray_FinalizeItem(&iself->u.CodeLinearArray, iself->fFuncFlag);
	else
		TJSCodeArray_FinalizeItem(&iself->u.CodeArray, iself->fFuncFlag);
	TJSLabelArray_FinalizeItem(&iself->fLabel);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	if (iself->fText)
		TJSString_Delete(iself->fText);
#endif
	TJSFunction_Unlock(self);
	js_handle_free((js_handle)self);
}

slim_int
TJSFunction_Use(TJSFunction self, slim_int in_count)
{
	iTJSFunction *iself;

	if (self == slim_nil)
		return -1;

	iself = TJSFunction_Locate(self);
	iself->fRef += in_count;
	in_count = iself->fRef;
	TJSFunction_Unlocate(self);
	if (in_count <= 0) {
		SLIM_ASSERT(in_count == 0);
		TJSFunction_Remove(self);
	}
	return in_count;
}

slim_int
TJSFunction_CodeType(TJSFunction self)
{
	slim_int codetype;

	codetype = TJSFunction_Locate(self)->fCodeType;
	TJSFunction_Unlocate(self);
	return codetype;
}

TFixedString
TJSFunction_FuncName(TJSFunction self)
{
	TFixedString name;

	if (self == slim_nil)
		return slim_nil;
	name = TJSFunction_Locate(self)->fFuncName;
	TJSFunction_Unlocate(self);
	return name;
}

void
TJSFunction_OrFlag(TJSFunction self, slim_int in_flag)
{
	iTJSFunction *iself;

	iself = TJSFunction_Locate(self);
	iself->fFuncFlag |= in_flag;
	TJSFunction_Unlocate(self);
}

slim_int
TJSFunction_Flag(TJSFunction self)
{
	iTJSFunction *iself;
	slim_int flag;

	iself = TJSFunction_Locate(self);
	flag = iself->fFuncFlag;
	TJSFunction_Unlocate(self);
	return flag;
}

static slim_int
TJSFunction_NewLabel(TJSFunction self)
{
	iTJSFunction *iself;
	TJSLabel l;
	slim_int i;

	iself = TJSFunction_Lock(self);
	l.fAddr = -1;
	i = TJSLabelArray_Append(&iself->fLabel, &l);
	TJSFunction_Unlock(self);
	return i;
}

static slim_int
TJSFunction_NumOfLabel(TJSFunction self)
{
	slim_int n;
	n = TJSLabelArray_Length(&TJSFunction_Locate(self)->fLabel);
	TJSFunction_Unlocate(self);
	return n;
}

/*
	label: label: statement;
	or 
	label: while();
 */

static slim_int
TJSFunction_NewBreakLabel(TJSFunction self, TJSParseStack *in_stack)
{
	slim_int l, i;
	TJSParseState *sp;

	i = TJSParseStack_Length(in_stack) - 2;
	l = -1;
	if (i >= 0) {
		sp = TJSParseStack_LocateItem(in_stack, i);
		if (sp->fSymbol == JS_SYM_LABEL)
			l = sp->fLabel1;
		TJSParseStack_UnlocateItem(in_stack, i);
	}
	if (l == -1)
		l = TJSFunction_NewLabel(self);
	return l;
}

static slim_int
TJSFunction_NewContinueLabel(TJSFunction self, TJSParseStack *in_stack)
{
	slim_int i, l;
	TJSParseState *sp;

	l = TJSFunction_NewLabel(self);
	if (l == -1)
		return -1;

	for(i = TJSParseStack_Length(in_stack) - 2; i >= 0; i--) {
		sp = TJSParseStack_LocateItem(in_stack, i);
		if (sp->fSymbol != JS_SYM_LABEL) {
			TJSParseStack_UnlocateItem(in_stack, i);
			break;
		}
		sp->fLabel2 = l;
		TJSParseStack_UnlocateItem(in_stack, i);
	}
	return l;
}

static void
TJSFunction_SetLabelAddr(TJSFunction self, slim_int in_id, slim_int in_addr)
{
	iTJSFunction *iself;

	SLIM_ASSERT(self != slim_nil);
	iself = TJSFunction_Locate(self);
	TJSLabelArray_LocateItem(&iself->fLabel, in_id)->fAddr = in_addr;
	TJSLabelArray_UnlocateItem(&iself->fLabel, in_id);
	TJSFunction_Unlocate(self);
}

static slim_int
TJSFunction_LabelAddr(TJSFunction self, slim_int in_id)
{
	iTJSFunction *iself;
	slim_int addr;

	SLIM_ASSERT(self != slim_nil);

	iself = TJSFunction_Locate(self);
	addr = TJSLabelArray_LocateItem(&iself->fLabel, in_id)->fAddr;
	TJSLabelArray_UnlocateItem(&iself->fLabel, in_id);
	TJSFunction_Unlocate(self);
	return addr;
}

static void
TJSFunction_SetCode(TJSFunction self, TJSCodeArray *in_carray)
{
	iTJSFunction *iself;
	iself = TJSFunction_Locate(self);
	SLIM_ASSERT(!(iself->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	TJSCodeArray_Move(&iself->u.CodeArray, in_carray);
	TJSFunction_Unlocate(self);
}

static void
TJSFunction_Code(TJSFunction self, TJSCodeArray *out_code)
{
	iTJSFunction *iself;
	iself = TJSFunction_Locate(self);
	SLIM_ASSERT(!(iself->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	TJSCodeArray_Move(out_code, &iself->u.CodeLinearArray);
	TJSFunction_Unlocate(self);
}

#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
void
TJSFunction_SetSourceOfflen(TJSFunction self, slim_int in_off, slim_int in_len)
{
	iTJSFunction *ifunc;
	ifunc = TJSFunction_Locate(self);
	ifunc->fOfflen.off = in_off;
	ifunc->fOfflen.len = in_len;
	TJSFunction_Unlocate(self);
}

TJSString
TJSFunction_SourceString(TJSFunction self)
{
	TJSString js;
	iTJSFunction *ifunc;
	ifunc = TJSFunction_Locate(self);
	js = ifunc->fText;
	TJSFunction_Unlocate(self);
	return js;
}

slim_char *
TJSFunction_LockSourceString(TJSFunction self, slim_int *out_len)
{
	iTJSFunction *ifunc;
	slim_char *s;

	ifunc = TJSFunction_Locate(self);
	s = TJSString_Lock(ifunc->fText) + ifunc->fOfflen.off;
	*out_len = ifunc->fOfflen.len;
	TJSFunction_Unlocate(self);
	return s;
}

void
TJSFunction_UnlockSourceString(TJSFunction self)
{
	iTJSFunction *ifunc;

	ifunc = TJSFunction_Locate(self);
	TJSString_Unlock(ifunc->fText);
	TJSFunction_Unlocate(self);
}
#endif

void
TJSFunction_GetItem(TJSFunction self, slim_int in_index, TJSCode *out_code)
{
	iTJSFunction *iself;
	iself = TJSFunction_Locate(self);
	if (iself->fFuncFlag & JS_FUNCTION_FLAG_LINEARARRAY)
		TJSCodeLinearArray_GetItem(&iself->u.CodeLinearArray, in_index, out_code);
	else
		TJSCodeArray_GetItem(&iself->u.CodeArray, in_index, out_code);
	TJSFunction_Unlocate(self);
}

slim_int
TJSFunction_BeginVisit(TJSFunction self, slim_int in_index, TJSFunctionCodeVisit *out_visit)
{
	iTJSFunction *iself;
	slim_int len;

	iself = TJSFunction_Lock(self);
	if (iself->fFuncFlag & JS_FUNCTION_FLAG_LINEARARRAY) {
		out_visit->fLinear = slim_true;
		len = TJSCodeLinearArray_BeginVisit(&iself->u.CodeLinearArray, in_index, &out_visit->u.LinearArrayVisit);
		out_visit->fArray = &iself->u.CodeLinearArray;
	} else {
		out_visit->fLinear = slim_false;
		len = TJSCodeArray_BeginVisit(&iself->u.CodeArray, in_index, &out_visit->u.ArrayVisit);
		out_visit->fArray = &iself->u.CodeArray;
	}
	out_visit->fLength = len;
	return len;
}

void
TJSFunction_EndVisit(TJSFunction self, TJSFunctionCodeVisit *in_visit)
{
	if (in_visit->fLinear) {
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TJSCodeLinearArray *larray = in_visit->fArray;
#else
		TJSCodeLinearArray *larray = in_visit->fArray;
#endif
#else
		TJSCodeLinearArray *larray = in_visit->fArray;
#endif
		if (in_visit->fLength > 0)
			TJSCodeLinearArray_EndVisit(larray, &in_visit->u.LinearArrayVisit);
	} else {
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifdef SLIM_CONFIG_MEMNODE_DEBUG
		TJSCodeArray *carray = in_visit->fArray;
#else
		TJSCodeArray *carray = in_visit->fArray;
#endif
#else
		TJSCodeArray *carray = in_visit->fArray;
#endif
		if (in_visit->fLength > 0)
			TJSCodeArray_EndVisit(carray, &in_visit->u.ArrayVisit);
	}
	TJSFunction_Unlock(self);
}

TJSIDList *
TJSFunction_ArgLock(TJSFunction self)
{
	return &TJSFunction_Lock(self)->fArg;
}

TJSIDList *
TJSFunction_LocalLock(TJSFunction self)
{
	return &TJSFunction_Lock(self)->fLocal;
}

TJSFunctionList *
TJSFunction_FunctionLock(TJSFunction self)
{
	return &TJSFunction_Lock(self)->fFunction;
}

TJSIDList *
TJSFunction_ArgLocate(TJSFunction self)
{
	return &TJSFunction_Locate(self)->fArg;
}

TJSIDList *
TJSFunction_LocalLocate(TJSFunction self)
{
	return &TJSFunction_Locate(self)->fLocal;
}

TJSFunctionList *
TJSFunction_FunctionLocate(TJSFunction self)
{
	return &TJSFunction_Locate(self)->fFunction;
}

TJSString
TJSFunction_MakeString(TJSFunction self)
{
	TJSString result;
	TJSStringFormatCookie cookie;
	iTJSFunction *iself;
	slim_pix pix;
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	slim_char *text;
#endif
	TFixedString arg_name;
	slim_bool ok;
	ok = slim_true;

	result = JSString_NewSS(SLIM_T("function "), 9);
	if (!result)
		return slim_nil;
	iself = TJSFunction_Lock(self);
	TJSString_StartFormat(result, &cookie);
	if (iself->fFuncName)
		ok = ok && TJSString_FormatFS(result, &cookie, iself->fFuncName);
	else
		ok = ok && TJSString_FormatSS(result, &cookie, SLIM_T("anonymous"), 9);
	ok = ok && TJSString_FormatChar(result, &cookie, SLIM_C('('));
	pix = TJSIDList_First(&iself->fArg);
	while(pix && ok) {
		arg_name = TJSIDList_GetItem(&iself->fArg, pix);
		ok = ok && TJSString_FormatFS(result, &cookie, arg_name);
		pix = TJSIDList_Next(&iself->fArg, pix);
		if (pix) {
			ok = ok && TJSString_FormatChar(result, &cookie, SLIM_C(','));
		}
	}
	ok = ok && TJSString_FormatSS(result, &cookie, SLIM_T(") {"), 3);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	if (!(iself->fFuncFlag & JS_FUNCTION_FLAG_HIDE_SOURCE)) {
		text = TJSString_Lock(iself->fText);
		ok = ok && TJSString_FormatSS(result, &cookie, text + iself->fOfflen.off, iself->fOfflen.len);
		TJSString_Unlock(iself->fText);
	}
#endif
	ok = ok && TJSString_FormatChar(result, &cookie, SLIM_C('}'));

	TJSString_EndFormat(result, &cookie);
	TJSFunction_Unlock(self);
	if (ok) {
		return result;
	} else {
		TJSString_Delete(result);
		return slim_nil;
	}
}

static void
TJSFunction_OptimizeCodeArray(TJSFunction self)
{
	iTJSFunction *iself;
	TJSCodeArray *carray;
	TJSCodeLinearArray larray;
	TJSCode *codes;
	slim_int len, bytes, i;
	slim_bool b;

	iself = TJSFunction_Lock(self);
	SLIM_ASSERT(!(iself->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	carray = &iself->u.CodeArray;
	len = TJSCodeArray_Length(carray);
	bytes = len * sizeof(TJSCode);
	if (bytes >= SLIM_MEMORY_BSIZE / 2) {
		iself->fFuncFlag |= JS_FUNCTION_FLAG_ARRAY_OPTIMIZED;
		TJSFunction_Unlock(self);
		return;
	}
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSCodeLinearArray_InitWithMargin(&larray, sizeof(TJSCode), bytes);
	SLIM_FROM_POP();
	if (!b) {
		TJSFunction_Unlock(self);
		return;
	}
	SLIM_VERIFY(TJSCodeLinearArray_SetLength(&larray, len) != slim_false);
	codes = TJSCodeLinearArray_LocateBuffer(&larray);
	for(i = 0; i < len; i++, codes++) {
		TJSCodeArray_GetItem(carray, i, codes);
	}
	TJSCodeLinearArray_UnlocateBuffer(&larray);
	TJSCodeArray_Finalize(carray);
	TJSCodeLinearArray_Move(&iself->u.CodeLinearArray, &larray);
	iself->fFuncFlag |= JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY;
	TJSFunction_Unlock(self);
}

static slim_int
TJSFunction_CodeLength(TJSFunction self)
{
	iTJSFunction *iself;
	slim_int len;

	iself = TJSFunction_Locate(self);
	if (iself->fFuncFlag & JS_FUNCTION_FLAG_LINEARARRAY)
		len = TJSCodeLinearArray_Length(&iself->u.CodeLinearArray);
	else
		len = TJSCodeArray_Length(&iself->u.CodeArray);
	TJSFunction_Unlocate(self);
	return len;
}

slim_int
TJSFunction_NumOfVariables(TJSFunction self)
{
	slim_int num_of_variables;
	TJSIDList *id_array;
	TJSFunctionList *f_list;

	/* arguments */
	id_array = TJSFunction_ArgLocate(self);
	num_of_variables = TJSIDList_Length(id_array);
	TJSFunction_ArgUnlocate(self);
	/* arguments property */
	num_of_variables += 1;
	/* local variables */
	id_array = TJSFunction_LocalLocate(self);
	num_of_variables += TJSIDList_Length(id_array);
	TJSFunction_LocalUnlocate(self);
	/* function */
	f_list = TJSFunction_FunctionLocate(self);
	num_of_variables += TJSFunctionList_Length(f_list);
	TJSFunction_FunctionUnlocate(self);
	return num_of_variables;
}

slim_bool
TJSFunction_AddVariablesToBindHash(TJSFunction self, TJSBindHash in_hash, TJSClass *in_class)
{
	TFixedString id;
	slim_int len, i;
	TJSFunction tfunc2, *pfunc;
	TJSIDList *id_array;
	TJSFunctionList *f_array;
	TListVisit visit;
	slim_pix pix;

	/* arguments */
	id_array = TJSFunction_ArgLock(self);
	len = TJSIDList_Length(id_array);
	pix = TJSIDList_First(id_array);
	for (i = 0; i < len; i++) {
		id = TJSIDList_GetItem(id_array, pix);
		TJSBindHash_InsertProperty(in_hash, id);
		pix = TJSIDList_Next(id_array, pix);
	}
	TJSFunction_ArgUnlock(self);

	/* arguments property */
	TJSBindHash_InsertProperty(in_hash, in_class->fFS_arguments);

	/* Add local variables */
	id_array = TJSFunction_LocalLock(self);
	len = TJSIDList_Length(id_array);
	pix = TJSIDList_First(id_array);
	for (i = 0; i < len; i++) {
		id = TJSIDList_GetItem(id_array, pix);
		TJSBindHash_InsertProperty(in_hash, id);
		pix = TJSIDList_Next(id_array, pix);
	}
	TJSFunction_LocalUnlock(self);

	f_array = TJSFunction_FunctionLock(self);
	/* Add functions */
	if (TJSFunctionList_BeginVisit(f_array, slim_pix_nil, &visit)) {
		pfunc = TJSFunctionList_VisitFirst(f_array, &visit);
		while(pfunc) {
			tfunc2 = *pfunc;
			if (TJSFunction_CodeType(tfunc2) != JS_CODETYPE_FUNCTIONDECLARATION ||
				(id = TJSFunction_FuncName(tfunc2)) == slim_nil) {
				goto next;
			}
			TJSBindHash_InsertProperty(in_hash, id);
next:
			pfunc = TJSFunctionList_VisitNext(f_array, &visit);
		}
		TJSFunctionList_EndVisit(f_array, &visit);
	}
	TJSFunction_FunctionUnlock(self);
	return slim_true;
}

#define JS_BJS_HEADER_VERSION 0x30313030	/* 0.1.0.0 */

#if 0
#define JS_BIN_DP SLIM_DP
#define JS_BIN_DPW SLIM_DPW
#else
#define JS_BIN_DP(arg)
#define JS_BIN_DPW(arg)
#endif

enum {
	JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING,
	JS_FUNCTABLEENTRY_TYPES
};

struct TJSFuncTableEntry_Common_ {
	slim_int fType;
};
typedef struct TJSFuncTableEntry_Common_ TJSFuncTableEntry_Common;

struct TJSFuncTableEntry_FixedString_ {
	slim_int fType;
	TFixedString fFixedString;
};
typedef struct TJSFuncTableEntry_FixedString_ TJSFuncTableEntry_FixedString;

union TJSFuncTableEntry_ {
	TJSFuncTableEntry_Common uCommon;
	TJSFuncTableEntry_FixedString uFixedString;
};
typedef union TJSFuncTableEntry_ TJSFuncTableEntry;

struct TJSFunctionSerializer_ {
	TSpecFastArray fTable;
};
typedef struct TJSFunctionSerializer_ TJSFunctionSerializer;

static slim_bool
TJSFunctionSerializer_Initialize(TJSFunctionSerializer *self)
{
	return TSpecFastArray_Initialize(&self->fTable, sizeof(TJSFuncTableEntry));
}

static void
TJSFunctionSerializer_Finalize(TJSFunctionSerializer *self)
{
	TSpecFastArray_Finalize(&self->fTable);
}

static slim_int
TJSFunctionSerializer_TableFindFixedString(TJSFunctionSerializer *self, TFixedString in_fs)
{
	slim_int len, i;
	TJSFuncTableEntry *entry;

	SLIM_ASSERT(in_fs != slim_nil);

	len = TSpecFastArray_Length(&self->fTable);
	for(i = 0; i < len; i++) {
		entry = TSpecFastArray_LocateItem(&self->fTable, i);
		switch(entry->uCommon.fType) {
		case JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING:
			if (in_fs == entry->uFixedString.fFixedString) {
				TSpecFastArray_UnlocateItem(&self->fTable, i);
				return i;
			}
			break;
		}
		TSpecFastArray_UnlocateItem(&self->fTable, i);
	}
	return -1;
}

static slim_bool
TJSFunctionSerializer_TableRegisterFixedString(TJSFunctionSerializer *self, TFixedString in_fs)
{
	slim_int entry_index;
	TJSFuncTableEntry_FixedString entry;

	entry_index = TJSFunctionSerializer_TableFindFixedString(self, in_fs);
	if (entry_index < 0) {
		entry.fType = JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING;
		entry.fFixedString = in_fs;
		if (TSpecFastArray_Append(&self->fTable, &entry) < 0)
			return slim_false;
	}
	return slim_true;
}

static slim_bool
TJSFunctionSerializer_MakeTableForIDList(TJSFunctionSerializer *self, TJSIDList *in_list)
{
	slim_pix pix;
	TFixedString fs;

	pix = TJSIDList_First(in_list);
	while(pix != slim_pix_nil) {
		fs = TJSIDList_GetItem(in_list, pix);
		if (!TJSFunctionSerializer_TableRegisterFixedString(self, fs)) {
			return slim_false;
		}
		pix = TJSIDList_Next(in_list, pix);
	}
	return slim_true;
}

static slim_bool
TJSFunctionSerializer_MakeTable(TJSFunctionSerializer *self, TJSFunction in_function)
{
	TJSCode code;
	slim_int i, code_len;
	TJSFunctionList *func_list;
	TListVisit visit;
	TJSFunction *pfunc;
	iTJSFunction *ifunc;

	/* funcname */
	ifunc = TJSFunction_Lock(in_function);
	if (ifunc->fFuncName) {
		if (!TJSFunctionSerializer_TableRegisterFixedString(self, ifunc->fFuncName)) {
			TJSFunction_Unlock(in_function);
			return slim_false;
		}
	}
	if (!TJSFunctionSerializer_MakeTableForIDList(self, &ifunc->fArg)) {
		TJSFunction_Unlock(in_function);
		return slim_false;
	}
	if (!TJSFunctionSerializer_MakeTableForIDList(self, &ifunc->fLocal)) {
		TJSFunction_Unlock(in_function);
		return slim_false;
	}
	TJSFunction_Unlock(in_function);

	code_len = TJSFunction_CodeLength(in_function);
	for(i = 0; i < code_len; i++) {
		TJSFunction_GetItem(in_function, i, &code);
		switch(code.uBase.fType) {
		case JS_PRM_ID:
		case JS_PRM_LID:
		case JS_PRM_DID:
		case JS_RSRV_VAR:
		case JS_RSRV_CATCH:
			if (!TJSFunctionSerializer_TableRegisterFixedString(self, code.uID.fID))
				return slim_false;
			break;
		}
	}
	func_list = TJSFunction_FunctionLock(in_function);
	if (TJSFunctionList_BeginVisit(func_list, slim_pix_nil, &visit)) {
		pfunc = TJSFunctionList_VisitFirst(func_list, &visit);
		while (pfunc) {
			TJSFunctionSerializer_MakeTable(self, *pfunc);
			pfunc = TJSFunctionList_VisitNext(func_list, &visit);
		}
		TJSFunctionList_EndVisit(func_list, &visit);
	}
	TJSFunction_FunctionUnlock(in_function)
	return slim_true;
}

static slim_int
TJSFunctionSerializer_WriteTable(TJSFunctionSerializer *self, slim_char **inout_dst, slim_int *inout_len)
{
	slim_int i, list_len, str_len;
	TFixedString fs;
	TJSFuncTableEntry *entry;

	/* type for table */
	SLIM_POKE_32_LE_UA(*inout_dst, JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING);
	*inout_dst += 4; *inout_len -= 4;
	/* size of table */
	list_len = TSpecFastArray_Length(&self->fTable);
	SLIM_POKE_32_LE_UA(*inout_dst, list_len);
	*inout_dst += 4; *inout_len -= 4;
	for(i = 0; i < list_len; i++) {
		entry = TSpecFastArray_LocateItem(&self->fTable, i);
		switch(entry->uCommon.fType) {
		case JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING:
			/* TFixedString */
			fs = entry->uFixedString.fFixedString;
			str_len = TFixedString_Length(fs);
			SLIM_POKE_32_LE_UA(*inout_dst, str_len);
			*inout_dst += 4; *inout_len -= 4;
			slim_memcpy(*inout_dst, TFixedString_Locate(fs), str_len);
			*inout_dst += str_len; *inout_len -= str_len;
			TFixedString_Unlocate(fs);
			break;
		}
		TSpecFastArray_UnlocateItem(&self->fTable, i);
	}
	/* end of table */
	SLIM_POKE_32_LE_UA(*inout_dst, -1);
	*inout_dst += 4; *inout_len -= 4;
	return SLIM_E_OK;
}

static slim_int
TJSFunctionSerializer_WriteJSString(TJSFunctionSerializer *self, TJSString in_string, slim_char **inout_dst, slim_int *inout_len)
{
	slim_int str_len;
	slim_char *ptr;

	ptr = TJSString_Lock(in_string);
	str_len = TJSString_Length(in_string);
	SLIM_POKE_32_LE_UA(*inout_dst, str_len);
	*inout_dst += 4; *inout_len -= 4;
	slim_memcpy(*inout_dst, ptr, str_len);
	*inout_dst += str_len; *inout_len -= str_len;
	TJSString_Unlock(in_string);
	return SLIM_E_OK;
}

static slim_int
TJSFunctionSerializer_WriteIDList(TJSFunctionSerializer *self, TJSIDList *in_list, slim_char **inout_dst, slim_int *inout_len)
{
	slim_int list_len, entry_index;
	slim_pix pix;
	TFixedString fs;

	/* length */
	list_len = TJSIDList_Length(in_list);
	SLIM_POKE_32_LE_UA(*inout_dst, list_len);
	*inout_dst += 4; *inout_len -= 4;

	/* fs */
	pix = TJSIDList_First(in_list);
	while(pix != slim_pix_nil) {
		fs = TJSIDList_GetItem(in_list, pix);
		entry_index = TJSFunctionSerializer_TableFindFixedString(self, fs);
		SLIM_ASSERT(entry_index >= 0);
		SLIM_POKE_32_LE_UA(*inout_dst, entry_index);
		*inout_dst += 4; *inout_len -= 4;
		pix = TJSIDList_Next(in_list, pix);
		list_len--;
	}
	SLIM_ASSERT(list_len == 0);
	return SLIM_E_OK;
}

#define TJSFunctionList_First(self) (TJSOpaqueCompoList_First(&((self)->fBase)))
#define TJSFunctionList_Next(self, pix) (TJSOpaqueCompoList_Next(&((self)->fBase), (pix)))

static slim_int
TJSFunctionSerializer_WriteFunction(TJSFunctionSerializer *self, TJSFunction in_function, slim_char **inout_dst, slim_int *inout_len)
{
	slim_char *dst;
	slim_int dst_len, version, flag, codetype, i, code_len, type, entry_index, err, num_of_funcs;
	iTJSFunction *ifunc;
	TJSFunction func;
	slim_pix pix;
	TJSCode code;

	dst = *inout_dst;
	dst_len = *inout_len;
	/* header */
	version = 0x3030;
	SLIM_POKE_16_LE_UA(dst, version);
	dst += 2; dst_len -= 2;

	ifunc = TJSFunction_Lock(in_function);
	/* flag, codetype */
	flag = ifunc->fFuncFlag & ~(JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY);
	*dst = (slim_char)flag;
	dst += 1; dst_len -= 1;
	codetype = ifunc->fCodeType;
	*dst = (slim_char)codetype;
	dst += 1; dst_len -= 1;
	/* fFuncName */
	if (ifunc->fFuncName) {
		entry_index = TJSFunctionSerializer_TableFindFixedString(self, ifunc->fFuncName);
		SLIM_ASSERT(entry_index >= 0);
	} else {
		entry_index = -1;
	}
	SLIM_POKE_32_LE_UA(dst, entry_index);
	dst += 4; dst_len -= 4;
	/* arg list */
	err = TJSFunctionSerializer_WriteIDList(self, &ifunc->fArg, &dst, &dst_len);
	SLIM_ASSERT(err == SLIM_E_OK);
	/* local list */
	err = TJSFunctionSerializer_WriteIDList(self, &ifunc->fLocal, &dst, &dst_len);
	SLIM_ASSERT(err == SLIM_E_OK);
	TJSFunction_Unlock(in_function);

	code_len = TJSFunction_CodeLength(in_function);
	/* code length */
JS_BIN_DPW(("[%d:code_len]", dst - *inout_dst));
	SLIM_POKE_32_LE_UA(dst, code_len);
	dst += 4; dst_len -= 4;
	for(i = 0; i < code_len; i++) {
		TJSFunction_GetItem(in_function, i, &code);
		/* type */
		type = code.uBase.fType;
		SLIM_ASSERT(type >= 0 && type <= 255);
/*JS_BIN_DPW(("[%d]", dst - *inout_dst));*/
		*dst = (slim_char)type;
		dst += 1; dst_len -= 1;
		switch(type) {
		case JS_PRM_ID:
		case JS_PRM_LID:
		case JS_PRM_DID:
			entry_index = TJSFunctionSerializer_TableFindFixedString(self, code.uID.fID);
			SLIM_ASSERT(entry_index >= 0);
			SLIM_POKE_32_LE_UA(dst, entry_index);
			dst += 4; dst_len -= 4;
			SLIM_POKE_32_LE_UA(dst, code.uID.fIDFlag);
			dst += 4; dst_len -= 4;
			break;
		case JS_RSRV_VAR:
		case JS_RSRV_CATCH:
			entry_index = TJSFunctionSerializer_TableFindFixedString(self, code.uID.fID);
			SLIM_ASSERT(entry_index >= 0);
			SLIM_POKE_32_LE_UA(dst, entry_index);
			dst += 4; dst_len -= 4;
			break;
		case JS_PRM_STRING:
			err = TJSFunctionSerializer_WriteJSString(self, code.uString.fString, &dst, &dst_len);
			SLIM_ASSERT(err == SLIM_E_OK);
			break;
		case JS_PRM_DOUBLE:
			/* Ugh!: */
			/* jsdouble = code.uDouble.fDouble; */
			SLIM_TRACE();
			SLIM_DP(("double is not supported."));
			break;
		case JS_PRM_INT:
		case JS_PRM_MINUSZERO:
			SLIM_POKE_32_LE_UA(dst, code.uInt.fInt);
			dst += 4; dst_len -= 4;
			break;
		case JS_PRM_BOOL:
			SLIM_POKE_32_LE_UA(dst, code.uBool.fBool);
			dst += 4; dst_len -= 4;
			break;
		case JS_PRM_OBJECT:
			SLIM_TRACE();
			SLIM_DP(("object is not supported."));
			break;
		case JS_RSRV_DELETE:
		case JS_RSRV_TYPEOF:
		case JS_OPRTR_ADDITION:
		case JS_OPRTR_SUBTRACTION:
		case JS_OPRTR_MULTIPLICATION:
		case JS_OPRTR_DIVISION:
		case JS_OPRTR_REMAINDER:
		case JS_OPRTR_EQUAL:
		case JS_OPRTR_STRICTEQUAL:
		case JS_OPRTR_INEQUAL:
		case JS_OPRTR_STRICTINEQUAL:
		case JS_OPRTR_LESS:
		case JS_OPRTR_LESSEQUAL:
		case JS_OPRTR_GREATER:
		case JS_OPRTR_GREATEREQUAL:
		case JS_OPRTR_LEFTSHIFT:
		case JS_OPRTR_RIGHTSHIFT:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
		case JS_OPRTR_BITWISEAND:
		case JS_OPRTR_BITWISEXOR:
		case JS_OPRTR_BITWISEOR:
		case JS_OPRTR_COMMA:
		case JS_OPRTR_ASSIGN:
		case JS_OPRTR_ADDITIONASSIGN:
		case JS_OPRTR_SUBTRACTIONASSIGN:
		case JS_OPRTR_MULTIPLICATIONASSIGN:
		case JS_OPRTR_DIVISIONASSIGN:
		case JS_OPRTR_REMAINDERASSIGN:
		case JS_OPRTR_LEFTSHIFTASSIGN:
		case JS_OPRTR_RIGHTSHIFTASSIGN:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		case JS_OPRTR_BITWISEXORASSIGN:
		case JS_OPRTR_BITWISEORASSIGN:
		case JS_OPRTR_BITWISEANDASSIGN:
		case JS_OPRTR_PREINCREMENT:
		case JS_OPRTR_PREDECREMENT:
		case JS_OPRTR_POSTINCREMENT:
		case JS_OPRTR_POSTDECREMENT:
			SLIM_POKE_32_LE_UA(dst, code.uFlag.fFlag);
			dst += 4; dst_len -= 4;
			break;
		case JS_RSRV_FUNCTION:
			err = TJSFunctionSerializer_WriteFunction(self, code.uFunction.fFunction, &dst, &dst_len);
			SLIM_ASSERT(err == SLIM_E_OK);
			break;
		case JS_INST_JT:
		case JS_INST_JF:
		case JS_INST_J:
		case JS_INST_GETPROP:
			SLIM_POKE_32_LE_UA(dst, code.uAddr.fAddr);
			dst += 4; dst_len -= 4;
			SLIM_POKE_32_LE_UA(dst, code.uAddr.fDepth);
			dst += 4; dst_len -= 4;
			break;
		case JS_OPRTR_LOGICALOR:
		case JS_OPRTR_LOGICALAND:
		case JS_OPRTR_CONDITIONAL:
		case JS_OPRTR_COLON:
		case JS_RSRV_CASE:
			SLIM_POKE_32_LE_UA(dst, code.uAddr.fAddr);
			dst += 4; dst_len -= 4;
			break;
		case JS_INST_CALL:
		case JS_RSRV_NEW:
			SLIM_POKE_32_LE_UA(dst, code.uIntpair.fInt1);
			dst += 4; dst_len -= 4;
			SLIM_POKE_32_LE_UA(dst, code.uIntpair.fInt3);
			dst += 4; dst_len -= 4;
			break;
		case JS_RSRV_TRY:
			SLIM_POKE_32_LE_UA(dst, code.uAddrpair.fAddr1);
			dst += 4; dst_len -= 4;
			SLIM_POKE_32_LE_UA(dst, code.uAddrpair.fAddr2);
			dst += 4; dst_len -= 4;
			break;
		default:
			break;
		}
	}

	ifunc = TJSFunction_Lock(in_function);
	/* # of nest functions */
	num_of_funcs = 0;
	pix = TJSFunctionList_First(&ifunc->fFunction);
	while (pix != slim_pix_nil) {
		func = TJSFunctionList_GetItem(&ifunc->fFunction, pix);
		codetype = TJSFunction_CodeType(func);
		if (codetype == JS_CODETYPE_FUNCTIONDECLARATION) {
			num_of_funcs++;
		} else {
			SLIM_ASSERT(codetype == JS_CODETYPE_FUNCTIONEXPRESSION);
		}
		pix = TJSFunctionList_Next(&ifunc->fFunction, pix);
	}
JS_BIN_DPW(("[%d:funcs]", dst - *inout_dst));
	SLIM_POKE_32_LE_UA(dst, num_of_funcs);	dst += 4; dst_len -= 4;

	pix = TJSFunctionList_First(&ifunc->fFunction);
	while(pix != slim_pix_nil) {
		func = TJSFunctionList_GetItem(&ifunc->fFunction, pix);
		if (TJSFunction_CodeType(func) == JS_CODETYPE_FUNCTIONDECLARATION) {
			err = TJSFunctionSerializer_WriteFunction(self, func, &dst, &dst_len);
			SLIM_ASSERT(err == SLIM_E_OK);
		}
		pix = TJSFunctionList_Next(&ifunc->fFunction, pix);
	}
	TJSFunction_Unlock(in_function);

	SLIM_ASSERT(dst_len >= 0);
	*inout_dst = dst;
	*inout_len = dst_len;
	return SLIM_E_OK;
}

slim_int
TJSFunction_Serialize(TJSFunction self, slim_char **inout_dst, slim_int *inout_len)
{
	slim_int err, version;
	TJSFunctionSerializer info;

	if (!TJSFunctionSerializer_Initialize(&info))
		return SLIM_E_NOMEM;
	err = TJSFunctionSerializer_MakeTable(&info, self);
	/* header */
	version = JS_BJS_HEADER_VERSION;
	SLIM_POKE_32_LE_UA(*inout_dst, version);
	*inout_dst += 4; *inout_len -= 4;
	/* dict */
	err = TJSFunctionSerializer_WriteTable(&info, inout_dst, inout_len);
	/* function */
	err = TJSFunctionSerializer_WriteFunction(&info, self, inout_dst, inout_len);
	TJSFunctionSerializer_Finalize(&info);
	return err;
}

struct TJSFunctionDeserializer_ {
	TSpecFastArray fTable;
	TJSClass *fClass;
};
typedef struct TJSFunctionDeserializer_ TJSFunctionDeserializer;

static slim_bool
TJSFunctionDeserializer_Initialize(TJSFunctionDeserializer *self, TJSClass *in_class)
{
	self->fClass = in_class;
	return TSpecFastArray_Initialize(&self->fTable, sizeof(TJSFuncTableEntry));
}

static void
TJSFunctionDeserializer_Finalize(TJSFunctionDeserializer *self)
{
	slim_int list_len, i;
	TJSFuncTableEntry *entry;

	list_len = TSpecFastArray_Length(&self->fTable);
	for(i = 0; i < list_len; i++) {
		entry = TSpecFastArray_LockItem(&self->fTable, i);
		switch(entry->uCommon.fType) {
		case JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING:
			TFixedString_Delete(entry->uFixedString.fFixedString);
			break;
		}
		TSpecFastArray_UnlockItem(&self->fTable, i);
	}
	TSpecFastArray_Finalize(&self->fTable);
}

static slim_int
TJSFunctionDeserializer_ParseTable(TJSFunctionDeserializer *self, slim_char **inout_src,
	slim_int *inout_len)
{
	slim_int type, list_len, i, str_len;
	TJSFuncTableEntry_FixedString entry;
	TFixedString fs;

	if (*inout_len < 4)
		return SLIM_E_INVAL;
	type = SLIM_PEEK_32_LE_UA(*inout_src); *inout_src += 4; *inout_len -= 4;
	if (type != JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING)
		return SLIM_E_INVAL;
	if (*inout_len < 4)
		return SLIM_E_INVAL;
	list_len = SLIM_PEEK_32_LE_UA(*inout_src); *inout_src += 4; *inout_len -= 4;
	for(i = 0; i < list_len; i++) {
		if (*inout_len < 4)
			return SLIM_E_INVAL;
		str_len = SLIM_PEEK_32_LE_UA(*inout_src); *inout_src += 4; *inout_len -= 4;
		if (*inout_len < str_len)
			return SLIM_E_INVAL;
		fs = FixedString_NewSS(*inout_src, str_len);
		*inout_src += str_len; *inout_len -= str_len;
		if (!fs)
			return SLIM_E_NOMEM;
		entry.fType = JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING;
		entry.fFixedString = fs;
		if (!TSpecFastArray_Append(&self->fTable, &entry) < 0) {
			TFixedString_Delete(fs);
			return SLIM_E_NOMEM;
		}
	}
	if (*inout_len < 4)
		return SLIM_E_INVAL;
	type = SLIM_PEEK_32_LE_UA(*inout_src); *inout_src += 4; *inout_len -= 4;
	if (type != -1)
		return SLIM_E_INVAL;
	return SLIM_E_OK;
}

static TFixedString
TJSFunctionDeserializer_TablePeekFixedString(TJSFunctionDeserializer *self, slim_int in_index)
{
	TJSFuncTableEntry *entry;
	TFixedString fs;

	if (in_index < 0 || in_index >= TSpecFastArray_Length(&self->fTable))
		return slim_nil;
	entry = TSpecFastArray_LocateItem(&self->fTable, in_index);
	SLIM_ASSERT(entry->uCommon.fType == JS_FUNCTABLEENTRY_TYPE_FIXEDSTRING);
	fs = entry->uFixedString.fFixedString;
	TSpecFastArray_UnlocateItem(&self->fTable, in_index);
	return fs;
}

static slim_int
TJSFunctionDeserializer_ParseIDList(TJSFunctionDeserializer *self, TJSIDList *in_list, slim_char **inout_src,
	slim_int *inout_len)
{
	slim_char *src;
	slim_int src_len, list_len, i, entry_index;
	TFixedString fs;
	slim_pix pix;

	src = *inout_src;
	src_len = *inout_len;
	/* length */
	if (src_len < 4)
		return SLIM_E_INVAL;
	list_len = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
	if (src_len < 4 * list_len)
		return SLIM_E_INVAL;
	for(i = 0; i < list_len; i++) {
		entry_index = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
		fs = TJSFunctionDeserializer_TablePeekFixedString(self, entry_index);
		if (!fs)
			return SLIM_E_INVAL;
		fs = FixedString_NewFS(fs);
		pix = TJSIDList_Append(in_list, fs);
		if (pix == slim_pix_nil) {
			TFixedString_Delete(fs);
			return SLIM_E_NOMEM;
		}
	}
	*inout_src = src;
	*inout_len = src_len;
	return SLIM_E_OK;
}

static slim_int
TJSFunctionSerializer_ParseJSString(TJSFunctionDeserializer *self, slim_char **inout_src,
	slim_int *inout_len, TJSString *out_string)
{
	slim_int str_len;
	TJSString string;

	if (*inout_len < 4)
		return SLIM_E_INVAL;
	str_len = SLIM_PEEK_32_LE_UA(*inout_src); *inout_src += 4; *inout_len -= 4;
	if (*inout_len < str_len)
		return SLIM_E_INVAL;
	string = JSString_NewSS(*inout_src, str_len); *inout_src += str_len; *inout_len -= str_len;
	if (!string)
		return SLIM_E_NOMEM;
	*out_string = string;
	return SLIM_E_OK;
}

static slim_int
TJSFunctionDeserializer_ParseFunction(TJSFunctionDeserializer *self, slim_char **inout_src,
	slim_int *inout_len, TJSFunction *out_function)
{
	TJSFunction func, child_func;
	iTJSFunction *ifunc;
	TJSString source;
	slim_char *src;
	slim_int src_len, version, flag, codetype, entry_index, err, code_len, i, addr, num_of_funcs;
	TFixedString fs;
	TJSCode code;
	slim_pix pix;

	src = *inout_src;
	src_len = *inout_len;
	/* header flag codetype */
	if (src_len < 12) /* header + fFuncName + code_len */
		return SLIM_E_INVAL;
	version = SLIM_PEEK_16_LE_UA(src); src += 2; src_len -= 2;
	flag = *src; src += 1; src_len -= 1;
	codetype = *src; src += 1; src_len -= 1;
	if (version != 0x3030)
		return SLIM_E_INVAL;

#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	source = JSString_NewSS(slim_nil, 0);
	if (!source)
		return SLIM_E_NOMEM;
#else
	source = slim_nil;
#endif
	func = JSFunction_New(&self->fClass->fFunctionContainer, source, codetype, SLIM_FLAG_NONE);
	if (!func) {
		if (source)
			TJSString_Delete(source);
		return SLIM_E_NOMEM;
	}
	/* fFuncName */
	entry_index = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
	if (entry_index >= 0) {
		fs = TJSFunctionDeserializer_TablePeekFixedString(self, entry_index);
		if (!fs) {
			TJSFunction_Delete(func);
			return SLIM_E_INVAL;
		}
		fs = FixedString_NewFS(fs);
	} else
		fs = slim_nil;

	ifunc = TJSFunction_Lock(func);
	ifunc->fFuncFlag = flag|JS_FUNCTION_FLAG_BINARY;
	ifunc->fCodeType = codetype;
	ifunc->fFuncName = fs;
	err = TJSFunctionDeserializer_ParseIDList(self, &ifunc->fArg, &src, &src_len);
	if (err != SLIM_E_OK)
		goto error_exit;
	err = TJSFunctionDeserializer_ParseIDList(self, &ifunc->fLocal, &src, &src_len);
	if (err != SLIM_E_OK)
		goto error_exit;
JS_BIN_DPW(("[%d:code_len]", src - *inout_src));
	code_len = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
	for(i = 0; i < code_len; i++) {
		slim_memset(&code, 0xcd, sizeof(TJSCode));
		if (src_len < 1) {
			err = SLIM_E_INVAL;
			goto error_exit;
		}
		/* check rest length */
/* JS_BIN_DPW(("[%d]", src - *inout_src)); */
		code.uBase.fType = *src; src += 1; src_len -= 1;
		TJSCode_SetDebugInfo(&code, 0, 0, 0, 1);
		switch(code.uBase.fType) {
		case JS_PRM_ID:
		case JS_PRM_LID:
		case JS_PRM_DID:
			entry_index = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			fs = TJSFunctionDeserializer_TablePeekFixedString(self, entry_index);
			if (!fs) {
				err = SLIM_E_INVAL;
				goto error_exit;
			}
			code.uID.fID = FixedString_NewFS(fs);
			code.uID.fIDFlag = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uID.fLocalIndex = -1;
			break;
		case JS_RSRV_VAR:
		case JS_RSRV_CATCH:
			entry_index = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			fs = TJSFunctionDeserializer_TablePeekFixedString(self, entry_index);
			if (!fs) {
				err = SLIM_E_INVAL;
				goto error_exit;
			}
			code.uID.fID = FixedString_NewFS(fs);
			break;
		case JS_PRM_STRING:
			err = TJSFunctionSerializer_ParseJSString(self, &src, &src_len, &code.uString.fString);
			if (err != SLIM_E_OK)
				goto error_exit;
			break;
		case JS_PRM_DOUBLE:
			SLIM_TRACE();
			SLIM_DP(("double is not supported."));
			err = SLIM_E_INVAL;
			goto error_exit;
		case JS_PRM_INT:
		case JS_PRM_MINUSZERO:
			code.uInt.fInt = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			break;
		case JS_PRM_BOOL:
			code.uBool.fBool = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			break;
		case JS_PRM_OBJECT:
			SLIM_TRACE();
			SLIM_DP(("object is not supported."));
			err = SLIM_E_INVAL;
			goto error_exit;
		case JS_RSRV_DELETE:
		case JS_RSRV_TYPEOF:
		case JS_OPRTR_ADDITION:
		case JS_OPRTR_SUBTRACTION:
		case JS_OPRTR_MULTIPLICATION:
		case JS_OPRTR_DIVISION:
		case JS_OPRTR_REMAINDER:
		case JS_OPRTR_EQUAL:
		case JS_OPRTR_STRICTEQUAL:
		case JS_OPRTR_INEQUAL:
		case JS_OPRTR_STRICTINEQUAL:
		case JS_OPRTR_LESS:
		case JS_OPRTR_LESSEQUAL:
		case JS_OPRTR_GREATER:
		case JS_OPRTR_GREATEREQUAL:
		case JS_OPRTR_LEFTSHIFT:
		case JS_OPRTR_RIGHTSHIFT:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
		case JS_OPRTR_BITWISEAND:
		case JS_OPRTR_BITWISEXOR:
		case JS_OPRTR_BITWISEOR:
		case JS_OPRTR_COMMA:
		case JS_OPRTR_ASSIGN:
		case JS_OPRTR_ADDITIONASSIGN:
		case JS_OPRTR_SUBTRACTIONASSIGN:
		case JS_OPRTR_MULTIPLICATIONASSIGN:
		case JS_OPRTR_DIVISIONASSIGN:
		case JS_OPRTR_REMAINDERASSIGN:
		case JS_OPRTR_LEFTSHIFTASSIGN:
		case JS_OPRTR_RIGHTSHIFTASSIGN:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		case JS_OPRTR_BITWISEXORASSIGN:
		case JS_OPRTR_BITWISEORASSIGN:
		case JS_OPRTR_BITWISEANDASSIGN:
		case JS_OPRTR_PREINCREMENT:
		case JS_OPRTR_PREDECREMENT:
		case JS_OPRTR_POSTINCREMENT:
		case JS_OPRTR_POSTDECREMENT:
			code.uFlag.fFlag = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			break;
		case JS_RSRV_FUNCTION:
			err = TJSFunctionDeserializer_ParseFunction(self, &src, &src_len, &code.uFunction.fFunction);
			if (err != SLIM_E_OK)
				goto error_exit;
			pix = TJSFunctionList_Append(&ifunc->fFunction, code.uFunction.fFunction);
			if (pix == slim_pix_nil) {
				TJSFunction_Delete(code.uFunction.fFunction);
				err = SLIM_E_NOMEM;
				goto error_exit;
			}
			break;
		case JS_INST_JT:
		case JS_INST_JF:
		case JS_INST_J:
		case JS_INST_GETPROP:
			addr = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uAddr.fAddr = (TJSAddr)addr;
			code.uAddr.fDepth = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			break;
		case JS_OPRTR_LOGICALOR:
		case JS_OPRTR_LOGICALAND:
		case JS_OPRTR_CONDITIONAL:
		case JS_OPRTR_COLON:
		case JS_RSRV_CASE:
			addr = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uAddr.fAddr = (TJSAddr)addr;
			break;
		case JS_INST_CALL:
		case JS_RSRV_NEW:
			code.uIntpair.fInt1 = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uIntpair.fInt3 = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			break;
		case JS_RSRV_TRY:
			addr = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uAddrpair.fAddr1 = (TJSAddr)addr;
			addr = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
			code.uAddrpair.fAddr2 = (TJSAddr)addr;
			break;
		default:
			break;
		}
		if (TJSCodeArray_Append(&ifunc->u.CodeArray, &code) < 0) {
			TJSCode_Delete(&code, ifunc->fFuncFlag);
			err = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
JS_BIN_DPW(("[%d:funcs]", src - *inout_src));
	/* # of child functions */
	if (src_len < 4) {
		err = SLIM_E_INVAL;
		goto error_exit;
	}
	num_of_funcs = SLIM_PEEK_32_LE_UA(src); src += 4; src_len -= 4;
	for(i = 0; i < num_of_funcs; i++) {
		err = TJSFunctionDeserializer_ParseFunction(self, &src, &src_len, &child_func);
		if (err != SLIM_E_OK)
			goto error_exit;
		pix = TJSFunctionList_Append(&ifunc->fFunction, child_func);
		if (pix == slim_pix_nil) {
			TJSFunction_Delete(child_func);
			err = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
	if (!TJSFunction_OptimizeLocalVariable(func, self->fClass)) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}
	TJSFunction_Unlock(func);
	TJSFunction_OptimizeCodeArray(func);
	*inout_src = src;
	*inout_len = src_len;
	*out_function = func;
	return SLIM_E_OK;
error_exit:
	TJSFunction_Unlock(func);
	TJSFunction_Delete(func);
	*inout_src = src;
	*inout_len = src_len;
	return err;
}

slim_int
JSFunction_NewBin(TJSThread in_thrd, slim_char *in_s, slim_int in_len, slim_int in_type, slim_int in_func_flag,
	TJSFunction *out_function)
{
	slim_char *src;
	slim_int len, version, err;
	TJSFunctionDeserializer info;

	src = in_s;
	len = in_len;

	if (!TJSFunctionDeserializer_Initialize(&info, TJSThread_JSClass(in_thrd)))
		return SLIM_E_NOMEM;
	/* header */
	if (len < 4) {
		err = SLIM_E_INVAL;
		goto parse_end;
	}
	version = SLIM_PEEK_32_LE_UA(src); src += 4; len -= 4;
	if (version != JS_BJS_HEADER_VERSION) {
		err = SLIM_E_INVAL;
		goto parse_end;
	}
	/* table */
	err = TJSFunctionDeserializer_ParseTable(&info, &src, &len);
	if (err != SLIM_E_OK)
		goto parse_end;
	/* function */
	err = TJSFunctionDeserializer_ParseFunction(&info, &src, &len, out_function);
parse_end:
	TJSFunctionDeserializer_Finalize(&info);
	if (err == SLIM_E_NOMEM) {
		TJSThread_SetMemoryError(in_thrd);
	} else if (err != SLIM_E_OK) {
		TJSSyntaxErrorInfo error_info;
		error_info.fLineNumber = src - in_s;
		error_info.fMessage = JSString_NewCS(SLIM_T("bad binary"));
		if (error_info.fMessage) {
			TJSThread_SetSyntaxError_Info(in_thrd, &error_info);
			TJSString_Delete(error_info.fMessage);
		} else
			TJSThread_SetMemoryError(in_thrd);
	} else {
		SLIM_ASSERT(len == 0);
	}
	return err;
}

/* TJSParse */

static js_ctype
TJSParse_SetMemoryError(TJSParse *self)
{
	TJSLexArray_SetMemoryError(self->fLexArray);
	return JS_C_MEMORYERROR;
}

static void
TJSParse_SetSyntaxErrorX(TJSParse *self)
{
#ifdef SLIM_CONFIG_JS_DEBUG
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	TJSDebugInfo_Source info;
	TJSString source;
	TJSToken *token;
	slim_int index;

	if (self->fClass->fDebugProc) {
		info.fType = SLIM_JSDEBUG_DUMP_CURRENT_SOURCE;
		info.fClass = self->fClass;
		source = TJSFunction_SourceString(self->fFunction);
		info.fScriptSrc = TJSString_Lock(source);
		index = self->fLexArray->fParsedItems;
		if (index >= 0 && index < TJSLexArray_Length(self->fLexArray)) {
			token = TJSLexArray_LocateItem(self->fLexArray, index);
			info.fOff = token->uDebugInfo.fOfflen.off;
			info.fLen = token->uDebugInfo.fOfflen.len;
			TJSLexArray_UnlocateItem(self->fLexArray, index);
			SLIM_DP(("JavaScript SyntaxError = %.*s", info.fLen, info.fScriptSrc + info.fOff));
		} else {
			/* end of source */
			SLIM_ASSERT(index == TJSLexArray_Length(self->fLexArray));
			info.fOff = TJSString_Length(source);
			info.fLen = 0;
			SLIM_DP(("JavaScript SyntaxError at the end of source"));
		}
		(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
		TJSString_Unlock(source);
	}
#endif
#endif
}

#ifdef SLIM_CONFIG_JS_DEBUG
static void
TJSParse_NotifyErrorMessage_BadSymbol(TJSParse *self, slim_int in_expected, TJSToken *in_token)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.BadSymbol.fMessageType = SLIM_JSERRMES_BADSYMBOL;
	info.u.BadSymbol.fExpectedSymbol = in_expected;
	info.u.BadSymbol.fToken = in_token;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}

static void
TJSParse_NotifyErrorMessage_BadCorrespond(TJSParse *self, slim_int in_symbol)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.BadCorrespond.fMessageType = SLIM_JSERRMES_BADCORRESPOND;
	info.u.BadCorrespond.fSymbol = in_symbol;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}

static void
TJSParse_NotifyErrorMessage_NoExpression(TJSParse *self)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.NoExpression.fMessageType = SLIM_JSERRMES_NOEXPRESSION;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}

static void
TJSParse_NotifyErrorMessage_InvalidReturn(TJSParse *self)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.InvalidReturn.fMessageType = SLIM_JSERRMES_INVALIDRETURN;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}

static void
TJSParse_NotifyErrorMessage_DuplicateLabel(TJSParse *self)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.DuplicateLabel.fMessageType = SLIM_JSERRMES_DUPLICATELABEL;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}

static void
TJSParse_NotifyErrorMessage_NoLabel(TJSParse *self, slim_int in_symbol, TFixedString in_label)
{
	TJSDebugInfo_NotifyError info;

	if (!self->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = self->fClass;
	info.fLine = self->fCurrentLine;
	info.u.NoLabel.fMessageType = SLIM_JSERRMES_NOLABEL;
	info.u.NoLabel.fSymbol = in_symbol;
	info.u.NoLabel.fName = in_label;
	(*self->fClass->fDebugProc)((TJSDebugInfo*)&info);
}
#else
#define TJSParse_NotifyErrorMessage_BadSymbol(self, symbol, token) ((void)0)
#define TJSParse_NotifyErrorMessage_BadCorrespond(self, symbol) ((void)0)
#define TJSParse_NotifyErrorMessage_NoExpression(self) ((void)0)
#define TJSParse_NotifyErrorMessage_InvalidReturn(self) ((void)0)
#define TJSParse_NotifyErrorMessage_DuplicateLabel(self) ((void)0)
#define TJSParse_NotifyErrorMessage_NoLabel(self, symbol, label) ((void)0)
#endif

static js_ctype
TJSParse_SetSyntaxError_CS(TJSParse *self, slim_char *in_message)
{
	TJSSyntaxErrorInfo info;
	info.fMessage = JSString_NewCS(in_message);
	info.fLineNumber = self->fCurrentLine;
	if (info.fMessage) {
		TJSParse_SetSyntaxErrorX(self);
		TJSThread_SetSyntaxError_Info(self->fLexArray->fThread, &info);
		TJSString_Delete(info.fMessage);
	} else {
		TJSThread_SetMemoryError(self->fLexArray->fThread);
	}
	return JS_C_USERERROR;
}

static js_ctype
TJSParse_SetSyntaxError_BadSymbol(TJSParse *self, slim_int in_expected, TJSToken *in_token)
{
	TJSString message;
	TJSStringFormatCookie cookie;
	js_ctype err;

	TJSParse_NotifyErrorMessage_BadSymbol(self, in_expected, in_token);
	message = JSString_NewSS(slim_nil, 0);
	if (!message)
		return TJSParse_SetMemoryError(self);
	TJSString_StartFormat(message, &cookie);

	if (in_expected >= JS_RSRVS && in_expected < JS_OPRTRS) {

		TJSString_FormatSS(message, &cookie, JSSpell_GetItemName(in_expected), JSSpell_GetItemNameLen(in_expected));
		TJSString_FormatCS(message, &cookie, SLIM_T(" is missing."));
	} else if (in_expected == JS_PRM_ID) {
		TJSString_FormatCS(message, &cookie, SLIM_T("Identifier is missing. "));
	}
	if (in_token) {
		if (in_token->uBase.fType == JS_PRM_ID ||
			in_token->uBase.fType == JS_PRM_DID ||
			in_token->uBase.fType == JS_PRM_LID) {
			TJSString_FormatCS(message, &cookie, SLIM_T("This is an unexpected identifier. "));
		} else {
			TJSString_FormatCS(message, &cookie, SLIM_T("This is an unexpected symbol. "));
		}
		TJSString_FormatTJSTokenX(message, &cookie, in_token);
	} else {
		TJSString_FormatCS(message, &cookie, SLIM_T("Source code is incomplete."));
	}
	TJSString_EndFormat(message, &cookie);
	err = TJSParse_SetSyntaxError_CS(self, TJSString_Lock(message));
	TJSString_Unlock(message);
	TJSString_Delete(message);
	return err;
}

static js_ctype
TJSParse_SetSyntaxError_InvalidAssign(TJSParse *self)
{
	JSDebug_NotifyErrorMessage_InvalidAssign(self->fClass, self->fCurrentLine);
	return TJSParse_SetSyntaxError_CS(self, SLIM_T("Assignment operator appears at an invalid position."));
}

static js_ctype
TJSParse_SetSyntaxError_BadCorrespond(TJSParse *self, slim_int in_symbol)
{
	TJSParse_NotifyErrorMessage_BadCorrespond(self, in_symbol);
	if (in_symbol == JS_OPRTR_CONDITIONAL) {
		return TJSParse_SetSyntaxError_CS(self, SLIM_T("Ternary operator ':' is missing."));
	} else {
		return TJSParse_SetSyntaxError_CS(self, SLIM_T("Parenthesis is not closed."));
	}
}

static js_ctype
TJSParse_SetSyntaxError_NoExpression(TJSParse *self)
{
	TJSParse_NotifyErrorMessage_NoExpression(self);
	return TJSParse_SetSyntaxError_CS(self, SLIM_T("Expression is missing."));
}

static js_ctype
TJSParse_SetSyntaxError_InvalidReturn(TJSParse *self)
{
	TJSParse_NotifyErrorMessage_InvalidReturn(self);
	return TJSParse_SetSyntaxError_CS(self, SLIM_T("There is an invalid return statement."));
}

static js_ctype
TJSParse_SetSyntaxError_DuplicateLabel(TJSParse *self)
{
	TJSParse_NotifyErrorMessage_DuplicateLabel(self);
	return TJSParse_SetSyntaxError_CS(self, SLIM_T("Label name is duplicated."));
}

static js_ctype
TJSParse_SetSyntaxError_NoLabel(TJSParse *self, slim_int in_symbol, TFixedString in_label)
{
	slim_char *s;

	TJSParse_NotifyErrorMessage_NoLabel(self, in_symbol, in_label);
	if (!in_label) {
		if (in_symbol == JS_RSRV_BREAK) {
			s = SLIM_T("Label used in the break statement does not exist.");
		} else {
			s = SLIM_T("Label used in the continue statement does not exist.");
		}
	} else {
		s = SLIM_T("Undefined label has been used.");
	}
	return TJSParse_SetSyntaxError_CS(self, s);
}

static slim_bool
TJSParse_Initialize(TJSParse *self, TJSFunction in_function, TJSLexArray *in_lex,
					TJSClass *in_class)
{

	SLIM_ASSERT(in_function && in_lex->fThread);

	self->fLexArray = in_lex;
	self->fClass = in_class;

	if (TJSLexArray_CheckError(in_lex))
		return slim_false;

	self->fFlagLT = slim_false;
	self->fFunction = in_function;
	self->fLen = TJSLexArray_BeginVisit(self->fLexArray, 0, &self->fVisit);
	self->fCurrentLine = -1;
	return slim_true;
}

static void
TJSParse_Finalize(TJSParse *self, TJSLexArray *in_lex)
{
	TJSToken *vp;

	if (TJSLexArray_Length(self->fLexArray) > 0)
		TJSLexArray_EndVisit(self->fLexArray, &self->fVisit);

	if (!TJSParse_CheckError(self) && self->fLen > 0) {
		vp = TJSLexArray_LockItem(in_lex, in_lex->fParsedItems);
		TJSParse_SetSyntaxError_BadSymbol(self, -1, vp);
		TJSLexArray_UnlockItem(in_lex, in_lex->fParsedItems);
	}
}

static TJSToken *
TJSParse_ReadToken(TJSParse *self)
{
	TJSToken *vp;

	SLIM_ASSERT(self->fLen >= 0);
	while(self->fLen > 0) {
		vp = TJSLexArray_VisitAt(self->fLexArray, self->fLexArray->fParsedItems, &self->fVisit);
		if (vp->uBase.fType != JS_PRM_LINETERM)
			return self->fLastToken = vp;
		self->fLexArray->fParsedItems++;
		self->fLen--;
#ifdef SLIM_CONFIG_JS_DEBUG
		self->fCurrentLine = vp->uDebugInfo.fLine;
#endif
		if (TJSParse_CheckEnableAutoSemicolon(self))
			self->fFlagLT = slim_true;
	}
	if (TJSParse_CheckEnableAutoSemicolon(self))
		self->fFlagLT = slim_true;
	return self->fLastToken = slim_nil;
}

#define TJSParse_Next(self) ((self)->fFlagLT = slim_false, ++((self)->fLexArray->fParsedItems), --((self)->fLen))

static void
TJSParse_RemoveLexArray(TJSParse *self)
{
	TJSLexArray *lexarray = self->fLexArray;
	slim_int index;

	index = lexarray->fParsedItems;
	if (index > TArrayVisit_CurrentIndex(&self->fVisit)) {
		index = TArrayVisit_CurrentIndex(&self->fVisit);
	}
	while (TJSLexArray_StartIndex(lexarray) < index) {
		TJSLexArray_RemoveFirst(lexarray);
	}
}

static slim_bool
TJSParse_MatchToken(TJSParse *in_parse, slim_int in_type)
{
	TJSToken *vp;
	if ((vp = TJSParse_ReadToken(in_parse)) == slim_nil || vp->uBase.fType != in_type) {
		TJSParse_SetSyntaxError_BadSymbol(in_parse, in_type, vp);
		return slim_false;
	}
	TJSParse_Next(in_parse);
	return slim_true;
}

/* The return value is the type of the last element in this array. */

static slim_int
TJSParse_AppendCode(TJSParse *self, TJSCodeArray *in_carray, TJSCode *in_item)
{
	TJSCode *p1, *p2, code;
	slim_int len, ret;
	iTJSFunction *ifunc;

	switch(in_item->uBase.fType) {
		/* The optimization of binary operators */
	case JS_OPRTR_ADDITION:
	case JS_OPRTR_SUBTRACTION:
	case JS_OPRTR_MULTIPLICATION:
	case JS_OPRTR_DIVISION:
	case JS_OPRTR_REMAINDER:
	case JS_OPRTR_EQUAL:
	case JS_OPRTR_STRICTEQUAL:
	case JS_OPRTR_INEQUAL:
	case JS_OPRTR_STRICTINEQUAL:
	case JS_OPRTR_LESS:
	case JS_OPRTR_LESSEQUAL:
	case JS_OPRTR_GREATER:
	case JS_OPRTR_GREATEREQUAL:
	case JS_OPRTR_LEFTSHIFT:
	case JS_OPRTR_RIGHTSHIFT:
	case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
	case JS_OPRTR_BITWISEAND:
	case JS_OPRTR_BITWISEXOR:
	case JS_OPRTR_BITWISEOR:
	case JS_OPRTR_COMMA:
		len = TJSCodeArray_Length(in_carray);
		SLIM_ASSERT(len >= 2);
		if (len - in_carray->fInhibitConsOptLen < 2)
			break;
		p1 = TJSCodeArray_LockItem(in_carray, len - 2);
		p2 = TJSCodeArray_LockItem(in_carray, len - 1);
		if (TJSCode_IsConstant(p1) && TJSCode_IsConstant(p2)) {
			if (TJSValue_ApplyBinaryOperator(self->fLexArray->fThread, in_item->uBase.fType,
				TJSCode_Value(p1), TJSCode_Value(p2), TJSCode_Value(&code))) {
				ifunc = TJSFunction_Lock(self->fFunction);
				TJSCode_Delete(p1, ifunc->fFuncFlag);
				TJSCode_Delete(p2, ifunc->fFuncFlag);
				TJSFunction_Unlock(self->fFunction);
				*TJSCode_Value(p1) = *TJSCode_Value(&code);
				TJSCodeArray_UnlockItem(in_carray, len - 2);
				TJSCodeArray_UnlockItem(in_carray, len - 1);
				TJSCodeArray_RemoveLast(in_carray);
				return code.uBase.fType;
			} else {
				TJSCodeArray_UnlockItem(in_carray, len - 2);
				TJSCodeArray_UnlockItem(in_carray, len - 1);
				return -1;
			}
		}
		TJSCodeArray_UnlockItem(in_carray, len - 2);
		TJSCodeArray_UnlockItem(in_carray, len - 1);
		break;
	case JS_OPRTR_UNARYPLUS:
	case JS_OPRTR_UNARYMINUS:
	case JS_OPRTR_LOGICALNOT:
	case JS_OPRTR_BITWISENOT:
	case JS_RSRV_VOID:
		len = TJSCodeArray_Length(in_carray);
		SLIM_ASSERT(len >= 1);
		if (len - in_carray->fInhibitConsOptLen < 1)
			break;
		p1 = TJSCodeArray_LockItem(in_carray, len - 1);
		if (TJSCode_IsConstant(p1)) {
			if (TJSValue_ApplyUnaryOperator(in_item->uBase.fType, TJSCode_Value(p1),
				TJSThread_Context(self->fLexArray->fThread), TJSCode_Value(&code))) {
				ifunc = TJSFunction_Lock(self->fFunction);
				TJSCode_Delete(p1, ifunc->fFuncFlag);
				TJSFunction_Unlock(self->fFunction);
				*TJSCode_Value(p1) = *TJSCode_Value(&code);
				TJSCodeArray_UnlockItem(in_carray, len - 1);
				return code.uBase.fType;
			} else {
				TJSCodeArray_UnlockItem(in_carray, len - 1);
				TJSParse_SetMemoryError(self);
				return -1;
			}
		}
		TJSCodeArray_UnlockItem(in_carray, len - 1);
		break;
	}
	ret = TJSCodeArray_Append(in_carray, in_item);
	if (ret < 0) {
		TJSParse_SetMemoryError(self);
		return -1;
	}
	return in_item->uBase.fType;
}

/*
	function f(...) {...}
*/

static TJSFunction
TJSParse_Function(TJSParse *in_parse, slim_int in_codetype)
{
	TJSFunction parent, func2;
	iTJSFunction *ifunc2;
	TJSFunctionList *func_list;
	slim_int s;
	slim_pix pix;
	TJSToken *vp;
	TJSString source;
	TJSParseState state;
	TJSParseStack stack;
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	slim_int off, len;
#endif

	TJSParse_Next(in_parse);
	parent = in_parse->fFunction;

#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	source = JSString_NewJS(TJSFunction_SourceString(parent));
	if (!source)
		return slim_nil;
#else
	source = slim_nil;
#endif
	func2 = JSFunction_New(&in_parse->fClass->fFunctionContainer, source, in_codetype,
		TJSFunction_Flag(parent) & JS_FUNCTION_FLAG_HIDE_SOURCE);
	if (func2 == slim_nil) {
		if (source)
			TJSString_Delete(source);
		TJSParse_SetMemoryError(in_parse);
		return slim_nil;
	}
	func_list = &TJSFunction_Lock(parent)->fFunction;
	pix = TJSFunctionList_Append(func_list, func2);
	TJSFunction_Unlock(parent);
	if (!pix) {
		TJSFunction_Delete(func2);
		TJSParse_SetMemoryError(in_parse);
		return slim_nil;
	}

	/* function name */
	vp = TJSParse_ReadToken(in_parse);
	ifunc2 = TJSFunction_Lock(func2);
	if (vp && vp->uBase.fType == JS_PRM_ID) {
		ifunc2->fFuncName = vp->uID.fID;
		TJSParse_Next(in_parse);
	} else {
		if (in_codetype == JS_CODETYPE_FUNCTIONDECLARATION) {
			TJSFunction_Unlock(func2);
			TJSParse_SetSyntaxError_BadSymbol(in_parse, JS_PRM_ID, vp);
			return slim_nil;
		}
		ifunc2->fFuncName = slim_nil;
	}
	TJSFunction_Unlock(func2);

	/* ( */
	if (!TJSParse_MatchToken(in_parse, JS_OPRTR_LEFTPARENTHESIS))
		return slim_nil;

	/* Formal Parameter */

	ifunc2 = TJSFunction_Lock(func2);
	TJSParse_FormalParameterList(in_parse, &ifunc2->fArg);
	TJSFunction_Unlock(func2);
	if (TJSParse_CheckError(in_parse))
		return slim_nil;

	/* ) { */
	if (!TJSParse_MatchToken(in_parse, JS_OPRTR_RIGHTPARENTHESIS) ||
		!TJSParse_MatchToken(in_parse, JS_OPRTR_LEFTOBJECTPARE))
		return slim_nil;
	
	/* A function Body */

	SLIM_ASSERT(in_parse->fLastToken && in_parse->fLastToken->uBase.fType == JS_OPRTR_LEFTOBJECTPARE);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	off = in_parse->fLastToken->uIntpair.fInt3;
#endif

	in_parse->fFunction = func2;
	s = in_parse->fExprState;
	if (!TJSParse_StatementList_Prepare(in_parse, &state, &stack)) {
		in_parse->fFunction = parent;
		return slim_nil;
	}
	TJSParse_StatementList_Progress(in_parse, in_parse->fLexArray, &state, &stack, slim_true);
	TJSParseStack_Finalize(&stack);

	in_parse->fFunction = parent;
	in_parse->fExprState = s;
	if (TJSParse_CheckError(in_parse))
		return slim_nil;

	/* } */

	if ((vp = TJSParse_ReadToken(in_parse)) == slim_nil || vp->uBase.fType != JS_OPRTR_RIGHTBRACE) {
		TJSParse_SetSyntaxError_BadSymbol(in_parse, JS_OPRTR_RIGHTBRACE, vp);
		return slim_nil;
	}

	SLIM_ASSERT(in_parse->fLastToken && in_parse->fLastToken->uBase.fType == JS_OPRTR_RIGHTBRACE);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	len = in_parse->fLastToken->uIntpair.fInt3 - off;
	TJSFunction_SetSourceOfflen(func2, off, len);
#endif

	if (in_codetype == JS_CODETYPE_FUNCTIONDECLARATION)
		TJSParse_Next(in_parse);
	return func2;
}

static js_ctype
TJSParse_Expression(TJSParse *in_parse, TJSCodeArray *in_carray)
{
	TJSTokenStack stack;
	TJSCodeArray carray;
	slim_int lasttype;
	TJSToken *top, *top2, *tknp, tkn;
	slim_bool b;
	
	SLIM_STRUCT_UNINITIALIZE(tkn);

	top = slim_nil;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSTokenStack_Initialize(&stack);
	SLIM_FROM_POP();
	if (!b)
		return TJSParse_SetMemoryError(in_parse);

	TJSCodeArray_Move(&carray, in_carray);

	lasttype = -1;

	while(in_parse->fLen > 0 || top != slim_nil) {
		tknp = TJSParse_ReadToken(in_parse);

		if (tknp) {
			tkn = *tknp;
			tknp = &tkn;
			if ((in_parse->fExprState & JS_PSTATE_ENDOFEXPR) ||
				(in_parse->fExprState & JS_PSTATE_NOCOMMA && tkn.uBase.fType == JS_OPRTR_COMMA) ||
				(in_parse->fExprState & JS_PSTATE_NOIN && tkn.uBase.fType == JS_RSRV_IN))
				tknp = slim_nil;
		}

		if (tknp) {
			if (top && TJSToken_IsTermEnd(top)) {
				switch(tkn.uBase.fType) {
				case JS_OPRTR_UNARYPLUS:
					tkn.uBase.fType = JS_OPRTR_ADDITION;
					break;
				case JS_OPRTR_UNARYMINUS:
					tkn.uBase.fType = JS_OPRTR_SUBTRACTION;
					break;
				case JS_OPRTR_PREINCREMENT:
					tkn.uBase.fType = JS_OPRTR_POSTINCREMENT;
					break;
				case JS_OPRTR_PREDECREMENT:
					tkn.uBase.fType = JS_OPRTR_POSTDECREMENT;
					break;
				case JS_OPRTR_LEFTPARENTHESIS:
					tkn.uBase.fType = JS_OPRTR_LEFTFUNCCALL;
					break;
				case JS_OPRTR_LEFTARRAYPARE:
					tkn.uBase.fType = JS_OPRTR_LEFTSUBSCRIPT;
					break;
				case JS_OPRTR_LEFTOBJECTPARE:
					tkn.uBase.fType = JS_OPRTR_LEFTBRACE;
					break; 
				}
			}
			if ((in_parse->fFlagLT && (tkn.uBase.fType == JS_OPRTR_POSTINCREMENT || tkn.uBase.fType == JS_OPRTR_POSTDECREMENT)) ||
				!TJSToken_IsExprPart(tknp) ||
				(top && TJSToken_IsTermEnd(top) && TJSToken_IsTermStart(tknp))) {
				tknp = slim_nil; /* The end of a expression. */
			}
		}
		if (tknp) {
			switch(tkn.uBase.fType) {
			case JS_PRM_ID:
				if (top && top->uBase.fType == JS_OPRTR_DOT)
					tkn.uBase.fType = JS_PRM_DID;	/* (obj).x */
				break;
			case JS_OPRTR_LEFTARRAYPARE:
				if (TJSParse_ArrayLiteral(in_parse, &carray))
					goto exit_expr;
				tkn.uBase.fType = JS_NONTERM_EXPRESSION;
				goto expr_push;
			case JS_OPRTR_LEFTOBJECTPARE:
				if (TJSParse_ObjectLiteral(in_parse, &carray))
					goto exit_expr;
				tkn.uBase.fType = JS_NONTERM_EXPRESSION;
				goto expr_push;
			case JS_OPRTR_LEFTPARENTHESIS:
/*				if (TJSToken_IsLeftPare(tknp))
					goto expr_push;	*/
				goto expr_push;
				
			case JS_OPRTR_RIGHTPARENTHESIS:
				/* func() */
				if (top && top->uBase.fType == JS_OPRTR_LEFTFUNCCALL2) {
					top->uIntpair.fInt1 = 0; /* # of arguments. */
					in_parse->fExprState = top->uIntpair.fInt2;
					if (TJSTokenStack_CheckNew(&stack)) {
						top->uBase.fType = JS_RSRV_NEW;
						if ((lasttype = TJSParse_AppendCode(in_parse, &carray, top)) == -1) {
							goto exit_expr;
						}
						top = TJSTokenStack_Pop(&stack);
						top->uBase.fType = JS_NONTERM_EXPRESSION;
					} else {
						top->uBase.fType = JS_INST_CALL;
					}
					TJSParse_Next(in_parse);
					continue;
				}
				break;
			case JS_RSRV_FUNCTION:
				tkn.uFunction.fFunction = TJSParse_Function(in_parse, JS_CODETYPE_FUNCTIONEXPRESSION);
				if (tkn.uFunction.fFunction == slim_nil)
					goto exit_expr;
				tkn.uBase.fType = JS_RSRV_FUNCTION;
				goto expr_push;
			}
		}

		if (TJSToken_IsNeedTerm(top) && (!tknp || !TJSToken_IsTermStart(tknp))) {
			TJSParse_SetSyntaxError_NoExpression(in_parse);
			break;
		}

retry_pop_stack:
		while(top != slim_nil && TJSToken_CmpPriority(top, tknp) > 0) {

			/* pop stack and append code-array */
			switch(top->uBase.fType) {
			case JS_OPRTR_LEFTPARENTHESIS:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
				if (!tknp || tknp->uBase.fType != JS_OPRTR_RIGHTPARENTHESIS)
					break;
#endif
				top->uBase.fType = JS_NONTERM_EXPRESSION;
				in_parse->fExprState = top->uIntpair.fInt2;
				goto expr_cont;

			case JS_OPRTR_LEFTFUNCCALL2:	/* f(...) or new f(...) */
				if (!tknp || tknp->uBase.fType != JS_OPRTR_RIGHTPARENTHESIS)
					break;
				top->uIntpair.fInt1 = tknp->uIntpair.fInt1 + 1; /* # of arguments. */
				in_parse->fExprState = top->uIntpair.fInt2;
				if (TJSTokenStack_CheckNew(&stack)) {
					top->uBase.fType = JS_RSRV_NEW;
					if ((lasttype = TJSParse_AppendCode(in_parse, &carray, top)) == -1) {
						goto exit_expr;
					}
					top = TJSTokenStack_Pop(&stack);
					top->uBase.fType = JS_NONTERM_EXPRESSION;
				} else {
					top->uBase.fType = JS_INST_CALL;
				}
				goto expr_cont;

			case JS_RSRV_NEW:
				/* 'new Object;', 'new func;', etc. */
				lasttype = TJSCodeArray_IsLeftExpr(&carray, slim_false);
				top->uIntpair.fInt1 = 0; /* # of arguments. new Object; */
				if (lasttype == JS_OPRTR_DOTREF || lasttype == JS_PRM_LID)
					top->uIntpair.fInt3 = SLIM_JSCODE_FLAG_REFERENCE;
				else
					top->uIntpair.fInt3 = SLIM_JSCODE_FLAG_NONE;
				break;

			case JS_OPRTR_LEFTSUBSCRIPT2:
				if (!tknp || tknp->uBase.fType != JS_OPRTR_RIGHTSUBSCRIPT)
					break;
				/* obj[p] */
				top->uBase.fType = JS_OPRTR_LEFTSUBSCRIPT3;
				in_parse->fExprState = top->uIntpair.fInt2;
				goto expr_cont;

			case JS_OPRTR_PREINCREMENT:
			case JS_OPRTR_PREDECREMENT:
				lasttype = TJSCodeArray_IsLeftExpr(&carray, slim_true);
				if (lasttype == -1) {
					top->uFlag.fFlag &= ~SLIM_JSCODE_FLAG_REFERENCE;
				} else {
					top->uFlag.fFlag |= SLIM_JSCODE_FLAG_REFERENCE;
				}
				break;
			case JS_RSRV_DELETE:
			case JS_RSRV_TYPEOF:
				lasttype = TJSCodeArray_IsLeftExpr(&carray, slim_true);
				if (lasttype == -1) {
					top->uFlag.fFlag = SLIM_JSCODE_FLAG_NONE;
				} else {
					top->uFlag.fFlag = SLIM_JSCODE_FLAG_REFERENCE;
				}
				break;
			case JS_OPRTR_LEFTSUBSCRIPT3:
				top->uBase.fType = JS_OPRTR_DOT;
				break;
			case JS_OPRTR_LOGICALOR:
			case JS_OPRTR_LOGICALAND:
			/* bool || bool || ... */
				if (tknp && tknp->uBase.fType == top->uBase.fType) {
					tknp->uInt.fInt = top->uInt.fInt;	/* Label ID */
					break;
				}
			case JS_OPRTR_COLON:
				TJSCodeArray_SetRightValue(&carray);
				TJSFunction_SetLabelAddr(in_parse->fFunction, top->uInt.fInt, TJSCodeArray_Addr(&carray));
				lasttype = (top->uBase.fType == JS_OPRTR_COLON) ? JS_OPRTR_COLON : -1 ; /* top->fType;*/
				top = TJSTokenStack_Pop(&stack);
				continue;
			case JS_OPRTR_COMMA:
				if (!(in_parse->fExprState & JS_PSTATE_IGNORECOMMA))
					break;
				 /* Counting the number of arguments. func(,,,) */
				if (tknp && (tkn.uBase.fType == JS_OPRTR_COMMA || tkn.uBase.fType == JS_OPRTR_RIGHTPARENTHESIS))
					tkn.uIntpair.fInt1 += top->uIntpair.fInt1 + 1;
			case JS_NONTERM_EXPRESSION:
				top = TJSTokenStack_Pop(&stack);
				continue;
			}

			if (TJSToken_IsLeftPare(top) || /* No right parerentheis exists. */
				TJSToken_IsMiddlePare(top) ||
				top->uBase.fType == JS_OPRTR_CONDITIONAL) {
				TJSParse_SetSyntaxError_BadCorrespond(in_parse, top->uBase.fType);
				goto exit_expr;
			} else if ((lasttype = TJSParse_AppendCode(in_parse, &carray, top)) == -1) {
				goto exit_expr;
			}
			top = TJSTokenStack_Pop(&stack);
		} /* ******** inner while end ******** */

		if (tknp == slim_nil || /* The end of a expression or a source code. */
			top == slim_nil && TJSToken_IsRightPare(tknp)) /* No left parenthesis exists. */
			break;

expr_push:
		/* push token to stack */
		SLIM_ASSERT(tknp);
		/* o.p =, o.f() */

		switch(tkn.uBase.fType) {
		case JS_OPRTR_LEFTFUNCCALL:
			lasttype = TJSCodeArray_IsLeftExpr(&carray, slim_false);
			tkn.uBase.fType = JS_OPRTR_LEFTFUNCCALL2;
			tkn.uIntpair.fInt2 = in_parse->fExprState;
			if (lasttype == JS_OPRTR_DOTREF || lasttype == JS_PRM_LID)
				tkn.uIntpair.fInt3 = SLIM_JSCODE_FLAG_REFERENCE;
			else
				tkn.uIntpair.fInt3 = SLIM_JSCODE_FLAG_NONE;
			in_parse->fExprState = JS_PSTATE_IGNORECOMMA;
			break;
		case JS_OPRTR_LEFTSUBSCRIPT:
			tkn.uBase.fType = JS_OPRTR_LEFTSUBSCRIPT2;
			tkn.uIntpair.fInt2 = in_parse->fExprState;
			in_parse->fExprState = JS_PSTATE_NORMAL;
			break;
		case JS_OPRTR_LEFTPARENTHESIS:
			tkn.uIntpair.fInt2 = in_parse->fExprState;
			in_parse->fExprState = JS_PSTATE_NORMAL;
			break;

		case JS_OPRTR_LOGICALOR:
		case JS_OPRTR_LOGICALAND:
			if (lasttype == tkn.uBase.fType)
				break;
		case JS_OPRTR_COLON:
			if (tkn.uBase.fType == JS_OPRTR_COLON) {
				if (!top) {
					goto exit_expr;	
				} else if (top->uBase.fType != JS_OPRTR_CONDITIONAL) {
					in_parse->fExprState |= JS_PSTATE_ENDOFEXPR;
					tknp = slim_nil;
					goto retry_pop_stack;
				}
			}
		case JS_OPRTR_CONDITIONAL:
			if ((tkn.uInt.fInt = TJSFunction_NewLabel(in_parse->fFunction)) == -1 ||
				TJSCodeArray_Append(&carray, tknp) == -1) {
				TJSParse_SetMemoryError(in_parse);
				goto exit_expr;
			}
			lasttype = tkn.uBase.fType;

			if (tkn.uBase.fType != JS_OPRTR_COLON)
				break;
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->uInt.fInt, TJSCodeArray_Addr(&carray));
			top = TJSTokenStack_Pop(&stack);
			break;
		case JS_OPRTR_ASSIGN:
		case JS_OPRTR_ADDITIONASSIGN:
		case JS_OPRTR_SUBTRACTIONASSIGN:
		case JS_OPRTR_MULTIPLICATIONASSIGN:
		case JS_OPRTR_DIVISIONASSIGN:
		case JS_OPRTR_REMAINDERASSIGN:
		case JS_OPRTR_LEFTSHIFTASSIGN:
		case JS_OPRTR_RIGHTSHIFTASSIGN:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		case JS_OPRTR_BITWISEXORASSIGN:
		case JS_OPRTR_BITWISEORASSIGN:
		case JS_OPRTR_BITWISEANDASSIGN:
		case JS_OPRTR_POSTINCREMENT:
		case JS_OPRTR_POSTDECREMENT:
			SLIM_ASSERT(TJSToken_IsAssign(tknp));
			lasttype = TJSCodeArray_IsLeftExpr(&carray, slim_true);
			if (lasttype == -1) {
				tkn.uFlag.fFlag &= ~SLIM_JSCODE_FLAG_REFERENCE;
			} else {
				tkn.uFlag.fFlag |= SLIM_JSCODE_FLAG_REFERENCE;
			}
			break;
		}

		top2 = TJSTokenStack_Push(&stack, tknp);
		if (!top2) {
			TJSParse_SetMemoryError(in_parse);
			goto exit_expr;
		}
		top = top2;
expr_cont:
		TJSParse_Next(in_parse);
	} /* while end */

exit_expr:
	TJSCodeArray_Move(in_carray, &carray);

	while(top) {
		TJSToken_Delete(top);
		top = TJSTokenStack_Pop(&stack);
	}

	TJSTokenStack_Finalize(&stack);
	return TJSParse_GetError(in_parse);
}

static js_ctype
TJSParse_Expression2(TJSParse *in_parse, TJSCodeArray *in_carray)
{
	slim_int index;

	index = in_parse->fLexArray->fParsedItems;
	if (TJSParse_Expression(in_parse, in_carray))
		return TJSParse_GetError(in_parse);
	if (index == in_parse->fLexArray->fParsedItems)
		return TJSParse_SetSyntaxError_NoExpression(in_parse);
	return JS_C_NORMAL;
}

static js_ctype
TJSParse_ArrayLiteral(TJSParse *in_parse, TJSCodeArray *in_carray)
{
	TJSCode code;
	TJSToken *vp;
	TFixedString fs;
	slim_int state, i;

	SLIM_ASSERT(in_carray);

	TJSParse_Next(in_parse);

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_Array, SLIM_TKLEN_JSTOKEN_Array);
	SLIM_FROM_POP();
	if (!fs)
		goto memory_error;
	TJSValue_SetLID(&code, fs);
	TJSCode_SetTokenOfflen(&code, in_parse->fLastToken, 0, in_parse->fCurrentLine);
	if (TJSCodeArray_Append(in_carray, &code) < 0) {
		TFixedString_Delete(fs);
		goto memory_error;
	}
	code.uBase.fType = JS_RSRV_NEW;
	code.uIntpair.fInt1 = 0;
	code.uIntpair.fInt3 = SLIM_JSCODE_FLAG_REFERENCE;
	TJSCode_SetDebugInfo(&code, 0, 0, 0, in_parse->fCurrentLine);
	if (TJSCodeArray_Append(in_carray, &code) < 0)
		goto memory_error;

	state = in_parse->fExprState;
	in_parse->fExprState = JS_PSTATE_NOCOMMA;

	i = 0;

	while((vp = TJSParse_ReadToken(in_parse)) != slim_nil) {
		if (vp->uBase.fType == JS_OPRTR_RIGHTSUBSCRIPT) {
			in_parse->fExprState = state;
			return JS_C_NORMAL;
		} else if (vp->uBase.fType == JS_OPRTR_COMMA) {
			TJSParse_Next(in_parse);
			i++;
			continue;
		}
		code.uBase.fType = JS_PRM_INT;
		code.uInt.fInt = i;
		TJSCode_SetTokenOfflen(&code, in_parse->fLastToken, 0, in_parse->fCurrentLine);
		if (TJSCodeArray_Append(in_carray, &code) == -1)
			goto memory_error;
		if (TJSParse_Expression(in_parse, in_carray))
			return TJSParse_GetError(in_parse);
		code.uBase.fType = JS_INST_DOTASSIGN2;
		TJSCode_SetDebugInfo(&code, 0, 0, SLIM_JSCODE_DEBUG_FLAG_EXPR, in_parse->fCurrentLine);
		if (TJSCodeArray_Append(in_carray, &code) == -1)
			goto memory_error;
		vp = TJSParse_ReadToken(in_parse);
		if (!vp || (vp->uBase.fType != JS_OPRTR_COMMA && vp->uBase.fType != JS_OPRTR_RIGHTSUBSCRIPT))
			break;
	}
	return TJSParse_SetSyntaxError_BadCorrespond(in_parse, JS_OPRTR_LEFTARRAYPARE);

memory_error:
	return TJSParse_SetMemoryError(in_parse);
}

static js_ctype
TJSParse_ObjectLiteral(TJSParse *in_parse, TJSCodeArray *in_carray)
{
	TJSToken *tknp, code;
	TFixedString fs;
	slim_int state, save_index, save_len, idflag;

	TJSParse_Next(in_parse);

	SLIM_ASSERT(in_carray);

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_Object, SLIM_TKLEN_JSTOKEN_Object);
	SLIM_FROM_POP();
	if (!fs)
		goto memory_error;
	code.uBase.fType = JS_PRM_LID;
	code.uID.fIDFlag = SLIM_FLAG_NONE;
	code.uID.fID = fs;
	TJSCode_SetTokenOfflen(&code, in_parse->fLastToken, 0, in_parse->fCurrentLine);
	if (TJSCodeArray_Append(in_carray, &code) == -1) {
		TFixedString_Delete(fs);
		goto memory_error;
	}
	code.uBase.fType = JS_RSRV_NEW;
	code.uIntpair.fInt1 = 0;
	code.uIntpair.fInt3 = SLIM_JSCODE_FLAG_REFERENCE;
	TJSCode_SetDebugInfo(&code, 0, 0, 0, in_parse->fCurrentLine);
	if (TJSCodeArray_Append(in_carray, &code) == -1)
		goto memory_error;

	state = in_parse->fExprState;
	in_parse->fExprState = JS_PSTATE_NOCOMMA;
	
	for (;;) {
		tknp = TJSParse_ReadToken(in_parse);
		if (tknp == slim_nil || !TJSToken_IsPropertyName(tknp))
			break;
		if (TJSToken_IsID(tknp)) {
			idflag = SLIM_FLAG_NONE;
			if (TFixedString_EqualSS(tknp->uID.fID, SLIM_T("get"), 3))
				idflag |= SLIM_JSCODE_FLAG_GETTER;
			if (TFixedString_EqualSS(tknp->uID.fID, SLIM_T("set"), 3))
				idflag |= SLIM_JSCODE_FLAG_SETTER;
			if (idflag) {
				save_index = in_parse->fLexArray->fParsedItems;
				save_len = in_parse->fLen;
				TJSParse_Next(in_parse);
				tknp = TJSParse_ReadToken(in_parse);
				if (tknp && TJSToken_IsID(tknp)) {
					/*
						get f() {} -> f: function f() {}
						set f() {} -> f: function f() {}
					*/
					TJSToken_ShallowCopy(&code, tknp);
					in_parse->fLexArray->fParsedItems = save_index;
					in_parse->fLen = save_len;
					/* f: */
					code.uBase.fType = JS_PRM_DID;
					code.uID.fIDFlag |= idflag;
					SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
					SLIM_ASSERT(code.uID.fID != slim_nil);
#endif
					code.uID.fID = FixedString_NewFS(code.uID.fID);
					SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
					if (!code.uID.fID)
						goto memory_error;
#endif
					if (TJSCodeArray_Append(in_carray, &code) == -1) {
						TFixedString_Delete(code.uID.fID);
						goto memory_error;
					}
					/* replace get/set -> function */
					tknp = TJSParse_ReadToken(in_parse);
					TJSToken_Delete(tknp);
					tknp->uBase.fType = JS_RSRV_FUNCTION;
					goto parse_expression;
				}
				/* restore */
				in_parse->fLexArray->fParsedItems = save_index;
				in_parse->fLen = save_len;
				tknp = TJSParse_ReadToken(in_parse);
			}
		}

		if (tknp->uBase.fType == JS_PRM_ID) {
			TJSToken_ShallowCopy(&code, tknp);
			code.uBase.fType = JS_PRM_DID;
			tknp = &code;
		}
		if (TJSCodeArray_Append(in_carray, tknp) == -1)
			goto memory_error;
		TJSParse_Next(in_parse);

		if (!TJSParse_MatchToken(in_parse, JS_OPRTR_COLON))
			return TJSParse_GetError(in_parse);
parse_expression:
		if (TJSParse_Expression(in_parse, in_carray))
			return TJSParse_GetError(in_parse);

		code.uBase.fType = JS_INST_DOTASSIGN2;
		TJSCode_SetDebugInfo(&code, 0, 0, SLIM_JSCODE_DEBUG_FLAG_EXPR, in_parse->fCurrentLine);
		if (TJSCodeArray_Append(in_carray, &code) == -1)
			goto memory_error;

		tknp = TJSParse_ReadToken(in_parse);
		if (tknp == slim_nil || tknp->uBase.fType != JS_OPRTR_COMMA)
			break;
		TJSParse_Next(in_parse);
	}
	if (tknp == slim_nil || tknp->uBase.fType != JS_OPRTR_RIGHTBRACE)
		return TJSParse_SetSyntaxError_BadCorrespond(in_parse, JS_OPRTR_LEFTOBJECTPARE);
	in_parse->fExprState = state;
	return JS_C_NORMAL;

memory_error:
	return TJSParse_SetMemoryError(in_parse);
}

static slim_int
js_ttable_search(slim_int in_state, slim_int in_symbol)
{
	slim_int h;
	TJSParseTransTable *ih;

	h = JSPARSE_TTABLE_HASH(in_state, in_symbol);
	ih = (TJSParseTransTable*)&g_js_ttable[h];
	while(ih->fState != 255) {
		if (in_state == ih->fState && in_symbol == ih->fSymbol)
			return ih->fNextState;
		h = ih->fNextHash;
		if (h == 255)
			break;
		ih = (TJSParseTransTable*)&g_js_ttable[h];
	}
	return 0;
}

static slim_int
Jsparse_transition(slim_int in_state, slim_int in_symbol)
{
	slim_int i;

	if (in_symbol == -1)
		return 0;
retry:
	i = js_ttable_search(in_state, in_symbol);
	if (i > 0)
		return i;

	switch(in_state) {
	case JS_LRS_STATEMENTLIST_0:
	case JS_LRS_STATEMENTLIST_SL_1:
	case JS_LRS_BLOCK_1:
	case JS_LRS_IFSTATEMENT_4:
	case JS_LRS_IFSTATEMENT_6:
	case JS_LRS_LABELLEDSTATEMENT_2:
	case JS_LRS_DOSTATEMENT_1:
	case JS_LRS_WHILESTATEMENT_4:
	case JS_LRS_FORSTATEMENT_11:
	case JS_LRS_FORINSTATEMENT_9:
	case JS_LRS_WITHSTATEMENT_4:
	case JS_LRS_TRYSTATEMENT_2:
	case JS_LRS_TRYSTATEMENT_3:
	case JS_LRS_TRYSTATEMENT_9:
	case JS_LRS_TRYSTATEMENT_10:
	case JS_LRS_TRYSTATEMENT_13:
	case JS_LRS_TRYSTATEMENT_14:
	case JS_LRS_CC_3R:
	case JS_LRS_DC_2R:
		in_state = JS_LRS_STATEMENT_0;
		goto retry;
	case JS_LRS_CB_1:
	case JS_LRS_CB_3:
		in_state = JS_LRS_CCS_0;
		goto retry;
	}
	return 0;
}

static TJSParseState *
TJSParseStack_BeginSearch(TJSParseStack *self, slim_int in_i, slim_int in_sym,
						  TStackVisit *out_visit)
{
	slim_int i, len;
	TJSParseState *sp;

	len = TJSParseStack_Length(self);
	i = (in_i < 0) ? len + in_i : in_i;
	if (i < 0 || i >= len) {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
	TJSParseStack_BeginVisit(self, i, out_visit);/* equals slim_true */
	for(; i >= 0; i--) {
		sp = TJSParseStack_VisitAt(self, i, out_visit);
		if (sp->fSymbol == in_sym)
			return sp;
	}
	TJSParseStack_EndVisit(self, out_visit);
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

static void
TJSParseStack_EndSearch(TJSParseStack *self, TStackVisit *inout_visit)
{
	TJSParseStack_EndVisit(self, inout_visit);
}

static slim_bool
TJSParseStack_CheckDuplicateLabel(TJSParseStack *self, TFixedString in_id)
{
	slim_int i;
	TJSParseState *sp;

	i = TJSParseStack_Length(self) - 2;
	for(; i >= 0; i--) {
		sp = TJSParseStack_LocateItem(self, i);
		if (sp->fSymbol == JS_SYM_LABEL && TFixedString_EqualFS(sp->fVal.uID.fID, in_id)) {
			TJSParseStack_UnlocateItem(self, i);
			return slim_false;/* A same name label exists. */
		}
		TJSParseStack_UnlocateItem(self, i);
	}
	return slim_true; /* The label is unique. */
}

static void
TJSParse_TransLabelToAddr(TJSParse *self)
{
	TJSFunction func;
	iTJSFunction *ifunc;
	TJSCodeArray *carray;
	TArrayVisit code_visit, label_visit;
	slim_int code_len, label_len, depth, i;
	TJSCode *code;
	slim_int addr1, addr2;

	func = self->fFunction;
	ifunc = TJSFunction_Lock(func);
	SLIM_ASSERT(!(ifunc->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	carray = &ifunc->u.CodeArray;
	code_len = TJSCodeArray_BeginVisit(carray, 0, &code_visit);
	if (code_len > 0) {
		label_len = TJSLabelArray_BeginVisit(&ifunc->fLabel, 0, &label_visit);
		if (label_len > 0) {
			for(i = 0; i < code_len; i++) {
				code = TJSCodeArray_VisitAt(carray, i, &code_visit);
				switch(code->uBase.fType) {
				case JS_OPRTR_LOGICALOR:
				case JS_OPRTR_LOGICALAND:
				case JS_OPRTR_CONDITIONAL:
				case JS_OPRTR_COLON:
				case JS_RSRV_CASE:
					addr1 = TJSLabelArray_VisitAt(&ifunc->fLabel, code->uInt.fInt, &label_visit)->fAddr;
					SLIM_ASSERT(addr1 >= 0);
					code->uAddr.fAddr = (TJSAddr)addr1;
					code->uAddr.fDepth = 0;
					break;
				case JS_INST_GETPROP:
				case JS_INST_JT:
				case JS_INST_JF:
				case JS_INST_J:	/* label_id and depth */
					addr1 = TJSLabelArray_VisitAt(&ifunc->fLabel, code->uIntpair.fInt1, &label_visit)->fAddr;
					depth = code->uIntpair.fInt2;
					SLIM_ASSERT(addr1 >= 0);
					code->uAddr.fAddr = (TJSAddr)addr1;
					code->uAddr.fDepth = depth;
					break;
				case JS_RSRV_TRY:
					addr1 = TJSLabelArray_VisitAt(&ifunc->fLabel, code->uIntpair.fInt1, &label_visit)->fAddr;
					addr2 = TJSLabelArray_VisitAt(&ifunc->fLabel, code->uIntpair.fInt2, &label_visit)->fAddr;
					/* addr1 may be -1 */
					SLIM_ASSERT(addr2 >= 0);
					code->uAddrpair.fAddr1 = (TJSAddr)addr1;
					code->uAddrpair.fAddr2 = (TJSAddr)addr2;
					break;
				}
			}
			TJSLabelArray_EndVisit(&ifunc->fLabel, &label_visit);
		}
		TJSCodeArray_EndVisit(carray, &code_visit);
	}
	TJSLabelArray_MakeEmpty(&ifunc->fLabel);
	TJSFunction_Unlock(func);
}

static TJSBindHash
TJSFunction_MakeBindHash(TJSFunction self, TJSClass *in_class)
{
	TJSBindHash hash;

	hash = JSBindHash_New(TJSFunction_NumOfVariables(self));
	if (!hash)
		return slim_nil;
	if (!TJSFunction_AddVariablesToBindHash(self, hash, in_class)) {
		TJSBindHash_Delete(hash);
		return slim_nil;
	}
	return hash;
}

enum {
	JSPARSE_OPTYPE_NOP,
	JSPARSE_OPTYPE_BINARY,
	JSPARSE_OPTYPE_2NDOPERAND,
	JSPARSE_OPTYPE_UNARYASSIGN,
	JSPARSE_OPTYPE_JTJF,
	JSPARSE_OPTYPE_J,
	JSPARSE_OPTYPES
};

static slim_bool
TJSFunction_OptimizeLocalVariable(TJSFunction self, TJSClass *in_class)
{
	iTJSFunction *ifunc;
	TJSCodeArray *carray;
	TArrayVisit code_visit;
	slim_int i, code_len, prev_type;
	TJSCode *code;
	TJSBindHash hash = slim_nil;

	ifunc = TJSFunction_Lock(self);
	SLIM_ASSERT(!(ifunc->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	switch(ifunc->fCodeType) {
	case JS_CODETYPE_FUNCTIONDECLARATION:
	case JS_CODETYPE_FUNCTIONEXPRESSION:
		if (!(ifunc->fFuncFlag & (JS_FUNCTION_FLAG_USE_WITH|JS_FUNCTION_FLAG_USE_CATCH))) {
			hash = TJSFunction_MakeBindHash(self, in_class);
			if (!hash) {
				TJSFunction_Unlock(self);
				return slim_false;
			}
		}
		break;
	default:
		break;
	}

	prev_type = JSPARSE_OPTYPE_NOP;
	carray = &ifunc->u.CodeArray;
	code_len = TJSCodeArray_BeginVisit(carray, 0, &code_visit);
	if (code_len > 0) {
		for(i = code_len - 1; i >= 0; i--) {
			code = TJSCodeArray_VisitAt(carray, i, &code_visit);
			switch(code->uBase.fType) {
#if 0
			case JS_OPRTR_ADDITION:
#endif
			case JS_OPRTR_SUBTRACTION:
			case JS_OPRTR_MULTIPLICATION:
			case JS_OPRTR_DIVISION:
			case JS_OPRTR_REMAINDER:
			case JS_OPRTR_EQUAL:
			case JS_OPRTR_STRICTEQUAL:
			case JS_OPRTR_INEQUAL:
			case JS_OPRTR_STRICTINEQUAL:
			case JS_OPRTR_LESS:
			case JS_OPRTR_LESSEQUAL:
			case JS_OPRTR_GREATER:
			case JS_OPRTR_GREATEREQUAL:
			case JS_OPRTR_LEFTSHIFT:
			case JS_OPRTR_RIGHTSHIFT:
			case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
			case JS_OPRTR_BITWISEAND:
			case JS_OPRTR_BITWISEXOR:
			case JS_OPRTR_BITWISEOR:
			case JS_OPRTR_COMMA:
				if (prev_type == JSPARSE_OPTYPE_JTJF) {
					code->uFlag.fFlag |= SLIM_JSCODE_FLAG_JTJF;
				}
				prev_type = JSPARSE_OPTYPE_BINARY;
				break;
			case JS_OPRTR_PREINCREMENT:
			case JS_OPRTR_PREDECREMENT:
			case JS_OPRTR_POSTINCREMENT:
			case JS_OPRTR_POSTDECREMENT:
				if (prev_type == JSPARSE_OPTYPE_J) {
					code->uFlag.fFlag |= SLIM_JSCODE_FLAG_J;
				}
				prev_type = JSPARSE_OPTYPE_UNARYASSIGN;
				break;
			case JS_INST_JT:
			case JS_INST_JF:
				prev_type = JSPARSE_OPTYPE_JTJF;
				break;
			case JS_INST_J:
				prev_type = JSPARSE_OPTYPE_J;
				break;
			case JS_PRM_NAN:
			case JS_PRM_POSITIVEINFINITY:
			case JS_PRM_NEGATIVEINFINITY:
			case JS_PRM_DOUBLE:
			case JS_PRM_INT:
			case JS_PRM_MINUSZERO:
			case JS_PRM_UNDEFINED:
			case JS_PRM_NULL:
			case JS_PRM_BOOL:
			case JS_PRM_STRING:
				if (prev_type == JSPARSE_OPTYPE_BINARY)
					prev_type = JSPARSE_OPTYPE_2NDOPERAND;
				else
					prev_type = JSPARSE_OPTYPE_NOP;
				break;
			case JS_PRM_ID:
				code->uID.fLocalIndex = -1;
				if (hash) {
					code->uID.fLocalIndex = TJSBindHash_IndexOfProperty(hash, code->uID.fID);
					if (code->uID.fLocalIndex >= 0)
						code->uID.fIDFlag |= SLIM_JSCODE_FLAG_LOCALVAR;
				}
				switch(prev_type) {
				case JSPARSE_OPTYPE_BINARY:
					code->uID.fIDFlag |= SLIM_JSCODE_FLAG_BO_2;
					break;
				case JSPARSE_OPTYPE_2NDOPERAND:
					code->uID.fIDFlag |= SLIM_JSCODE_FLAG_BO_1;
					break;
				}
				if (prev_type == JSPARSE_OPTYPE_BINARY)
					prev_type = JSPARSE_OPTYPE_2NDOPERAND;
				else
					prev_type = JSPARSE_OPTYPE_NOP;
				break;
			case JS_PRM_LID:
				code->uID.fLocalIndex = -1;
				if (hash) {
					code->uID.fLocalIndex = TJSBindHash_IndexOfProperty(hash, code->uID.fID);
					if (code->uID.fLocalIndex >= 0)
						code->uID.fIDFlag |= SLIM_JSCODE_FLAG_LOCALVAR;
				}
				if (prev_type == JSPARSE_OPTYPE_UNARYASSIGN) {
					code->uID.fIDFlag |= SLIM_JSCODE_FLAG_UO;
				}
				prev_type = JSPARSE_OPTYPE_NOP;
				break;
			default:
				prev_type = JSPARSE_OPTYPE_NOP;
				break;
			}
		}
		TJSCodeArray_EndVisit(carray, &code_visit);
	}
	TJSFunction_Unlock(self);
	if (hash)
		TJSBindHash_Delete(hash);
	return slim_true;
}

#ifdef SLIM_CONFIG_JS_DEBUG
static void
TJSFunction_DumpFunction(TJSClass *in_class, TJSFunction in_function, slim_int in_depth)
{
	slim_int i, code_len, type;
	TJSCode code;

	code_len = TJSFunction_CodeLength(in_function);

	for(i = 0; i < code_len; i++) {
		TJSFunction_GetItem(in_function, i, &code);
		/* type */
		type = code.uBase.fType;
		SLIM_ASSERT(type >= 0 && type <= 255);
		SLIM_DPW(("%4d:%4d %-8s ", in_depth, i, JSPRM_GetItemName(type)));

		switch(type) {
		case JS_PRM_ID:
		case JS_PRM_LID:
		case JS_PRM_DID:
			SLIM_DP(("%s %x %d", TFixedString_Lock(code.uID.fID), code.uID.fIDFlag, code.uID.fLocalIndex));
			SLIM_D(TFixedString_Unlock(code.uID.fID));
			break;
		case JS_RSRV_VAR:
		case JS_RSRV_CATCH:
			SLIM_DP(("%s", TFixedString_Lock(code.uID.fID)));
			SLIM_D(TFixedString_Unlock(code.uID.fID));
			break;
		case JS_PRM_STRING:
			SLIM_DP(("%s", TString_Lock(code.uString.fString)));
			SLIM_D(TString_Unlock(code.uString.fString));
			break;
		case JS_PRM_DOUBLE:
			SLIM_DP(("%f", code.uDouble.fDouble));
			break;
		case JS_PRM_INT:
		case JS_PRM_MINUSZERO:
			SLIM_DP(("%d", code.uInt.fInt));
			break;
		case JS_PRM_BOOL:
			if (code.uBool.fBool) {
				SLIM_DP(("true"));
			}else{
				SLIM_DP(("false"));
			}
			break;
		case JS_RSRV_DELETE:
		case JS_RSRV_TYPEOF:
		case JS_OPRTR_ADDITION:
		case JS_OPRTR_SUBTRACTION:
		case JS_OPRTR_MULTIPLICATION:
		case JS_OPRTR_DIVISION:
		case JS_OPRTR_REMAINDER:
		case JS_OPRTR_EQUAL:
		case JS_OPRTR_STRICTEQUAL:
		case JS_OPRTR_INEQUAL:
		case JS_OPRTR_STRICTINEQUAL:
		case JS_OPRTR_LESS:
		case JS_OPRTR_LESSEQUAL:
		case JS_OPRTR_GREATER:
		case JS_OPRTR_GREATEREQUAL:
		case JS_OPRTR_LEFTSHIFT:
		case JS_OPRTR_RIGHTSHIFT:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
		case JS_OPRTR_BITWISEAND:
		case JS_OPRTR_BITWISEXOR:
		case JS_OPRTR_BITWISEOR:
		case JS_OPRTR_COMMA:
		case JS_OPRTR_ASSIGN:
		case JS_OPRTR_ADDITIONASSIGN:
		case JS_OPRTR_SUBTRACTIONASSIGN:
		case JS_OPRTR_MULTIPLICATIONASSIGN:
		case JS_OPRTR_DIVISIONASSIGN:
		case JS_OPRTR_REMAINDERASSIGN:
		case JS_OPRTR_LEFTSHIFTASSIGN:
		case JS_OPRTR_RIGHTSHIFTASSIGN:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		case JS_OPRTR_BITWISEXORASSIGN:
		case JS_OPRTR_BITWISEORASSIGN:
		case JS_OPRTR_BITWISEANDASSIGN:
		case JS_OPRTR_PREINCREMENT:
		case JS_OPRTR_PREDECREMENT:
		case JS_OPRTR_POSTINCREMENT:
		case JS_OPRTR_POSTDECREMENT:
			SLIM_DP(("%x", code.uFlag.fFlag));
			break;
		case JS_RSRV_FUNCTION:
			SLIM_DP((""));
			TJSFunction_DumpFunction(in_class, code.uFunction.fFunction, in_depth + 1);
			break;
		case JS_INST_JT:
		case JS_INST_JF:
		case JS_INST_J:
		case JS_INST_GETPROP:
			SLIM_DP(("%d %d", code.uAddr.fAddr, code.uAddr.fDepth));
			break;
		case JS_OPRTR_LOGICALOR:
		case JS_OPRTR_LOGICALAND:
		case JS_OPRTR_CONDITIONAL:
		case JS_OPRTR_COLON:
		case JS_RSRV_CASE:
			SLIM_DP(("%d", code.uAddr.fAddr));
			break;
		case JS_INST_CALL:
		case JS_RSRV_NEW:
			SLIM_DP(("%d %d", code.uIntpair.fInt1, code.uIntpair.fInt3));
			break;
		case JS_RSRV_TRY:
			SLIM_DP(("%d %d", code.uAddrpair.fAddr1, code.uAddrpair.fAddr2));
			break;
		default:
			SLIM_DP((""));
			break;
		}
	}
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
TJSFunction_DumpCode(TJSClass *in_class, TJSFunction in_function)
{
	TJSFunction_DumpFunction(in_class, in_function, 0);
}
#endif

static void
TJSParse_UnionDebugInfo(TJSParse *self)
{
#ifdef SLIM_CONFIG_JS_DEBUG
	TJSFunction func;
	iTJSFunction *ifunc;
	TJSCodeArray *carray;
	TArrayVisit code_visit;
	TJSCode *code;
	slim_int code_len, i, j;
	slim_offlen offlen;

	func = self->fFunction;
	ifunc = TJSFunction_Lock(func);
	SLIM_ASSERT(!(ifunc->fFuncFlag & (JS_FUNCTION_FLAG_ARRAY_OPTIMIZED|JS_FUNCTION_FLAG_LINEARARRAY)));
	carray = &ifunc->u.CodeArray;
	code_len = TJSCodeArray_BeginVisit(carray, 0, &code_visit);
	for(i = 0; i < code_len; i++) {
		code = TJSCodeArray_VisitAt(carray, i, &code_visit);
		if (code->uDebugInfo.fOfflen.len > 0) {
			offlen.off = 0; offlen.len = 0;
			j = i;
			for (;;) {
				slim_jsutil_offlen_union(&offlen, &code->uDebugInfo.fOfflen, &offlen);
				if (code->uDebugInfo.fFlag != 0 || i >= code_len - 1)
					break;
				i++;
				code = TJSCodeArray_VisitAt(carray, i, &code_visit);
			}
			code = TJSCodeArray_VisitAt(carray, j, &code_visit);
			code->uDebugInfo.fFlag |= SLIM_JSCODE_DEBUG_FLAG_BREAKPOINT;
			for(; j <= i; j++) {
				code = TJSCodeArray_VisitAt(carray, j, &code_visit);
				code->uDebugInfo.fOfflen = offlen;
			}
		}
	}
	if (code_len > 0)
		TJSCodeArray_EndVisit(carray, &code_visit);
	TJSFunction_Unlock(func);
#endif
}

#ifdef SLIM_CONFIG_JS_DEBUG
static void
TJSCodeArray_LastOrTokenOfflen(TJSCodeArray *self, TJSToken *in_token, slim_int in_flag)
{
	TJSCode *code;
	if (TJSCodeArray_Length(self) > 0) {
		code = TJSCodeArray_LocateItem(self, TJSCodeArray_Length(self) - 1);
		if (in_token) {
			slim_jsutil_offlen_union(&code->uDebugInfo.fOfflen, &in_token->uDebugInfo.fOfflen,
				&code->uDebugInfo.fOfflen);
		}
		code->uDebugInfo.fFlag |= in_flag;
		TJSCodeArray_UnlocateItem(self, TJSCodeArray_Length(self) - 1);
	}
}
#else
#define TJSCodeArray_LastOrTokenOfflen(self, token, flag) ((void)0)
#endif

static void
TJSParseState_InitializeToken(TJSParseState *self, TJSToken *in_token)
{
	self->fSymbol = in_token->uBase.fType;
	self->fVal = *in_token;
	switch(self->fSymbol) {
	case JS_RSRV_FOR:
	case JS_RSRV_SWITCH:
		self->fStateFlag = SLIM_FLAG_NONE;
		break;
	case JS_SYM_LABEL:
		SLIM_ASSERT(slim_false);
		break;
	case JS_RSRV_BREAK:
	case JS_RSRV_CONTINUE:
		self->fVal.uID.fID = slim_nil;
		break;
	}
}

static slim_bool
TJSParse_StatementList_Prepare(TJSParse *in_parse, TJSParseState *out_state, TJSParseStack *out_stack)
{
	TJSParseState *top;
	slim_bool b;

	out_state->fLRState = JS_LRS_STATEMENTLIST_0;
	out_state->fSymbol = -1;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSParseStack_Initialize(out_stack);
	SLIM_FROM_POP();
	if (!b) {
		TJSParse_SetMemoryError(in_parse);
		return slim_false;
	}

	in_parse->fFlagLT = slim_false;
	top = TJSParseStack_Push(out_stack, out_state);
	if (!top) {
		TJSParse_SetMemoryError(in_parse);
		TJSParseStack_Finalize(out_stack);
		return slim_false;
	} else {
		return slim_true;
	}

}

static slim_int
TJSParse_StatementList_Progress(TJSParse *in_parse, TJSLexArray *in_array, TJSParseState *in_state, TJSParseStack *in_stack, slim_bool in_blocking)
{
	TJSParseState *top, *top2, *sp;
	TStackVisit visit;
	TJSToken *tknp, *tknp2;
	TJSCode inst;
	TJSCodeArray carray, carray2;
	slim_int symbol, index, len, i, label, state, err, max_stay_steps;
	TFixedString fs;
	js_ctype ctype;
	TJSIDList *id_list;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int debug_flag;
#endif
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	tknp = slim_nil;
#endif

	SLIM_PTR_UNINITIALIZE(tknp);

	TJSFunction_Code(in_parse->fFunction, &carray);
	in_parse->fLexArray = in_array;
	top = TJSParseStack_PeekTop(in_stack);
	max_stay_steps = in_parse->fLexArray->fParsedItems + in_parse->fClass->fMaxStayParseSteps;
	do {
		SLIM_ASSERT(top);
		TJSParseStack_Display(in_parse->fClass, in_stack);
		if (top->fSymbol == -1) {
			if ((tknp = TJSParse_ReadToken(in_parse)) != slim_nil) {
				TJSParseState_InitializeToken(top, tknp);
			}
		}
		in_state->fSymbol = -1;

		if ((in_state->fLRState = Jsparse_transition(top->fLRState, top->fSymbol)) > 0) {
			switch(in_state->fLRState) {
			case JS_LRS_VD_1R:	/* var x */
				in_parse->fExprState = JS_PSTATE_NOCOMMA;
			case JS_LRS_FORSTATEMENT_4R:
				SLIM_ASSERT(top->fSymbol == JS_PRM_ID);
				if (TJSParse_AppendVar(in_parse, &carray, tknp->uID.fID) < 0)
					goto memerr_lr;
				/* Duplicate ? */
				id_list = &TJSFunction_Lock(in_parse->fFunction)->fLocal;
				len = TJSIDList_Append(id_list, tknp->uID.fID);
				TJSFunction_Unlock(in_parse->fFunction);
				if (len < 0)
					goto memerr_lr;

				top->fSymbol = JS_SYM_VD;
				top->fVal.uID.fID = tknp->uID.fID;

				index = in_parse->fLexArray->fParsedItems;
				len = in_parse->fLen;
				tknp2 = tknp;
				TJSParse_Next(in_parse);
				tknp = TJSParse_ReadToken(in_parse);
				if (tknp && tknp->uBase.fType == JS_OPRTR_ASSIGN) {
					/* var x = */
					in_parse->fLexArray->fParsedItems = index;
					in_parse->fLen = len;
					SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
					SLIM_ASSERT(top->fVal.uID.fID != slim_nil);
#endif
					tknp2->uID.fID = FixedString_NewFS(top->fVal.uID.fID);
					SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
					if (!tknp2->uID.fID)
						goto memerr_lr;
#endif
					if (TJSParse_Expression(in_parse, &carray)) {
						goto exit_lr;
					}
#ifdef SLIM_CONFIG_JS_DEBUG
					sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_VAR, &visit);
					TJSCodeArray_LastOrTokenOfflen(&carray, &sp->fVal, SLIM_JSCODE_DEBUG_FLAG_EXPR);
					TJSParseStack_EndSearch(in_stack, &visit);
#endif
				}
				continue;

			case JS_LRS_IFSTATEMENT_4:
			case JS_LRS_IFSTATEMENT_6:
				inst.uBase.fType = (in_state->fLRState == JS_LRS_IFSTATEMENT_4) ? JS_INST_JF : JS_INST_J;
				inst.uIntpair.fInt2 = 0;
				TJSCode_SetDebugInfo(&inst, 0, 0, SLIM_JSCODE_DEBUG_FLAG_IF, in_parse->fCurrentLine);
				if ((inst.uIntpair.fInt1 = TJSFunction_NewLabel(in_parse->fFunction)) == -1 ||
					(TJSCodeArray_Append(&carray, &inst) == -1))
					goto memerr_lr;
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_IF, &visit);
				if (in_state->fLRState == JS_LRS_IFSTATEMENT_6)
					TJSFunction_SetLabelAddr(in_parse->fFunction, sp->fLabel1, TJSCodeArray_Addr(&carray));
				sp->fLabel1 = inst.uIntpair.fInt1;
				TJSParseStack_EndSearch(in_stack, &visit);
				break;

			case JS_LRS_FORSTATEMENT_1:
				if (TJSParse_AppendFor(in_parse, &carray) < 0)
					goto memerr_lr;
				in_parse->fExprState = JS_PSTATE_NOIN | JS_PSTATE_NOCOMMA;
				top->fLen1 = top->fLen2 = -1;
			case JS_LRS_DOSTATEMENT_1:
			case JS_LRS_WHILESTATEMENT_1:
				top->fLabel1 = TJSFunction_NewBreakLabel(in_parse->fFunction, in_stack);
				if (top->fLabel1 == -1)
					goto memerr_lr;
				top->fLabel2 = TJSFunction_NewContinueLabel(in_parse->fFunction, in_stack);
				if (top->fLabel2 == -1)
					goto memerr_lr;
				
				TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel2, TJSCodeArray_Addr(&carray));
				break;

			case JS_LRS_FORSTATEMENT_7:
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_FOR, &visit);
				TJSFunction_SetLabelAddr(in_parse->fFunction, sp->fLabel2, TJSCodeArray_Addr(&carray));
				TJSParseStack_EndSearch(in_stack, &visit);
				break;

			case JS_LRS_WHILESTATEMENT_4:
			case JS_LRS_FORSTATEMENT_8:
				symbol = (in_state->fLRState == JS_LRS_WHILESTATEMENT_4) ? JS_RSRV_WHILE : JS_RSRV_FOR;
				SLIM_JS_D(debug_flag = (in_state->fLRState == JS_LRS_WHILESTATEMENT_4) ? SLIM_JSCODE_DEBUG_FLAG_WHILE : SLIM_FLAG_NONE)
				sp = TJSParseStack_BeginSearch(in_stack, -1, symbol, &visit);
				SLIM_ASSERT(sp && sp->fLabel1 >= 0);
				inst.uBase.fType = JS_INST_JF;
				inst.uIntpair.fInt1 = sp->fLabel1;
				inst.uIntpair.fInt2 = 0;
				TJSParseStack_EndSearch(in_stack, &visit);
				SLIM_JS_D(TJSCode_SetDebugInfo(&inst, 0, 0, debug_flag, in_parse->fCurrentLine))
				if (TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				break;

			case JS_LRS_FORINSTATEMENT_6A:
				if (TJSCodeArray_IsLeftExpr(&carray, slim_true) == -1) {
					TJSParse_SetSyntaxError_InvalidAssign(in_parse);
					goto exit_lr;
				}
				break;

			case JS_LRS_FORINSTATEMENT_6:
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_SYM_VD, &visit);
				inst.uBase.fType = JS_PRM_LID;
				inst.uID.fIDFlag = SLIM_FLAG_NONE;
				SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
				SLIM_ASSERT(sp->fVal.uID.fID != slim_nil);
#endif
				inst.uID.fID = FixedString_NewFS(sp->fVal.uID.fID);
				SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if (!inst.uID.fID)
					goto memerr_lr;
#endif
				TJSParseStack_EndSearch(in_stack, &visit);
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (TJSCodeArray_Append(&carray, &inst) == -1) {
					TFixedString_Delete(inst.uID.fID);
					goto memerr_lr;
				}
				break;

			case JS_LRS_FORINSTATEMENT_8:
				inst.uBase.fType = JS_INST_FORIN;
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_FOR, &visit);
				sp->fSymbol = JS_INST_FORIN;
				TJSFunction_SetLabelAddr(in_parse->fFunction, sp->fLabel2, TJSCodeArray_Addr(&carray));
				inst.uBase.fType = JS_INST_GETPROP;
				inst.uIntpair.fInt1 = sp->fLabel1;
				inst.uIntpair.fInt2 = 1;
				TJSParseStack_EndSearch(in_stack, &visit);
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				break;

			case JS_LRS_CONTINUESTATEMENT_1R:
			case JS_LRS_BREAKSTATEMENT_1R:
				SLIM_ASSERT(top->fSymbol == JS_RSRV_CONTINUE || top->fSymbol == JS_RSRV_BREAK);
				top->fVal.uID.fID = slim_nil;
				break;

			case JS_LRS_CONTINUESTATEMENT_2R:
			case JS_LRS_BREAKSTATEMENT_2R:
				if (in_parse->fFlagLT)
					goto expr_reduc;
				symbol = (in_state->fLRState == JS_LRS_CONTINUESTATEMENT_2R) ? JS_RSRV_CONTINUE : JS_RSRV_BREAK;
				sp = TJSParseStack_BeginSearch(in_stack, -1, symbol, &visit);
				SLIM_ASSERT(sp && tknp->uBase.fType == JS_PRM_ID);
				top->fVal.uID.fID = sp->fVal.uID.fID = tknp->uID.fID;
				TJSParseStack_EndSearch(in_stack, &visit);
				break;

			case JS_LRS_WITHSTATEMENT_4:
				inst.uBase.fType = JS_RSRV_WITH;
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				TJSFunction_OrFlag(in_parse->fFunction, JS_FUNCTION_FLAG_USE_WITH);
				break;

			case JS_LRS_TRYSTATEMENT_1:
				inst.uBase.fType = JS_RSRV_TRY;
				inst.uIntpair.fInt1 = top->fLabel1 = TJSFunction_NewLabel(in_parse->fFunction);
				inst.uIntpair.fInt2 = top->fLabel2 = TJSFunction_NewLabel(in_parse->fFunction);
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (top->fLabel1 == -1 || top->fLabel2 == -1 ||
					TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				break;

			case JS_LRS_TRYSTATEMENT_7:
			case JS_LRS_TRYSTATEMENT_12:
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_TRY, &visit);
				if (in_state->fLRState == JS_LRS_TRYSTATEMENT_7) {
					SLIM_ASSERT(tknp->uBase.fType == JS_PRM_ID);
					inst.uBase.fType = JS_RSRV_CATCH;
					inst.uID.fID = tknp->uID.fID;
					label = sp->fLabel1;
					TJSFunction_OrFlag(in_parse->fFunction, JS_FUNCTION_FLAG_USE_CATCH);
				} else {
					inst.uBase.fType = JS_RSRV_FINALLY;
					label = sp->fLabel2;
				}
				TJSParseStack_EndSearch(in_stack, &visit);
				SLIM_ASSERT(label >= 0);
				TJSFunction_SetLabelAddr(in_parse->fFunction, label, TJSCodeArray_Addr(&carray));
				TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
				if (TJSCodeArray_Append(&carray, &inst) == -1)
					goto memerr_lr;
				break;

			case JS_LRS_SWITCHSTATEMENT_1:
				/* New a label used by break. */
				top->fLen1 = TJSFunction_NumOfLabel(in_parse->fFunction);
				top->fLabel1 = TJSFunction_NewBreakLabel(in_parse->fFunction, in_stack);
				if (top->fLabel1 == -1)
					goto memerr_lr;
				top->fLabel2 = -1;

				TJSCodeArray_Move(&top->fCode, &carray);
				if (!TJSCodeArray_Initialize(&carray, TJSCodeArray_Nest(&top->fCode) + 1)) {
					TJSCodeArray_Move(&carray, &top->fCode);
					top = TJSParseStack_Pop(in_stack);
					goto memerr_lr;
				}
				top->fStateFlag |= JS_PSTATE_FLAG_CODEARRAY_VALID;
				break;

			case JS_LRS_DC_1:
				/* default label */
				label = TJSFunction_NewLabel(in_parse->fFunction);
				if (label == -1)
					goto memerr_lr;
				TJSFunction_SetLabelAddr(in_parse->fFunction, label, TJSCodeArray_Addr(&carray));
				sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_SWITCH, &visit);
				sp->fLabel2 = label;
				sp->fDefaultLine = in_parse->fCurrentLine;
				TJSParseStack_EndSearch(in_stack, &visit);
				break;

			case JS_LRS_FUNCTIONSTATEMENT_1:
				if (TJSParse_Function(in_parse, JS_CODETYPE_FUNCTIONDECLARATION) == slim_nil)
					goto exit_lr;
				top->fSymbol = JS_SYM_STATEMENT;
				continue;
				
			}

			if (top->fSymbol >= 0 && top->fSymbol < JS_OPRTRSS) {
				TJSParse_Next(in_parse);
				TJSParse_RemoveLexArray(in_parse);
			}
			top2 = TJSParseStack_Push(in_stack, in_state);
			if (!top2)
				goto memerr_lr;
			top = top2;
			continue;
		}

expr_reduc:
		state = top->fLRState;
		switch(state) {
		case JS_LRS_STATEMENTLIST_SL_2R:
			top = TJSParseStack_Pop(in_stack);
		case JS_LRS_STATEMENTLIST_S_1R:
			top = TJSParseStack_Pop(in_stack);
			SLIM_ASSERT(top);
			top->fSymbol = JS_SYM_STATEMENTLIST;
			continue;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		case JS_LRS_VDL_VDL_3R:
			TJSParseStack_Pop(in_stack);
			TJSParseStack_Pop(in_stack);
#else
		case JS_LRS_VDL_VDL_3R:
			top = TJSParseStack_Pop(in_stack);
			top = TJSParseStack_Pop(in_stack);
#endif
		case JS_LRS_FORSTATEMENT_5R:
		case JS_LRS_VDL_VD_1R:
			top = TJSParseStack_Pop(in_stack);
			SLIM_ASSERT(top);
			top->fSymbol = JS_SYM_VDL;
			continue;

		case JS_LRS_BLOCK_2R:
		case JS_LRS_CC_4R:
		case JS_LRS_DC_3R:
			top = TJSParseStack_Pop(in_stack);
			SLIM_ASSERT(top);
			top->fSymbol = -1;
			continue;

		case JS_LRS_CC_3R:
		case JS_LRS_DC_2R:
			if (!tknp || tknp->uBase.fType == JS_OPRTR_RIGHTBRACE ||
				tknp->uBase.fType == JS_RSRV_CASE || tknp->uBase.fType == JS_RSRV_DEFAULT) {
				symbol = (top->fLRState == JS_LRS_CC_3R) ? JS_RSRV_CASE : JS_RSRV_DEFAULT;
				while ((top = TJSParseStack_Pop(in_stack)) != slim_nil && top->fSymbol != symbol);
				SLIM_ASSERT(top);
				top->fSymbol = (symbol == JS_RSRV_CASE) ? -1 : JS_SYM_DEFAULT;
				continue;
			}
		case JS_LRS_STATEMENTLIST_SL_1:
		case JS_LRS_STATEMENTLIST_0:
			if (!tknp || !TJSToken_IsTermStart(tknp))
				goto exit_lr;
		case JS_LRS_STATEMENT_0:
		case JS_LRS_BLOCK_1:
		case JS_LRS_IFSTATEMENT_4:
		case JS_LRS_IFSTATEMENT_6:
		case JS_LRS_LABELLEDSTATEMENT_2:
		case JS_LRS_DOSTATEMENT_1:
		case JS_LRS_WHILESTATEMENT_4:
		case JS_LRS_FORSTATEMENT_11:
		case JS_LRS_FORINSTATEMENT_9:
		case JS_LRS_WITHSTATEMENT_4:
		case JS_LRS_TRYSTATEMENT_2:
		case JS_LRS_TRYSTATEMENT_3:
		case JS_LRS_TRYSTATEMENT_9:
		case JS_LRS_TRYSTATEMENT_10:
		case JS_LRS_TRYSTATEMENT_13:
		case JS_LRS_TRYSTATEMENT_14:
			if (!tknp || !TJSToken_IsTermStart(tknp)) {
				TJSParse_SetSyntaxError_BadSymbol(in_parse, -1, tknp);
				goto exit_lr;
			}
			index = in_parse->fLexArray->fParsedItems;
			len = in_parse->fLen;
			if (tknp->uBase.fType == JS_PRM_ID) {
				TJSParse_Next(in_parse);
				tknp2 = TJSParse_ReadToken(in_parse);
				if (tknp2 && tknp2->uBase.fType == JS_OPRTR_COLON) {
					TJSParse_Next(in_parse);
					/* New a NamedLabel. */
					top->fLabel1 = TJSFunction_NewBreakLabel(in_parse->fFunction, in_stack);
					if (top->fLabel1 == -1)
						goto memerr_lr;
					top->fLabel2 = -1;
					top->fSymbol = JS_SYM_LABEL;
					top->fVal.uID.fID = tknp->uID.fID;
					if (!TJSParseStack_CheckDuplicateLabel(in_stack, tknp->uID.fID)) {
						TJSParse_SetSyntaxError_DuplicateLabel(in_parse);
						goto exit_lr;
					}
					in_state->fLRState = JS_LRS_LABELLEDSTATEMENT_2;
					in_state->fSymbol = -1;
					top2 = TJSParseStack_Push(in_stack, in_state);
					if (!top2)
						goto memerr_lr;
					top = top2;
					continue;
				}
			}
			in_parse->fLexArray->fParsedItems = index;
			in_parse->fLen = len;
		case JS_LRS_EXPRESSIONSTATEMENT_0:
		case JS_LRS_IFSTATEMENT_2:
		case JS_LRS_DOSTATEMENT_4:
		case JS_LRS_WHILESTATEMENT_2:
		case JS_LRS_WITHSTATEMENT_2:
		case JS_LRS_FORSTATEMENT_2:
		case JS_LRS_FORSTATEMENT_7:
		case JS_LRS_FORINSTATEMENT_6A:	/* Don't stack clear */
		case JS_LRS_FORINSTATEMENT_6:	/* Don't stack clear */
			in_parse->fFlagLT = slim_false;
			/* Ugh!: stack clear ? */
			in_parse->fExprState = (top->fLRState == JS_LRS_FORSTATEMENT_2) ? JS_PSTATE_NOIN : JS_PSTATE_NORMAL;
			if (TJSParse_Expression2(in_parse, &carray))
				goto exit_lr;
			TJSCodeArray_LastOrTokenOfflen(&carray, slim_nil, SLIM_JSCODE_DEBUG_FLAG_EXPR);
			top->fSymbol = JS_SYM_EXPRESSION;
			continue;

		case JS_LRS_SWITCHSTATEMENT_2:
			sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_SWITCH, &visit);
			in_parse->fExprState = JS_PSTATE_NORMAL;
			ctype = TJSParse_Expression2(in_parse, &sp->fCode);
			TJSCodeArray_LastOrTokenOfflen(&sp->fCode, &sp->fVal, SLIM_JSCODE_DEBUG_FLAG_EXPR);
			TJSParseStack_EndSearch(in_stack, &visit);
			if (ctype)
				goto exit_lr;
			top->fSymbol = JS_SYM_EXPRESSION;
			continue;

		case JS_LRS_CC_1:
			inst.uInt.fInt = TJSFunction_NewLabel(in_parse->fFunction);
			if (inst.uInt.fInt == -1)
				goto memerr_lr;
			TJSFunction_SetLabelAddr(in_parse->fFunction, inst.uInt.fInt, TJSCodeArray_Addr(&carray));
			sp = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_SWITCH, &visit);
			in_parse->fExprState = JS_PSTATE_NORMAL;
			if (TJSParse_Expression2(in_parse, &sp->fCode)) {
				TJSParseStack_EndSearch(in_stack, &visit);
				goto exit_lr;
			}
			inst.uBase.fType = JS_RSRV_CASE;
			/* inst.uInt.fInt is a label ID. */
#ifdef SLIM_CONFIG_JS_DEBUG
			{
				TJSParseState *sp2;
				TStackVisit visit2;
				sp2 = TJSParseStack_BeginSearch(in_stack, -1, JS_RSRV_CASE, &visit2);
				TJSCode_SetTokenOfflen(&inst, &sp2->fVal, SLIM_JSCODE_DEBUG_FLAG_EXPR, sp2->fVal.uDebugInfo.fLine);
				TJSParseStack_EndSearch(in_stack, &visit2);
			}
#endif
			if (TJSCodeArray_Append(&sp->fCode, &inst) < 0) {
				TJSParseStack_EndSearch(in_stack, &visit);
				goto exit_lr;
			}
			TJSParseStack_EndSearch(in_stack, &visit);
			top->fSymbol = JS_SYM_EXPRESSION;
			continue;

		case JS_LRS_RETURNSTATEMENT_1R:
			if (TJSFunction_Flag(in_parse->fFunction) & JS_FUNCTION_FLAG_INHIBIT_RETURN) {
				TJSParse_SetSyntaxError_InvalidReturn(in_parse);
				goto exit_lr;
			}

			if (TJSParse_CheckEnableAutoSemicolon(in_parse) &&
				(in_parse->fFlagLT || top->fSymbol == JS_OPRTR_RIGHTBRACE))
				break;
			/* through */
		case JS_LRS_THROWSTATEMENT_1:
			in_parse->fExprState = JS_PSTATE_NORMAL;
			if (TJSParse_Expression2(in_parse, &carray))
				goto exit_lr;
			top->fSymbol = JS_SYM_EXPRESSION;
			continue;

		case JS_LRS_FORSTATEMENT_9:
			len = TJSFunction_NumOfLabel(in_parse->fFunction);
			in_parse->fFlagLT = slim_false;
			in_parse->fExprState = JS_PSTATE_NORMAL;
			if (!TJSCodeArray_Initialize(&carray2, TJSCodeArray_Nest(&carray)))
				goto memerr_lr;

			if (TJSParse_Expression2(in_parse, &carray2)) {
				TJSCodeArray_Finalize(&carray2);
				goto exit_lr;
			}
			TJSCodeArray_LastOrTokenOfflen(&carray2, slim_nil, SLIM_JSCODE_DEBUG_FLAG_EXPR);

			sp = TJSParseStack_BeginSearch(in_stack, -2, JS_RSRV_FOR, &visit);
			sp->fLen1 = len;
			TJSCodeArray_Move(&sp->fCode, &carray2);
			SLIM_ASSERT(!(sp->fStateFlag & JS_PSTATE_FLAG_CODEARRAY_VALID));
			sp->fStateFlag |= JS_PSTATE_FLAG_CODEARRAY_VALID;
			sp->fLen2 = TJSFunction_NumOfLabel(in_parse->fFunction);
			top->fSymbol = JS_SYM_EXPRESSION;
			TJSParseStack_EndSearch(in_stack, &visit);
			continue;

		case JS_LRS_VARIABLESTATEMENT_2R:
		case JS_LRS_EXPRESSIONSTATEMENT_1R:
		case JS_LRS_CONTINUESTATEMENT_1R:
		case JS_LRS_CONTINUESTATEMENT_2R:
		case JS_LRS_BREAKSTATEMENT_1R:
		case JS_LRS_BREAKSTATEMENT_2R:
		case JS_LRS_RETURNSTATEMENT_2R:
		case JS_LRS_THROWSTATEMENT_2R:
			if (TJSParse_CheckEnableAutoSemicolon(in_parse) &&
				(in_parse->fFlagLT || top->fSymbol == JS_OPRTR_RIGHTBRACE))
				break;
			TJSParse_SetSyntaxError_BadSymbol(in_parse, JS_OPRTR_SEMICOLON, tknp);
			goto exit_lr;

		case JS_LRS_DOSTATEMENT_6R:
			if (TJSParse_CheckEnableAutoSemicolon(in_parse))
				break;
			TJSParse_SetSyntaxError_BadSymbol(in_parse, JS_OPRTR_SEMICOLON, tknp);
			goto exit_lr;

		case JS_LRS_BLOCK_3R:
		case JS_LRS_VARIABLESTATEMENT_3R:
		case JS_LRS_EMPTYSTATEMENT_1R:
		case JS_LRS_EXPRESSIONSTATEMENT_2R:
		case JS_LRS_LABELLEDSTATEMENT_3R:
		case JS_LRS_IFSTATEMENT_5R:
		case JS_LRS_IFSTATEMENT_7R:
		case JS_LRS_DOSTATEMENT_7R:
		case JS_LRS_WHILESTATEMENT_5R:
		case JS_LRS_CONTINUESTATEMENT_3R:
		case JS_LRS_BREAKSTATEMENT_3R:
		case JS_LRS_RETURNSTATEMENT_3R:
		case JS_LRS_WITHSTATEMENT_5R:
		case JS_LRS_TRYSTATEMENT_11R:
		case JS_LRS_TRYSTATEMENT_15R:
		case JS_LRS_THROWSTATEMENT_3R:
		case JS_LRS_FORSTATEMENT_12R:
		case JS_LRS_FORINSTATEMENT_10R:
		case JS_LRS_CB_5R:
			break;
		default:
			TJSParse_SetSyntaxError_BadSymbol(in_parse, -1, tknp);
			goto exit_lr;
		}

		SLIM_ASSERT(state >= JS_LRS_REDUCTION && state <= JS_LRSS);
		symbol = cSlim_JSParse_ReductionTable[state - JS_LRS_REDUCTION].fSymbol;
		inst.uBase.fType = cSlim_JSParse_ReductionTable[state - JS_LRS_REDUCTION].fInst;
		TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
		SLIM_ASSERT(symbol != -1);

		if (state == JS_LRS_RETURNSTATEMENT_3R) {
			/* check 'return;' or 'return expr;' */
			top = TJSParseStack_Pop(in_stack);
			SLIM_ASSERT(top != slim_nil && top->fSymbol != symbol);
			SLIM_ASSERT(top->fLRState == JS_LRS_RETURNSTATEMENT_1R || top->fLRState == JS_LRS_RETURNSTATEMENT_2R);
			if (top->fLRState == JS_LRS_RETURNSTATEMENT_1R)
				state = JS_LRS_RETURNSTATEMENT_1R; /* return; */
		}
		while ((top = TJSParseStack_Pop(in_stack)) != slim_nil && top->fSymbol != symbol);

		switch(state) {
		case JS_LRS_LABELLEDSTATEMENT_3R:
			SLIM_ASSERT(top->fVal.uID.fID);
			TFixedString_Delete(top->fVal.uID.fID);
		case JS_LRS_IFSTATEMENT_5R:
		case JS_LRS_IFSTATEMENT_7R:
			SLIM_ASSERT(top->fLabel1 >= 0);
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel1, TJSCodeArray_Addr(&carray));
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_CB_5R:
			/* The end of a switch statement */
			SLIM_ASSERT(top->fLabel1 >= 0 && top->fLen1 >= 0);
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel1, TJSCodeArray_Addr(&carray));
			/*	If the default-clause exists, goto default(label2).
				Otherwise, goto break(label1). */
			inst.uIntpair.fInt1 = (top->fLabel2 != -1) ? top->fLabel2 : top->fLabel1;
			inst.uIntpair.fInt2 = 0;
			if (top->fLabel2 != -1) {
				TJSCode_SetDebugInfo(&inst, 0, 0, SLIM_JSCODE_DEBUG_FLAG_DEFAULT, top->fDefaultLine);
			} else {
				TJSCode_SetDebugInfo(&inst, 0, 0, SLIM_FLAG_NONE, in_parse->fCurrentLine);
			}
			if (TJSCodeArray_Append(&top->fCode, &inst) == -1)
				goto memerr_lr;
			top->fLen2 = TJSFunction_NumOfLabel(in_parse->fFunction);
			if (TJSCodeArray_Concat(in_parse->fFunction, &top->fCode, &carray, top->fLen1, top->fLen2) == -1)
				goto memerr_lr;
			TJSCodeArray_Finalize(&carray);
			TJSCodeArray_Move(&carray, &top->fCode);
			top->fStateFlag &= ~JS_PSTATE_FLAG_CODEARRAY_VALID;
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_FORSTATEMENT_12R:
			SLIM_ASSERT(top->fLabel1 >= 0 && top->fLabel2 >= 0);
			index = TJSFunction_LabelAddr(in_parse->fFunction, top->fLabel2);
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel2, TJSCodeArray_Addr(&carray));
			if ((top->fLabel2 = TJSFunction_NewLabel(in_parse->fFunction)) == -1)
				goto memerr_lr;
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel2, index);

			if (top->fLen1 >= 0) {
				if (TJSCodeArray_Concat(in_parse->fFunction, &carray, &top->fCode,
					top->fLen1, top->fLen2) == -1)
					goto memerr_lr;
				TJSCodeArray_Finalize(&top->fCode);
				top->fStateFlag &= ~JS_PSTATE_FLAG_CODEARRAY_VALID;
			}
		case JS_LRS_DOSTATEMENT_6R:
		case JS_LRS_DOSTATEMENT_7R:
		case JS_LRS_WHILESTATEMENT_5R:
		case JS_LRS_FORINSTATEMENT_10R:
			SLIM_ASSERT(top->fLabel1 >= 0 && top->fLabel2 >= 0);
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel1, 1 + TJSCodeArray_Addr(&carray));

			inst.uIntpair.fInt1 = top->fLabel2;
			inst.uIntpair.fInt2 = 0;
#ifdef SLIM_CONFIG_JS_DEBUG
			if (state == JS_LRS_DOSTATEMENT_6R || state == JS_LRS_DOSTATEMENT_7R)
				debug_flag = SLIM_JSCODE_DEBUG_FLAG_DO;
			else
				debug_flag = SLIM_FLAG_NONE;
			TJSCode_SetDebugInfo(&inst, 0, 0, debug_flag, in_parse->fCurrentLine);
#endif
		case JS_LRS_WITHSTATEMENT_5R:
		case JS_LRS_TRYSTATEMENT_15R:
			if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_THROWSTATEMENT_2R:
		case JS_LRS_THROWSTATEMENT_3R:
		case JS_LRS_RETURNSTATEMENT_2R:
		case JS_LRS_RETURNSTATEMENT_3R:
			TJSCode_SetTokenOfflen(&inst, &top->fVal, SLIM_JSCODE_DEBUG_FLAG_STAT, top->fVal.uDebugInfo.fLine);
			if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_RETURNSTATEMENT_1R:
			inst.uBase.fType = JS_PRM_UNDEFINED;
			if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			inst.uBase.fType = JS_RSRV_RETURN;
			TJSCode_SetTokenOfflen(&inst, &top->fVal, SLIM_JSCODE_DEBUG_FLAG_STAT, top->fVal.uDebugInfo.fLine);
			if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_TRYSTATEMENT_11R:
			SLIM_ASSERT(top->fLabel2 >= 0);
			TJSFunction_SetLabelAddr(in_parse->fFunction, top->fLabel2, TJSCodeArray_Addr(&carray));
			if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			top->fSymbol = JS_SYM_STATEMENT;
			continue;

		case JS_LRS_CONTINUESTATEMENT_1R:
		case JS_LRS_CONTINUESTATEMENT_2R:
		case JS_LRS_CONTINUESTATEMENT_3R:
		case JS_LRS_BREAKSTATEMENT_1R:
		case JS_LRS_BREAKSTATEMENT_2R:
		case JS_LRS_BREAKSTATEMENT_3R:
			fs = top->fVal.uID.fID;
			inst.uIntpair.fInt1 = -1;
			inst.uIntpair.fInt2 = 0;
			for(i = TJSParseStack_Length(in_stack) - 2; i >= 0; i--) {
				sp = TJSParseStack_LocateItem(in_stack, i);
				if ((!fs && (sp->fSymbol == JS_RSRV_FOR || sp->fSymbol == JS_INST_FORIN ||
							 sp->fSymbol == JS_RSRV_WHILE || sp->fSymbol == JS_RSRV_DO ||
							 (symbol == JS_RSRV_BREAK && sp->fSymbol == JS_RSRV_SWITCH))) ||
					(fs && sp->fSymbol == JS_SYM_LABEL && TFixedString_EqualFS(fs, sp->fVal.uID.fID))) {
					inst.uIntpair.fInt1 = (symbol == JS_RSRV_CONTINUE) ? sp->fLabel2 : sp->fLabel1;
					SLIM_JS_D(debug_flag = (symbol == JS_RSRV_CONTINUE) ? SLIM_JSCODE_DEBUG_FLAG_CONTINUE : SLIM_JSCODE_DEBUG_FLAG_BREAK)
					if (sp->fSymbol == JS_INST_FORIN && symbol == JS_RSRV_BREAK)
						inst.uIntpair.fInt2++;
					SLIM_JS_D(TJSCode_SetTokenOfflen(&inst, &top->fVal, SLIM_JSCODE_DEBUG_FLAG_STAT | debug_flag, top->fVal.uDebugInfo.fLine))
					TJSParseStack_UnlocateItem(in_stack, i);
					break;
				}
				if (sp->fSymbol == JS_RSRV_WITH || sp->fSymbol == JS_RSRV_TRY)
					inst.uIntpair.fInt2++;
				TJSParseStack_UnlocateItem(in_stack, i);
			}
			if (inst.uIntpair.fInt1 == -1) {
				TJSParse_SetSyntaxError_NoLabel(in_parse, symbol, fs);
				goto exit_lr;
			} else if (TJSCodeArray_Append(&carray, &inst) == -1)
				goto memerr_lr;
			if (fs)
				TFixedString_Delete(fs);
			top->fSymbol = JS_SYM_STATEMENT;
			continue;
		default:
			top->fSymbol = JS_SYM_STATEMENT;
			continue;
		}/* ******** switch end ******** */
	} while (in_blocking ? 1 : in_parse->fLexArray->fParsedItems - max_stay_steps < 0 && !slimIsYielding());

	TJSFunction_SetCode(in_parse->fFunction, &carray);
	return SLIM_E_WOULDBLOCK;
memerr_lr:
	TJSParse_SetMemoryError(in_parse);
exit_lr:
	if (!TJSParse_CheckError(in_parse)) {
		inst.uBase.fType = JS_INST_END;
		TJSCode_SetDebugInfo(&inst, 0, 0, 0, in_parse->fCurrentLine);
		if (TJSCodeArray_Append(&carray, &inst) == -1)
			TJSParse_SetMemoryError(in_parse);
	}
	if (TJSParse_CheckError(in_parse)) {
		TJSParseStack_Display(in_parse->fClass, in_stack);
	}
	while(top) {
		switch(top->fSymbol) {
		case JS_RSRV_FOR:
		case JS_RSRV_SWITCH:
			if (top->fStateFlag & JS_PSTATE_FLAG_CODEARRAY_VALID) {
				iTJSFunction *ifunc = TJSFunction_Lock(in_parse->fFunction);
				TJSCodeArray_FinalizeItem(&top->fCode, ifunc->fFuncFlag);
				TJSFunction_Unlock(in_parse->fFunction);
			}
			break;
		case JS_SYM_LABEL:
			TFixedString_Delete(top->fVal.uID.fID);
			break;
		case JS_RSRV_BREAK:
		case JS_RSRV_CONTINUE:
			if (top->fVal.uID.fID) {
				TFixedString_Delete(top->fVal.uID.fID);
			}
			break;
		}
		top = TJSParseStack_Pop(in_stack);
	}

	TJSFunction_SetCode(in_parse->fFunction, &carray);
	if (!TJSParse_CheckError(in_parse)) {
		TJSParse_TransLabelToAddr(in_parse);
		if (!TJSFunction_OptimizeLocalVariable(in_parse->fFunction, in_parse->fClass)) {
			TJSParse_SetMemoryError(in_parse);
			return SLIM_E_NOMEM;
		}
		TJSParse_UnionDebugInfo(in_parse);
		TJSFunction_OptimizeCodeArray(in_parse->fFunction);
	}
	err = TJSParse_GetError(in_parse);
	switch (err) {
	case JS_C_NORMAL:
		return SLIM_E_OK;
	case JS_C_MEMORYERROR:
		return SLIM_E_NOMEM;
	case JS_C_USERERROR:
		/* Syntax error */
		return SLIM_E_GENERIC;
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_array->fThread);
		return SLIM_E_GENERIC;
	}
}

static js_ctype
TJSParse_FormalParameterList(TJSParse *in_parse, TJSIDList *in_param)
{
	TJSToken *tknp;

	tknp = TJSParse_ReadToken(in_parse);
	if (tknp == slim_nil || tknp->uBase.fType != JS_PRM_ID)
		return JS_C_NORMAL;
	if (TJSIDList_Append(in_param, tknp->uID.fID) < 0)
		return TJSParse_SetMemoryError(in_parse);
	TJSParse_Next(in_parse);
	tknp = TJSParse_ReadToken(in_parse);
	if (tknp == slim_nil || tknp->uBase.fType != JS_OPRTR_COMMA)
		return JS_C_NORMAL;
	TJSParse_Next(in_parse);

	for (;;) {
		tknp = TJSParse_ReadToken(in_parse);
		if (tknp == slim_nil || tknp->uBase.fType != JS_PRM_ID) {
			return TJSParse_SetSyntaxError_BadSymbol(in_parse, JS_PRM_ID, tknp);
		}
		if (TJSIDList_Append(in_param, tknp->uID.fID) < 0) {
			return TJSParse_SetMemoryError(in_parse);
		}
		TJSParse_Next(in_parse);

		tknp = TJSParse_ReadToken(in_parse);
		if (tknp == slim_nil || tknp->uBase.fType != JS_OPRTR_COMMA)
			return JS_C_NORMAL;
		TJSParse_Next(in_parse);
	}
}

#ifdef JS_CONFIG_CONSOLE
static void
TJSParseStack_Display(TJSClass *in_class, TJSParseStack *in_stack)
{
	slim_int i, sym, len;
	TJSParseState *sp;
	TJSToken tkn;
	slim_char *str;
	TJSString buf;
	TJSStringFormatCookie cookie;

	if (!(JSConsole_DisplayFlag(in_class) & JSCONSOLE_DISPLAY_PARSESTACK))
		return;

	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		return;
	TJSString_StartFormat(buf, &cookie);

	len = TJSParseStack_Length(in_stack);
	for(i = 0; i < len; i++) {
		sp = TJSParseStack_LockItem(in_stack, i);
		TJSString_FormatInt(buf, &cookie, sp->fLRState);
		TJSString_FormatChar(buf, &cookie, SLIM_C(':'));
		tkn = sp->fVal;
		sym = tkn.uBase.fType = sp->fSymbol;
		if (sym != -1) {
			TJSString_FormatTJSToken(buf, &cookie, &tkn);
			if (sym == JS_SYM_LABEL || sym == JS_RSRV_FOR || sym == JS_RSRV_WHILE || sym == JS_RSRV_DO || sym == JS_INST_FORIN) {
				TJSString_FormatChar(buf, &cookie, SLIM_C('['));
				TJSString_FormatInt(buf, &cookie, sp->fLabel1);
				TJSString_FormatChar(buf, &cookie, SLIM_C(','));
				TJSString_FormatInt(buf, &cookie, sp->fLabel2);
				TJSString_FormatChar(buf, &cookie, SLIM_C(']'));
			}
		}
		TJSString_FormatChar(buf, &cookie, SLIM_C(' '));
		TJSParseStack_UnlockItem(in_stack, i);
	}
	TJSString_EndFormat(buf, &cookie);
	str = TJSString_Lock(buf);
	SLIM_JS_DP(in_class, ("%s", str));
	TJSString_Unlock(buf);
	TJSString_Delete(buf);
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
static slim_bool
TJSString_FormatAddr(TJSString self, TJSStringFormatCookie *inout_cookie,
					TJSFunction in_function, TJSAddr in_addr, slim_int in_depth)
{
	return TJSString_FormatInt(self, inout_cookie, (slim_int)in_addr) &&
		TJSString_FormatChar(self, inout_cookie, SLIM_C('(')) &&
		TJSString_FormatInt(self, inout_cookie, in_depth) &&
		TJSString_FormatChar(self, inout_cookie, SLIM_C(')'));
}

static slim_bool
TJSString_FormatAddrpair(TJSString self, TJSStringFormatCookie *inout_cookie,
					TJSFunction in_function, TJSAddr in_addr1, TJSAddr in_addr2)
{
	return TJSString_FormatInt(self, inout_cookie, (slim_int)in_addr1) &&
		TJSString_FormatChar(self, inout_cookie, SLIM_C(',')) &&
		TJSString_FormatInt(self, inout_cookie, (slim_int)in_addr2);
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
slim_bool
TJSString_FormatTJSCode(TJSString self, TJSStringFormatCookie *inout_cookie,
					  TJSFunction in_function, TJSCode *in_v)
{
	slim_char *str, buf[64];
	slim_bool b;
	slim_int i;

	i = in_v->uBase.fType;
	switch(i) {
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_OBJECT:
	case JS_PRM_CCODE:
	case JS_PRM_FUNCTION:
		return TJSString_FormatSS(self, inout_cookie, JSPRM_GetItemName(i), JSPRM_GetItemNameLen(i));
	case JS_PRM_DOUBLE:
		js_double_tostring(in_v->uDouble.fDouble, 10, buf);
		return TJSString_FormatCS(self, inout_cookie, buf);
	case JS_PRM_INT:
		return TJSString_FormatInt(self, inout_cookie, in_v->uInt.fInt);
	case JS_PRM_BOOL:
		str = TJSValue_Bool(in_v) ? SLIM_T("true") : SLIM_T("false");
		break;
	case JS_PRM_STRING:
		return TJSString_FormatJS(self, inout_cookie, in_v->uString.fString);
	case JS_PRM_ID:
	case JS_PRM_LID:
	case JS_PRM_DID:
		if (!in_v->uID.fID)
			return TJSString_FormatCS(self, inout_cookie, SLIM_T("<null>"));
		b = TJSString_FormatFS(self, inout_cookie, in_v->uID.fID);
		return b;
	case JS_PRM_LINETERM:
		TJSString_FormatChar(self, inout_cookie, SLIM_C('\n'));
		TJSString_FormatInt(self, inout_cookie, in_v->uIntpair.fInt1);
		str = SLIM_T(": ");
		break;
	default:
		if (i >= JS_PRMS && i < JS_INSTS) {
			str = JSSpell_GetItemName(i);
			if (!TJSString_FormatSS(self, inout_cookie, str, JSSpell_GetItemNameLen(i)) ||
				!TJSString_FormatChar(self, inout_cookie, SLIM_C(' ')))
				return slim_false;
			if (!in_function)
				return slim_true;
			switch(i) {
			case JS_OPRTR_LOGICALOR:
			case JS_OPRTR_LOGICALAND:
			case JS_OPRTR_CONDITIONAL:
			case JS_OPRTR_COLON:
			case JS_RSRV_CASE:
				return TJSString_FormatAddr(self, inout_cookie, in_function, in_v->uAddr.fAddr, 0);
			case JS_INST_CALL:
			case JS_RSRV_NEW:
				return TJSString_FormatInt(self, inout_cookie, in_v->uIntpair.fInt1);

			case JS_INST_J:
			case JS_INST_JT:
			case JS_INST_JF:
			case JS_INST_GETPROP:
				return TJSString_FormatAddr(self, inout_cookie, in_function, in_v->uAddr.fAddr,
					in_v->uAddr.fDepth);
			case JS_RSRV_TRY:
				return TJSString_FormatAddrpair(self, inout_cookie, in_function, in_v->uAddrpair.fAddr1,
					in_v->uAddrpair.fAddr2);
			case JS_RSRV_CATCH:
				return TJSString_FormatFS(self, inout_cookie, in_v->uID.fID);
			}
			return slim_true;
		}
		SLIM_ASSERT(slim_false);
		str = SLIM_T("????");
		break;
	}
	return TJSString_FormatCS(self, inout_cookie, str);
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
static slim_bool
TJSString_FormatTJSIDList(TJSString self, TJSStringFormatCookie *inout_cookie, TJSIDList *in_a)
{
	TFixedString fs;
	slim_int i, len;

	len = TJSIDList_Length(in_a);
	if (len > 0) {
		for(i = 0; i < len; i++) {
			fs = TJSIDList_GetItem(in_a, i);
			TJSString_FormatFS(self, inout_cookie, fs);
			if (i < len - 1) {
				TJSString_FormatCS(self, inout_cookie, SLIM_T(", "));
			}
		}
	}
	return slim_true;
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
static slim_bool
TJSString_FormatTJSFunction(TJSString self, TJSStringFormatCookie *inout_cookie,
						  TJSFunction in_function)
{
	iTJSFunction *ifunc;
	TJSFunction *pfunc;
	slim_int i, len;
	TArrayVisit visit;
	TListVisit list_visit;
	TJSCode *cp;
	slim_bool b;

	ifunc = TJSFunction_Lock(in_function);
	/* Inner functions */
	if (TJSFunctionList_BeginVisit(&ifunc->fFunction, slim_pix_nil, &list_visit)) {
		pfunc = TJSFunctionList_VisitFirst(&ifunc->fFunction, &list_visit);
		while(pfunc) {
			if (!TJSString_FormatTJSFunction(self, inout_cookie, *pfunc)) {
				TJSFunctionList_EndVisit(&ifunc->fFunction, &list_visit);
				goto memory_error;
			}
			pfunc = TJSFunctionList_VisitNext(&ifunc->fFunction, &list_visit);
		}
		TJSFunctionList_EndVisit(&ifunc->fFunction, &list_visit);
	}
	/* Function Name */
	if (!TJSString_FormatCS(self, inout_cookie, SLIM_T("\nFunction: ")))
		goto memory_error;
	if (ifunc->fFuncName) {
		b = TJSString_FormatFS(self, inout_cookie, ifunc->fFuncName);
		if (!b)
			goto memory_error;
	}

	/* Arguments */
	if (!TJSString_FormatCS(self, inout_cookie, SLIM_T("\nArguments: ")) ||
		!TJSString_FormatTJSIDList(self, inout_cookie, &ifunc->fArg))
		goto memory_error;

	/* Local variables */
	if (!TJSString_FormatCS(self, inout_cookie, SLIM_T("\nLocal: ")) ||
		!TJSString_FormatTJSIDList(self, inout_cookie, &ifunc->fLocal) ||
		!TJSString_FormatChar(self, inout_cookie, SLIM_C('\n')))
		goto memory_error;

	/* Function Body */
	len = TJSCodeArray_BeginVisit(&ifunc->fCode, 0, &visit);
	for(i = 0; i < len; i++) {
		if (!TJSString_FormatInt(self, inout_cookie, i) ||
			!TJSString_FormatCS(self, inout_cookie, SLIM_T(": ")))
			goto memory_error2;
		cp = TJSCodeArray_VisitAt(&ifunc->fCode, i, &visit);
		switch(cp->uBase.fType) {
		case JS_PRM_INT:
		case JS_PRM_DOUBLE:
		case JS_PRM_ID:
		case JS_PRM_LID:
		case JS_PRM_DID:
		case JS_PRM_STRING:
			if (!TJSString_FormatSS(self, inout_cookie,
				JSPRM_GetItemName(cp->uBase.fType), JSPRM_GetItemNameLen(cp->uBase.fType)))
				goto memory_error2;
		}
		if (!TJSString_FormatTJSCode(self, inout_cookie, in_function, cp) ||
			!TJSString_FormatChar(self, inout_cookie, SLIM_C('\n')))
			goto memory_error2;
	}
	if (len > 0)
		TJSCodeArray_EndVisit(&ifunc->fCode, &visit);
	TJSFunction_Unlock(in_function);
	return slim_true;
memory_error2:
	if (len > 0)
		TJSCodeArray_EndVisit(&ifunc->fCode, &visit);
memory_error:
	TJSFunction_Unlock(in_function);
	return slim_false;
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
void
TJSFunction_Display(TJSClass *in_class, TJSFunction in_function)
{
	slim_char *s, *p;
	slim_int l;
	TJSStringFormatCookie cookie;
	TJSString buf;

	SLIM_ASSERT(in_function);

	if (!(JSConsole_DisplayFlag(in_class) & JSCONSOLE_DISPLAY_FUNCTION))
		return;

	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		return;
	TJSString_StartFormat(buf, &cookie);

	if (TJSString_FormatTJSFunction(buf, &cookie, in_function))
		TJSString_FormatChar(buf, &cookie, 0);

	l = TJSString_EndFormat(buf, &cookie);

	s = TJSString_Lock(buf);
	while(l > 0) {
		p = s;
		while(l > 0 && *s >= 0x20) {
			s++; l--;
		}
		if (s - p > 0) {
			SLIM_JS_DP(in_class, ("%.*s", s - p, p));
		}
		while(l > 0 && *s < 0x20) {
			s++; l--;
		}
	}
	TJSString_Unlock(buf);
	TJSString_Delete(buf);
}
#endif /* JS_CONFIG_CONSOLE */

enum {
	JS_PARSESCRIPTCONTEXT_STATE_LEX_PREPARE,
	JS_PARSESCRIPTCONTEXT_STATE_LEX_PROGRESS,
	JS_PARSESCRIPTCONTEXT_STATE_PARSE_PREPARE,
	JS_PARSESCRIPTCONTEXT_STATE_PARSE_PROGRESS,
	JS_PARSESCRIPTCONTEXT_STATE_CALL,
	JS_PARSESCRIPTCONTEXT_STATE_RETURN,
	JS_PARSESCRIPTCONTEXT_STATES
};

#define JS_PARSESCRIPTCONTEXT_FLAG_LEXARRAY	0x00000001
#define JS_PARSECRIPTCONTEXT_FLAG_PARSE	0x00000002

struct TJSParseScriptContext_ {
	slim_int fState;
	slim_int fContextFlag;
	TJSString fText;
	slim_int fLine;
	slim_int fCodeType;
	slim_int fFuncFlag;
	TJSFunction fFunction;
	TJSLex fLex;
	TJSLexArray fLexArray;
	slim_int fLexLen;
	TJSParse fJSParse;
	TJSParseState fParseState;
	TJSParseStack fStack;
};
typedef struct TJSParseScriptContext_ TJSParseScriptContext;

static slim_bool
TJSParseScriptContext_Initialize(TJSParseScriptContext *self, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag)
{
	TJSString text;

	slim_memset(self, 0, sizeof(TJSParseScriptContext));
	text = JSString_NewSS(in_s, in_len);
	if (!text)
		return slim_false;
	self->fState = JS_PARSESCRIPTCONTEXT_STATE_LEX_PREPARE;
	self->fContextFlag = SLIM_FLAG_NONE;
	self->fText = text;
	self->fLine = in_line;
	self->fCodeType = in_codetype;
	self->fFuncFlag = in_func_flag;
	return slim_true;
}

static void
TJSParseScriptContext_Finalize(TJSParseScriptContext *self)
{
	if (self->fContextFlag & JS_PARSECRIPTCONTEXT_FLAG_PARSE) {
		TJSParseStack_Finalize(&self->fStack);
		TJSParse_Finalize(&self->fJSParse, &self->fLexArray);
	}
	if (self->fContextFlag & JS_PARSESCRIPTCONTEXT_FLAG_LEXARRAY) {
		TJSLexArray_Finalize(&self->fLexArray);
	}
	if (self->fFunction) {
		TJSFunction_Delete(self->fFunction);
	}
	TJSString_Delete(self->fText);
}

static slim_int
TJSParseScriptContext_LexPrepare(TJSParseScriptContext *self, TJSThread in_thread)
{
	TJSClass *classe;
	TJSString text;
	slim_bool ok;
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	text = JSString_NewJS(self->fText);
	if (!text) {
		TJSThread_SetMemoryError(in_thread);
		return SLIM_E_NOMEM;
	}
#else
	text = slim_nil;
#endif
	classe = TJSThread_JSClass(in_thread);
	self->fFunction = JSFunction_New(&classe->fFunctionContainer, text, self->fCodeType, self->fFuncFlag);
	if (!self->fFunction) {
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
		TJSString_Delete(text);
#endif
		TJSThread_SetMemoryError(in_thread);
		return SLIM_E_NOMEM;
	}
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	TJSFunction_SetSourceOfflen(self->fFunction, 0, TJSString_Length(text));
#endif

	ok = TJSLex_Initialize(&self->fLex, &self->fLexArray, in_thread, self->fLine, TJSThread_CharSet(in_thread));
	
	if (!ok) {
		TJSFunction_Delete(self->fFunction);
		self->fFunction = slim_nil;
		return SLIM_E_GENERIC;
	}
	self->fContextFlag |= JS_PARSESCRIPTCONTEXT_FLAG_LEXARRAY;
	return SLIM_E_OK;
}

static slim_int
TJSParseScriptContext_LexProgress(TJSParseScriptContext *self)
{
	slim_int ret;
	slim_char *text_s;

	text_s = TJSString_Lock(self->fText);
	ret = TJSLex_Progress(&self->fLex, &self->fLexArray, text_s, TJSString_Length(self->fText), &self->fLexLen, slim_false);
	TJSString_Unlock(self->fText);

	return ret;
}

static slim_int
TJSParseScriptContext_ParsePrepare(TJSParseScriptContext *self, TJSThread in_thread)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thread);

	if (!TJSParse_Initialize(&self->fJSParse, self->fFunction, &self->fLexArray, classe))
		return SLIM_E_GENERIC;
	if (!TJSParse_StatementList_Prepare(&self->fJSParse, &self->fParseState, &self->fStack)) {
		TJSParse_Finalize(&self->fJSParse, &self->fLexArray);
		return SLIM_E_GENERIC;
	}
	self->fContextFlag |= JS_PARSECRIPTCONTEXT_FLAG_PARSE;
	return SLIM_E_OK;
}

static slim_int
TJSParseScriptContext_ParseProgress(TJSParseScriptContext *self, TJSThread in_thread)
{
	slim_int ret;
	
	ret = TJSParse_StatementList_Progress(&self->fJSParse, &self->fLexArray, &self->fParseState, &self->fStack, slim_false);
	if (ret == SLIM_E_WOULDBLOCK)
		return ret;

	TJSParseStack_Finalize(&self->fStack);
	TJSParse_Finalize(&self->fJSParse, &self->fLexArray);
	self->fContextFlag &= ~JS_PARSECRIPTCONTEXT_FLAG_PARSE;
	TJSFunction_Display(self->fClass, self->fFunction);
	TJSLexArray_Finalize(&self->fLexArray);
	self->fContextFlag &= ~JS_PARSESCRIPTCONTEXT_FLAG_LEXARRAY;
	if (ret != SLIM_E_OK) {
		TJSFunction_Delete(self->fFunction);
		self->fFunction = slim_nil;
		return ret;
	} else {
		return SLIM_E_OK;
	}
}

void
TJSThread_ParseScript(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg)
{
	slim_handle handle;
	TJSParseScriptContext *parse_context;
	slim_int err, limittime;
	TJSObject context_object, global_object, function_object;
	TJSClass *classe;
	slim_bool ok;

	classe = TJSThread_JSClass(in_thread);
	handle = (slim_handle)TJSThread_FrameUserData(in_thread, 0);
	SLIM_ASSERT(handle != slim_nil);

	limittime = TJSThread_ProgressLimitTime(in_thread);
	parse_context = slim_handle_lock(handle);
	do {
		switch (parse_context->fState) {
		case JS_PARSESCRIPTCONTEXT_STATE_LEX_PREPARE:
			err = TJSParseScriptContext_LexPrepare(parse_context, in_thread);
			if (err != SLIM_E_OK) {
				slim_handle_unlock(handle);
				return;
			}
			parse_context->fState = JS_PARSESCRIPTCONTEXT_STATE_LEX_PROGRESS;
			/* fall through */
		case JS_PARSESCRIPTCONTEXT_STATE_LEX_PROGRESS:
			err = TJSParseScriptContext_LexProgress(parse_context);
			if (err == SLIM_E_OK) {
				parse_context->fState = JS_PARSESCRIPTCONTEXT_STATE_PARSE_PREPARE;
			} else if (err == SLIM_E_NOMEM || err == SLIM_E_GENERIC) {
				slim_handle_unlock(handle);
				return;
			} else {
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
			}
			break;
		case JS_PARSESCRIPTCONTEXT_STATE_PARSE_PREPARE:
			err = TJSParseScriptContext_ParsePrepare(parse_context, in_thread);
			if (err != SLIM_E_OK) {
				slim_handle_unlock(handle);
				return;
			}
			parse_context->fState = JS_PARSESCRIPTCONTEXT_STATE_PARSE_PROGRESS;
			/* fall through */
		case JS_PARSESCRIPTCONTEXT_STATE_PARSE_PROGRESS:
			err = TJSParseScriptContext_ParseProgress(parse_context, in_thread);
			if (err == SLIM_E_OK) {
				parse_context->fState = JS_PARSESCRIPTCONTEXT_STATE_CALL;
			} else if (err == SLIM_E_NOMEM || err == SLIM_E_GENERIC) {
				slim_handle_unlock(handle);
				return;
			} else {
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK);
			}
			break;
		case JS_PARSESCRIPTCONTEXT_STATE_CALL:
			context_object = TJSThread_ContextObject(in_thread);
			function_object = JSFunctionObject_New(in_thread, context_object, JS_OBJ_GCLOCK, parse_context->fFunction, slim_nil);
			if (function_object == slim_nil) {
				TJSFunction_Delete(parse_context->fFunction);
				parse_context->fFunction = slim_nil;
				slim_handle_unlock(handle);
				return;
			}
			TJSFunction_SetGCFlag(parse_context->fFunction);
			TJSFunction_Delete(parse_context->fFunction);
			parse_context->fFunction = slim_nil;
			ok = TJSRegArray_SetLength(in_reg, 1);
			if (!ok) {
				TJSObject_GCUnlock(classe, function_object);
				slim_handle_unlock(handle);
				TJSThread_SetMemoryError(in_thread);
				return;
			}
			in_reg->fArgc = 0;
			in_reg->fRet = 0;
			in_reg->fRefSize = 1;
			/* Ignore the return value of This InvokeCall(). */
			TJSThread_EndVisitCode(in_thread);
			global_object = TJSContextObject_GlobalObject(classe, context_object);
			TJSFunctionObject_InvokeCall(in_thread, global_object, function_object, in_reg);
			TJSObject_GCUnlock(classe, function_object);
			TJSThread_BeginVisitCode(in_thread);
			parse_context->fState = JS_PARSESCRIPTCONTEXT_STATE_RETURN;
			slim_handle_unlock(handle);
			return;
		default:
			SLIM_ASSERT(slim_false);
			/* fall through */
		case JS_PARSESCRIPTCONTEXT_STATE_RETURN:
			slim_handle_unlock(handle);
			TJSThread_ReturnSetUndefined(in_thread);
			return;
		}
	} while ((slimGetTickCount() - limittime < 0) && !slimIsYielding());
	slim_handle_unlock(handle);
	TJSThread_WouldBlock(in_thread);
}

static void
TJSThread_NotifyDeleteParseScriptContext(TJSThread in_thread, slim_opaque *in_userdata)
{
	slim_handle handle = (slim_handle)in_userdata[0];
	TJSParseScriptContext *parse_context;

	parse_context = slim_handle_lock(handle);
	TJSParseScriptContext_Finalize(parse_context);
	slim_handle_unlock(handle);
	slim_handle_free(handle);
}

TJSThread
JSThread_NewAndStartProgressiveParse(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line,
	slim_int in_codetype, slim_int in_func_flag)
{
	TJSClass *classe;
	TJSThread self;
	TJSObject parse_script_object, context_object, thisobj;
	slim_bool ok;
	slim_handle handle;
	TJSParseScriptContext *parse_context;

	/* only global scope is supported */

	classe = TJSContext_JSClass(in_cnt);
	self = JSThread_New(in_cnt);
	if (!self)
		return slim_nil;
	context_object = TJSContext_ContextObject(in_cnt);
	parse_script_object = TJSContext_ParseScriptObject(in_cnt);
	if (parse_script_object == slim_nil) {
		parse_script_object = JSCCodeObject_New(self, context_object, JS_OBJ_PERMANENT, slim_nil, slim_nil, classe->fJSParseScript, slim_nil);
		if (!parse_script_object) {
			TJSThread_Delete(self);
			return slim_nil;
		}
		TJSContext_SetParseScriptObject(in_cnt, parse_script_object);
		TJSObject_GCUnlock(classe, parse_script_object);
	}
	ok = TJSThread_Begin(self);
	if (!ok) {
		TJSThread_Delete(self);
		return slim_nil;
	}
	thisobj = TJSContextObject_GlobalObject(classe, context_object);
	ok = TJSThread_InvokeCall(self, thisobj, parse_script_object);
	if (!ok) {
		TJSThread_Delete(self);
		return slim_nil;
	}
	/* alloc parse context */
/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	handle = slim_handle_alloc(sizeof(TJSParseScriptContext));
/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	if (!handle) {
		TJSThread_Delete(self);
		return slim_nil;
	}
	parse_context = slim_handle_lock(handle);
	ok = TJSParseScriptContext_Initialize(parse_context, in_s, in_len, in_line, in_codetype, in_func_flag);
	slim_handle_unlock(handle);
	if (!ok) {
		slim_handle_free(handle);
		TJSThread_Delete(self);
		return slim_nil;
	}
	TJSThread_SetFrameUserData(self, 0, (slim_opaque)handle);
	TJSThread_SetFrameUserDataDeleteProc(self, TJSThread_NotifyDeleteParseScriptContext);
	return self;
}
#endif /* end !SLIM_CONFIG_LOOM */
