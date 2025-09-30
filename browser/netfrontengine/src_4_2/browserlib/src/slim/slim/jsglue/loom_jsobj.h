/*
	loom_jsobj.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_OBJ_H
#define LOOM_JS_OBJ_H

SLIM_BEGIN_C_LINKAGE

/* Loom expansion */

struct jsFCellObjectObjectX_ {
    jsFCellObject b;
};
typedef struct jsFCellObjectObjectX_ jsFCellObjectObjectX;

struct jsFCellObjectObjectF_ {
	jsFCellObjectObjectX b;
	slim_handle fDelayedFuncItemHandle; /* handle to TJSDelayCCodeObjectContext */
};
typedef struct jsFCellObjectObjectF_ jsFCellObjectObjectF;

struct jsFCellFunctionProgressiveFX_ {
    jsFCellFunctionProgressiveF b;
    sii_opaque fUserData;
    jsframe_userdata_delete_proc fDeleteProc;
	sii_wchar *fFuncName;
	sii_int fFuncNameLen;
};
typedef struct jsFCellFunctionProgressiveFX_ jsFCellFunctionProgressiveFX;

struct iTJSObject_ {
	union {
		jsFCellObject CellObject;
		jsFCellObjectObjectX CellObjectObject;
		jsFCellObjectObjectF CellObjectObjectF;
		jsFCellFunction CellFunction;
		jsFCellFunctionLambda CellFunctionLambda;
		jsFCellFunctionNative CellFunctionNative;
		jsFCellFunctionProgressive CellFunctionProgressive;
		jsFCellFunctionProgressiveFX CellFunctionProgressiveFX;
	} u;
    TJSValue fValue;	/* wrapper object */
	slim_opaque fScope;	/* scope chain */
    TJSObjectClass *fClass;
	void            *fUserData2;
	slim_pix	hbbtvwindowpix;
	slim_handle fObjectValue;
	TJSObject fPrev; /* object list for GC */
	TJSObject fNext; /* object list for GC */
	slim_int fGCLockCount; /* lock counter */
	slim_short fUserData1;
	slim_char fColor;
#if defined SLIM_CONFIG_USE_WEBGL | defined SLIM_CONFIG_USE_TYPEDARRAYS
	slim_handle fGLValue; /* to store value of webGl object's */
#endif
#ifdef SLIM_CONFIG_DEBUG
	TFixedString fDebugObjectName;
#endif
};

/* gClass */
extern SII_ROM jsFObjectClass JSObject_gClass;
extern SII_ROM jsFObjectClass JSObjectObject_gClass;
extern SII_ROM jsFObjectClass JSDormantObject_gClass;
extern SII_ROM jsFObjectClass TDOMObj_DOMObj_gClass;
extern SII_ROM jsFObjectClass TDOMObj_ProtoObj_gClass;
extern SII_ROM jsFObjectClass TDOMObj_WindowProtoObj_gClass;
extern SII_ROM jsFObjectClass TDOMObj_ClassObj_gClass;
extern SII_ROM jsFObjectClass TRedirectObj_gClass;
extern SII_ROM jsFObjectClass TJSCCodeObject_gClass;
extern SII_ROM jsFObjectClass jsFCellFunctionProgressiveFX_gClass;
extern SII_ROM jsFObjectClass TDOMObj_DOMEventObj_gClass;
extern SII_ROM jsFObjectClass jsFCellWindowGlobal_gClass;
#define jsFCellObject_BelongsToJSObjectClass_(self) jsFCellObject_BelongsToClass(self, &JSObject_gClass)
#define jsFCellObject_BelongsToJSDormantObjectClass_(self) jsFCellObject_BelongsToClass(self, &JSDormantObject_gClass)
#define jsFCellObject_BelongsToDomObjectClass_(self) jsFCellObject_BelongsToClass(self, &TDOMObj_DOMObj_gClass)
#define jsFCellObject_BelongsToDomClassClass_(self) jsFCellObject_BelongsToClass(self, &TDOMObj_ClassObj_gClass)
#define jsFCellObject_BelongsToDomPrototypeClass_(self) jsFCellObject_BelongsToClass(self, &TDOMObj_ProtoObj_gClass)
#define jsFCellObject_BelongsToDomWindowPrototypeClass_(self) jsFCellObject_BelongsToClass(self, &TDOMObj_WindowProtoObj_gClass)
#define jsFCellObject_MatchesRedirectObjClass_(self) jsFCellObject_MatchesClass(self, &TRedirectObj_gClass)
#define jsFCellObject_BelongsToCCodeObjectClass_(self) jsFCellObject_BelongsToClass(self, &TJSCCodeObject_gClass)
#define jsFCellObject_BelongsToFunctionProgressiveFXClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellFunctionProgressiveFX_gClass)
#define jsFCellObject_MatchesDOMEventObjClass_(self) jsFCellObject_MatchesClass(self, &TDOMObj_DOMEventObj_gClass)
#define jsFCellObject_MatchesWindowGlobalClass_(self) jsFCellObject_MatchesClass(self, &jsFCellWindowGlobal_gClass)
#define jsFCellObject_BelongsToJSObjectClass(self) jsFCellObject_BelongsToJSObjectClass_(self)
#define jsFCellObject_BelongsToJSDormantObjectClass(self) jsFCellObject_BelongsToJSDormantObjectClass_(self)
#define jsFCellObject_BelongsToDomObjectClass(self) jsFCellObject_BelongsToDomObjectClass_(self)
#define jsFCellObject_BelongsToDomClassClass(self) jsFCellObject_BelongsToDomClassClass_(self)
#define jsFCellObject_BelongsToDomPrototypeClass(self) jsFCellObject_BelongsToDomPrototypeClass_(self)
#define jsFCellObject_BelongsToDomWindowPrototypeClass(self) jsFCellObject_BelongsToDomWindowPrototypeClass_(self)
#define jsFCellObject_MatchesRedirectObjClass(self) jsFCellObject_MatchesRedirectObjClass_(self)
#define jsFCellObject_BelongsToCCodeObjectClass(self) jsFCellObject_BelongsToCCodeObjectClass_(self)
#define jsFCellObject_BelongsToFunctionProgressiveFXClass(self) jsFCellObject_BelongsToFunctionProgressiveFXClass_(self)
#define jsFCellObject_MatchesDOMEventObjClass(self) jsFCellObject_MatchesDOMEventObjClass_(self)
#define jsFCellObject_MatchesWindowGlobalClass(self) jsFCellObject_MatchesWindowGlobalClass_(self)
#define jsFCellObject_IsDOMObjX(iobj) (jsFCellObject_BelongsToDomObjectClass(iobj) || jsFCellObject_MatchesWindowGlobalClass(iobj) || jsFCellObject_MatchesRedirectObjClass(iobj))
slim_bool jsbFObject_SearchGetSetSpecialCase(jsbFObject *self);

