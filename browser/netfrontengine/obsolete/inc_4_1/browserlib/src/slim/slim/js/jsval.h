/*
	jsval.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSVAL_H
#define SLIM_JSVAL_H

SLIM_BEGIN_C_LINKAGE

/* JS primitive types, bytecode types, token types and etc.  */

#define JS_TYPE_NUMBER 0

/*
	see		cSlim_JSPRM_Spelling[]			in jslex.c
			cSlim_JSOPRTR_Precedence[][]	in jsparse.c
*/

	/* TJSValue.fType */
enum {
	JS_PRM_NAN = 0,
	JS_PRM_POSITIVEINFINITY = 1,	/* don't change */
	JS_PRM_NEGATIVEINFINITY = 2,	/* don't change */
	JS_PRM_DOUBLE,
	JS_PRM_INT,
	JS_PRM_MINUSZERO,
	JS_PRM_UNDEFINED,
	JS_PRM_NULL,
	JS_PRM_BOOL,
	JS_PRM_STRING,
	JS_PRM_GETTERSETTER,	/* for getter, setter. internal value type */
	JS_PRM_OBJECT,
	JS_PRM_DID,				/* An code type, IDentifier after '.' */
	JS_PRM_DELAYOBJECT,		/* An internal type */
	JS_PRM_CCODE,
	JS_PRM_FUNCTION,		/* An internal type */
	JS_PRM_ID,				/* A token type */
	JS_PRM_LID,				/* A token type, Left-Hand-Side Expression */
	JS_PRM_RESERVED,		/* obsolete */
	JS_PRM_AUTOSEMICOLON,	/* obsolete */
	JS_PRM_LINETERM,		/* A token type */
	JS_PRMS
};

/* reserved word's ID */
enum {
	JS_RSRV_BREAK = JS_PRMS,
	JS_RSRV_CASE,
	JS_RSRV_CATCH,
	JS_RSRV_CONTINUE,
	JS_RSRV_DEFAULT,
	JS_RSRV_DELETE,
	JS_RSRV_DO,
	JS_RSRV_ELSE,
	JS_RSRV_FALSE,
	JS_RSRV_FINALLY,
	JS_RSRV_FOR,
	JS_RSRV_FUNCTION,
	JS_RSRV_IF,
	JS_RSRV_IN,
	JS_RSRV_INSTANCEOF,
	JS_RSRV_NEW,
	JS_RSRV_NULL,
	JS_RSRV_RETURN,
	JS_RSRV_SWITCH,
	JS_RSRV_THIS,
	JS_RSRV_THROW,
	JS_RSRV_TRUE,
	JS_RSRV_TRY,
	JS_RSRV_TYPEOF,
	JS_RSRV_UNDEFINED,
	JS_RSRV_VAR,
	JS_RSRV_VOID,
	JS_RSRV_WHILE,
	JS_RSRV_WITH,
	JS_RSRVS
};

/* operator's ID */
enum {
	JS_OPRTR_LOGICALNOT	= JS_RSRVS,
	JS_OPRTR_INEQUAL,
	JS_OPRTR_STRICTINEQUAL,
	JS_OPRTR_REMAINDER,
	JS_OPRTR_REMAINDERASSIGN,
	JS_OPRTR_BITWISEAND,
	JS_OPRTR_LOGICALAND,
	JS_OPRTR_BITWISEANDASSIGN,
	JS_OPRTR_LEFTPARENTHESIS,
	JS_OPRTR_RIGHTPARENTHESIS,
	JS_OPRTR_MULTIPLICATION,
	JS_OPRTR_MULTIPLICATIONASSIGN,
	JS_OPRTR_UNARYPLUS,
	JS_OPRTR_PREINCREMENT,
	JS_OPRTR_ADDITIONASSIGN,
	JS_OPRTR_COMMA,
	JS_OPRTR_UNARYMINUS,
	JS_OPRTR_PREDECREMENT,
	JS_OPRTR_SUBTRACTIONASSIGN,
	JS_OPRTR_DOT,
	JS_OPRTR_DIVISION,
	JS_OPRTR_MULTICOMMENT,
	JS_OPRTR_SINGLECOMMENT,
	JS_OPRTR_DIVISIONASSIGN,
	JS_OPRTR_COLON,
	JS_OPRTR_SEMICOLON,
	JS_OPRTR_LESS,
	JS_OPRTR_HTMLCOMMENT,
	JS_OPRTR_LEFTSHIFT,
	JS_OPRTR_LEFTSHIFTASSIGN,
	JS_OPRTR_LESSEQUAL,
	JS_OPRTR_ASSIGN,
	JS_OPRTR_EQUAL,
	JS_OPRTR_STRICTEQUAL,
	JS_OPRTR_GREATER,
	JS_OPRTR_GREATEREQUAL,
	JS_OPRTR_RIGHTSHIFT,
	JS_OPRTR_RIGHTSHIFTASSIGN,
	JS_OPRTR_UNSIGNEDRIGHTSHIFT,
	JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN,
	JS_OPRTR_CONDITIONAL,
	JS_OPRTR_LEFTARRAYPARE,
	JS_OPRTR_RIGHTSUBSCRIPT,
	JS_OPRTR_BITWISEXOR,
	JS_OPRTR_BITWISEXORASSIGN,
	JS_OPRTR_LEFTOBJECTPARE,
	JS_OPRTR_BITWISEOR,
	JS_OPRTR_BITWISEORASSIGN,
	JS_OPRTR_LOGICALOR,
	JS_OPRTR_RIGHTBRACE,
	JS_OPRTR_BITWISENOT,
	JS_OPRTRS
};

