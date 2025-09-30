/*
	jsclass.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSCLASS_H
#define SLIM_JSCLASS_H

SLIM_BEGIN_C_LINKAGE

/* js class */

#define JSCLASS_FLAG_SUPPORT_ESMP 0x00000001
#define JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON	0x00000002
#define JSCLASS_FLAG_REQUEST_GC 0x00000004
#define JSCLASS_FLAG_ESMP_STRICT_READONLY	0x00000008
#define JSCLASS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL	0x00000010
#define JSCLASS_FLAG_JSSTRING_DIRTY_DEFAULTVALUE	0x00000020
#define JSCLASS_FLAG_CONTEXT_DELETED	0x00000040
#define JSCLASS_FLAG_GC_ON_DOC_PROG 0x00000080

#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
#define JSCLASS_FLAG_GC_RECOVER_MEMORY_CRISIS 0x00001000
#endif
#ifdef SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC
#define JSCLASS_FLAG_REQUEST_COLLECT_ALL_GC 0x00002000
#endif

#define JS_SetStandardMode(classe) ((classe)->fFlag &= ~(JSCLASS_FLAG_SUPPORT_ESMP|JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON))
#define JS_SetESMPMode(classe) ((classe)->fFlag |= (JSCLASS_FLAG_SUPPORT_ESMP|JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON))
#define JS_SetLooseESMPMode(classe) ((classe)->fFlag = (((classe)->fFlag | JSCLASS_FLAG_SUPPORT_ESMP) & ~(JSCLASS_FLAG_DISABLE_AUTO_SEMICOLON)))
#define JS_SetESMPStrictReadOnlyMode(classe) ((classe)->fFlag |= JSCLASS_FLAG_ESMP_STRICT_READONLY)
#define JS_SetESMPIgnoreAssignNegValMode(classe) ((classe)->fFlag |= JSCLASS_FLAG_ESMP_IGNORE_ASSIGN_NEGVAL)

/* Related to JSGC for Performance */
#define JS_SetGCDelayPeriodOnProg(classe, GCDelayPeriodOnProg) \
{ \
	(classe)->fGCDelayPeriod = GCDelayPeriodOnProg; \
	(classe)->fFlag |= JSCLASS_FLAG_GC_ON_DOC_PROG; \
}
#ifdef SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC
#define JS_SetGCDelayPeriodByDefault(classe) \
{ \
	(classe)->fGCDelayPeriod = JS_DEFAULT_GC_DELAY_PERIOD;\
	(classe)->fFlag &= ~JSCLASS_FLAG_GC_ON_DOC_PROG; \
	(classe)->fFlag |= JSCLASS_FLAG_REQUEST_COLLECT_ALL_GC; \
}
#else
#define JS_SetGCDelayPeriodByDefault(classe) \
{ \
	(classe)->fGCDelayPeriod = JS_DEFAULT_GC_DELAY_PERIOD;\
	(classe)->fFlag &= ~JSCLASS_FLAG_GC_ON_DOC_PROG; \
	(classe)->fFlag |= JSCLASS_FLAG_REQUEST_GC; \
}
#endif

#ifdef SLIM_CONFIG_USE_HOOK_FOR_JSGC
typedef slim_bool (*js_notify_before_alloc_object_proc)(TJSClass *in_class, TJSContext in_context);
#endif
typedef slim_bool (*js_post_timeout_dialog_proc)(slim_opaque in_thread);
typedef void (*js_zap_timeout_related_commands_proc)(slim_opaque in_thread);

#define JS_SetUserData(classe, userdata) ((classe)->fUserData = (userdata))
#define JS_UserData(classe) ((classe)->fUserData)

struct TJSClass_ {
	slim_int fFlag;
	TJSObjectList	fObjList;
	TJSMarkStack	fMark;
	TJSListVisitN	fObjVisit;
	slim_int		fItems;
	slim_int		fRemain;
	/* bind */
	TJSBindListContainer fBindContainer;
	TMultiTableHash fHash;
	THashTableNode fTableNode[JS_HASH_TABLE_MAX_LEVEL];
	js_ibind_find_proc fBindFindProc;
	slim_opaque fBindFindArg;
	/* cache */
	TJSBindHit fBindHitTable[JS_BIND_HIT_TABLE_SIZE];
	TJSBindMiss fBindMissTable[JS_BIND_MISS_TABLE_SIZE];
	/* first item of list */
	TJSContext fContextFirst;
	slim_int fUsedContext;
	TJSThread fThreadFirst;
	TJSThread fProgressThread;
	/* function container */
	TJSOpaqueContainerList fFunctionContainer;
	/* string */
	TFixedString fFS_arguments;
	TFixedString fFS_toString;
	TFixedString fFS_valueOf;
	TFixedString fFS_length;
	TFixedString fFS_callee;
	TFixedString fFS_constructor;
	TFixedString fFS_prototype;
#ifdef SLIM_CONFIG_REUSE_EMPTYSTRING
	TJSString fEmptyJSString;
#endif

	/* class table */
	TJSObjectClass *fJSContextObjectClass;

	TJSObjectClass *fJSArrayObjectClass;
	TJSDelayCCodeObject *fJSArrayPrototype_BindDelayCCodeObj;
	slim_int fJSArrayPrototype_Size_BindDelayCCodeObj;
	TJSDelayCConsObject *fJSDelayCConsObject_Array;

	TJSObjectClass *fJSBooleanObjectClass;
	TJSDelayCCodeObject *fJSBooleanPrototype_MethodTable;
	slim_int fJSBooleanPrototype_Size_MethodTable;
	TJSDelayCConsObject *fJSDelayCConsObject_Boolean;
	
