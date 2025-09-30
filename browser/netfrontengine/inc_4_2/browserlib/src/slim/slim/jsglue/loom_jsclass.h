/*
	loom_jsclass.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_CLASS_H
#define LOOM_JS_CLASS_H

SLIM_BEGIN_C_LINKAGE

/* TJSGCRootCellList */

struct iTJSGCRootItem_ {
	TJSCell fCell;
	slim_int fGCLockCount;
};
typedef struct iTJSGCRootItem_ iTJSGCRootItem;
typedef iTJSGCRootItem **TJSGCRootItem;

typedef TSpecList TJSGCRootCellList;

#define TJSGCRootCellList_Initialize(self)			(TSpecList_Initialize((self),sizeof(iTJSGCRootItem)))
#define TJSGCRootCellList_Finalize(self)				{TSpecList_Finalize((self));}
#define TJSGCRootCellList_MakeEmpty(self)			{TSpecList_MakeEmpty((self));}
#define TJSGCRootCellList_IsEmpty(self)				(TSpecList_IsEmpty((self)))
#define TJSGCRootCellList_Length(self)				(TSpecList_Length((self)))
#define TJSGCRootCellList_First(self)				((TJSGCRootItem)TSpecList_First(self))
#define TJSGCRootCellList_Last(self)					((TJSGCRootItem)TSpecList_Last(self))
#define TJSGCRootCellList_Next(self, pix)			((TJSGCRootItem)TSpecList_Next((self),(slim_pix)(pix)))
#define TJSGCRootCellList_Prev(self, pix)			((TJSGCRootItem)TSpecList_Prev((self),(slim_pix)(pix)))
#define TJSGCRootCellList_GetItem(self, pix, r)		(TSpecList_GetItem((self),(slim_pix)(pix), (r)))
#define TJSGCRootCellList_SetItem(self, pix, r)		(TSpecList_SetItem((self),(slim_pix)(pix), (r)))
#define TJSGCRootCellList_LockItem(self, pix)		((iTJSGCRootItem *)TSpecList_LockItem(self,(slim_pix)(pix)))
#define TJSGCRootCellList_LocateItem(self, pix)		((iTJSGCRootItem *)TSpecList_LocateItem(self,(slim_pix)(pix)))
#define TJSGCRootCellList_UnlockItem(self, pix)		(TSpecList_UnlockItem(self,(slim_pix)(pix)))
#define TJSGCRootCellList_UnlocateItem(self, pix)	(TSpecList_UnlocateItem(self,(slim_pix)(pix)))
#define TJSGCRootCellList_Prepend(self, r)			((TJSGCRootItem)TSpecList_Prepend((self), (r)))
#define TJSGCRootCellList_Append(self, r)			((TJSGCRootItem)TSpecList_Append((self), (r)))
#define TJSGCRootCellList_Remove(self, pix)			(TSpecList_Remove((self), (slim_pix)(pix)))
#define TJSGCRootCellList_RemoveFirst(self)			(TSpecList_Remove((self), TJSGCRootCellList_First(self)))
#define TJSGCRootCellList_RemoveLast(self)			(TSpecList_Remove((self), TJSGCRootCellList_Last(self)))

#define TJSGCRootCellList_BeginVisit(self, pix, visit)	(TSpecList_BeginVisit((self),(slim_pix)(pix),(visit)))
#define TJSGCRootCellList_EndVisit(self, visit)			(TSpecList_EndVisit((self), (visit)))
#define TJSGCRootCellList_VisitFirst(self, visit)		((iTJSGCRootItem *)(TSpecList_VisitFirst((self), (visit))))
#define TJSGCRootCellList_VisitLast(self, visit)			((iTJSGCRootItem *)(TSpecList_VisitLast((self), (visit))))
#define TJSGCRootCellList_VisitNext(self, visit)			((iTJSGCRootItem *)(TSpecList_VisitNext((self), (visit))))
#define TJSGCRootCellList_VisitPrev(self, visit)			((iTJSGCRootItem *)(TSpecList_VisitPrev((self), (visit))))
#define TJSGCRootCellList_VisitAt(self, pix, visit)		((iTJSGCRootItem *)(TSpecList_VisitAt((self),(slim_pix)(pix), (visit))))

/* TJSGCRootList */