enum {
	JS_OPRTR_ADDITION = JS_OPRTRS,
	JS_OPRTR_POSTINCREMENT,
	JS_OPRTR_SUBTRACTION,
	JS_OPRTR_POSTDECREMENT,
	JS_OPRTR_DOTREF,
	JS_OPRTR_LEFTFUNCCALL, /* f( */
	JS_OPRTR_LEFTFUNCCALL2, /* f( */
	JS_INST_CALL, /* call */
	JS_OPRTR_LEFTSUBSCRIPT, /* obj[ */
	JS_OPRTR_LEFTSUBSCRIPT2, /* obj[ */
	JS_OPRTR_LEFTSUBSCRIPT3, /* obj[ */
	JS_OPRTR_LEFTBRACE,
	JS_NONTERM_EXPRESSION,
	JS_INST_DOTASSIGN2,
	JS_OPRTRSS
};

/* parsing ID */
enum {
	JS_SYM_STATEMENT = JS_OPRTRSS,
	JS_SYM_STATEMENTLIST,
	JS_SYM_EXPRESSION,
	JS_SYM_VDL,
	JS_SYM_VD,
	JS_SYM_LABEL,
	JS_SYM_CC,
	JS_SYM_DEFAULT,
	JS_INST_J,
	JS_INST_JT,
	JS_INST_JF,
	JS_INST_POPWITH,
	JS_INST_POPFINALLY,
	JS_INST_FORIN,
	JS_INST_GETPROP,
	JS_INST_END,
	JS_INSTS
};

/* for host object, etc.  */
#define JS_PRM_COREDATA (1022)
enum {
	JS_PRM_REGEXP = JS_PRM_COREDATA,
	JS_PRM_TIME,
	JS_PRM_USERDATA
};

/* TJSValue structure */

struct TJSValue_Base_ {
	slim_int fType;
};
typedef struct TJSValue_Base_ TJSValue_Base;

struct TJSValue_String_ {
	slim_int fType;
	TJSString fString;
};
typedef struct TJSValue_String_ TJSValue_String;

struct TJSValue_Int_ {
	slim_int fType;
	slim_int fInt;
};
typedef struct TJSValue_Int_ TJSValue_Int;

struct TJSValue_Bool_ {
	slim_int fType;
	slim_bool fBool;
};
typedef struct TJSValue_Bool_ TJSValue_Bool;

struct TJSValue_Double_ {
	slim_int fType;
	slim_double fDouble;
};
typedef struct TJSValue_Double_ TJSValue_Double;

struct TJSValue_Object_ {
	slim_int fType;
	TJSClass *fClass;
	TJSObject fObject;
};
typedef struct TJSValue_Object_ TJSValue_Object;

struct TJSValue_GetterSetter_ {
	slim_int fType;
	TJSClass *fClass;
	TJSObject fGetter;
	TJSObject fSetter;
};
typedef struct TJSValue_GetterSetter_ TJSValue_GetterSetter;

struct TJSValue_Function_ {
	slim_int fType;
	TJSFunction fFunction;
	TJSObject fContextObject;
};
typedef struct TJSValue_Function_ TJSValue_Function;

