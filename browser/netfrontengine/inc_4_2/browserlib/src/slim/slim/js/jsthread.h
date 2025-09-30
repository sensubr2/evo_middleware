/*
	jsthread.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSTHREAD_H
#define SLIM_JSTHREAD_H

SLIM_BEGIN_C_LINKAGE

/* hint for type convert */

enum js_hint {
	JS_HINT_NOHINT,
	JS_HINT_STRING,
	JS_HINT_NUMBER
};

#define TJSRegContainerArray TJSContainerArray

#define JSRegContainerArray_New() (JSContainerArray_New(sizeof(TJSValue)))
#define TJSRegContainerArray_Delete(self) (TJSContainerArray_Delete(self))
#define TJSRegContainerArray_BaseIndex(self) (TJSContainerArray_BaseIndex(self))
#define TJSRegContainerArray_LocateBufferX(self) ((TJSValue*)TJSContainerArray_LocateBufferX(self))
#define TJSRegContainerArray_UnlocateBufferX(self) (TJSContainerArray_UnlocateBufferX(self))

struct TJSRegArray_ {
	TJSCompoArray fBase;
	slim_int fArgc;
	slim_int fRet;
	slim_int fRefSize;
	slim_int fDVCookie;/* for [[DefaultValue]] */
};

#define TJSRegArrayVisit TJSCompoArrayVisit

#define TJSRegArray_Finalize(self) (TJSCompoArray_Finalize(&(self)->fBase))
#define TJSRegArray_MakeEmpty(self) ((void)TJSRegArray_TidyLastN((self), TJSRegArray_Length(self)))
#define TJSRegArray_Length(self) (TJSCompoArray_Length(&(self)->fBase))
#define TJSRegArray_Append(self,item) (TJSCompoArray_Append(&(self)->fBase,(item)))
#define TJSRegArray_AppendN(self,item, n) (TJSCompoArray_AppendN(&(self)->fBase,(item),(n)))
#define TJSRegArray_RemoveLast(self) (TJSCompoArray_RemoveLast(&(self)->fBase))
#define TJSRegArray_RemoveLastN(self, n) (TJSCompoArray_RemoveLastN(&(self)->fBase, (n)))
#define TJSRegArray_GetItemX(self,index,item) (TJSCompoArray_GetItem(&(self)->fBase,(index),(item)))
#define TJSRegArray_SetItemX(self,index,item) (TJSCompoArray_SetItem(&(self)->fBase,(index),(item)))
#define TJSRegArray_LockItemX(self,index) ((TJSValue*)TJSCompoArray_LockItem(&(self)->fBase,(index)))
#define TJSRegArray_UnlockItemX(self,index) (TJSCompoArray_UnlockItem(&(self)->fBase,(index)))
#define TJSRegArray_LocateItemX(self,index) ((TJSValue*)TJSCompoArray_LocateItem(&(self)->fBase,(index)))
#define TJSRegArray_UnlocateItemX(self,index) (TJSCompoArray_UnlocateItem(&(self)->fBase,(index)))
#define TJSRegArray_LockBuffer(self) ((TJSValue*)TJSCompoArray_LockBuffer(&(self)->fBase))
#define TJSRegArray_UnlockBuffer(self) (TJSCompoArray_UnlockBuffer(&(self)->fBase))
#define TJSRegArray_LocateBuffer(self) ((TJSValue*)TJSCompoArray_LocateBuffer(&(self)->fBase))
#define TJSRegArray_UnlocateBuffer(self) (TJSCompoArray_UnlocateBuffer(&(self)->fBase))
#define TJSRegArray_LockTop(self) ((TJSValue*)TJSCompoArray_LockBufferEnd(&(self)->fBase))
#define TJSRegArray_UnlockTop(self) (TJSCompoArray_UnlockBufferEnd(&(self)->fBase))
#define TJSRegArray_LocateTop(self) ((TJSValue*)TJSCompoArray_LocateBufferEnd(&(self)->fBase))
#define TJSRegArray_UnlocateTop(self) (TJSCompoArray_UnlocateBufferEnd(&(self)->fBase))
#define TJSRegArray_LockLast(self) (&(TJSRegArray_LockTop(self))[-1])
#define TJSRegArray_UnlockLast(self) (TJSRegArray_UnlockTop(self))
#define TJSRegArray_LocateLast(self) (&(TJSRegArray_LocateTop(self))[-1])
#define TJSRegArray_UnlocateLast(self) (TJSRegArray_UnlocateTop(self))
#define TJSRegArray_Move(dst, src) ((*(TJSRegArray*)(dst)) = (*(TJSRegArray*)(src)))