struct TJSGCRootList_ {
	TJSObject fFirst;
	TJSGCRootCellList fList;
};

enum {
	SLIM_JSDEBUG_ERROR,
	SLIM_JSDEBUG_EVALERROR,
	SLIM_JSDEBUG_RANGEERROR,
	SLIM_JSDEBUG_REFERROR,
	SLIM_JSDEBUG_SYNTAXERROR,
	SLIM_JSDEBUG_TYPEERROR,
	SLIM_JSDEBUG_URIERROR,
	SLIM_JSDEBUGS
};

#ifdef SLIM_CONFIG_LOOM_DEBUG
struct TJSDebugInfo_ {
	slim_int fType; /* SLIM_JSDEBUG_XXX*/
	sii_wchar *fMessage;
	slim_int fMessageLen;
	slim_int fLineNumber;
	slim_int fLinePosition;
	slim_pix fScriptPix;
	slim_opaque fPane; /*TBrowserPane*/
};
typedef struct TJSDebugInfo_ TJSDebugInfo;

typedef void (JSClass_DebugProc)(TJSClass *self,void* in_arg, TJSDebugInfo *in_debug_info);
#endif

struct TJSClass_ {
    slim_int fFlag;
	TJSMarkStack fMark;
	slim_int fItems;
	slim_int fRemain;
    TJSScriptEngine fScriptEngine; /* [loom] silkworm */
    TJSBindContext fBindContext;

	/* first item of list */
	TJSContext fContextFirst;
	slim_int fUsedContext;
	TJSThread fThreadFirst;
	TJSThread fProgressThread;

    /* string */
	TFixedString fFS_prototype;

	TJSObjectClass fJSContextObjectClass;
	TJSObjectClass fJSObjectClass;
	TJSObjectClass fJSObjectObjectClass;
    TJSObjectClass fJSCCodeObjectClass;
	TJSObjectClass fJSDormantObjectClass;

    slim_int fExecutionTimeout; /* Maximum script run time */
#ifdef STB_PATCHES_IGNORE_SOP
	slim_bool fIgnoreSameOriginPolicy;
#endif
    slim_int fMaxStayTime;
    /* procedure */
	js_post_timeout_dialog_proc fPostTimeoutDialogProc;
	js_zap_timeout_related_commands_proc fZapTimeoutRelatedCommandsProc;
	/* userdata */
	slim_opaque fUserData;
	/* for gc */
	slim_int fGCHeartBeatPeriod;
	slim_int fRequestGCTime;
	slim_int fNAllocatedBytes;
	slim_int fGCHeadRoom;
	slim_int fGCSweepMaxTime;
	TJSGCRootList fGCRootList;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	JSClass_DebugProc *fDebugProc;
	slim_handle fDebugProcArg;
#endif
	TI18NConverterClass *fI18NConverterClass;
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_opaque fObjectHolder;
#endif
};