struct TJSValue_CCode_ {
	TJSCCodeInfo *fCCodeInfo;
	slim_opaque fPreCheckData;
	TJSObject fContextObject;
};
typedef struct TJSValue_CCode_ TJSValue_CCode;

struct TJSValue_ID_ {
	slim_int fType;
	slim_int fIDFlag;
	TFixedString fID;
	slim_int fLocalIndex;
};
typedef struct TJSValue_ID_ TJSValue_ID;

struct TJSValue_Intpair_ {
	slim_int fType;
	slim_int fInt1;
	slim_int fInt2;
	slim_int fInt3;
};
typedef struct TJSValue_Intpair_ TJSValue_Intpair;

struct TJSValue_UserData_ {
	slim_int fType;
	slim_opaque fUserData;
	slim_opaque fUserData2;
};
typedef struct TJSValue_UserData_ TJSValue_UserData;

struct TJSValue_Addr_ {
	slim_int fType;
	TJSAddr fAddr;
	slim_int fDepth;
};
typedef struct TJSValue_Addr_ TJSValue_Addr;

struct TJSValue_Addrpair_ {
	slim_int fType;
	TJSAddr fAddr1;
	TJSAddr fAddr2;
};
typedef struct TJSValue_Addrpair_ TJSValue_Addrpair;

struct TJSValue_DelayObject_ {
	slim_int fType;
	TJSClass *fClass;
	TJSObject fContextObject;
	TJSDelayObjectBase *fDelayObjectBase;
};
typedef struct TJSValue_DelayObject_ TJSValue_DelayObject;

union TJSValue_ {
	TJSValue_Base uBase;
	TJSValue_String uString;
	TJSValue_Int uInt;
	TJSValue_Bool uBool;
	TJSValue_Double uDouble;
	TJSValue_Object uObject;
	TJSValue_GetterSetter uGetterSetter;
	TJSValue_Function uFunction;
	TJSValue_CCode uCCode;
	TJSValue_ID uID;
	TJSValue_Intpair uIntpair;
	TJSValue_UserData uUserData;
	TJSValue_Addr uAddr;
	TJSValue_Addrpair uAddrpair;
	TJSValue_DelayObject uDelayObject;
};
typedef union TJSValue_ TJSValue;

/* type */
#define TJSValue_Type(vp) ((vp)->uBase.fType)

/* TJSDelayObject */

#define TJSValue_SetDelayObj(vp, classe, context_object, delay_object) \
		{(vp)->uDelayObject.fType = JS_PRM_DELAYOBJECT; \
		 (vp)->uDelayObject.fClass = (classe); \
		 (vp)->uDelayObject.fContextObject = (context_object); \
		 (vp)->uDelayObject.fDelayObjectBase = (delay_object);}
#define TJSValue_IsDelayObj(vp) ((vp)->uBase.fType == JS_PRM_DELAYOBJECT)
#define TJSValue_DelayObj(vp) ((vp)->uDelayObject.fDelayObjectBase)

/* Ugh!: Some macros are unsafe macros. */

#define TJSValue_SetNaN(vp) {(vp)->uBase.fType = JS_PRM_NAN;}
#define TJSValue_IsNaN(vp) ((vp)->uBase.fType == JS_PRM_NAN)
#define TJSValue_SetNegativeInfinity(vp) ((vp)->uBase.fType = JS_PRM_NEGATIVEINFINITY)
#define TJSValue_IsNegativeInfinity(vp) ((vp)->uBase.fType == JS_PRM_NEGATIVEINFINITY)
#define TJSValue_SetPositiveInfinity(vp) ((vp)->uBase.fType = JS_PRM_POSITIVEINFINITY)
#define TJSValue_IsPositiveInfinity(vp) ((vp)->uBase.fType == JS_PRM_POSITIVEINFINITY)

/* double */
#define TJSValue_SetDouble(vp, dbl) {(vp)->uDouble.fType = JS_PRM_DOUBLE; (vp)->uDouble.fDouble = dbl;}
#define TJSValue_Double(vp) ((vp)->uDouble.fDouble)
#define TJSValue_IsDouble(vp) ((vp)->uBase.fType == JS_PRM_DOUBLE)


/* int */
#define TJSValue_SetInt(vp, i) {(vp)->uInt.fType = JS_PRM_INT; (vp)->uInt.fInt = i;}
#define TJSValue_Int(vp) ((vp)->uInt.fInt)
#define TJSValue_IsInt(vp) ((vp)->uBase.fType == JS_PRM_INT)