#define TJSRegArray_BeginVisit(self,index,visit) (TJSCompoArray_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSRegArray_EndVisit(self,visit) (TJSCompoArray_EndVisit(&(self)->fBase,(visit)))
#define TJSRegArray_VisitAt(self,index,visit) ((TJSValue*)TJSCompoArray_VisitAt(&(self)->fBase,(index),(visit)))

#define TJSRegArray_Argc(self) ((self)->fArgc)
#define TJSRegArray_SetArgc(self, argc) {(self)->fArgc = argc;}
#define TJSRegArray_RefSize(self) ((self)->fRefSize)





/* The Flow-Control Type */

enum {
	JS_F_EMPTY,
	JS_F_END,
	JS_F_WITH,
	JS_F_TRY,
	JS_F_CATCH,
	JS_F_FINALLY,
	JS_F_CALL,
	JS_F_CONSTRUCT,
	JS_F_FORIN
};

#define JS_FRAME_USERDATA_NUM 4

	/* user-state (userdata0)'s registered value. */
enum {
	JS_FRAME_USERSTATE_ERROR = -1,
	JS_FRAME_USERSTATE_INIT = 0,
	JS_FRAME_USERSTATE_USERUSE = 1 /* >= 1 user's states */
};

typedef void(*jsframe_userdata_delete_proc)(TJSThread in_thrd, slim_opaque *in_userdata);

struct TJSFlowControl_Call_ {
	slim_opaque fUserData[JS_FRAME_USERDATA_NUM];
	jsframe_userdata_delete_proc fDeleteProc;
};
typedef struct TJSFlowControl_Call_ TJSFlowControl_Call;

struct TJSEnumCookie_ {
	TJSObject		fCurrentObj;
	slim_pix	fCurrentPix;
	slim_int	fEnumData;		/* user data for extension */
};
typedef struct TJSEnumCookie_ TJSEnumCookie;

struct TJSFlowControl_Forin_ {
	TJSObject			fEnumObj;	/* the top object of a prototype chain */
	TJSObject			fBaseObj;
	TFixedString	fEnumID;
	TJSEnumCookie	fEnumCookie;
};
typedef struct TJSFlowControl_Forin_ TJSFlowControl_Forin;

struct TJSFlowControl_Try_ {
	TJSAddr		fCatch;
	TJSAddr		fFinally;
	js_ctype	fCType;		/* Completion type */
	TJSValue	fCValue;	/* return, throw value */
	TJSAddr		fCTarget;	/* jmp to */
	slim_int	fCDepth;	/* jmp depth */
};
typedef struct TJSFlowControl_Try_ TJSFlowControl_Try;

union TJSFlowControl_ {
	TJSFlowControl_Call uCall;
	TJSFlowControl_Forin uForin;
	TJSFlowControl_Try uTry;
};
typedef union TJSFlowControl_ TJSFlowControl;

/* TJSFrame::fInstructionState */
#define JS_INST_STATE_INIT (0)

/* TJSFrame::fFrameFlag */
#define SLIM_JSFRAME_FLAG_NONE				SLIM_FLAG_NONE
#define SLIM_JSFRAME_FLAG_DONE_PRECHECK		0x00000002
#define SLIM_JSFRAME_FLAG_BREAKING			0x00000004
#define SLIM_JSFRAME_FLAG_THISISWRAPPER		0x00000008
#define SLIM_JSFRAME_FLAG_REQUESTINTERNALRETURN	0x00000010

