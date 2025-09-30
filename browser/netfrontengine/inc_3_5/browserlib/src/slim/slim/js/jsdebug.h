/*
	jsdebug.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSDEBUG_H
#define SLIM_JSDEBUG_H

SLIM_BEGIN_C_LINKAGE

#define JSCONSOLE_DISPLAY_LEX	0x00000001
#define JSCONSOLE_DISPLAY_PARSESTACK	0x00000002
#define JSCONSOLE_DISPLAY_FUNCTION	0x00000004
#define JSCONSOLE_DISPLAY_PROGRESS	0x00000008

#ifdef JS_CONFIG_CONSOLE



#else /* JS_CONFIG_CONSOLE */

#define JSConsole_SetDisplayFlag(classe,b) ((void)0)
#define JSConsole_DisplayFlag(classe) (SLIM_FLAG_NONE)

#define TJSFunctionObject_Display(classe,func) ((void)0)
#define TJSRegArray_Display(classe,self) ((void)0)
#define TJSValue_Display(classe,self) ((void)0)

#endif /* JS_CONFIG_CONSOLE */

/* JSDebug */

#ifdef SLIM_CONFIG_JS_DEBUG
#define JSTHREAD_PUSH_USAGE(classe, usage) ((void)((classe)->fThreadUsage = (usage)))
#define JSTHREAD_POP_USAGE(classe) ((void)((classe)->fThreadUsage = slim_nil))
#else
#define JSTHREAD_PUSH_USAGE(classe, usage) ((void)0)
#define JSTHREAD_POP_USAGE(classe) ((void)0)
#define JSDebug_SetCallFuncName(self, id) ((void)0)
#define JSDebug_NotifyCall(self, iself) ((void)0)
#define JSDebug_NotifyReturn(self, iself, ctype, prop) ((void)0)
#define JSDebug_NotifyError(classe) ((void)0)
#define JSDebug_NotifyObject(classe, obj, mes) ((void)0)
#define JSDebug_ThreadDumpCurrentSource(self, iself) ((void)0)
#define JSDebug_ThreadDumpScope(self, iself) ((void)0)
#define JSDebug_ThreadNotifyObjectGet(self, obj, prop, value) ((void)0)
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
enum {
	SLIM_JSDEBUG_DUMP_CURRENT_SOURCE,
	SLIM_JSDEBUG_DUMP_SCOPE,
	SLIM_JSDEBUG_DUMP_ASSIGN,
	SLIM_JSDEBUG_NOTIFY_ASSIGN,
	SLIM_JSDEBUG_NOTIFY_BREAKPOINT,
	SLIM_JSDEBUG_NOTIFY_CALL,
	SLIM_JSDEBUG_NOTIFY_RETURN,
	SLIM_JSDEBUG_NOTIFY_OBJECT_GET,
	SLIM_JSDEBUG_NOTIFY_ERROR,
	SLIM_JSDEBUG_NOTIFY_EXECUTE,
	SLIM_JSDEBUGS
};

#define SLIM_JSDEBUG_FLAG_BREAKING 0x00000001
#define SLIM_JSDEBUG_FLAG_THROW 0x00000002

struct TJSDebugInfo_Base_ {
	slim_int fType;
	TJSClass *fClass;
};
typedef struct TJSDebugInfo_Base_ TJSDebugInfo_Base;

struct TJSDebugInfo_Source_ {
	slim_int fType;
	TJSClass *fClass;
	slim_char *fScriptSrc;
	slim_int fOff;
	slim_int fLen;
};
typedef struct TJSDebugInfo_Source_ TJSDebugInfo_Source;

struct TJSDebugInfo_Scope_ {
	slim_int fType;
	TJSClass *fClass;
	TJSThread fThread;
	iTJSThread *fiThread;
};
typedef struct TJSDebugInfo_Scope_ TJSDebugInfo_Scope;

struct TJSDebugInfo_Assign_ {
	slim_int fType;
	TJSClass *fClass;
	slim_int fDebugFlag;
	slim_int fBreakStackDepth;
	slim_int fCurrentStackDepth;
	slim_char *fUsage;
	TJSObject fObject;
	TFixedString fProp;
	TJSValue *fValue;
};
typedef struct TJSDebugInfo_Assign_ TJSDebugInfo_Assign;

struct TJSDebugInfo_BreakPoint_ {
	slim_int fType;
	TJSClass *fClass;
	slim_int fDebugFlag;
	slim_int fBreakStackDepth;
	slim_int fCurrentStackDepth;
	slim_char *fUsage;
};
typedef struct TJSDebugInfo_BreakPoint_ TJSDebugInfo_BreakPoint;

struct TJSDebugInfo_Call_ {
	slim_int fType;
	TJSClass *fClass;
	TFixedString fFuncName;
	slim_int fLine;
	slim_int fStackDepth;
	slim_int fBreakStackDepth;
	slim_char *fUsage;
	TJSFrame *fFrame;
	TJSFrame *fCalleeFrame;
};
typedef struct TJSDebugInfo_Call_ TJSDebugInfo_Call;

