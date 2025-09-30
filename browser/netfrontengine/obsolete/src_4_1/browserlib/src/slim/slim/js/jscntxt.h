/*
	jscntxt.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSCONTEXT_H
#define SLIM_JSCONTEXT_H

SLIM_BEGIN_C_LINKAGE

/* Types of prototype objects. */

enum {
	JS_CONTEXT_NOSTORE = -1, 
	JS_CONTEXT_OBJECT_PROTOTYPE = 0,
	JS_CONTEXT_FUNCTION_PROTOTYPE,
	JS_CONTEXT_ARRAY_PROTOTYPE,
	JS_CONTEXT_STRING_PROTOTYPE,
	JS_CONTEXT_BOOLEAN_PROTOTYPE,
	JS_CONTEXT_NUMBER_PROTOTYPE,
	JS_CONTEXT_DATE_PROTOTYPE,
	JS_CONTEXT_REGEXP_PROTOTYPE,
	JS_CONTEXT_PROTOTYPES
};

#define JS_FLAG_NO_DOUBLE 0x00000001
#define JS_FLAG_NOSUPPORT_DATE_ANNEX 0x00000002
#define JS_FLAG_SUPPORT_ESMP	0x00000004
#define JS_FLAG_DISABLE_AUTO_SEMICOLON	0x00000008
#define JS_FLAG_ESMP_STRICT_READONLY	0x00000010
#define JS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL	0x00000020

/* iTJSContext */

struct iTJSContext_ {
	TJSObject fContextObject;
	TJSObject	fPrototype[JS_CONTEXT_PROTOTYPES];	/* Object.prototype, etc. (pseudo) weak reference  */
	TJSObject	fGlobal;
	TJSObject fParseScriptObject;
	TJSClass *fClass;
	slim_int fCharSet;
	slim_opaque fUserData;
	slim_int fBehaviorFlag;
	jsdate_make_date_string_proc fMakeDateStringProc;
	slim_int fRegexpVariableNum;
	TJSContext fNext;
};
typedef struct iTJSContext_ iTJSContext;


/* context API */


#define TJSContext_First(classe) ((classe)->fContextFirst)
#define TJSContext_Next(classe, self) ((TJSContext)slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fNext)))
#define TJSContext_GObj(self) ((TJSObject)slim_handle_peek_pix((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fGlobal)))

#define TJSContext_JSClass(self) ((TJSClass*)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fClass)))
#define TJSContext_CharSet(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fCharSet)))
#define TJSContext_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fUserData)))
#define TJSContext_BehaviorFlag(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSContext, fBehaviorFlag)))
#define TJSContext_CheckUseDouble(self) (!(TJSContext_BehaviorFlag(self) & JS_FLAG_NO_DOUBLE))
#define TJSContext_CheckSupportDateAnnex(self) (!(TJSContext_BehaviorFlag(self) & JS_FLAG_NOSUPPORT_DATE_ANNEX))
#define TJSContext_CheckSupportESMP(self) (TJSContext_BehaviorFlag(self) & JS_FLAG_SUPPORT_ESMP)
#define TJSContext_CheckEnableAutoSemicolon(self) (!(TJSContext_BehaviorFlag(self) & JS_FLAG_DISABLE_AUTO_SEMICOLON))
#define TJSContext_CheckESMPStrictReadOnly(self) (TJSContext_BehaviorFlag(self) & JS_FLAG_ESMP_STRICT_READONLY)
#define TJSContext_CheckESMPIgnoreAssignNegVal(self) (TJSContext_BehaviorFlag(self) & JS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL)

SLIM_END_C_LINKAGE

#endif