struct TJSFrame_ {
	TJSRegArray fReg;			/* first member */
	TJSObject	fLocal;
	TJSObject	fThis;
	TJSScope	fScope;
	TJSObject	fFObj;		/* The current executing function object */
	TJSObject fContextObject;
	TJSFunction		fTJSFunction;
	js_ccode		fCCode;
	slim_int		fPC;
	slim_int fInstructionState;
	slim_int		fCount;
	slim_int fFrameFlag;
	slim_int fFCType;	/* The Flow-Control Type */
	TJSFlowControl fFC;
	slim_opaque	fDebugData;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_offlen fCurrentOfflen;
#endif
};
typedef struct TJSFrame_ TJSFrame;

struct TJSFrameArray_ {
	TFastArray fBase;
};
typedef struct TJSFrameArray_ TJSFrameArray;

#define TJSFrameArray_Initialize(self) (TFastArray_Initialize(&(self)->fBase,sizeof(TJSFrame)))
#define TJSFrameArray_Finalize(self) {TFastArray_Finalize(&(self)->fBase);}
#define TJSFrameArray_MakeEmpty(self) {TFastArray_MakeEmpty(&(self)->fBase);}
#define TJSFrameArray_IsEmpty(self) (TFastArray_IsEmpty(&(self)->fBase))
#define TJSFrameArray_Length(self) (TFastArray_Length(&(self)->fBase))
#define TJSFrameArray_Append(self,item) (TFastArray_AppendSpec(&(self)->fBase,(item)))
#define TJSFrameArray_RemoveLast(self) (TFastArray_RemoveLast(&(self)->fBase))
#define TJSFrameArray_GetItem(self,index,item) (TFastArray_GetSpec(&(self)->fBase,(index),(item)))
#define TJSFrameArray_SetItem(self,index,item) (TFastArray_SetSpec(&(self)->fBase,(index),(item)))
#define TJSFrameArray_LocateItem(self,index) ((TJSFrame*)TFastArray_LocateItem(&(self)->fBase,(index)))
#define TJSFrameArray_UnlocateItem(self,index) (TFastArray_UnlocateItem(&(self)->fBase,(index)))
#define TJSFrameArray_LockItem(self,index) ((TJSFrame*)TFastArray_LockItem(&(self)->fBase,(index)))
#define TJSFrameArray_UnlockItem(self,index) (TFastArray_UnlockItem(&(self)->fBase,(index)))
#define TJSFrameArray_Move(dst, src) {slim_memcpy(dst, src, sizeof(TJSFrameArray));}

#define TJSFrameArray_BeginVisit(self,index,visit) (TFastArray_BeginVisit(&(self)->fBase,(index),(visit)))
#define TJSFrameArray_EndVisit(self,visit) (TFastArray_EndVisit(&(self)->fBase,(visit)))
#define TJSFrameArray_VisitAt(self,index,visit) ((TJSFrame*)TFastArray_VisitAt(&(self)->fBase,(index),(visit)))

/* ---- jsthread definitions ---- */

/* current thread */

struct TJSCurrentThreadBuffer_ {
	TJSFunctionCodeVisit fCodeVisit;
	TJSObject fFObj;	/* for debug */
};
typedef struct TJSCurrentThreadBuffer_ TJSCurrentThreadBuffer;

/* The completion type */

enum {
	JS_C_NORMAL = 0,
	JS_C_POPWITH,
	JS_C_BREAK,
#if 0
	JS_C_CONTINUE,
#endif
	JS_C_RETURN,
	JS_C_THROW,
	JS_C_POPFINALLY,
	JS_C_USERERROR,
	JS_C_MEMORYERROR,
	JS_C_MAKEEMPTY,
	JS_COMPLETIONS
};

#define JSTHREAD_OBJECTPOOL_MAX (16)
/* StringObject pool */
#ifndef JSTHREAD_STRINGPOOL_MAX
#define JSTHREAD_STRINGPOOL_MAX (4) /* 2^N */
#endif
#ifndef JSTHREAD_STRINGPOOL_HASH
#define JSTHREAD_STRINGPOOL_HASH(string) ((((slim_int)(string)) >> 3) & (JSTHREAD_STRINGPOOL_MAX - 1))
#endif

struct TJSStringObjectPoolItem_ {
	TJSString fJSString;
	TJSObject fJSStringObject;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int fDebugCount;
#endif
};
typedef struct TJSStringObjectPoolItem_ TJSStringObjectPoolItem;