struct TJSDebugInfo_Return_ {
	slim_int fType;
	TJSClass *fClass;
	TFixedString fFuncName;
	slim_int fLine;
	slim_int fStackDepth;
	slim_char *fUsage;
	TJSValue *fValue;
};
typedef struct TJSDebugInfo_Return_ TJSDebugInfo_Return;

struct TJSDebugInfo_ObjectGet_ {
	slim_int fType;
	TJSClass *fClass;
	slim_char *fScriptSrc;	/* TJSDebugInfo_Source */
	slim_int fOff;
	slim_int fLen;
	TJSObject fObject;
	TFixedString fProp;
	TJSValue *fValue;
};
typedef struct TJSDebugInfo_ObjectGet_ TJSDebugInfo_ObjectGet;

/* error message */

enum {
	/* syntax error */
	SLIM_JSERRMES_SYNTAXERROR,
	SLIM_JSERRMES_BADSYMBOL,
	SLIM_JSERRMES_INVALIDASSIGN,
	SLIM_JSERRMES_BADCORRESPOND,
	SLIM_JSERRMES_NOEXPRESSION,
	SLIM_JSERRMES_INVALIDRETURN,
	SLIM_JSERRMES_DUPLICATELABEL,
	SLIM_JSERRMES_NOLABEL,
	/* type error */
	SLIM_JSERRMES_TYPEERROR,
	SLIM_JSERRMES_NOT_FUNCTION,
	SLIM_JSERRMES_NOT_CONSTRUCTOR,
	SLIM_JSERRMES_FAIL_TOOBJECT,
	SLIM_JSERRMES_NULL_ACCESS,
	SLIM_JSERRMES_IN_NOT_OBJECT,
	SLIM_JSERRMES_INSTANCEOF_NOT_FUNCTION,
	SLIM_JSERRMES_NOT_GENERIC_METHOD,
	/* RangeError */
	SLIM_JSERRMES_RANGEERROR,
	SLIM_JSERRMES_OVER_ARRAY_LENGTH,
	/* ReferenceError */
	SLIM_JSERRMES_REFERENCEERROR,
	SLIM_JSERRMES_VARIABLE_NOT_DEFINED,
	/* URIError */
	SLIM_JSERRMES_URIERROR,
	/* EvalError */
	SLIM_JSERRMES_EVALERROR,
	/* Error */
	SLIM_JSERRMES_ERROR,
	SLIM_JSERRMESS
};

struct TJSErrorMessage_Common_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_Common_ TJSErrorMessage_Common;

struct TJSErrorMessage_BadSymbol_ {
	slim_int fMessageType;
	slim_int fExpectedSymbol;
	TJSToken *fToken;
};
typedef struct TJSErrorMessage_BadSymbol_ TJSErrorMessage_BadSymbol;

struct TJSErrorMessage_InvalidAssign_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_InvalidAssign_ TJSErrorMessage_InvalidAssign;

struct TJSErrorMessage_BadCorrespond_ {
	slim_int fMessageType;
	slim_int fSymbol;
};
typedef struct TJSErrorMessage_BadCorrespond_ TJSErrorMessage_BadCorrespond;

struct TJSErrorMessage_NoExpression_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_NoExpression_ TJSErrorMessage_NoExpression;

struct TJSErrorMessage_InvalidReturn_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_InvalidReturn_ TJSErrorMessage_InvalidReturn;

struct TJSErrorMessage_DuplicateLabel_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_DuplicateLabel_ TJSErrorMessage_DuplicateLabel;

struct TJSErrorMessage_NoLabel_ {
	slim_int fMessageType;
	slim_int fSymbol;
	TFixedString fName;
};
typedef struct TJSErrorMessage_NoLabel_ TJSErrorMessage_NoLabel;

struct TJSErrorMessage_NotFunction_ {
	slim_int fMessageType;
	TFixedString fID;
	TJSValue *fValue;
};
typedef struct TJSErrorMessage_NotFunction_ TJSErrorMessage_NotFunction;

struct TJSErrorMessage_NotConstructor_ {
	slim_int fMessageType;
	TFixedString fID;
	TJSValue *fValue;
};
typedef struct TJSErrorMessage_NotConstructor_ TJSErrorMessage_NotConstructor;

struct TJSErrorMessage_FailToObject_ {
	slim_int fMessageType;
	TJSValue *fValue;
};
typedef struct TJSErrorMessage_FailToObject_ TJSErrorMessage_FailToObject;

struct TJSErrorMessage_NullAccess_ {
	slim_int fMessageType;
	TJSValue *fLeftValue;
	TJSValue *fRightValue;
};
typedef struct TJSErrorMessage_NullAccess_ TJSErrorMessage_NullAccess;

struct TJSErrorMessage_InNotObject_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_InNotObject_ TJSErrorMessage_InNotObject;

struct TJSErrorMessage_InstanceofNotFunction_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_InstanceofNotFunction_ TJSErrorMessage_InstanceofNotFunction;

struct TJSErrorMessage_NotGenericMethod_ {
	slim_int fMessageType;
	TJSObject fThis;
};
typedef struct TJSErrorMessage_NotGenericMethod_ TJSErrorMessage_NotGenericMethod;