/* gVTable */
extern SII_ROM jsFCellObject_vtbl JSDormantObject_gVTable;

/* TJSObject */
#define iTJSObject_CellObject(self) (&(self)->u.CellObject)
#define iTJSObject_Cell(self) (&(self)->u.CellObject.b)
slim_int iTJSObject_GCLockCount(iTJSObject *self);
slim_opaque iTJSObject_GetBind(iTJSObject *self);
slim_pix iTJSObject_GetBindPix(iTJSObject *self);
void iTJSObject_GetBindAndBindPix(iTJSObject *self, slim_opaque *out_bind, slim_pix *out_pix);
void iTJSObject_GetBindAndInterface(iTJSObject *self, slim_opaque *out_bind, slim_int *out_interface);
slim_int iTJSObject_GetInterface(iTJSObject *self);
slim_pix iTJSObject_GetWindowPix(iTJSObject *self);
void iTJSObject_GetBindAndBindPixAndWindowPix(iTJSObject *self, slim_opaque *out_bind, slim_pix *out_pix1, slim_pix *out_pix2);
void iTJSObject_SetBind(iTJSObject *self, slim_opaque in_bind);
void iTJSObject_SetBindPix(iTJSObject *self, slim_pix in_bind_pix);
void iTJSObject_SetClass(iTJSObject *self, TJSObjectClass *in_class);
void iTJSObject_SetInterface(iTJSObject *self, slim_int in_interface);
void iTJSObject_SetPrototype(iTJSObject *self, TJSObject in_prototype);
void iTJSObject_SetWindowPix(iTJSObject *self, slim_pix in_window_pix);
void iTJSObject_SetYoung(iTJSObject *self, slim_int in_gen);
slim_int iTJSObject_Young(iTJSObject *self);
slim_int TJSObject_ApplyOperator(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, jsFValue *out_value);
slim_int TJSObject_CanPut(TJSThread in_thrd, TJSObject self, jsbFString *in_prop, TJSCanPutInfo *out_canput);
TJSObjectClass* TJSObject_Class(TJSClass *in_class, TJSObject self);
slim_int TJSObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_bool TJSObject_Delete(TJSThread in_thrd, TJSObject self, TFixedString in_prop);
slim_int TJSObject_Enumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
slim_bool TJSCell_GCLock(TJSClass *in_class, TJSCell self);
#define TJSObject_GCLock(in_class, self) (TJSCell_GCLock((in_class), iTJSObject_Cell(self)))
void TJSCell_GCUnlock(TJSClass *in_class, TJSCell self);
#define TJSObject_GCUnlock(in_class, self) (TJSCell_GCUnlock((in_class), iTJSObject_Cell(self)))
slim_bool TJSObject_Get(TJSThread self, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, jsFValue *out_v);
slim_bool TJSObject_HasProperty(TJSThread self, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_bool TJSObject_InvokeCanPut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSObject_InvokeDefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSObject_InvokeDefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);
slim_bool TJSObject_InvokeDelete(TJSThread in_thrd, TJSObject self, TFixedString in_prop);
slim_bool TJSObject_InvokeGet(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, jsFValue *out_v);
slim_bool TJSObject_InvokeGetSSW(TJSThread in_thrd, TJSObject self, sii_wchar *in_s, sii_int in_len, slim_int in_flag, jsFValue *out_v);
slim_bool TJSObject_InvokeGetSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsFValue *out_v);
slim_bool TJSObject_InvokeHasProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_attr);
slim_bool TJSObject_InvokeGetRefSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsbFString **out_name, jsFPropertyRef_EError *out_err, jsFPropertyRef *out_propref);
slim_bool TJSObject_Put(TJSThread in_thrd, TJSObject self, TFixedString in_prop, jsFValue *in_v, slim_int in_attr);
slim_bool TJSObject_PutDelayCCodeObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCCodeObject *in_obj, slim_int in_size);
slim_bool TJSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, jsFValue *in_v, slim_int in_attr);
slim_bool TJSObject_PutSSW(TJSThread in_thrd, TJSObject self, sii_wchar *in_s, sii_int in_l, jsFValue *in_v, slim_int in_attr);
slim_bool TJSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr);
void TJSObject_SetClass(TJSClass *in_class, TJSObject self, TJSObjectClass *in_obj_class);
void TJSObject_SetPrototype(TJSClass *in_class, TJSObject self, TJSObject in_prototype);
void TJSObject_SetValue(TJSClass *in_class, TJSObject self, TJSValue *in_v);
void TJSObject_Value(TJSClass *in_class, TJSObject self, TJSValue *out_v);
TJSObject JSObject_New(TJSThread in_thrd, slim_int in_state); /* in_state: SLIM_JSGC_GEN_TEMPORARY, SLIM_JSGC_GEN_PERMANENT */
TJSObject JSObject_NewX(TJSClass *in_class, jsbFHostContext *in_context);
#define iTJSObject_SetBase(self, base) ((self)->fBase = (slim_opaque)(base))
#define iTJSObject_Base(self) ((self)->fBase)
#define iTJSObject_Value(iobj) (&(iobj)->fValue)