#define JSTHREAD_FLAG_WOULDBLOCK	0x00000001
#define JSTHREAD_FLAG_IOSLEEP		0x00000002
#define JSTHREAD_FLAG_MEMORYERROR	0x00000004
#define JSTHREAD_FLAG_USERERROR		0x00000008
#define JSTHREAD_FLAG_CHECKCOUNT	0x00000010
#define JSTHREAD_FLAG_REQUESTGETTER	0x00000020
#define JSTHREAD_FLAG_REQUESTSETTER	0x00000040
#define JSTHREAD_FLAG_INTERNALRETURN	0x00000080
#define JSTHREAD_FLAG_IGNORE_TIMEOUT	0x00000100
#define JSTHREAD_FLAG_TIMEOUT_POSTED	0x00000200
#define JSTHREAD_FLAG_ENABLE_LOOPCOUNT	0x00000400

#define JSTHREAD_FLAG_BREAKPROGRESS	(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP|JSTHREAD_FLAG_MEMORYERROR|JSTHREAD_FLAG_USERERROR|JSTHREAD_FLAG_REQUESTGETTER|JSTHREAD_FLAG_REQUESTSETTER)

struct TJSInternalParameter_RequestGetter_ {
	TJSObject fThis;
	TJSObject fGetter;
};
typedef struct TJSInternalParameter_RequestGetter_ TJSInternalParameter_RequestGetter;

struct TJSInternalParameter_RequestSetter_ {
	TJSObject fThis;
	TJSObject fSetter;
	TJSValue fAssignValue;
};
typedef struct TJSInternalParameter_RequestSetter_ TJSInternalParameter_RequestSetter;

struct TJSInternalParameter_Return_ {
	TJSValue fReturnValue;
};
typedef struct TJSInternalParameter_Return_ TJSInternalParameter_Return;

struct TJSInternalParameter_ {
	TJSInternalParameter_RequestGetter uRequestGetter;
	TJSInternalParameter_RequestSetter uRequestSetter;
	TJSInternalParameter_Return uReturn;
};
typedef struct TJSInternalParameter_ TJSInternalParameter;

struct iTJSThread_ {
	TJSClass *fClass;
	TJSContext	fContext;
	TJSFrame	fFrame;		/* current frame */
	TJSFrameArray	fStack;	/* An array of TJSFrame */
	TJSRegContainerArray fRegContainer;
	TJSCurrentThreadBuffer fCurrentThreadBuffer;
	slim_int fCharSet;
	slim_int	fCallType;
	js_ctype	fCType;	/* A completion type */
	TJSValue	fCValue;
	TJSAddr		fCTarget;
	slim_int	fCDepth;
	slim_int fThreadFlag;
	TJSInternalParameter fInternalParameter;
	slim_opaque fUserData;
	slim_int fPooledObjects;
	TJSObject fObjectPool[JSTHREAD_OBJECTPOOL_MAX];
	TJSStringObjectPoolItem fJSStringObjectPool[JSTHREAD_STRINGPOOL_MAX];
	slim_int fExecutionTimeout; /* Maximum script run time */
	slim_int fElapsedTime; /* accumulated execution time of script */
	slim_int fProgressLimitTime; /* available in TJSThread_Progress() only */
#ifdef STB_PATCHES_IGNORE_SOP
	slim_bool fIgnoreSameOriginPolicy;
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int fBreakStackDepth; /* for debug */
	slim_char *fUsage; /* for debug */
	slim_int fStartTickCount;
#endif
	struct iTJSThread_ **fNext;
};
typedef struct iTJSThread_ iTJSThread;