struct TJSErrorMessage_OverArrayLength_ {
	slim_int fMessageType;
};
typedef struct TJSErrorMessage_OverArrayLength_ TJSErrorMessage_OverArrayLength;

struct TJSErrorMessage_VariableNotDefined_ {
	slim_int fMessageType;
	TFixedString fID;
};
typedef struct TJSErrorMessage_VariableNotDefined_ TJSErrorMessage_VariableNotDefined;

union TJSErrorMessage_ {
	TJSErrorMessage_Common Common;
	TJSErrorMessage_BadSymbol BadSymbol;
	TJSErrorMessage_InvalidAssign InvalidAssign;
	TJSErrorMessage_BadCorrespond BadCorrespond;
	TJSErrorMessage_NoExpression NoExpression;
	TJSErrorMessage_InvalidReturn InvalidReturn;
	TJSErrorMessage_DuplicateLabel DuplicateLabel;
	TJSErrorMessage_NoLabel NoLabel;
	TJSErrorMessage_NotFunction NotFunction;
	TJSErrorMessage_NotConstructor NotConstructor;
	TJSErrorMessage_FailToObject FailToObject;
	TJSErrorMessage_NullAccess NullAccess;
	TJSErrorMessage_InNotObject InNotObject;
	TJSErrorMessage_InstanceofNotFunction InstanceofNotFunction;
	TJSErrorMessage_NotGenericMethod NotGenericMethod;
	TJSErrorMessage_OverArrayLength OverArrayLength;
	TJSErrorMessage_VariableNotDefined VariableNotDefined;
};
typedef union TJSErrorMessage_ TJSErrorMessage;

struct TJSDebugInfo_NotifyError_ {
	slim_int fType;
	TJSClass *fClass;
	slim_int fLine;
	TJSErrorMessage u;
};
typedef struct TJSDebugInfo_NotifyError_ TJSDebugInfo_NotifyError;

struct TJSDebugInfo_NotifyExecute_ {
	slim_int fType;
	TJSClass *fClass;
	slim_int fLine;
	slim_int fCodeType;
	slim_int fCodeFlag;
	TJSValue *fValue;
	TJSObject fObject;
	TFixedString fID;
	slim_bool fBool;
	slim_int fStackDepth;
	slim_char *fUsage;
};
typedef struct TJSDebugInfo_NotifyExecute_ TJSDebugInfo_NotifyExecute;

union TJSDebugInfo_ {
	TJSDebugInfo_Base uBase;
	TJSDebugInfo_Source uSource;
	TJSDebugInfo_Assign uAssign;
	TJSDebugInfo_Scope uScope;
	TJSDebugInfo_BreakPoint uBreakPoint;
	TJSDebugInfo_Call uCall;
	TJSDebugInfo_Return uReturn;
	TJSDebugInfo_ObjectGet uObjectGet;
	TJSDebugInfo_NotifyError uNotifyError;
	TJSDebugInfo_NotifyExecute uNotifyExecute;
};
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
#else
#define JSDebug_NotifyErrorMessage_NotFunction(thread, id, value) ((void)0)
#define JSDebug_NotifyErrorMessage_NotConstructor(thread, id, value) ((void)0)
#define JSDebug_NotifyErrorMessage_FailToObject(thread, value) ((void)0)
#define JSDebug_NotifyErrorMessage_NullAccess(thread, left, right) ((void)0)
#define JSDebug_NotifyErrorMessage_InNotObject(thread) ((void)0)
#define JSDebug_NotifyErrorMessage_InstanceofNotFunction(thread) ((void)0)
#define JSDebug_NotifyErrorMessage_NotGenericMethod(thread, this_obj) ((void)0)
#define JSDebug_NotifyErrorMessage_OverArrayLength(thread) ((void)0)
#define JSDebug_NotifyErrorMessage_VariableNotDefined(thread, id) ((void)0)
#define JSDebug_NotifyErrorMessage_NoMessage(thread, type) ((void)0)
#define JSDebug_NotifyErrorMessage_InvalidAssign(classe, line) ((void)0)
#define JSDebug_NotifyExecute(self, iself, code) ((void)0)
#define JSDebug_NotifyAssign(self, iself, code, obj, id, value) ((void)0)
#endif


#ifdef SLIM_CONFIG_JS_DEBUG
#define SLIM_JS_D(tokens) tokens;
#define SLIM_JS_DP(classe, args) { \
	if ((classe)->fPrintfProc) { \
		(*(classe)->fPrintfProc) args ;\
		(*(classe)->fPrintfProc)("\r\n");\
}}
#define SLIM_JS_DPW(classe, args) { \
	if ((classe)->fPrintfProc) { \
		(*(classe)->fPrintfProc) args ;\
}}
#else
#define SLIM_JS_D(tokens)
#define SLIM_JS_DP(classe, args) ((void)0)
#define SLIM_JS_DPW(classe, args) ((void)0)
#endif

SLIM_END_C_LINKAGE

#endif /* SLIM_JSDEBUG_H */
