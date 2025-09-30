/*
	jsobj.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSOBJ_H
#define SLIM_JSOBJ_H

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_OBJCLASS_JS_OBJECT = 0,
	SLIM_OBJCLASS_JS_ARRAY,
	SLIM_OBJCLASS_JS_BOOLEAN,
	SLIM_OBJCLASS_JS_DATE,
	SLIM_OBJCLASS_JS_ERROR,
	SLIM_OBJCLASS_JS_ARGUMENTS,
	SLIM_OBJCLASS_JS_LOCAL,
	SLIM_OBJCLASS_JS_FUNCTION,
	SLIM_OBJCLASS_JS_CCODE,
	SLIM_OBJCLASS_JS_MATH,
	SLIM_OBJCLASS_JS_NUMBER,
	SLIM_OBJCLASS_JS_REGEXP,
	SLIM_OBJCLASS_JS_STRING,
	SLIM_OBJCLASS_JS_DORMANT,
	SLIM_OBJCLASS_JS_CONTEXT,
	SLIM_OBJCLASS_JS_enums
};

/* direct accessor */

#define TJSDirectAccessor_LockItem(h, off) (TJSValue*)((slim_byte*)(slim_vhandle_lock((slim_vhandle)(h))) + (off))
#define TJSDirectAccessor_UnlockItem(h, off) (slim_vhandle_unlock((slim_vhandle)(h)))
#define TJSDirectAccessor_LocateItem(h, off) (TJSValue*)((slim_byte*)(slim_vhandle_locate((slim_vhandle)(h))) + (off))
#define TJSDirectAccessor_UnlocateItem(h, off) (slim_vhandle_unlocate((slim_vhandle)(h)))

/* for js_method_get */
#define JS_OBJECTGET_FLAG_NONE	0x00000000
#define JS_OBJECTGET_FLAG_LOOKUPGETTER	0x00000001

/* Special treatment of property */

#define JS_HASPROP_NONE			0x00000000
#define JS_HASPROP_IGNOREHOST	0x00000001 /* ignore host property */

/* for js_method_can_put */
struct TJSCanPutInfo_ {
	slim_int fAttrFlag;
	TJSObject fSetterObject;
};
typedef struct TJSCanPutInfo_ TJSCanPutInfo;

/* definition of internal method */