/* -0 */
#define TJSValue_SetMinusZero(vp) {(vp)->uInt.fType = JS_PRM_MINUSZERO; (vp)->uInt.fInt = 0;}
#define TJSValue_IsMinusZero(vp) ((vp)->uBase.fType == JS_PRM_MINUSZERO)

/* iszero, sign check */
#define TJSValue_IsPlusZero(vp) (TJSValue_IsInt(vp) && (vp)->uInt.fInt == 0)
#define TJSValue_SetPMZero(vp, b) {(vp)->uBase.fType = (b) ? JS_PRM_INT : JS_PRM_MINUSZERO; \
	(vp)->uInt.fInt = 0;}
	/*	vp must be JS_PRM_INT or JS_PRM_MINUSZERO. */
#define TJSValue_IsZeroInt(vp) ((vp)->uInt.fInt == 0)

/* Ugh!: How to check double is 0 ? */
	/*#define js_double_iszero(dbl) ((dbl) == 0.0)*/
#define js_double_iszero(dbl) (js_fabs(dbl) < JS_DBL_MIN_VALUE)
#define TJSValue_IsZero(vp) ((TJSValue_IsInt(vp) && (vp)->uInt.fInt == 0) || \
	TJSValue_IsMinusZero(vp) || \
	((vp)->uBase.fType == JS_PRM_DOUBLE && js_double_iszero((vp)->uDouble.fDouble)))

#define TJSValue_IsPositiveInt(vp) ((vp)->uInt.fInt >= 0 && TJSValue_IsInt(vp))
#define TJSValue_EqualSignInt(vp0, vp1) (TJSValue_IsPositiveInt(vp0) == TJSValue_IsPositiveInt(vp1))

#define TJSValue_EqualSign(vp0, vp1) (TJSValue_IsPositive(vp0) == TJSValue_IsPositive(vp1))

/* number type */
#define TJSValue_IsFinite(vp) ((vp)->uBase.fType > JS_PRM_NEGATIVEINFINITY)

#define TJSValue_IsNumber(vp) ((vp)->uBase.fType >= JS_PRM_NAN && (vp)->uBase.fType <= JS_PRM_MINUSZERO)


	/* for array.length and array[index] */

/* undefined */
#define TJSValue_SetUndefined(vp) {(vp)->uBase.fType = JS_PRM_UNDEFINED;}
#define TJSValue_IsUndefined(vp) ((vp)->uBase.fType == JS_PRM_UNDEFINED)

/* null */
#define TJSValue_SetNull(vp) {(vp)->uBase.fType = JS_PRM_NULL;}
#define TJSValue_IsNull(vp) ((vp)->uBase.fType == JS_PRM_NULL)

/* boolean */
#define TJSValue_SetBool(vp, b) {(vp)->uBool.fBool = b; (vp)->uBool.fType = JS_PRM_BOOL;}
#define TJSValue_Bool(vp) ((vp)->uBool.fBool)
#define TJSValue_IsBool(vp) ((vp)->uBase.fType == JS_PRM_BOOL)
#define TJSValue_SetTrue(vp) TJSValue_SetBool(vp, slim_true)
#define TJSValue_IsTrue(vp) ((vp)->uBool.fBool)
#define TJSValue_SetFalse(vp) TJSValue_SetBool(vp, slim_false)
#define TJSValue_IsFalse(vp) (!(vp)->uBool.fBool)
#define TJSValue_NegBool(vp) ((vp)->uBool.fBool = !(vp)->uBool.fBool)


/* string */
#define TJSValue_SetJS(vp, ts) {(vp)->uString.fType = JS_PRM_STRING; \
			(vp)->uString.fString = ts;}

#define TJSValue_JS(vp) ((vp)->uString.fString)

#define TJSValue_IsString(vp) ((vp)->uBase.fType == JS_PRM_STRING)

/* object */
#define TJSValue_SetObj(vp,classe,obj) {(vp)->uObject.fType = JS_PRM_OBJECT; (vp)->uObject.fClass = (classe); (vp)->uObject.fObject = (obj);}
#define TJSValue_ObjClass(vp) ((vp)->uObject.fClass)
#define TJSValue_Obj(vp) ((vp)->uObject.fObject)
#define TJSValue_IsObj(vp) ((vp)->uBase.fType == JS_PRM_OBJECT)