#ifdef SLIM_CONFIG_DEBUG
slim_bool TJSObject_InvokePutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, jsFValue *in_v);
slim_bool TJSObject_InvokePutX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, jsFValue *in_v, slim_int in_attr);
slim_bool TJSObject_InvokePutXSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsFValue *in_value, slim_int in_attr);
iTJSObject* TJSObject_Locate(TJSClass *in_class, TJSObject self);
iTJSObject* TJSObject_Lock(TJSClass *in_class, TJSObject self);
slim_char* TJSObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len);
void TJSObject_Unlocate(TJSClass *in_class, TJSObject self);
void TJSObject_Unlock(TJSClass *in_class, TJSObject self);
slim_bool TJSObject_IsChained(TJSObject in_obj);
#else /* else SLIM_CONFIG_DEBUG */
#define TJSObject_InvokePutSS(thrd, self, s, l, v)	(TJSObject_PutSS((thrd), (self), (s), (l), (v), JS_A_NORMAL))
#define TJSObject_InvokePutX						(TJSObject_Put)
#define TJSObject_InvokePutXSS						(TJSObject_PutSS)
#define TJSObject_Lock(jsclass, self)				((iTJSObject*)self)
#define TJSObject_Locate(jsclass, self)				((iTJSObject*)self)
#define TJSObject_TypeofProc(jsclass, self, len)	(slim_nil)
#define TJSObject_Unlocate(jsclass, self)			{}
#define TJSObject_Unlock(jsclass, self)				{}
#define TJSObject_IsChained(obj)					((obj)->fPrev != slim_nil)
#endif /* end SLIM_CONFIG_DEBUG */

/* JSObject */
#define JSObject__ValueVTable jsFCellObject__ValueVTable

#define JSObject__CountChildCells jsFCellObject__CountChildCells

#define JSObject__GetNthField jsFCellObject__GetNthField

#define JSObject__GetOwnRef jsFCellObject__GetOwnRef

#define JSObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define JSObject__DefaultValue jsFCellObject__DefaultValue

#define JSObject__Construct jsFCellObject__Construct

#define JSObject__Call jsFCellObject__Call

#define JSObject__ExecProgress jsFCellObject__ExecProgress

#define JSObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define JSObject__HasInstance jsFCellObject__HasInstance

#define JSObject__GetEqValue jsFCellObject__GetEqValue

void JSObject__Tidy(jsFCell *self, jsFGlobalState *in_gs);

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

#define TJSMarkStack_Length(self) ((self)->fLength)

#define SLIM_JSGC_COLOR_WHITE (0)
#define SLIM_JSGC_COLOR_GRAY (1)
#define SLIM_JSGC_COLOR_BLACK (1)

#define iTJSObject_SetColor(iself, color) {(iself)->fColor = (slim_char)color;}

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_OBJ_H */