#define TJSThread_JSClass(self) ((TJSClass*)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fClass)))
#define TJSThread_CType(self) ((js_ctype)slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fCType)))
#define TJSThread_FCType(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fFrame.fFCType)))
#define TJSThread_CharSet(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fCharSet)))
#define TJSThread_Context(self) ((TJSContext)slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fContext)))
#define TJSThread_CallType(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fCallType)))
#define TJSThread_FrameDebugData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fFrame.fDebugData)))
#define TJSThread_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fUserData)))
#define TJSThread_BehaviorFlag(self) (TJSContext_BehaviorFlag(TJSThread_Context(self)))
#define TJSThread_CheckSupportESMP(self) (TJSContext_CheckSupportESMP(TJSThread_Context(self)))
#define TJSThread_CheckEnableAutoSemicolon(self) (TJSContext_CheckEnableAutoSemicolon(TJSThread_Context(self)))
#define TJSThread_CheckESMPStrictReadOnly(self) (TJSContext_CheckESMPStrictReadOnly(TJSThread_Context(self)))
#define TJSThread_CheckESMPIgnoreAssignNegVal(self) (TJSContext_CheckESMPIgnoreAssignNegVal(TJSThread_Context(self)))
#define iTJSThread_CheckBreakProgress(iself) (iself->fThreadFlag & JSTHREAD_FLAG_BREAKPROGRESS)
#define TJSThread_CheckBreakProgress(self) (slim_handle_peek_int((slim_handle)(self), \
	SLIM_OFFSETOF(iTJSThread, fThreadFlag)) & JSTHREAD_FLAG_BREAKPROGRESS)
#define TJSThread_RegContainer(self) ((TJSRegContainerArray)slim_handle_peek_vhandle((slim_handle)(self), SLIM_OFFSETOF(iTJSThread, fRegContainer)))
#define TJSThread_MaxStayTime(self) (TJSThread_JSClass(self)->fMaxStayTime)


#define TJSThread_IsEmpty(self) (TJSThread_FCType(self) == JS_F_EMPTY)
#define TJSThread_IsEnd(self) (TJSThread_FCType(self) == JS_F_END)
#define TJSThread_IsInvokedByCall(self) (TJSThread_FCType(self) == JS_F_CALL)
#define TJSThread_IsInvokedByConstruct(self) (TJSThread_FCType(self) == JS_F_CONSTRUCT)

#define TJSThread_FrameUserState(self) ((slim_int)TJSThread_FrameUserData(self, 0))
#define TJSThread_SetFrameUserState(cnt, i) (TJSThread_SetFrameUserData(cnt, 0, (slim_opaque)(i)))
#define TJSThread_GObj(self) (TJSContext_GObj(TJSThread_Context(self)))



#define TJSThread_CheckMemoryError(self) (TJSThread_CType(self) == JS_C_MEMORYERROR)
#define TJSThread_SetFatalError(self) (TJSThread_SetMemoryError(self))


#define TJSThread_SetEvalError(self) (TJSThread_SetNativeError(self, JS_ERR_EVALERROR))
#define TJSThread_SetRangeError(self) (TJSThread_SetNativeError(self, JS_ERR_RANGEERROR))
#define TJSThread_SetReferenceError(self) (TJSThread_SetNativeError(self, JS_ERR_REFERENCEERROR))
#define TJSThread_SetSyntaxError(self) (TJSThread_SetNativeError(self, JS_ERR_SYNTAXERROR))

struct TJSSyntaxErrorInfo_ {
	TJSString fMessage;
	slim_int fLineNumber;
};
typedef struct TJSSyntaxErrorInfo_ TJSSyntaxErrorInfo;

#define TJSThread_SetTypeError(self) (TJSThread_SetNativeError(self, JS_ERR_TYPEERROR))
#define TJSThread_SetURIError(self) (TJSThread_SetNativeError(self, JS_ERR_URIERROR))


#define TJSThread_First(classe) ((classe)->fThreadFirst)

#define TJSThread_Lock(self) ((iTJSThread *)slim_handle_lock((slim_handle)(self)))
#define TJSThread_Locate(self) ((iTJSThread *)slim_handle_locate((slim_handle)(self)))
#define TJSThread_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TJSThread_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))
#define TJSThread_UnlockReg(self) (TJSThread_Unlock(self))
#define TJSThread_UnlockFrame(self) (TJSThread_Unlock(self))
#define TJSThread_UnlockStack(self) (TJSThread_Unlock(self))

#ifdef JS_CONFIG_CONSOLE
#else
#define TJSThread_Display(classe, self) ((void)0)
#define TJSThread_DisplayResult(classe, self) ((void)0)
#endif /* JS_CONFIG_CONSOLE */

/* counter to reduce calling slimGetTickCount() in TJSThread_Progress() */
#define JSTHREAD_TICK_COUNT (300)

SLIM_END_C_LINKAGE

#endif