/* getter, setter */
#define TJSValue_IsGetterSetter(vp) ((vp)->uBase.fType == JS_PRM_GETTERSETTER)
#define TJSValue_SetGetterSetter(vp, get, set) {(vp)->uBase.fType = JS_PRM_GETTERSETTER; (vp)->uGetterSetter.fGetter = (get); (vp)->uGetterSetter.fSetter = (set);}
#define TJSValue_GetterObject(vp) ((vp)->uGetterSetter.fGetter)
#define TJSValue_SetterObject(vp) ((vp)->uGetterSetter.fSetter)

/* c function */
#define TJSValue_CCodeInfo(vp) ((vp)->uCCode.fCCodeInfo)

/* js function */
#define TJSValue_SetFunction(vp, f, c) {(vp)->uFunction.fType = JS_PRM_FUNCTION; (vp)->uFunction.fFunction = f; (vp)->uFunction.fContextObject = (c);}
#define TJSValue_Function(vp) ((vp)->uFunction.fFunction)
#define TJSValue_IsFunction(vp) ((vp)->uBase.fType == JS_PRM_FUNCTION)

/* ID */
#define TJSValue_IsID(vp) ((vp)->uBase.fType == JS_PRM_ID)

#define TJSValue_MakeFixedString(vp) (FixedString_NewTJSValue(vp))

/* LID, Left-Hand-Side Expression */
#define TJSValue_SetLID(vp, id) {(vp)->uID.fType = JS_PRM_LID; (vp)->uID.fIDFlag = SLIM_FLAG_NONE; (vp)->uID.fID = id;}
#define TJSValue_LID(vp) ((vp)->uID.fID)
#define TJSValue_IsLID(vp) ((vp)->uBase.fType == JS_PRM_LID)

/* reserved and operand for lex, parse and etc. */
#define TJSValue_IsDefault(vp) ((vp)->uBase.fType == JS_RSRV_DEFAULT)
#define TJSValue_IsBreak(vp) ((vp)->uBase.fType == JS_RSRV_BREAK)
#define TJSValue_IsOperand(vp) (cSlim_JSOPRTR_Precedence[(vp)->uBase.fType][2] & (JS_RTYPE_CONSTANT | JS_RTYPE_OPERAND))

/* user data for host object */
#define TJSValue_SetUserData(vp, o) {(vp)->uUserData.fUserData = (o);}
#define TJSValue_UserData(vp) ((vp)->uUserData.fUserData)
#define TJSValue_UserData2(vp) ((vp)->uUserData.fUserData2)
#define TJSValue_IsUserData(vp) ((vp)->uBase.fType >= JS_PRM_USERDATA)

/* copy and delete */

#define TJSValue_ShallowCopy(dst, src) (*((TJSValue*)(dst)) = *((TJSValue*)(src)))
#define TJSValue_Move(dst, src) (*((TJSValue*)(dst)) = *((TJSValue*)(src)))

/* operator */



/* token, code */

#define SLIM_JSCODE_DEBUG_FLAG_EXPR			0x00000001
#define SLIM_JSCODE_DEBUG_FLAG_STAT			0x00000002
#define SLIM_JSCODE_DEBUG_FLAG_BREAKPOINT	0x00000004
#define SLIM_JSCODE_DEBUG_FLAG_IF			0x00000008
#define SLIM_JSCODE_DEBUG_FLAG_WHILE		0x00000010
#define SLIM_JSCODE_DEBUG_FLAG_CONTINUE		0x00000020
#define SLIM_JSCODE_DEBUG_FLAG_BREAK		0x00000040
#define SLIM_JSCODE_DEBUG_FLAG_DO			0x00000080
#define SLIM_JSCODE_DEBUG_FLAG_DEFAULT		0x00000100

struct TJSToken_DebugInfo_ {
	TJSValue fValue;	/* for padding */
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_offlen fOfflen;
	slim_int fFlag;
	slim_int fLine;
#endif
};
typedef struct TJSToken_DebugInfo_ TJSToken_DebugInfo;