void JS_Finalize(TJSClass *self);
/* TFixedString JS_FS_prototype(TJSClass *self); */ /* be obsolete */
/* slim_int JS_GCDelayPeriod(TJSClass *self); */ /* be obsolete */
/* slim_int JS_GCSweepMaxTime(TJSClass *self); */ /* be obsolete */
slim_bool JS_Initialize(TJSClass *in_class, TI18NConverterClass *in_conv_class);
/* slim_bool JS_IsContextDeleted(TJSClass *self); */ /* be obsolete */
/* slim_bool JS_IsGCOnDocProg(TJSClass *self); */ /* be obsolete */
/* slim_bool JS_IsRequestCollectAllGC(TJSClass *self); */ /* be obsolete */
/* slim_bool JS_IsRequestGC(TJSClass *self); */ /* be obsolete */
/* slim_bool JS_IsSupportESMP(TJSClass *self); */ /* be obsolete */
/* slim_int JS_Items(TJSClass *self); */ /* be obsolete */
/* TJSObjectClass* JS_JSCCodeObjectClass(TJSClass *self); */ /* be obsolete */
/* TJSObjectClass* JS_JSDormantObjectClass(TJSClass *self); */ /* be obsolete */
/* void JS_MakeEmpty(TJSClass *self); */ /* be obsolete */
slim_int JS_Progress(TJSClass *self, slim_int in_max_staytime, slim_int in_thread_staytime); /* by svgdom */
/* slim_int JS_Remain(TJSClass *self); */ /* be obsolete */
/* slim_int JS_RequestGCTime(TJSClass *self); */ /* be obsolete */
/* void JS_SetContextDeleted(TJSClass *self); */ /* be obsolete */
/* void JS_SetDisableAutoSemicolon(TJSClass *self); */ /* be obsolete */
/* void JS_SetESMPIgnoreAssignNegVal(TJSClass *self); */ /* be obsolete */
/* void JS_SetESMPMode(TJSClass *self); */ /* be macro */
/* void JS_SetESMPStrictReadonly(TJSClass *self); */ /* be obsolete */
/* void JS_SetESMPStrictReadOnlyMode(TJSClass *self); */ /* be macro */
/* void JS_SetExactTimeAdjustTime(TJSClass *self); */ /* be obsolete */
/* void JS_SetExecutionTimeout(TJSClass *self); */ /* be obsolete */
void JS_SetGCPrefsByDefault(TJSClass *self);
void JS_SetGCPrefsOnProg(TJSClass *self, slim_int in_period, slim_int in_headroom);
slim_bool JSGC_ExceedGCHeadroom(TJSClass *self);
/* void JS_SetGCRecoverMemoryCrisis(TJSClass *self); */ /* be obsolete */
/* void JS_SetGCSweepMaxTime(TJSClass *self); */ /* be obsolete */
/* void JS_SetMaxStayTime(TJSClass *self); */ /* be obsolete */
/* void JS_SetPostTimeoutDialogProc(TJSClass *self); */ /* be obsolete */
/* void JS_SetRequestCollectAllGC(TJSClass *self); */ /* be obsolete */
/* void JS_SetRequestGC(TJSClass *self); */ /* be obsolete */
/* void JS_SetSupportESMP(TJSClass *self); */ /* be obsolete */
/* void JS_SetZapTimeoutRelatedCommandsProc(TJSClass *self); */ /* be obsolete */
/* slim_int JS_UsedContext(TJSClass *self); */ /* be obsolete */
#ifdef SLIM_CONFIG_LOOM_DEBUG
void JS_DebugProc(TJSClass *self, TJSDebugInfo *in_debug_info);
void JS_SetDebugProc(TJSClass *self,slim_handle in_arg, JSClass_DebugProc in_debug_proc);
#endif

#ifdef SLIM_CONFIG_DEBUG
void JS_SetUserData(TJSClass *self, slim_opaque in_userdata);
slim_opaque JS_UserData(TJSClass *self);
#else /* else SLIM_CONFIG_DEBUG */
#define JS_SetUserData(self, userdata)	((self)->fUserData = (userdata))
#define JS_UserData(classe)				((classe)->fUserData)
#endif /* end SLIM_CONFIG_DEBUG */

/* JSGC */
#ifndef SLIM_CONFIG_LOOM_STOP_JSGC
slim_bool JSGC_Collect(TJSClass *self, slim_int in_gen);
#else
#define JSGC_Collect(self, in_gen) (slim_false)
#endif
void JSGC_SuspendGC(TJSClass *self);
void JSGC_ResumeGC(TJSClass *self);

/* TJSObjectSet */
void TJSObjectSet_RemoveObject(TJSClass *self, TJSObject in_obj);

/* Loom expansion */
TJSScriptEngine JS_ScriptEngine(TJSClass *self);
TJSBindContext JS_BindContext(TJSClass *self);
#define JS_GetArchCharSet(self) LangSetInfo_GetArchCharSet((self)->fI18NConverterClass->fArchLangSet);

/* TJSGCRootList */
#define TJSGCRootList_First(self) ((self)->fFirst)
TJSObject TJSGCRootList_Next(TJSGCRootList *self, TJSObject in_obj);
TJSObject TJSGCRootList_Prev(TJSGCRootList *self, TJSObject in_obj);
void TJSGCRootList_ChainBefore(TJSGCRootList *self, TJSObject in_before_this, TJSObject in_obj);
#define TJSGCRootList_Append(self, item) (TJSGCRootList_ChainBefore((self), slim_nil, (item)))
void TJSGCRootList_Remove(TJSGCRootList *self, TJSObject in_obj);

void TJSObject_SetGCGray(TJSClass *in_class, TJSObject in_obj, jsFGlobalState *in_gs);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_CLASS_H */