typedef slim_char * (*js_method_name)(TJSClass *in_class, TJSObject self);
typedef slim_char * (*js_method_typeof)(TJSClass *in_class, TJSObject self, slim_int *out_len);
typedef slim_bool (*js_method_get)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
typedef slim_bool (*js_method_put)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
typedef slim_int (*js_method_can_put)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
typedef slim_bool (*js_method_has_property)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
typedef slim_bool (*js_method_delete)(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
typedef slim_int (*js_method_default_value)(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
typedef slim_int (*js_method_first_enum_object)(TJSThread in_thrd, TJSObject in_obj, TJSObject *out_first_object);
typedef slim_int (*js_method_enum)(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
typedef void (*js_method_finalize)(TJSClass *in_class, TJSObject in_obj);
typedef slim_bool (*js_method_construct)(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
typedef slim_bool (*js_method_call)(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
typedef slim_bool (*js_method_has_instance)(TJSThread in_thrd, TJSObject self, TJSValue *in_v);
typedef slim_int (*js_method_gc_count)(TJSClass *in_class, TJSObject in_obj);
typedef void (*js_method_gc_mark)(TJSClass *in_class, TJSObject in_obj);
typedef slim_int (*js_apply_operator_proc)(TJSValue *self, slim_int in_attribute, slim_opaque in_userdata, TJSValue *out_value);
typedef slim_int (*js_method_apply_operator)(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value);
typedef TJSDirectAccessor (*js_method_peek_direct_accessor)(TJSClass *in_class, TJSObject self);
typedef slim_bool (*js_method_is_undetectable)(TJSClass *in_class, TJSObject self);
typedef slim_int (*js_method_define_getter_setter)(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);

struct TJSObjectClass_ {
	slim_int			fID;
	js_method_name		fNameProc;	/* toString() */
	js_method_typeof	fTypeofProc;	/* typeof */
	js_method_get		fGet;
	js_method_put		fPut;
	js_method_can_put	fCanPut;
	js_method_has_property	fHasProperty;
	js_method_delete	fDelete;
	js_method_default_value	fDefaultValue;
	js_method_first_enum_object fFirstEnumObject;
	js_method_enum		fEnumerate;
	js_method_finalize	fFinalize;
	js_method_construct	fConstruct;
	js_method_call		fCall;
	js_method_has_instance	fHasInstance;
	js_method_gc_count	fGCCount;
	js_method_gc_mark	fGCMark;
	js_method_apply_operator fApplyOperator;
	js_method_peek_direct_accessor fPeekDirectAccessor;
	js_method_is_undetectable	fIsUndetectable;
	js_method_define_getter_setter fDefineGetterSetter;
	struct TJSObjectClass_	*fParentClass;	/* for host object class */
};

/* The attribute of properties */

#define JS_A_NORMAL			0x00000000
#define JS_A_READONLY		0x00000001
#define JS_A_DONTENUM		0x00000002
#define JS_A_DONTDELETE		0x00000004
#define JS_A_DELETED		0x00000008
#define JS_A_TOSTRING		0x00000020 /* for CanPut */
#define JS_A_TONUMBER		0x00000040 /* for CanPut */
#define JS_A_USE_DOUBLE		0x00000080
#define JS_A_DATE_ANNEX		0x00000100
#define JS_A_HOST			0x00000200 /* for CanPut */
#define JS_A_GETTERSETTER	0x00000400 /* for CanPut */

#define JS_A_CANPUT_READWRITE_MASK	(JS_A_NORMAL|JS_A_READONLY)
#define JS_A_CANPUT_TOXXX_MASK		(JS_A_TOSTRING|JS_A_TONUMBER)

	/* alias */
#define JS_A_RO	JS_A_READONLY
#define JS_A_DE	JS_A_DONTENUM
#define JS_A_DD	JS_A_DONTDELETE

struct iTJSBind_ {
	slim_opaque		fHashNext;
	TJSObject		fObject;
	TFixedString	fID;
	slim_int		fAttribute;
	TJSValue		fValue;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	slim_int		fHash;
#endif
};
typedef struct iTJSBind_ iTJSBind;

typedef void (*js_ibind_find_proc)(iTJSBind *iself, slim_opaque inout_arg);
	/* js_ibind_find_proc functions must not do alloc-operation. */


/* Singly-Linked List */

struct TJSSingleListContainer_ {
	TList fBase;
};
typedef struct TJSSingleListContainer_ TJSSingleListContainer;

struct TJSSingleListItemHolder_ {
	slim_pix fNext;
};
typedef struct TJSSingleListItemHolder_ TJSSingleListItemHolder;

#define TJSSingleListContainer_Finalize(self) (TList_Finalize(&(self)->fBase))
#define TJSSingleListContainer_Length(self)	(TList_Length(&(self)->fBase))
#define TJSSingleListContainer_LocateItem(self,pix)	(TBag_LocateItem(&(self)->fBase.fBase, (pix)))
#define TJSSingleListContainer_UnlocateItem(self,pix) (TBag_UnlocateItem(&(self)->fBase.fBase, (pix)))

struct TJSSingleList_ {
	TJSSingleListContainer *fContainer;
	slim_pix fFirst;
	slim_pix fLast;
};
typedef struct TJSSingleList_ TJSSingleList;

#define TJSSingleList_IsEmpty(self) (!(self)->fFirst)
#define TJSSingleList_First(self) ((self)->fFirst)
#define TJSSingleList_GetItem(self,pix,p) (TBag_GetSpec(&(self)->fContainer->fBase.fBase,(pix),(p)))
#define TJSSingleList_SetItem(self,pix,p) (TBag_SetSpec(&(self)->fContainer->fBase.fBase,(pix),(p)))
#define TJSSingleList_LockItem(self,pix) (TBag_LockItem(&(self)->fContainer->fBase.fBase,(pix)))
#define TJSSingleList_UnlockItem(self,pix) (TBag_UnlockItem(&(self)->fContainer->fBase.fBase,(pix)))
#define TJSSingleList_LocateItem(self,pix) (TBag_LocateItem(&(self)->fContainer->fBase.fBase,(pix)))
#define TJSSingleList_UnlocateItem(self,pix) (TBag_UnlocateItem(&(self)->fContainer->fBase.fBase,(pix)))

#define TJSSingleListVisit TListVisit
#define TJSSignleListVisit_CurrentPix(self) TListVisit_CurrentPix(self)

#define TJSSingleList_EndVisit(self,visit) (TList_EndVisit(&(self)->fContainer->fBase,(visit)))
#define TJSSingleList_VisitAt(self,pix,visit) (TList_VisitAt(&(self)->fContainer->fBase,(pix),(visit)))
#define TJSSingleList_VisitFirst(self,visit) (TJSSingleList_VisitAt((self), (self)->fFirst, (visit)))

/* TJSBindList */

struct TJSBindListContainer_ {
	TJSSingleListContainer fBase;
};
typedef struct TJSBindListContainer_ TJSBindListContainer;

#define TJSBindListContainer_Initialize(self) (TJSSingleListContainer_Initialize(&(self)->fBase, sizeof(iTJSBind)))
#define TJSBindListContainer_Finalize(self) (TJSSingleListContainer_Finalize(&(self)->fBase))
#define TJSBindListContainer_Length(self)	(TJSSingleListContainer_Length(&(self)->fBase))
#define TJSBindListContainer_LocateItem(self,pix)	((iTJSBind *)TJSSingleListContainer_LocateItem(&(self)->fBase, pix))
#define TJSBindListContainer_UnlocateItem(self,pix)	(TJSSingleListContainer_UnlocateItem(&(self)->fBase, pix))

struct TJSBindList_ {
	TJSSingleList fBase;
};
typedef struct TJSBindList_ TJSBindList;

#define TJSBindList_Initialize(self, container) (TJSSingleList_Initialize(&(self)->fBase, &(container)->fBase))
#define TJSBindList_Finalize(self)	{TJSSingleList_Finalize(&(self)->fBase);}
#define TJSBindList_MakeEmpty(self)		{TJSSingleList_MakeEmpty(&(self)->fBase);}
#define TJSBindList_IsEmpty(self)			(TJSSingleList_IsEmpty(&(self)->fBase))
#define TJSBindList_First(self)			(TJSSingleList_First(&(self)->fBase))
#define TJSBindList_Next(self,pix)		(TJSSingleList_Next(&(self)->fBase, (pix)))
#define TJSBindList_GetItem(self,pix,r)	(TJSSingleList_GetItem(&(self)->fBase, (pix), (r)))
#define TJSBindList_SetItem(self,pix,r)	(TJSSingleList_SetItem(&(self)->fBase, (pix), (r)))
#define TJSBindList_LockItem(self,pix)	((iTJSBind *)TJSSingleList_LockItem(&(self)->fBase, pix))
#define TJSBindList_LocateItem(self,pix)	((iTJSBind *)TJSSingleList_LocateItem(&(self)->fBase, pix))
#define TJSBindList_UnlockItem(self,pix)	(TJSSingleList_UnlockItem(&(self)->fBase, pix))
#define TJSBindList_UnlocateItem(self,pix)	(TJSSingleList_UnlocateItem(&(self)->fBase, pix))
#define TJSBindList_Append(self,item) (TJSSingleList_Append(&(self)->fBase,(item)))
#define TJSBindList_Remove(self,pix)	(TJSSingleList_Remove(&(self)->fBase, (pix)))

#define TJSBindList_BeginVisit(self,pix,visit) (TJSSingleList_BeginVisit(&(self)->fBase,(pix),(visit)))
#define TJSBindList_EndVisit(self,visit)		(TJSSingleList_EndVisit(&(self)->fBase, (visit)))
#define TJSBindList_VisitAt(self,pix,visit)	((iTJSBind*)(TJSSingleList_VisitAt(&(self)->fBase, (pix), (visit))))
#define TJSBindList_VisitFirst(self,visit)		((iTJSBind*)(TJSSingleList_VisitFirst(&(self)->fBase, (visit))))
#define TJSBindList_VisitNext(self,visit) ((iTJSBind*)(TJSSingleList_VisitNext(&(self)->fBase,(visit))))

#if 0
#define JS_OBJ_NORMAL		0
#define JS_OBJ_GCLOCK		0x100
#define JS_OBJ_PERMANENT	JS_GEN_MAX
#else
	/* obsoleted */
#define JS_OBJ_GCLOCK		SLIM_JSGC_GEN_TEMPORARY
#define JS_OBJ_PERMANENT	SLIM_JSGC_GEN_PERMANENT
#endif
#define JS_OBJ_WRAPPER		0x00080000

#define SLIM_JSGC_COLOR_WHITE (0)
#define SLIM_JSGC_COLOR_GRAY (1)
#define SLIM_JSGC_COLOR_BLACK (1)

#define SLIM_JSOBJECT_FLAG_NONE (0)
#define SLIM_JSOBJECT_FLAG_TEMPORARY	(0x02)
#define SLIM_JSOBJECT_FLAG_REFERED	(0x04)
#define SLIM_JSOBJECT_FLAG_WRAPPER	(0x08)
#define SLIM_JSOBJECT_FLAG_USEDASTHIS	(0x10)

struct iTJSObject_ {
	TJSValue	fValue;	/* wrapper object */
	TJSBindList fBindList;
	TJSObject		fPrototype;
	TJSScope	fScope;	/* scope chain */
	TJSObjectClass	*fClass;
#ifdef SLIM_CONFIG_USE_HBBTV
	void            *fUserData2;
	slim_pix	hbbtvwindowpix;
#endif
	slim_int	fGCLockCount;	/* lock counter */
	slim_short	fGen;	/* generation */
	slim_short	fYoung;	/* the youngest object's generation refered by the object. */
	slim_short	fUserData1;
	slim_char	fColor;
	slim_char	fObjectFlag;
#ifdef STB_PATCHES_165
#if defined SLIM_CONFIG_JS_DEBUG || defined SLIM_CONFIG_DEBUG
	TFixedString fDebugObjectName;
#endif /* defined SLIM_CONFIG_JS_DEBUG || defined SLIM_CONFIG_DEBUG */
#else /* !STB_PATCHES_165 */
#ifdef SLIM_CONFIG_DEBUG
	TFixedString fDebugObjectName;
#endif /* SLIM_CONFIG_DEBUG */
#endif /* STB_PATCHES_165 */

#ifdef SLIM_CONFIG_USE_HBBTV_CHANNEL_LIST
	TSpecList fcList;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_PROGRAMMECOLLECTION
	TSpecList fprcList;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALRATINGSCHEMECOLLECTION
	TSpecList fprscList;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_DOWNLOADCOLLECTION
	TSpecList fdcList;
#endif
};
typedef struct iTJSObject_ iTJSObject;

typedef TSpecList TJSObjectList;

#define TJSObjectList_Initialize(self) (TSpecList_Initialize((self),sizeof(iTJSObject)))
#define TJSObjectList_Finalize(self)		{TSpecList_Finalize((self));}
#define TJSObjectList_MakeEmpty(self)		{TSpecList_MakeEmpty((self));}
#define TJSObjectList_IsEmpty(self)			(TSpecList_IsEmpty((self)))
#define TJSObjectList_Length(self)			(TSpecList_Length((self)))
#define TJSObjectList_First(self)			((TJSObject)TSpecList_First(self))
#define TJSObjectList_Last(self)			((TJSObject)TSpecList_Last(self))
#define TJSObjectList_Next(self, pix)		((TJSObject)TSpecList_Next((self),(slim_pix)(pix)))
#define TJSObjectList_Prev(self, pix)		((TJSObject)TSpecList_Prev((self),(slim_pix)(pix)))
#define TJSObjectList_GetItem(self, pix, r)	(TSpecList_GetItem((self),(slim_pix)(pix), (r)))
#define TJSObjectList_SetItem(self, pix, r)	(TSpecList_SetItem((self),(slim_pix)(pix), (r)))
#define TJSObjectList_LockItem(self, pix)	((iTJSObject *)TSpecList_LockItem(self,(slim_pix)(pix)))
#define TJSObjectList_LocateItem(self, pix)	((iTJSObject *)TSpecList_LocateItem(self,(slim_pix)(pix)))
#define TJSObjectList_UnlockItem(self, pix)	(TSpecList_UnlockItem(self,(slim_pix)(pix)))
#define TJSObjectList_UnlocateItem(self, pix)	(TSpecList_UnlocateItem(self,(slim_pix)(pix)))
#define TJSObjectList_Prepend(self, r)		((TJSObject)TSpecList_Prepend((self), (r)))
#define TJSObjectList_Append(self, r)		((TJSObject)TSpecList_Append((self), (r)))
#define TJSObjectList_Remove(self, pix)		(TSpecList_Remove((self), (slim_pix)(pix)))
#define TJSObjectList_RemoveFirst(self)		(TSpecList_Remove((self), TJSObjectList_First(self)))
#define TJSObjectList_RemoveLast(self)		(TSpecList_Remove((self), TJSObjectList_Last(self)))

#define TJSObjectList_BeginVisit(self, pix, visit)	(TSpecList_BeginVisit((self),(slim_pix)(pix),(visit)))
#define TJSObjectList_EndVisit(self, visit)		(TSpecList_EndVisit((self), (visit)))
#define TJSObjectList_VisitFirst(self, visit)		((iTJSObject *)(TSpecList_VisitFirst((self), (visit))))
#define TJSObjectList_VisitLast(self, visit)		((iTJSObject *)(TSpecList_VisitLast((self), (visit))))
#define TJSObjectList_VisitNext(self, visit)		((iTJSObject *)(TSpecList_VisitNext((self), (visit))))
#define TJSObjectList_VisitPrev(self, visit)		((iTJSObject *)(TSpecList_VisitPrev((self), (visit))))
#define TJSObjectList_VisitAt(self, pix, visit)		((iTJSObject *)(TSpecList_VisitAt((self),(slim_pix)(pix), (visit))))

struct TJSListVisitN_ {
	TListVisit fMain;
	TListVisit fSub;
	TJSObject fPermanentObj;
};
typedef struct TJSListVisitN_ TJSListVisitN;

#ifdef STB_PATCHES_150
struct TJSMarkStack_ {
            TOpaqueFastArray        fBase;
            slim_int                fLength;
};
typedef struct TJSMarkStack_ TJSMarkStack;

#define TJSMarkArray_Initialize(self) (TOpaqueFastArray_Initialize(&(self)->fBase))
#define TJSMarkArray_Finalize(self) {TOpaqueFastArray_Finalize(&(self)->fBase);}
#define TJSMarkArray_IsEmpty(self) (TOpaqueFastArray_IsEmpty(&(self)->fBase))
#define TJSMarkArray_Length(self) (TOpaqueFastArray_Length(&(self)->fBase))
#define TJSMarkArray_Append(self,item) (TOpaqueFastArray_Append(&(self)->fBase,(slim_opaque)(item)))
#define TJSMarkArray_RemoveLast(self) (TOpaqueFastArray_RemoveLast(&(self)->fBase))
#define TJSMarkArray_GetItem(self,index) ((TJSObject)TOpaqueFastArray_GetItem(&(self)->fBase,(index)))
#define TJSMarkArray_SetItem(self,index,item) (TOpaqueFastArray_SetItem(&(self)->fBase,(index),(slim_opaque)(item)))
#define TJSMarkArray_BeginVisit(self, ix, visit) (TOpaqueFastArray_BeginVisit(&(self)->fBase, ix, visit))
#define TJSMarkArray_EndVisit(self, visit) (TOpaqueFastArray_EndVisit(&(self)->fBase, visit))
#define TJSMarkArray_VisitAt(self, ix, visit) ((TJSObject*)TOpaqueFastArray_VisitAt(&(self)->fBase, ix, visit))
#else /*STB_PATCHES_150*/

struct TJSMarkStack_ {
	TOpaqueArray	fBase;
	slim_int		fLength;
};
typedef struct TJSMarkStack_ TJSMarkStack;

#define TJSMarkArray_Initialize(self) (TOpaqueArray_Initialize(&(self)->fBase))
#define TJSMarkArray_Finalize(self) {TOpaqueArray_Finalize(&(self)->fBase);}
#define TJSMarkArray_IsEmpty(self) (TOpaqueArray_IsEmpty(&(self)->fBase))
#define TJSMarkArray_Length(self) (TOpaqueArray_Length(&(self)->fBase))
#define TJSMarkArray_Append(self,item) (TOpaqueArray_Append(&(self)->fBase,(slim_opaque)(item)))
#define TJSMarkArray_RemoveLast(self) (TOpaqueArray_RemoveLast(&(self)->fBase))
#define TJSMarkArray_GetItem(self,index) ((TJSObject)TOpaqueArray_GetItem(&(self)->fBase,(index)))
#define TJSMarkArray_SetItem(self,index,item) (TOpaqueArray_SetItem(&(self)->fBase,(index),(slim_opaque)(item)))
#define TJSMarkArray_BeginVisit(self, ix, visit) (TOpaqueArray_BeginVisit(&(self)->fBase, ix, visit))
#define TJSMarkArray_EndVisit(self, visit) (TOpaqueArray_EndVisit(&(self)->fBase, visit))
#define TJSMarkArray_VisitAt(self, ix, visit) ((TJSObject*)TOpaqueArray_VisitAt(&(self)->fBase, ix, visit))

#endif /*STB_PATCHES_150*/

#define TJSMarkStack_Length(self) ((self)->fLength)

/* cache */

struct TJSBindHit_ {
	iTJSBind fiBind;
	slim_pix fBind;
};
typedef struct TJSBindHit_ TJSBindHit;

struct TJSBindMiss_ {
	TJSObject fObject;
	TFixedString fID;
};
typedef struct TJSBindMiss_ TJSBindMiss;

/* API */

#define TJSObject_Lock(classe,obj) (TJSObjectList_LockItem(&(classe)->fObjList, (obj)))
#define TJSObject_Unlock(classe,obj) (TJSObjectList_UnlockItem(&(classe)->fObjList, (obj)))
#define TJSObject_Locate(classe,obj) (TJSObjectList_LocateItem(&(classe)->fObjList, (obj)))
#define TJSObject_Unlocate(classe,obj) (TJSObjectList_UnlocateItem(&(classe)->fObjList, (obj)))

#define iTJSBind_IsDeleted(iself) ((iself)->fAttribute & JS_A_DELETED)
#define iTJSBind_IsDontEnum(iself) ((iself)->fAttribute & JS_A_DONTENUM)
#define iTJSBind_ShallowCopy(dst, src) (*((iTJSBind*)(dst)) = *((iTJSBind*)(src)))



#define TJSObject_GCLock(classe,obj) (TJSObject_GCUse((classe),(obj), 1))
#define TJSObject_GCUnlock(classe,obj) (TJSObject_GCUse((classe),(obj), -1))
#define iTJSObject_Value(iobj) (&(iobj)->fValue)
#define iTJSObject_SetPrototype(iself, prototype) ((iself)->fPrototype = (prototype))
#define iTJSObject_Prototype(iself) ((iself)->fPrototype)
#define iTJSObject_SetClass(iself, classe) ((iself)->fClass = (classe))
#define iTJSObject_Class(iself) ((iself)->fClass)
#define iTJSObject_Scope(iself) ((iself)->fScope)
#define iTJSObject_SetColor(iself, color) {(iself)->fColor = (slim_char)color;}
#define TJSObject_Equal(classe,self,obj) ((self) == (obj))
#define TJSObject_IsFunction(classe,obj) (TJSObject_Class((classe),(obj))->fCall != slim_nil)

SLIM_END_C_LINKAGE
#endif