#define SLIM_JSCODE_FLAG_NONE		0x00000000
#define SLIM_JSCODE_FLAG_REFERENCE	0x00000001
#define SLIM_JSCODE_FLAG_RVALUE		0x00000002 /* JS_OPRTR_DOT JS_OPRTR_DOTREF JS_PRM_ID */
#define SLIM_JSCODE_FLAG_LOCALVAR	0x00000004
#define SLIM_JSCODE_FLAG_BO_2		0x00000008	/* the second operand for binary operator */
#define SLIM_JSCODE_FLAG_BO_1		0x00000010	/* the first operand for binary operator */
#define SLIM_JSCODE_FLAG_UO			0x00000020	/* the operand for unary operator */
#define SLIM_JSCODE_FLAG_JTJF		0x00000040	/* conditional jmp */
#define SLIM_JSCODE_FLAG_J			0x00000080	/* jmp */
#define SLIM_JSCODE_FLAG_GETTER		0x00000100	/* TJSCode -> JS_PRM_DID, TJSValue -> JS_PRM_LID */
#define SLIM_JSCODE_FLAG_SETTER		0x00000200	/* TJSCode -> JS_PRM_DID, TJSValue -> JS_PRM_LID */

struct TJSCode_Flag_ {
	slim_int fType;	/* JS_RSRV_DELETE or JS_RSRV_TYPEOF */
	slim_int fFlag;
};
typedef struct TJSCode_Flag_ TJSCode_Flag;

union TJSToken_ {
	TJSValue_Base uBase;
	TJSValue_String uString;
	TJSValue_Int uInt;
	TJSValue_Bool uBool;
	TJSValue_Double uDouble;
	TJSValue_Object uObject;
	TJSValue_Function uFunction;
	TJSValue_CCode uCCode;
	TJSValue_ID uID;
	TJSValue_Intpair uIntpair;
	TJSValue_UserData uUserData;
	TJSValue_Addr uAddr;
	TJSValue_Addrpair uAddrpair;
	TJSToken_DebugInfo uDebugInfo;
	TJSCode_Flag uFlag;
};
typedef union TJSToken_ TJSToken;

#define TJSToken_Value(tkn) (&(tkn)->uDebugInfo.fValue)
#ifdef SLIM_CONFIG_JS_DEBUG
#define TJSToken_SetDebugOfflen(tkn, o, l, ln) {(tkn)->uDebugInfo.fOfflen.off = (o); \
	(tkn)->uDebugInfo.fOfflen.len = (l); (tkn)->uDebugInfo.fFlag = 0; (tkn)->uDebugInfo.fLine = (ln);}
#else
#define TJSToken_SetDebugOfflen(tkn, o, l, ln) {}
#endif

#if 1
#define TJSCode TJSToken
#else
union TJSCode_ {
	TJSValue_Base uBase;
	TJSValue_String uString;
	TJSValue_Int uInt;
	TJSValue_Bool uBool;
	TJSValue_Double uDouble;
	TJSValue_Object uObject;
	TJSValue_Function uFunction;
	TJSValue_CCode uCCode;
	TJSValue_ID uID;
	TJSValue_Intpair uIntpair;
	TJSValue_UserData uUserData;
	TJSValue_Addr uAddr;
	TJSValue_Addrpair uAddrpair;
	TJSToken_DebugInfo uDebugInfo;
};
typedef union TJSCode_ TJSCode;
#endif

#define TJSCode_Value(code) (&(code)->uDebugInfo.fValue)
#define TJSCode_SetValue(code, v) ((code)->uDebugInfo.fValue = *(v))
#ifdef SLIM_CONFIG_JS_DEBUG
#define TJSCode_SetDebugInfo(code, o, l, f, ln) {(code)->uDebugInfo.fOfflen.off = (o); \
	(code)->uDebugInfo.fOfflen.len = (l); (code)->uDebugInfo.fFlag = (f); (code)->uDebugInfo.fLine = (ln);}
#define TJSCode_DebugOfflen(code, o, l) {*(o) = (code)->uDebugInfo.fOfflen.off; *(l) = (code)->uDebugInfo.fOfflen.len;}
#define TJSCode_SetTokenOfflen(code, tkn, f, ln) {(code)->uDebugInfo.fOfflen = (tkn)->uDebugInfo.fOfflen; \
	(code)->uDebugInfo.fFlag = (f); (code)->uDebugInfo.fLine = (ln);}
#else
#define TJSCode_SetDebugInfo(code, o, l, f, ln) {}
#define TJSCode_DebugOfflen(code, o, l) {*(o) = 0; *(l) = 0;}
#define TJSCode_SetTokenOfflen(code, tkn, f, ln) {}
#endif

/* format */

#define TJSValue_Format(self, out_s) js_format_jsvalue(out_s, self)

SLIM_END_C_LINKAGE

#endif