	TJSObjectClass *fJSDateObjectClass;
	TJSDelayCCodeObject *fJSDate_BindDelayCCodeObj;
	slim_int fJSDate_Size_BindDelayCCodeObj;
	TJSDelayCCodeObject *fJSDatePrototype_BindDelayCCodeObj;
	slim_int fJSDatePrototype_Size_BindDelayCCodeObj;
	TJSDelayCConsObject *fJSDelayCConsObject_Date;

	TJSObjectClass *fJSErrorObjectClass;
	TJSDelayCCodeObject *fJSErrorPrototype_BindDelayCCodeObj;
	slim_int fJSErrorPrototype_Size_BindDelayCCodeObj;
	TJSDelayCConsObject *fJSDelayCConsObject_Error;
	TJSDelayCConsObject *fJSDelayCConsObject_EvalError;
	TJSDelayCConsObject *fJSDelayCConsObject_RangeError;
	TJSDelayCConsObject *fJSDelayCConsObject_ReferenceError;
	TJSDelayCConsObject *fJSDelayCConsObject_SyntaxError;
	TJSDelayCConsObject *fJSDelayCConsObject_TypeError;
	TJSDelayCConsObject *fJSDelayCConsObject_URIError;

	TJSObjectClass *fJSArgumentsObjectClass;
	TJSDelayObject *fJSDelayObject_Arguments;
	TJSObjectClass *fJSLocalObjectClass;
	TJSObjectClass *fJSLocalHashObjectClass;
	TJSObjectClass *fJSFunctionObjectClass;
	TJSObjectClass *fJSCCodeObjectClass;
	TJSCCodeTable *fJSFunctionClass_InitializeTable;
	TJSDelayCCodeObject *fJSFunctionPrototype_DelayCCodeObjTable;
	slim_int fJSFunctionPrototype_Size_DelayCCodeObjTable;
	TJSCCodeInfo *fJSFunctionPrototype;

	TJSDelayCCodeObject *fJSGlobalObject_BindFunction;
	slim_int fJSGlobalObject_Size_BindFunction;

	TJSObjectClass *fJSMathObjectClass;
	TJSDelayCCodeObject *fJSMathObject_BindFunction;
	slim_int fJSMathObject_Size_BindFunction;
	TJSDelayObject *fJSDelayObject_Math;

	TJSObjectClass *fJSNumberObjectClass;
	TJSDelayCCodeObject *fJSNumberPrototype_BindMethod;
	slim_int fJSNumberPrototype_Size_BindMethod;
	TJSDelayCConsObject *fJSDelayCConsObject_Number;

	TJSObjectClass *fJSObjectObjectClass;
	TJSCCodeTable *fJSObjectClass_InitializeTable;
	TJSDelayPrototype *fJSDelayPrototype_New;
	TJSDelayCCodeObject *fJSObjectPrototype_BindMethod;
	slim_int fJSObjectPrototype_Size_BindMethod;

	TJSObjectClass *fJSRegExpObjectClass;
	TJSDelayCCodeObject *fJSRegExpPrototype_BindMethod;
	slim_int fJSRegExpPrototype_Size_BindMethod;
	TJSDelayCConsObject *fJSDelayCConsObject_RegExp;

	TJSObjectClass *fJSStringObjectClass;
	TJSDelayCCodeObject *fJSStringConstructor_BindFunction;
	slim_int fJSStringConstructor_Size_BindFunction;
	TJSDelayCCodeObject *fJSStringPrototype_BindMethod;
	slim_int fJSStringPrototype_Size_BindMethod;
	TJSDelayCConsObject *fJSDelayCConsObject_String;

	TJSObjectClass *fJSDormantObjectClass;
	/* for progressive parse */
	TJSCCodeInfo *fJSParseScript;

	TRegExpClass fRegExpClass;
	TJSExactTime fExactTime;
	TI18NConverterClass *fI18NConverterClass;
	/* Maximum script run time */
	slim_int fExecutionTimeout;
	/* stay time */
	slim_int fMaxStayTime;
	slim_int fMaxStayParseSteps;
	/* procedure */
#ifdef SLIM_CONFIG_USE_HOOK_FOR_JSGC
	js_notify_before_alloc_object_proc fNotifyBeforeAllocObjectProc;
#endif
	js_post_timeout_dialog_proc fPostTimeoutDialogProc;
	js_zap_timeout_related_commands_proc fZapTimeoutRelatedCommandsProc;
	/* userdata */
	slim_opaque fUserData;
	/* for gc */
	slim_int fGCDelayPeriod;
	slim_int fRequestGCTime;
	slim_int fGCSweepMaxTime;
	/* debug, console */
#ifdef JS_CONFIG_CONSOLE
	slim_int fConsoleDisplayFlag;
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
	TFixedString fDebugCallFuncName;
	slim_char *fThreadUsage;
	void (*fPrintfProc)(char *in_format, ...);
	void (*fDebugProc)(TJSDebugInfo *in_info);
#endif
};

/* JS API */

/*//#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
//#define JS_IsYielded(cls) TBrowser_IsYielded(((TBrowser*)(((slim_byte*)(cls)) - SLIM_OFFSETOF(TBrowser, fJavaScriptCoreClass))))
//#define JS_SetIsYielded(cls,yield) TBrowser_SetIsYielded(((TBrowser*)(((slim_byte*)(cls)) - SLIM_OFFSETOF(TBrowser, fJavaScriptCoreClass))),(yield))
//#endif*/

SLIM_END_C_LINKAGE

#endif
