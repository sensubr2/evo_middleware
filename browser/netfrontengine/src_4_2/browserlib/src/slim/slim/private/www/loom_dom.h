/*
	loom_dom.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM_H_PRIVATE
#define SLIM_LOOM_DOM_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM

#include <slim/private/token/htel.h>
#include <slim/private/token/domfeature.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/miglue.h>
#include <slim/private/token/dom1a.h>
#endif /* SLIM_CONFIG_USE_MEDIA */
#include <jsb/jsbinding.h>
#include <jsb/jsbinding_glue_util.h>
#include <sii/js.h>
#include <sii/encode.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

/*                        */
/* JavaScript-DOM binding */
/*                        */

enum {
	SLIM_DOM_PARENT,
	SLIM_DOM_FIRST_CHILD,
	SLIM_DOM_LAST_CHILD,
	SLIM_DOM_NEXT_SIBLING,
	SLIM_DOM_PREV_SIBLING,
	SLIM_DOM_NEXT_NODE,
	SLIM_DOM_PREV_NODE,
	SLIM_DOM_DIRECTIONS
};

/* data manipulations */
#define TDOMObj_Nil					slim_nil
#define TDOMObj_IsNil(obj)			((obj) == slim_nil)
#define TDOMObj_IsEqual(obj,other)	((obj) == (other))
#define TDOMObj_Lock(classe,obj)		TJSObject_Lock((classe), (obj))
#define TDOMObj_Unlock(classe,obj)		TJSObject_Unlock((classe), (obj))
#define TDOMObj_Locate(classe,obj)		TJSObject_Locate((classe), (obj))
#define TDOMObj_Unlocate(classe,obj)	TJSObject_Unlocate((classe), (obj))
#define TDOMObj_GCLock(classe,obj)		TJSObject_GCLock((classe), (obj))
#define TDOMObj_GCUnlock(classe,obj)	TJSObject_GCUnlock((classe), (obj))
#define TDOMObj_SetGCGray(classe, obj, gs) TJSObject_SetGCGray((classe), (obj), (gs))
#define TDOMObj_ResetClass(classe, obj, final) TJSObject_ResetClass((classe), (obj), (final))
#define TDOMObj_SetClass(classe, obj, objclass) TJSObject_SetClass((classe), (obj), (objclass))
#define TDOMObj_Class(classe, obj) (TJSObject_Class((classe), (obj)))
#define TDOMObj_SetJSValue(classe, obj, vp) (TJSObject_SetValue((classe),(obj),(vp)))
#define TDOMObj_JSValue(classe, obj, vp) (TJSObject_Value((classe),(obj),(vp)))
#define iTDOMObj_JSValue(obj) (iTJSObject_Value(obj))
#define TDOMObj_SetPrototype(classe, obj, prototype) (TJSObject_SetPrototype((classe), (obj), (prototype)))
#define iTDOMObj_SetClass(iobj, classe) (iTJSObject_SetClass((iobj), (classe)))
#define iTDOMObj_SetPrototype(iobj, prototype) (iTJSObject_SetPrototype((iobj), (prototype)))

#define iTDOMObj_CellObject(iobj) (iTJSObject_CellObject(iobj))
#define iTDOMObj_IsDOMObjX(iobj) (jsFCellObject_IsDOMObjX(iTJSObject_CellObject(iobj)))
#define iTDOMObj_IsClassObj(iobj) (jsFCellObject_BelongsToDomClassClass(iTJSObject_CellObject(iobj)))
#define iTDOMObj_IsProtoObj(iobj) (jsFCellObject_BelongsToDomPrototypeClass(iTJSObject_CellObject(iobj)))
#define iTDOMObj_IsRedirectObj(iobj) (jsFCellObject_MatchesRedirectObjClass(iTJSObject_CellObject(iobj)))
#define iTDOMObj_IsDormantObjX(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_DORMANT)
#define iTDOMObj_CheckGetBind(iobj) (iTDOMObj_IsDOMObjX(iobj) || iTDOMObj_IsClassObj(iobj) || iTDOMObj_IsProtoObj(iobj) || iTDOMObj_IsRedirectObj(iobj))
#define iTDOMObj_CheckGetBindPix(iobj) (iTDOMObj_CheckGetBind(iobj))
#define iTDOMObj_CheckGetInterface(iobj) (iTDOMObj_CheckGetBind(iobj) || iTDOMObj_IsDormantObjX(iobj))
#define iTDOMObj_CheckGetWindowPix(iobj) (iTDOMObj_CheckGetBind(iobj) || iTDOMObj_IsDormantObjX(iobj))

#define iTDOMObj_SetInterface(iobj, iftype)	(iTJSObject_SetInterface((iobj), (iftype)))
#define iTDOMObj_GetInterface(iobj)			(iTJSObject_GetInterface(iobj))
#define iTDOMObj_SetBind(iobj, dom)			(iTJSObject_SetBind((iobj), (slim_opaque)(dom)))
#define iTDOMObj_GetBind(iobj)				((TDOMBind*)(iTJSObject_GetBind(iobj)))
/* we assume sizeof(*), sizeof(slim_pix) <= sizeof(slim_int) */
/* in case method object, do not SetBindPix, becauce it will over write JavaScript managment info */
#define iTDOMObj_SetBindPix(iobj, pix)		(iTJSObject_SetBindPix((iobj), (pix)))
#define iTDOMObj_GetBindPix(iobj)			(iTJSObject_GetBindPix(iobj))
#define iTDOMObj_GetBindAndBindPix(iobj, bind, pix)	(iTJSObject_GetBindAndBindPix((iobj), (bind), (pix)))
#define iTDOMObj_GetBindAndInterface(iobj, bind, iftype)	(iTJSObject_GetBindAndInterface((iobj), (bind), (iftype)))
#define iTDOMObj_SetWindowPix(iobj, pix)	(iTJSObject_SetWindowPix((iobj), (pix)))
#define iTDOMObj_GetWindowPix(iobj)			(iTJSObject_GetWindowPix(iobj))
#define iTDOMObj_GetBindAndBindPixAndWindowPix(iobj, bind, pix1, pix2) (iTJSObject_GetBindAndBindPixAndWindowPix((iobj), (bind), (pix1), (pix2)))

#define TDOMArgsContainer_Initialize(self)	(TLinearArray_Initialize(&(self)->fBase, sizeof(TDOMValue)))
void TDOMArgsContainer_Finalize(TScriptEngineClass *in_engine_class, TDOMArgsContainer *self);
#define TDOMArgsContainer_Length(self)		(TLinearArray_Length(&(self)->fBase))
#define TDOMArgsContainer_LocateItem(self,i)	((TDOMValue*)TLinearArray_LocateItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_UnlocateItem(self,i)	(TLinearArray_UnlocateItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_LockItem(self,i)		((TDOMValue*)TLinearArray_LockItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_UnlockItem(self,i)	(TLinearArray_UnlockItem(&(self)->fBase, (i)))
slim_int TDOMArgsContainer_Append(TScriptEngine in_engine, TDOMArgsContainer *self, TDOMValue *in_value);
#define TDOMArgsContainer_BeginVisit(self,ix,visit) (TLinearArray_BeginVisit(&(self)->fBase,(ix),(visit)))
#define TDOMArgsContainer_EndVisit(self,visit)		(TLinearArray_EndVisit(&(self)->fBase,(visit)))
#define TDOMArgsContainer_VisitAt(self,ix,visit)	(TLinearArray_VisitAt(&(self)->fBase,(ix),(visit)))

slim_int TDOMArgs_Length(TDOMArgs *self);
/* #define TDOMArgs_LockItem(arg,i)			TJSRegArray_LockItem((arg),(i)) */ /* be obsolete */
/* #define TDOMArgs_UnlockItem(arg,i)			TJSRegArray_UnlockItem((arg),(i)) */ /* be obsolete */
/* #define TDOMArgs_LocateItem(arg,i)			TJSRegArray_LocateItem((arg),(i)) */ /* be obsolete */
/* #define TDOMArgs_UnlocateItem(arg,i)		TJSRegArray_UnlocateItem((arg),(i)) */ /* be obsolete */
void TDOMArgs_Display(TDOMArgs *self);
TJSString TDOMArgs_ToString(TScriptEngine in_engine,TDOMArgs *self, slim_int in_i);
TJSString TDOMArgs_ToStringDefaultSS(TScriptEngine in_engine,TDOMArgs *self, slim_int in_i, slim_char *in_str, slim_int in_len);
slim_bool TDOMArgs_ToBoolean(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i);
slim_int TDOMArgs_GetDOMObj(TDOMArgs *self, slim_int in_i, TDOMObj *out_obj);
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
slim_int TDOMArgs_GetDOMObjAfterToString(TDOMArgs *self, slim_int in_i,slim_int in_obji, TDOMObj *out_obj);
void TDOMArgs_GetItemAfterToString(TDOMArgs *self, slim_int in_index, slim_int in_obji,TDOMValue *out_value);
#endif
slim_bool TDOMArgs_GetDOMString(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i, TDOMString *out_uri);
slim_bool TDOMArgs_ToNumber(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_int *out_n);
slim_bool TDOMArgs_ToDouble(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_double *out_n, slim_bool *out_finite);
#define TDOMArgs_Move(dst,src)				((*(TDOMArgs*)(dst)) = (*(TDOMArgs*)(src)))
void TDOMArgs_GetItem(TDOMArgs *self, slim_int in_index, TDOMValue *out_value);
void TDOMArgs_SetItem(TDOMArgs *self, slim_int in_index, TDOMValue *inout_value);

slim_bool TDOMValue_IsTrue(TDOMValue *self);
slim_bool TDOMValue_IsFalse(TDOMValue *self);
slim_bool TDOMValue_SetInt(TScriptEngine in_engine, TDOMValue *self, slim_int in_int); /* ugh!; change (add argument, void to slim_bool) */
slim_int TDOMValue_GetInt(TDOMValue *self);
slim_bool TDOMValue_IsInt(TDOMValue *self);
slim_bool TDOMValue_SetDouble(TScriptEngine in_engine, TDOMValue *self, slim_double in_double); /* ugh!; change (add argument, void to slim_bool) */
slim_double TDOMValue_GetDouble(TDOMValue *self);
slim_bool TDOMValue_IsDouble(TDOMValue *self);
slim_bool TDOMValue_SetWord(TScriptEngine in_engine, TDOMValue *self, slim_word in_word); /* ugh!; change (add argument, void to slim_bool) */
slim_bool TDOMValue_IsFinite(TDOMValue *self);
/* TJSClass* TDOMValue_GetObjClass(TDOMValue *self); */ /* be obsolete */
slim_bool TDOMValue_IsFObj(TDOMValue *self);
slim_bool TDOMValue_SetDOMString(TScriptEngine in_engine, TDOMValue *self, TDOMString in_str); /* ugh!; change (add argument, void to slim_bool) */
/* TJSString TDOMValue_GetDOMString(TDOMValue *self); */ /* be obsolete */
slim_bool TDOMValue_SetNewDOMString(TScriptEngine in_engine, TDOMValue *self, TDOMString in_str); /* ugh!; change (add argument, void to slim_bool) */
slim_bool TDOMValue_SetUTF16TS(TScriptEngine in_engine, TDOMValue *self, TSharedStringUTF16 in_str);
sii_wchar * TDOMValue_GetStringBuffer(TScriptEngine in_engine, TDOMValue *self, sii_int *out_len);
void TDOMValue_SetUndefined(TDOMValue *self);
slim_bool TDOMValue_IsUndefined(TDOMValue *self);
/* slim_bool TDOMValue_SetUserData(TDOMValue *self, slim_opaque in_data); */ /* be obsolete */
/* slim_opaque TDOMValue_UserData(TDOMValue *self); */ /* be obsolete */
slim_bool TDOMValue_NeedGCLock(TDOMValue *self);
TJSCell TDOMValue_GetCell(TDOMValue *self);
void TDOMValue_LocalMark(TDOMValue *self);
slim_bool TDOMValue_GCLock(TScriptEngineClass *in_class, TDOMValue *self);
void TDOMValue_GCUnlock(TScriptEngineClass *in_class, TDOMValue *self);

TJSString TDOMValue_MakeDOMString(TScriptEngine in_engine, TDOMValue *self); /* change (add argument) */
TJSString TDOMValue_ToDOMString(TScriptEngine in_engine, TDOMValue *self); /* change (add argument) */
slim_bool TDOMValue_ToBoolean(TDOMValue *self);
slim_bool TDOMValue_ToInt32(TDOMValue *self, TScriptEngine in_engine, slim_int *out_val);
slim_double TDOMValue_ToDouble(TDOMValue *self);
slim_bool TDOMValue_ToNumber(TDOMValue *self, TScriptEngine in_engine, TDOMValue *out_value);
TJSObject TDOMValue_FObj(TDOMValue *self); /* ugh!; */
slim_bool TDOMValue_DeleteNewDOMString(TDOMValue *self);

slim_bool TDOMValue_SetReservedForFutureUse(TScriptEngine in_engine, TDOMValue *self); /* ugh!; change (change argument, void to slim_bool) */
void TDOMValue_Delete(TDOMValue *self); /* Loom expansion */
slim_bool TDOMValue_Use(TDOMValue *self, TDOMValue *out_item); /* Loom expansion */
slim_bool TDOMValue_SetTime(TScriptEngine in_engine, TDOMValue *self, slim_bool in_bool, slim_time *in_time); /* Loom expansion */

#ifdef SLIM_CONFIG_DEBUG
void TDOMValue_SetNull(TDOMValue *self);
slim_bool TDOMValue_IsNull(TDOMValue *self);
void TDOMValue_SetBool(TDOMValue *self,slim_bool in_bool);
slim_bool TDOMValue_GetBool(TDOMValue *self);
slim_bool TDOMValue_IsBool(TDOMValue *self);
void TDOMValue_SetNaN(TDOMValue *self);
void TDOMValue_SetPositiveInfinity(TDOMValue *self);
slim_bool TDOMValue_IsNumber(TDOMValue *self);
void TDOMValue_SetObj(TDOMValue *self, TJSClass *in_class, TJSObject in_obj);
TJSObject TDOMValue_GetObj(TDOMValue *self);
slim_bool TDOMValue_IsObj(TDOMValue *self);
slim_bool TDOMValue_IsDOMString(TDOMValue *self);
#else /* else SLIM_CONFIG_DEBUG */
#define TDOMValue_SetNull(self)					(*((jsFValue*)(self)) = jsFValue_ValueOfNull())
#define TDOMValue_IsNull(self)					(jsFValue_IsNull(*((jsFValue*)(self))))
#define TDOMValue_SetBool(self, b)				(*((jsFValue*)(self)) = jsFValue_IDLBoolToValue((sii_bool)(b)))
#define TDOMValue_GetBool(self)					(jsFValue_GetIDLBool(*((jsFValue*)(self))))
#define TDOMValue_IsBool(self)					(jsFValue_IsBoolean(*((jsFValue*)(self))))
#define TDOMValue_SetPositiveInfinity(self)		(*((jsFValue*)(self)) = jsFValue_ValueOfNumberPositiveInfinity())
#define TDOMValue_SetNaN(self)					(*((jsFValue*)(self)) = jsFValue_ValueOfNumberNaN())
#define TDOMValue_IsNumber(self)				(jsFValue_IsNumber(*((jsFValue*)(self))))
#define TDOMValue_SetObj(self, jsclass, obj)	(*((jsFValue*)(self)) = jsFValue_ValueOfObject((sii_reint_cast(jsFCellObject *, (obj)))))
#define TDOMValue_GetObj(self)					((TJSObject)jsFValue_GetObject(*((jsFValue*)(self))))
#define TDOMValue_IsObj(self)					(jsFValue_IsObject(*((jsFValue*)(self))))
#define TDOMValue_IsDOMString(self)				(jsFValue_IsString(*((jsFValue*)(self))))
#endif /* end SLIM_CONFIG_DEBUG */

#ifdef SLIM_CONFIG_USE_HBBTV
  /* 14-Jul-2011 by M. Folgmann */
  /* bugfix for error #0277196 */
  /* new macro to clear HBBTV specific properties */
  #define TDOMValue_HbbtvSetAllNull(obj)        {(obj)->fObjectValue = slim_nil; (obj)->fUserData2 = slim_nil; (obj)->hbbtvwindowpix = slim_pix_nil;}
#endif /* SLIM_CONFIG_USE_HBBTV */

#define DOMString_NewCS(s)					JSString_NewCS(s)
#define DOMString_NewSS(s,len)				JSString_NewSS((s),(len))
#define DOMString_NewTS(str)				JSString_NewTS(str)
#define DOMString_NewFS(s)					JSString_NewFS(s)
#define DOMString_NewUS(s)					JSString_NewUS(s)
#define DOMString_NewDS(s)					JSString_NewJS(s)
#define DOMString_DelegateSS(s,len)		JSString_DelegateSS(s,len)
#define TDOMString_Delete(str)				TJSString_Delete(str)
#define TDOMString_Lock(str)				TJSString_Lock(str)
#define TDOMString_Unlock(str)				TJSString_Unlock(str)
#define TDOMString_Locate(str)				TJSString_Locate(str)
#define TDOMString_Unlocate(str)			TJSString_Unlocate(str)
#define TDOMString_Length(str)				TJSString_Length(str)
#define	TDOMString_IEqualCS(str,s)			TJSString_IEqualCS((str),(s))
#define	TDOMString_EqualCS(str,s)			TJSString_EqualCS((str),(s))
#define	TDOMString_EqualDS(str1,str2)		TJSString_EqualJS((str1),(str2))
#define TDOMString_StartFormat(str,cookie)	TJSString_StartFormat((str),(cookie))
#define TDOMString_FormatCS(str,cookie,s)	TJSString_FormatCS((str),(cookie),(s))
#define TDOMString_FormatSS(str,cookie,s,len)	TJSString_FormatSS((str),(cookie),(s),(len))
#define TDOMString_FormatFS(str,cookie,fs)	TJSString_FormatFS((str),(cookie),(fs))
#define TDOMString_FormatInt(str,cookie,s)	TJSString_FormatInt((str),(cookie),(s))
#define TDOMString_FormatChar(str,cookie,c)	TJSString_FormatChar((str),(cookie),(c))
#define TDOMString_EndFormat(str,cookie)	TJSString_EndFormat((str),(cookie))
/*#define TDOMString_FormatTDOMValue(str,cookie,val)	TJSString_FormatTJSValue((str),(cookie),(val))*/ /* rename */
#define TDOMString_FormatTDOMValue(engine,str,cookie,val)	TJSString_FormatjsFValue((engine),(str),(cookie),(val))

/* methods */
#define TScriptEngineContext_ContextObject(context) (TJSContext_ContextObject(context))
#define TScriptEngineClass_GetBindClass(classe)	((TDOMBindClass*)JS_UserData(classe))
#define TScriptEngineClass_RemoveObject(in_class, in_obj) TJSObjectSet_RemoveObject((in_class), (in_obj))
#define TScriptEngine_CharSet(self) (TJSThread_CharSet(self))
#define TScriptEngine_SIICharSet(self) (TJSThread_SIICharSet(self))
#define TScriptEngineContext_GetBind(self)	((TDOMBind*)TJSContext_UserData(self))
#define TScriptEngine_GetBind(self)			TScriptEngineContext_GetBind(TScriptEngine_GetContext(self))
#define TScriptEngine_DefaultTypeofProc		TJSObject_TypeofProc
#define TScriptEngine_DefaultGet			TJSObject_Get
#define TScriptEngine_DefaultPut			TJSObject_Put
#define TScriptEngine_DefaultCanPut			TJSObject_CanPut
#define TScriptEngine_DefaultHasProperty	TJSObject_HasProperty
#define TScriptEngine_DefaultDelete			TJSObject_Delete
#define TScriptEngine_DefaultDefaultValue	TJSObject_DefaultValue
#define TScriptEngine_DefaultEnumerate		TJSObject_Enumerate
#define TScriptEngine_DefaultFinalize		TJSObject_Finalize
#define slim_dom_apply_operator_proc js_apply_operator_proc
#define TScriptEngine_DefaultApplyOperator TJSObject_ApplyOperator
#define TScriptEngine_DefaultDefineGetterSetter TJSObjectObject_DefineGetterSetter
/* Loom expansion */
#define TScriptEngine_ErrorCheck(self) TJSThread_ErrorCheck((self))

#define TScriptEngine_InvokeGet				TJSObject_InvokeGet
#define TScriptEngine_InvokePutX			TJSObject_InvokePutX
#define TScriptEngine_InvokePut				TJSObject_InvokePut
#define TScriptEngine_InvokeCanPut			TJSObject_InvokeCanPut
#define TScriptEngine_InvokeHasProperty		TJSObject_InvokeHasProperty
#define TScriptEngine_InvokeGetRefSS		TJSObject_InvokeGetRefSS
#define TScriptEngine_InvokeDelete			TJSObject_InvokeDelete
#define TScriptEngine_InvokeDefaultValue	TJSObject_InvokeDefaultValue
#define TScriptEngine_InvokeEnumerate		TJSObject_InvokeEnumerate
#define TScriptEngine_InvokeFinalize		TJSObject_InvokeFinalize
#define TScriptEngine_InvokeApplyOperator	TJSObject_InvokeApplyOperator
#define TScriptEngine_InvokeDefineGetterSetter	TJSObject_InvokeDefineGetterSetter

#define TScriptEngine_WouldBlock(self)				TJSThread_WouldBlock(self)
#define TScriptEngine_IOSleep(self)					TJSThread_IOSleep(self)
#define TScriptEngine_CheckBreakProgress(self)		TJSThread_CheckBreakProgress(self)
#define TScriptEngine_CheckRestartProgress(self)	TJSThread_CheckRestartProgress(self)

#define TScriptEngine_SetReturn_value(self,val)		TJSThread_ReturnSet((self),(val))
#define TScriptEngine_SetReturn_null(self)			TJSThread_ReturnSetNull(self)
#define TScriptEngine_SetReturn_void(self)			TJSThread_ReturnSetUndefined(self)
#define TScriptEngine_SetReturn_boolean(self,val)	TJSThread_ReturnSetBool((self),(val))
#define TScriptEngine_SetReturn_obj(self,val)		TJSThread_ReturnSetObj((self),(val))
#define TScriptEngine_SetReturn_DOMString(self,val)	TJSThread_ReturnSetTS((self),(val))
#define TScriptEngine_SetReturn_long(self,val)		TJSThread_ReturnSetInt((self),(val))

#define TScriptEngine_SetMemoryError(self)			TJSThread_SetMemoryError(self)
#define TScriptEngine_SetFatalError(self)			TJSThread_SetFatalError(self)
#define TScriptEngine_SetEvalError(self)			TJSThread_SetEvalError(self)
#define TScriptEngine_SetRangeError(self)			TJSThread_SetRangeError(self)
#define TScriptEngine_SetReferenceError(self)		TJSThread_SetReferenceError(self)
#define TScriptEngine_SetSyntaxError(self)			TJSThread_SetSyntaxError(self)
#define TScriptEngine_SetTypeError(self)			TJSThread_SetTypeError(self)
#define TScriptEngine_SetURIError(self)				TJSThread_SetURIError(self)
#define TScriptEngine_SetError(engine)				TJSThread_SetNativeError(engine, JS_ERR_ERROR);
#define TScriptEngine_ClearMemoryError(self)			TJSThread_ClearMemoryError(self)

#define TScriptEngine_NewCCode(self,context_object,proto,ccode,info)	\
	JSCCodeObject_New((self), (context_object), JS_OBJ_PERMANENT, (proto), slim_nil, (ccode), (info))
#define TScriptEngine_GetContext(self)				TJSThread_Context(self)
#define TScriptEngine_Progress(self, maxstay)		TJSThread_Progress((self),(maxstay))
#define TScriptEngine_IsProgress(self)				TJSThread_IsProgress(self)
#define TScriptEngine_ProgressLimitTime(self)		TJSThread_ProgressLimitTime(self)
#define TScriptEngine_CheckMemoryError(self)		TJSThread_CheckMemoryError(self)
#define TScriptEngine_Class(self)					TJSThread_JSClass(self)
#define TScriptEngine_CheckSupportESMP(self)		TJSThread_CheckSupportESMP(self)
#define TScriptEngine_CheckESMPStrictReadOnly(self)	TJSThread_CheckESMPStrictReadOnly(self)
#define TScriptEngine_CheckESMPIgnoreAssignNegVal(self)	TJSThread_CheckESMPIgnoreAssignNegVal(self)
#define TDOMBind_ScriptEngineClass(self) (&(self)->fClass->fBrowser->fJavaScriptCoreClass)

#define SLIM_DOM_FRAME_USERSTATE_INIT JS_FRAME_USERSTATE_INIT
#define TScriptEngine_FrameUserState(self) (TJSThread_FrameUserState(self))
#define TScriptEngine_SetFrameUserState(self, state) (TJSThread_SetFrameUserState((self), (state)))
#define TScriptEngine_SetFrameUserData(engine, index, userdata) TJSThread_SetFrameUserData((engine), (index), (userdata))
#define TScriptEngine_FrameUserData(engine, index) TJSThread_FrameUserData(engine, index)
#define TScriptEngine_SetFrameUserDataDeleteProc(engine, proc) TJSThread_SetFrameUserDataDeleteProc((engine), (proc))

TScriptEngine ScriptEngine_NewFunc(TScriptEngineContext self, TDOMObj in_function, TDOMArgsContainer *in_argv, slim_int in_ofs);
TScriptEngine ScriptEngine_NewScript(TScriptEngineContext self, TDOMString in_script);
void TScriptEngine_Delete(TScriptEngine self);

TDOMObj TScriptEngine_NewDOMObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype);
void TDOMObj_SetUndetectable(TDOMObj self);
TDOMObj TScriptEngine_NewHeapDOMObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype);
TDOMObj TScriptEngine_NewNobindingObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype);
TDOMObj TScriptEngine_NewRedirectObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype);
TDOMObj TScriptEngine_NewClassObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype);
TDOMObj TScriptEngine_NewProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype);
TDOMObj TScriptEngine_NewExceptionProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype);
TDOMObj TScriptEngine_NewWindowProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_pix in_window_pix, slim_int in_iftype);
TDOMObj TScriptEngine_NewBoxObject(TScriptEngine in_engine, TDOMBind *in_bind, slim_int in_x, slim_int in_y, slim_int in_screen_x, slim_int in_screen_y, slim_int in_width, slim_int in_height);
void TScriptEngine_ThrowException(TScriptEngine self, slim_int in_code);
void TScriptEngine_ThrowSOPSecurityException(TScriptEngine self);
void TScriptEngine_ThrowRangeException(TScriptEngine self, TDOMBind *in_bind, slim_int in_code);
slim_bool TScriptEngine_SetNewDOMStringSS(TScriptEngine self, TDOMValue *out_val, slim_char *in_s, slim_int in_len);
slim_bool TScriptEngine_DupArgv(TScriptEngine self, TDOMArgsContainer *out_dest, TDOMArgs *in_src, slim_int in_ofs);
void TDOMObj_DeleteHeapDOMObj(TDOMObj self);
void TScriptEngine_QuickObjectCheck(TScriptEngine self, TDOMObj in_obj, slim_bool *out_is_domobj, slim_bool *out_sop_is_checked);

jsFValue jsFOwnPropertyRef__GetSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__PutSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__DeleteSecurityException(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);

/*             */
/* DOM binding */
/*             */

#define DOMBind_TreeInitialize(classe) (TTree_Initialize(&(classe)->fClassTree))
#define DOMBind_TreeFinalize(classe) (TTree_Finalize(&(classe)->fClassTree))
#define DOMBind_MakeEmpty(classe) (TTree_MakeEmpty(&(classe)->fClassTree))
#define DOMBind_Root(classe) (TTree_Root(&(classe)->fClassTree))
#define DOMBind_SetRoot(classe,pix) (TTree_SetRoot(&(classe)->fClassTree,(pix)))
#define DOMBind_ParentItem(classe,pix) (TTree_Parent(&(classe)->fClassTree,(pix)))
#define DOMBind_FirstChild(classe,pix) (TTree_FirstChild(&(classe)->fClassTree,(pix)))
#define DOMBind_LastChild(classe,pix) (TTree_LastChild(&(classe)->fClassTree,(pix)))
#define DOMBind_NextItem(classe,pix) (TTree_Next(&(classe)->fClassTree,(pix)))
#define DOMBind_PrevItem(classe,pix) (TTree_Prev(&(classe)->fClassTree,(pix)))
#define DOMBind_NewItem(classe,size) (TTree_ZeroNewItem(&(classe)->fClassTree,(size)))
#define DOMBind_ZeroNewItem(classe,size) (TTree_ZeroNewItem(&(classe)->fClassTree,(size)))
#define DOMBind_RemoveItem(classe,pix) (TTree_Remove(&(classe)->fClassTree,(pix)))
#define DOMBind_LockItem(classe,pix) (TTree_LockItem(&(classe)->fClassTree,(pix)))
#define DOMBind_UnlockItem(classe,pix) (TTree_UnlockItem(&(classe)->fClassTree,(pix)))
#define DOMBind_LocateItem(classe,pix) (TTree_LocateItem(&(classe)->fClassTree,(pix)))
#define DOMBind_UnlocateItem(classe,pix) (TTree_UnlocateItem(&(classe)->fClassTree,(pix)))
#define DOMBind_UnchainItem(classe,pix) (TTree_Unchain(&(classe)->fClassTree,(pix)))
#define DOMBind_ChainChildFirst(classe,parent,pix) (TTree_ChainChildFirst(&(classe)->fClassTree,(parent),(pix)))
#define DOMBind_ChainChildLast(classe,parent,pix) (TTree_ChainChildLast(&(classe)->fClassTree,(parent),(pix)))
#define DOMBind_ChainChildAfter(classe,parent,after,pix) (TTree_ChainChildAfter(&(classe)->fClassTree,(parent),(after),(pix)))
#define DOMBind_ChainChildBefore(classe,parent,before,pix) (TTree_ChainChildBefore(&(classe)->fClassTree,(parent),(before),(pix)))
#define DOMBind_Unchain(classe,pix) (TTree_Unchain(&(classe)->fClassTree,(pix)))
#define DOMBind_DebugOutStatistics(classe,boolean) (TTree_DebugOutStatistics(&(classe)->fClassTree,(boolean)))

slim_bool DOMBind_Initialize(TDOMBindClass *in_class, TBrowser *in_browser,
				   TDOMModules *in_modules, TNSPlugin *in_plugin, TDOMSpecialProc in_proc, TScriptEngineClass *in_engine_class);
void DOMBind_Finalize(TDOMBindClass *in_class);

#ifdef SLIM_CONFIG_DOM_DEBUG
void DOMBind_SetDebugProc(TDOMBindClass *in_class, TDOMDebugPrintfProc in_printf_proc, TDOMDebugNotifyProc in_notify_proc);
#endif
void DOMBind_UseDOMBindWindow(TDOMBindClass *in_classe, slim_pix in_window_pix, slim_int in_count);
#define DOMBind_DeleteDOMBindWindow(classe, window) (DOMBind_UseDOMBindWindow(classe, window, -1))
TDOMBind *DOMBind_WindowTargetBind(TDOMBindClass *in_class, slim_pix in_window_pix);
void DOMBind_NotifyDeletePane(TDOMBindClass *in_class, TBrowserPane *in_pane, slim_bool in_delete);
void DOMBind_QueryDeleteNode(TDOMBindClass *in_class, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_bool *out_can_delete);
void DOMBind_NotifyMutation(TDOMBindClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_tree_pix, slim_pix in_tree2_pix, slim_pix in_tree3_pix);
void TDOMBind_NotifyReplaceTextData(TDOMBind *self, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_int in_offset, slim_int in_count, slim_int in_data_len);
void DOMBind_PreProgress(TDOMBindClass *in_class);
slim_int DOMBind_PostProgress(TDOMBindClass *in_class);
slim_bool DOMBind_SetNavigatorAttr(TDOMBindClass *in_class, slim_int in_attr, slim_opaque in_value);
slim_bool DOMBind_RegisterTimer(TDOMBindClass *in_class, TDOMBindTimerEntry *in_entry, slim_int *out_id);
void DOMBind_UnregisterTimer(TDOMBindClass *in_class, slim_int in_id);
void DOMBind_UnregisterBind(TDOMBindClass *in_class, TDOMBind *in_bind);
slim_bool DOMBind_ObjGet(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_flag, TDOMValue *out_v);
slim_int DOMBind_ObjCanPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMCanPutInfo *out_canput);
slim_bool DOMBind_ObjPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr);
#define DOMBind_SetObjNameProc(classe, proc) ((classe)->fObjNameProc = (proc))
#define DOMBind_SetObjTypeofProc(classe, proc) ((classe)->fObjTypeofProc = (proc))
#define DOMBind_SetCheckPolicyProc(classe, proc) ((classe)->fCheckPolicyProc = (proc))
#define DOMBind_SetCheckPolicyUSProc(classe, proc) ((classe)->fCheckPolicyUSProc = (proc))
#define DOMBind_SetCheckXHRPolicyProc(classe, proc) ((classe)->fCheckXHRPolicyProc = (proc))

void TDOMBindTimerEntry_Tidy(TDOMBindTimerEntry *self, slim_bool in_new);
void DOMBind_DeleteTimerEntry(TDOMBindClass *in_class, slim_pix in_timer_pix);
TNetDoc * DOMBind_WindowValidNetDoc(TDOMBindClass *in_class, slim_pix in_window_pix);
slim_pix TDOMBind_NewProgressEntry(TDOMBind *self, TDOMBindProgressEntry_ProgressProc in_progress_proc, TDOMBindProgressEntry_FinalizeProc in_finalize_proc, slim_int in_sizeof);
void TDOMBind_DeleteProgressEntry(TDOMBind *self, slim_pix in_pix, slim_int in_err);
void TDOMBind_DeleteAllProgressEntry(TDOMBind *self, slim_int in_err);
slim_int TDOMBind_Progress(TDOMBind *self, slim_int in_maxstaytime);
slim_int DOMBind_ClassGetConst(TScriptEngine self, jsFCellObject *in_query_target, jsbFString *in_key_string, slim_int *out_const);

#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
void TScriptEngine_SkipUpdateWindow(TScriptEngine self, TDOMObj in_obj, slim_int in_flag);
#define TScriptEngine_SkipUpdateWindowByAppendChild(self, obj) TScriptEngine_SkipUpdateWindow((self), (obj), SLIM_BRWIN_RENDERING_SKIP_APPENDCHCIHLD)
void TScriptEngine_NotifyUpdateWindow(TScriptEngine self, TDOMObj in_obj, slim_int in_flag);
#define TScriptEngine_NotifyUpdateWindowByAppendChild(self, obj) TScriptEngine_NotifyUpdateWindow((self), (obj), SLIM_BRWIN_RENDERING_SKIP_APPENDCHCIHLD)
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */

/* TDOMObj access method */
slim_bool TDOMObj_IsDOMObjX(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_IsDOMObj(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_IsRedirectObj(TScriptEngineClass *in_engine_class, TDOMObj self);
slim_bool TDOMObj_IsValidRedirectObj(TScriptEngineClass *in_engine_class, TDOMObj self);
void TDOMObj_SetInterface(TScriptEngineClass *in_class, TDOMObj self, slim_int in_iftype);
void TDOMObj_SetBind(TScriptEngineClass *in_class, TDOMObj self, TDOMBind* in_dom);	
void TDOMObj_SetBindPix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix);
void TDOMObj_SetTreePix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix);
void TDOMObj_SetWindowPix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix);
slim_int TDOMObj_GetInterface(TScriptEngineClass *in_class, TDOMObj self);
TDOMBind * TDOMObj_GetBind(TScriptEngineClass *in_class, TDOMObj self);		
void
TDOMObj_SetObjectValue(TScriptEngineClass *in_class, TDOMObj self, slim_handle in_value);
slim_handle
TDOMObj_GetObjectValue(TScriptEngineClass *in_class, TDOMObj self);
void TDOMObj_GetBindAndInterface(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_int *out_iftype);
void TDOMObj_GetBindAndBindPix(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_pix *out_pix);
slim_pix TDOMObj_GetBindPix(TScriptEngineClass *in_class, TDOMObj self);
slim_pix TDOMObj_GetTreePix(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_GetNetDocPix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix);
slim_bool TDOMObj_GetNetDoc(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc);
slim_bool TDOMObj_GetNodePix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix, TDOMBindClass **out_bind_class, slim_int *out_iftype);
slim_bool TDOMObj_GetNodeOrDocumentFragmentPix(TScriptEngineClass *in_engine_class, TDOMObj in_obj, TNetDoc **out_netdoc, slim_pix *out_start_pix, slim_pix *out_end_pix, slim_int *out_iftype);
slim_pix TDOMObj_GetDepotInputPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot);
slim_int TDOMObj_GetDepotInputPix2(TScriptEngineClass *in_engine_class, TDOMObj self, TPageDepot** out_depot, slim_pix *out_pix);
slim_pix TDOMObj_GetDepotProgPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot);
slim_pix TDOMObj_GetDepotOutputPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot);
slim_int TDOMObj_GetDepotOutputPix2(TScriptEngineClass *in_engine_class, TDOMObj self, TPageDepot** out_depot, slim_pix *out_pix);
slim_int TDOMObj_GetElementPix2(TScriptEngine in_engine, TDOMObj self, TPageEditor** out_editor, slim_pix *out_element_pix);
slim_pix TDOMObj_GetWindowPix(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_GetPane(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane);
slim_int TDOMObj_GetPane2(TScriptEngineClass *in_engine_class, TDOMObj self, TBrowserPane **out_pane, slim_bool *out_deleted);
slim_bool TDOMObj_GetPane3(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane);
TURLString TDOMObj_GetURL(TScriptEngineClass *in_class, TDOMObj self);
TURLString TDOMObj_GetLocation(TScriptEngineClass *in_class, TDOMObj self);
TString TDOMObj_GetFragment(TScriptEngineClass *in_class, TDOMObj self);
#if defined SLIM_CONFIG_USE_WEBGL || defined SLIM_CONFIG_USE_TYPEDARRAYS
slim_handle TDOMObj_GetWebGLObjectValue(TScriptEngineClass *in_class, TDOMObj self);
void TDOMObj_SetWebGLObjectValue(TScriptEngineClass *in_class, TDOMObj self, slim_handle in_value);
#endif
#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TDOMVarBag_Initialize(varbag)			TPtrVarBag_Initialize(varbag)
#define TDOMVarBag_Finalize(varbag)				TPtrVarBag_Finalize(varbag)
#define TDOMVarBag_NewItem(varbag, size)		TPtrVarBag_NewItem(varbag, size)
#define TDOMVarBag_Remove(varbag, pix)			TPtrVarBag_Remove(varbag, pix)
#define TDOMVarBag_IsEmpty(varbag)				TPtrVarBag_IsEmpty(varbag)
#define TDOMVarBag_LockItem(varbag, pix)		TPtrVarBag_LockItem(varbag, pix)
#define TDOMVarBag_UnlockItem(varbag, pix)		TPtrVarBag_UnlockItem(varbag, pix)
#define TDOMVarBag_LocateItem(varbag, pix)		TPtrVarBag_LocateItem(varbag, pix)
#define TDOMVarBag_UnlocateItem(varbag, pix)	TPtrVarBag_UnlocateItem(varbag, pix)
#else
#define TDOMVarBag_Initialize(varbag)			TVarBag_Initialize(varbag)
#define TDOMVarBag_Finalize(varbag)				TVarBag_Finalize(varbag)
#define TDOMVarBag_NewItem(varbag, size)		TVarBag_NewItem(varbag, size)
#define TDOMVarBag_Remove(varbag, pix)			TVarBag_Remove(varbag, pix)
#define TDOMVarBag_IsEmpty(varbag)				TVarBag_IsEmpty(varbag)
#define TDOMVarBag_LockItem(varbag, pix)		TVarBag_LockItem(varbag, pix)
#define TDOMVarBag_UnlockItem(varbag, pix)		TVarBag_UnlockItem(varbag, pix)
#define TDOMVarBag_LocateItem(varbag, pix)		TVarBag_LocateItem(varbag, pix)
#define TDOMVarBag_UnlocateItem(varbag, pix)	TVarBag_UnlocateItem(varbag, pix)
#endif

#define DOMBind_MethodFind(self, in_mod, in_s, in_len, out_proc_info) \
	((*self->fModules.fEntry[in_mod].fMethodFind)(&self->fModules.fEntry[(in_mod)],(in_s),(in_len),(out_proc_info),(slim_nil)))
#define DOMBind_AttrFind(self, in_mod, in_s, in_len, out_proc, out_vtbl, out_name) \
	((*self->fModules.fEntry[in_mod].fAttrFind)(&self->fModules.fEntry[(in_mod)],(in_s),(in_len),(out_proc),(out_vtbl),(out_name)))
#define DOMBind_CheckIF(self, in_mod, in_flags, in_iftype) \
	((*self->fModules.fEntry[in_mod].fCheckIF)((in_flags), (in_iftype)))
#define DOMBind_HasInterfaceObject(self, in_mod, in_iftype) \
	((*self->fModules.fEntry[in_mod].fHasInterfaceObject)(in_iftype))
TDOMObj TDOMBind_FindBind(TDOMBind *self, TDOMBindEntry *in_entry);
TDOMObj TDOMBind_FindNodeObj(TDOMBind *self, slim_pix in_window_pix, slim_pix in_tree_pix, slim_bool in_read_only);
void TDOMObj_GetListNodeObj(TScriptEngineClass *in_engine_class, TDOMObj in_simple_list_obj, TDOMObj *out_elem_obj, TToken **out_token);
TDOMMethodInfo *DOMBind_FindMethodInfo(TDOMBindClass *self, slim_int in_iftype, jsbFString *in_prop, TDOMMethodProcInfo **out_proc_info);
TDOMAttrInfo *DOMBind_FindAttrInfo(TDOMBindClass *self, slim_int in_iftype, jsbFString *in_prop, slim_int in_type, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl);
TDOMIFInfo *DOMBind_GetIFInfo(TDOMBindClass *self, slim_int in_iftype);
slim_char *DOMBind_GetIFName(TDOMBindClass *self, slim_int in_iftype);
jsFCellObject_vtbl *DOMBind_GetIFClassTable(TDOMBindClass *self, slim_int in_iftype);
slim_bool DOMBind_CheckIFConstructor(TDOMBindClass *self, slim_int in_iftype);
slim_bool DOMBind_IsInherit(TDOMBindClass *self, slim_int in_base, slim_int in_target);
#define DOMBind_GetNodeType(bind_class, iftype) (DOMBind_GetIFInfo((bind_class),(iftype))->fNodeType)
#define DOMBind_BaseInterface(bind_class, iftype) (DOMBind_GetIFInfo((bind_class), (iftype))->fBaseIFType)
TDOMObj DOMBind_NewMethodBind(TScriptEngine self, TDOMBindClass *in_bind_class, slim_pix in_window_pix, slim_int in_objiftype,
	TDOMObj in_prototype, TDOMMethodProcInfo *in_method_proc, slim_opaque in_opaque);

#define DOMIF_GetModuleNum(domif)		(((domif) & 0x0000ff00) >> 8)
#define DOMIF_GetInterfaceNum(domif)	((domif) & 0x000000ff)
#define DOMIF_SetModule(domif, mod)	((domif) |= ((mod) << 8))

#define TDOMBindWindow_NetDoc(window)			((window)->fNetDoc)
#define TDOMBindWindow_IsInvalid(window) ((window)->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_INVALID)
#define TDOMBindWindow_IsDeleted(window) ((window)->fWindowFlag & SLIM_DOM_BIND_WINDOW_FLAG_DELETED)

void TDOMBindEntry_Tidy(TDOMBindEntry *self, TDOMBind *in_bind);

slim_bool TDOMBind_Initialize(TDOMBind *self, TDOMBindClass *in_class, TScriptEngineClass *in_engine_class,
					TScriptEngineContext in_context, TContentParserStore *in_parser, TPageDepotScriptEngine *in_page_depot_script_engine);
void TDOMBind_Finalize(TDOMBind *self);

#define TDOMBind_NewEntry(self,size)		(TDOMVarBag_NewItem(&(self)->fVarBag, (size)))
#define TDOMBind_RemoveEntry(self,pix)		(TDOMVarBag_Remove(&(self)->fVarBag, (pix)))
#define TDOMBind_LockEntry(self,pix)		((TDOMBindEntry *)(TDOMVarBag_LockItem(&(self)->fVarBag, (pix))))
#define TDOMBind_UnlockEntry(self,pix)		(TDOMVarBag_UnlockItem(&(self)->fVarBag, (pix)))
#define TDOMBind_LocateEntry(self,pix)		((TDOMBindEntry *)(TDOMVarBag_LocateItem(&(self)->fVarBag, (pix))))
#define TDOMBind_UnlocateEntry(self,pix)	(TDOMVarBag_UnlocateItem(&(self)->fVarBag, (pix)))

#define TDOMBind_NewListItem(self)			(TDOMVarBag_NewItem(&(self)->fVarBag, sizeof(TDOMBindListItem)))
#define TDOMBind_RemoveListItem(self,pix)	(TDOMVarBag_Remove(&(self)->fVarBag, (pix)))
#define TDOMBind_LockListItem(self,pix)		((TDOMBindListItem *)(TDOMVarBag_LockItem(&(self)->fVarBag, (pix))))
#define TDOMBind_UnlockListItem(self,pix)	(TDOMVarBag_UnlockItem(&(self)->fVarBag, (pix)))
#define TDOMBind_LocateListItem(self,pix)	((TDOMBindListItem *)(TDOMVarBag_LocateItem(&(self)->fVarBag, (pix))))
#define TDOMBind_UnlocateListItem(self,pix)	(TDOMVarBag_UnlocateItem(&(self)->fVarBag, (pix)))

TDOMObj DOMBind_CreatePrototypeChain(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype, slim_bool in_windowproto);
#define DOMBind_CreateProtoObj(self, in_engine, in_window_pix, in_iftype) DOMBind_CreatePrototypeChain((self), (in_engine), (in_window_pix), (in_iftype), slim_false)
TDOMObj TScriptEngine_CreateNobindingObjByConstructor(TScriptEngine in_engine, TDOMObj in_constructor);
TDOMObj TDOMBind_CreateBind(TDOMBind *self, TScriptEngine in_engine, TDOMBindEntry *in_entry, slim_pix in_window_pix,
					slim_int in_size, slim_int in_iftype, TDOMValue *out_val);
slim_bool TDOMBind_CreateWindowObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val,
								   TBrowserPane *in_pane, slim_bool in_self);
void TDOMBind_DeleteTDOMObjFromGlobalObject(TDOMBind *self, TDOMObj in_obj);

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
void DOMBind_SetCryptoInterface(TDOMBindClass *in_class, TDOMBindCryptoInterface *in_crypto_if);
void  TDOMBindCryptoInterface_Initialize(TDOMBindCryptoInterface *in_crypto_if);

slim_bool TDOMBind_CreateCryptoObj(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val);
void TDOMBindCryptoObjEntry_Delete(TDOMBindCryptoObjEntry *self, TDOMBind *in_bind);

slim_int TDOMBindCryptoObjEntry_NotifyStartRandom(TDOMBindCryptoObjEntry *self, TDOMBindCryptoRandomInfo *in_info);
slim_int TDOMBindCryptoObjEntry_Random(TDOMBindCryptoObjEntry *self, slim_char **out_random, slim_int *out_random_len);
void TDOMBindCryptoObjEntry_NotifyEndRandom(TDOMBindCryptoObjEntry *self);
slim_int TDOMBindCryptoObjEntry_NotifyStartSignText(TDOMBindCryptoObjEntry *self, TDOMBindCryptoSignTextInfo *in_info);
slim_int TDOMBindCryptoObjEntry_SignText(TDOMBindCryptoObjEntry *self, slim_char **out_signed_text, slim_int *out_signedtext_len);
void TDOMBindCryptoObjEntry_NotifyEndSignText(TDOMBindCryptoObjEntry *self);
slim_int TDOMBindCryptoObjEntry_NotifyStartKeyGen(TDOMBindCryptoObjEntry *self, TDOMBindCryptoKeyGenInfo *in_info);
slim_int TDOMBindCryptoObjEntry_KeyGen(TDOMBindCryptoObjEntry *self, slim_char **out_publickey_hash, slim_int *out_publickeyhash_len);
void TDOMBindCryptoObjEntry_NotifyEndKeyGen(TDOMBindCryptoObjEntry *self);
slim_int TDOMBindCryptoObjEntry_NotifyStartGenEnrollReq(TDOMBindCryptoObjEntry *self, TDOMBindCrypoGenEnrollReqInfo *in_info);
slim_int TDOMBindCryptoObjEntry_GenEnrollReq(TDOMBindCryptoObjEntry *self, slim_char **out_enroll_req, slim_int *out_enrollreq_len);
void TDOMBindCryptoObjEntry_NotifyEndGenEnrollReq(TDOMBindCryptoObjEntry *self);

#define TDOMBindCryptoObjEntry_MethodStart(entry, method)			((entry)->fFlag |= (method))
#define TDOMBindCryptoObjEntry_MethodEnd(entry, method)				((entry)->fFlag &= ~(method))
#define TDOMBindCryptoObjEntry_CheckMethodStarted(entry, method)	((entry)->fFlag & (method))

#define TDOMBindCryptoRandomInfo_Initialize(info)		((info)->fBytes = 0)
#define TDOMBindCryptoSignTextInfo_Initialize(info)		((info)->fText = (info)->fCAList = slim_nil, \
														 (info)->fTextLength = (info)->fCAListLen = 0, \
														 (info)->fCharset = SLIM_CHARSET_UNKNOWN, \
														 (info)->fOptions = SLIM_FLAG_NONE)
#define TDOMBindCryptoKeyGenInfo_Initialize(info)		((info)->fKeyLabel = (info)->fEncAttrs = (info)->fAuthCode = slim_nil, \
														 (info)->fKeyLabelLength = (info)->fEncAttrsLength = (info)->fAuthCodeLength = 0, \
														 (info)->fKeyLen = -1, (info)->fKeyType = (info)->fKeyUsage = SLIM_DOM_BIND_CRYPTO_UNSPECIFIED, \
														 (info)->fCharset = SLIM_CHARSET_UNKNOWN)
#define TDOMBindCryptoGenEnrollReqInfo_Initialize(info)	((info)->fNameInfo = (info)->fKeyID = (info)->fAuthCode = slim_nil, \
														 (info)->fNameInfoLength = (info)->fKeyIDLength = (info)->fAuthCodeLength = 0, \
														 (info)->fKeyLen = -1, (info)->fKeyType = (info)->fKeyUsage = (info)->fKeyIDType = SLIM_DOM_BIND_CRYPTO_UNSPECIFIED, \
														 (info)->fCharset = SLIM_CHARSET_UNKNOWN)
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
void  TDOMBindExternalInterface_Initialize(TDOMBindExternalInterface *in_external_if);

void DOMBind_SetExternalInterface(TDOMBindClass *in_class, TDOMBindExternalInterface *in_external_if);

slim_bool TDOMBind_CreateExternalObj(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val);
void TDOMBindExternalObjEntry_Delete(TDOMBindExternalObjEntry *self, TDOMBind *in_bind);

void TDOMBindExternalObjEntry_AddFavorite(TDOMBindExternalObjEntry *self, slim_char *in_url, slim_int in_url_len, slim_char *in_title, slim_int in_title_len, slim_int in_charset);
#endif	/* SLIM_CONFIG_USE_DOM_EXTERNAL */

#ifdef SLIM_CONFIG_USE_CANVAS
slim_int TDOMObj_GetDepotCanvasPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot, slim_pix *out_pix);
#ifdef SLIM_CONFIG_USE_WEBGL
slim_int TDOMObj_SetCanvasWebGLiD(TScriptEngine in_engine, TDOMObj self, slim_handle in_webglisntanceid);
slim_int TDOMObj_GetCanvasCord(TScriptEngine in_engine, TDOMObj self, slim_int* outx,slim_int* outy,slim_int* outwidth,slim_int* outheigth,TBrowserPane * outpane,slim_pix* out_pix,slim_pix* out_stylePix);
slim_int TDOMObj_IsDirtyCanvas(TScriptEngine in_engine, TDOMObj self,slim_bool * out_dirty);
#endif
slim_int TDOMObj_GetWWWCanvas(TScriptEngine in_engine, TDOMObj self, TWWWCanvas *out_wwwcanvas);
slim_int DOMUtil_GetCanvasWidthHeightAttr(TScriptEngine in_engine, TDOMObj in_obj,
										 slim_int in_default_value, slim_int in_tkid, TDOMValue *out_val);
slim_int
DOMUtil_SetWebglSizeFromCanvas(TScriptEngine in_engine, TDOMObj in_obj,slim_int in_default_value, slim_int in_tkid);
TDOMString DOMUtil_ColorToString(TScriptEngine in_engine, TColor in_color);
slim_int DOMUtil_GetDrawImageRects(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs *in_argv, slim_int *out_args_len,
						  slim_double *out_sx, slim_double *out_sy, slim_double *out_sw, slim_double *out_sh,
						  slim_double *out_dx, slim_double *out_dy, slim_double *out_dw, slim_double *out_dh, slim_bool *out_finite);
slim_bool DOMUtil_GetWWWCanvasInfo(TScriptEngine in_engine, TDOMObj in_canvas_obj, TWWWCanvas *out_canvas, slim_double *out_width, slim_double *out_height);
slim_int DOMUtil_GetWWWImageInfo(TScriptEngineClass *in_engine_class, TDOMObj in_image_obj, TWWWImage *out_image, slim_double *out_width, slim_double *out_height);
TDOMObj TDOMBind_CreateCanvasGradientObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_opaque in_userdata, TDOMValue *out_val);
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
TDOMObj TDOMBind_CreateTypedArraysObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_handle in_userdata, TDOMValue *out_val,slim_int in_interface);
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj TDOMBind_CreateWebGLObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_handle in_userdata, TDOMValue *out_val,slim_int in_interface,slim_bool in_memory);
void DOMUtil_WebGLObj_Destructor(TDOMBindWebGLObjEntry *self, TDOMBind *in_bind);
#endif
void TDOMBindCanvasGradientObjEntry_Delete(TDOMBindCanvasGradientObjEntry *self, TDOMBind *in_bind);
#endif /* SLIM_CONFIG_USE_CANVAS */

TDOMObj DOMBind_CreateClassObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype);
TDOMObj DOMBind_CreateNodeObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_pix in_tree_pix,
							   slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val);
slim_int DOMBind_CreateDocumentObj(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_window_obj, slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateStyleObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMObj in_node_obj,
								slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateAttrNodeObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMObj in_node_obj,
	slim_split_ss *in_uri_ss, slim_split_ss *in_prefix_ss, slim_split_ss *in_localname_ss, slim_split_ss *in_value_ss,
	slim_int in_flag, TDOMValue *out_val);
void TDOMObj_GetAttrNameValue(TScriptEngineClass *in_engine_class, TDOMObj in_attr_obj, TDOMObj *out_elem_obj, TFixedString *out_uri,
	TFixedString *out_prefix, TFixedString *out_name, TDOMString *out_value);
TDOMObj TDOMBind_CreateSimpleObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
								 slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val);
/*#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj
TDOMBind_CreateSimpleUniqueObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						 slim_bool in_read_only, slim_bool in_attr, slim_int in_iftype, TDOMValue *out_val,slim_int in_idNumber);
#endif*/
TDOMObj DOMBind_CreateSimpleList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
								  slim_char *in_htel_name, slim_bool in_read_only, slim_bool in_attr,
								  slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateTagNameList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
						  slim_char *in_uri, slim_char *in_local_name, slim_int in_bind_flag,
						  slim_int in_iftype, TDOMValue *out_val);
TDOMObj TDOMBind_CreateComplexObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
								  TFixedString in_arg, slim_bool in_read_only, slim_bool in_attr,
								  slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateComplexList(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, TToken *in_token,
								   slim_char *in_arg, slim_bool in_read_only, slim_bool in_attr,
								   slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateIndexedObj(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_parent, slim_pix in_pix,
								  slim_bool in_read_only, slim_int in_iftype, TDOMValue *out_val);
TDOMObj DOMBind_CreateAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent,
								   slim_bool in_read_only, TDOMValue *out_val);
#ifdef SLIM_CONFIG_USE_GEOLOCATION
slim_int TDOMBind_CreateGeolocationObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent,
									  slim_int in_iftype, TDOMValue *out_val);
void TDOMBindGeolocationObjEntry_Delete(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind);
slim_int TDOMBindGeolocationObjEntry_PostGetCurrentPosition(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
											 TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options);
slim_int TDOMBindGeolocationObjEntry_PostWatchPosition(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
											 TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options, slim_int *out_watch_id);
slim_int TDOMBindGeolocationObjEntry_ClearWatch(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, slim_int in_watch_id);
slim_int DOMBind_NotifyGeolocationPosition(TDOMBindClass *in_class, TGeolocationAsyncInfo in_async_info, TBrowserPane *in_pane, slim_int in_result_type, slim_opaque in_result_data);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
slim_int TDOMBind_CreateWebStorageObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, slim_int in_iftype, slim_int in_storage_type, TDOMValue *out_val);
void TDOMBindWebStorageObjEntry_Delete(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind);
slim_int TDOMBindWebStorageObjEntry_Length(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, slim_int *out_len);
slim_int TDOMBindWebStorageObjEntry_Key(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
							   slim_int in_index, TDOMValue *out_key);
slim_int TDOMBindWebStorageObjEntry_GetItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
								   TDOMValue *in_key, TDOMValue *out_value);
slim_int TDOMBindWebStorageObjEntry_SetItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
								   TDOMValue *in_key, TDOMValue *in_value);
slim_int TDOMBindWebStorageObjEntry_RemoveItem(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, TDOMValue *in_key);
slim_int TDOMBindWebStorageObjEntry_Clear(TDOMBindWebStorageObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine);
slim_bool TPageEvent_WebStorage_Clone(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event);
void TPageEvent_WebStorage_Tidy(TBrowserPane *in_pane, TPageEvent *self);
void TScriptEngine_ThrowQuoteExceededException(TScriptEngine self);
slim_bool TBrowserWindow_WebStorage_Clone(TBrowserWindow *self, TBrowserWindow *in_source);
slim_int BRLocalParam_WebStorageWindow_GetEntry(TBrowser *in_browser, TBrowserWindow *in_window, TURLString out_origin, slim_int in_charset, slim_int in_index, TString *out_key, TString *out_value);
slim_int BRLocalParam_WebStorageWindow_GetOrigin(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_index, TURLString *out_origin);
slim_int BRLocalParam_WebStorageWindow_Clear(TBrowser *in_browser, TBrowserWindow *in_window);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

slim_bool DOMBind_CheckCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent);
TDOMObj DOMBind_PeekCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent);
TScriptEngineContext TDOMBind_Context(TDOMBind *self);
TDOMObj TDOMBind_ContextObject(TDOMBind *self);
slim_pix TDOMBind_FindHash(TDOMBind *self, TDOMBindEntry *in_entry, slim_int *out_hash);
slim_bool TDOMBind_RemoveHash(TDOMBind *self, slim_pix in_entry_pix);

void TScriptEngine_DetermineInvoker(TScriptEngine self, TDOMObj in_obj, TInvokerInfo *out_info);
void TScriptEngine_ClearInterruptScript(TScriptEngine self, TNetDoc *in_netdoc);
void TScriptEngine_PrepareInterruptScript(TScriptEngine self, TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_invoker);

void TDOMBind_ZapCommands(TDOMBind *self);
enum {
	SLIM_DOM_SOP_TYPE_PUT,
	SLIM_DOM_SOP_TYPE_GET,
	SLIM_DOM_SOP_TYPE_METHOD,
	SLIM_DOM_SOP_TYPES
};
slim_bool TScriptEngine_CheckXHRPolicy(TScriptEngine self, TURLString in_target_url);
slim_bool TScriptEngine_CheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url, slim_bool in_target_override);
slim_bool TScriptEngine_CheckSameOriginPolicy(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type);
slim_bool TScriptEngine_DefaultCheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url, slim_bool in_xhr, slim_bool in_target_override);
slim_int TScriptEngine_GetDocumentDomain(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* out_val);
slim_int TScriptEngine_SetDocumentDomain(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* in_val);
slim_int DOMBind_PageMakerNotifyChangeContent(TPageMaker *in_self, TBrowserPane *in_pane, TContentRequest *in_req, TInvokerInfo *in_invoker_info, slim_bool *out_need_req);
void TScriptEngine_DocumentWrite(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_ln);
void TScriptEngine_DocumentOpen(TScriptEngine self, TDOMObj in_obj, slim_int in_mime_type);
slim_int TScriptEngine_DocumentClose(TScriptEngine self, TDOMObj in_obj, TContent *out_content);
slim_int TScriptEngine_CheckDocumentCloseDone(TScriptEngine self, TDOMObj in_obj, TContent in_content);
slim_int TScriptEngine_ChangeContent(TScriptEngine self, TDOMObj in_obj, TBrowserPane *in_pane, TBrowserPane *in_src, TURLString in_base_url, slim_int in_flag, slim_char *in_s, slim_int in_len);
slim_int TScriptEngine_Replace(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_blank);
slim_int TScriptEngine_Reload(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv);
slim_int TScriptEngine_HistoryBackForw(TScriptEngine self, TDOMObj in_obj, slim_int in_delta);
void TScriptEngine_SetTimer(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_periodic);
void TScriptEngine_ClearTimer(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv);
slim_bool TScriptEngine_Scroll(TScriptEngine self, TDOMObj in_obj, slim_int in_x, slim_int in_y, slim_bool in_to);
TString TScriptEngine_SetGetURL(TScriptEngine self, TDOMBindClass *in_bind_class, slim_char *in_info_str, TURLString in_url, TString in_fragment, TDOMValue* out_value, slim_bool in_get);
void TScriptEngine_CheckValidity(TScriptEngine self, TDOMObj in_obj);
void TScriptEngine_SubmitReset(TScriptEngine self, TDOMObj in_obj, slim_bool in_submit);
void TScriptEngine_Alert(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len);
void TScriptEngine_Confirm(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_positive_label, slim_int in_positive_label_len, slim_char *in_negative_label, slim_int in_negative_label_len);
void TScriptEngine_Prompt(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_default_reply, slim_int in_default_reply_len);
void TScriptEngine_OpenWindow(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, TBrowserPane *in_src_pane, TFixedString in_window_name, TFixedString in_feature, TContentRequest *in_req);
void TScriptEngine_CloseWindow(TScriptEngine self, TDOMObj in_obj, TBrowserWindow *in_window, TBrowserPane *in_src_pane);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
slim_int TScriptEngine_PushStateX(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool in_replace_state);
#define TScriptEngine_PushState(self, in_obj, in_argv) TScriptEngine_PushStateX(self, in_obj, in_argv, slim_false)
#define TScriptEngine_ReplaceState(self, in_obj, in_argv) TScriptEngine_PushStateX(self, in_obj, in_argv, slim_true)
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#define SLIM_DOM_READONLY	slim_true
#define SLIM_DOM_READWRITE	slim_false


/* local param */

enum {
	SLIM_DBLCPRM_DIALOG = SLIM_BRLCPRM_DOMBIND_start
};

enum {
	SLIM_DBLCPRM_TYPE_DUMMY = -1,
	SLIM_DBLCPRM_TYPE_ALERT = 0,
	SLIM_DBLCPRM_TYPE_CONFIRM,
	SLIM_DBLCPRM_TYPE_PROMPT,
	SLIM_DBLCPRM_TYPE_NEWWINDOW,

	SLIM_DBLCPRM_TYPE_extend = 100
};

#define SLIM_DBLCPRM_FLAG_WAIT_FOR_REPLY	0x00000001
#define SLIM_DBLCPRM_FLAG_REPLIED			0x00000002

#define TDOMBind_FindLocalParam(self,id)			(TBrowser_FindLocalParamX((self)->fClass->fBrowser,(id),(self)->fLocalParamRoot))
#define TDOMBind_AppendLocalParam(self,param,sz)	(TBrowser_AppendLocalParamX((self)->fClass->fBrowser,(param),(sz),(self)->fLocalParamRoot))
#define TDOMBind_DeleteLocalParam(self,pix)			(TBrowser_DeleteLocalParam((self)->fClass->fBrowser,(pix)))
#define TDOMBind_ClearLocalParams(self)				(TBrowser_ClearLocalParamsX((self)->fClass->fBrowser,(self)->fLocalParamRoot))
#define TDOMBind_LocateLocalParam(self,pix)			(TBrowser_LocateLocalParam((self)->fClass->fBrowser,(pix)))
#define TDOMBind_UnlocateLocalParam(self,pix)		(TBrowser_UnlocateLocalParam((self)->fClass->fBrowser,(pix)))

slim_bool TDOMBind_SetWaitForDialogX(TDOMBind *self, slim_opaque in_thread, slim_int in_type, slim_bool in_ts);
void TDOMBind_SetClearDialogFlag(TDOMBind *self, slim_int in_flag, slim_bool in_set);
void TDOMBind_ClearReturnFromDialog(TDOMBind *self);
slim_int TDOMBind_BlockingDialogType(TDOMBind *self, slim_int in_flag);
slim_bool TDOMBind_IsBlockingByOtherDialog(TDOMBind *self, slim_opaque in_thread);
slim_opaque TDOMBind_GetSetDialogUserData(TDOMBind *self, slim_opaque *in_userdata);

#define TDOMBind_SetWaitForAlertDialog(self,thrd)	(TDOMBind_SetWaitForDialogX((self),(thrd),SLIM_DBLCPRM_TYPE_ALERT,slim_false))
#define TDOMBind_SetWaitForConfirmDialog(self,thrd)	(TDOMBind_SetWaitForDialogX((self),(thrd),SLIM_DBLCPRM_TYPE_CONFIRM,slim_false))
#define TDOMBind_SetWaitForPromptDialog(self,thrd)	(TDOMBind_SetWaitForDialogX((self),(thrd),SLIM_DBLCPRM_TYPE_PROMPT,slim_true))
#define TDOMBind_SetWaitForNewWindow(self,thrd)		(TDOMBind_SetWaitForDialogX((self),(thrd),SLIM_DBLCPRM_TYPE_NEWWINDOW,slim_false))
#define TDOMBind_IsWaitForDialog(self)				(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_WAIT_FOR_REPLY) >= 0)
#define TDOMBind_IsBlockingByDialog(self,thrd)		(TDOMBind_IsWaitForDialog(self) || TDOMBind_IsBlockingByOtherDialog((self),(thrd)))
#define TDOMBind_ClearWaitForDialog(self)			(TDOMBind_SetClearDialogFlag((self),SLIM_DBLCPRM_FLAG_WAIT_FOR_REPLY,slim_false))
#define TDOMBind_SetReturnFromDialog(self)			(TDOMBind_SetClearDialogFlag((self),SLIM_DBLCPRM_FLAG_REPLIED,slim_true))
#define TDOMBind_IsReturnFromAlertDialog(self)		(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_REPLIED) == SLIM_DBLCPRM_TYPE_ALERT)
#define TDOMBind_IsReturnFromConfirmDialog(self)	(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_REPLIED) == SLIM_DBLCPRM_TYPE_CONFIRM)
#define TDOMBind_IsReturnFromPromptDialog(self)		(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_REPLIED) == SLIM_DBLCPRM_TYPE_PROMPT)
#define TDOMBind_IsReturnFromNewWindow(self)		(TDOMBind_BlockingDialogType((self),SLIM_DBLCPRM_FLAG_REPLIED) == SLIM_DBLCPRM_TYPE_NEWWINDOW)
#define TDOMBind_IsLegalDomain(self,domain,domainlen)	(HTTPStream_IsLegalDomain(TBrowser_HTTPStreamClass((self)->fClass->fBrowser), (domain), (domainlen), (slim_true)))
#define TDOMBind_SetDomainManualOverride(self)		((self)->fBindFlag |= SLIM_DOM_BIND_FLAG_DOMAIN_MANUAL_OVERRIDE)

/* dom1 */

#define SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD		0x00000001
#define SLIM_EDITOR_ELEMRECT_FLAG_CLIENT		0x00000002
#define SLIM_EDITOR_ELEMRECT_FLAG_SCROLL		0x00000004
#define SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY	0x00000008
slim_int TPageEditor_ElementRect(TPageEditor *self, slim_pix in_element_pix, slim_int in_flag, TRect *out_r);
void TPageEditor_ScrollElement(TPageEditor *self, slim_pix in_element_pix, slim_int in_val, slim_bool in_val_is_x);

#define SLIM_DOM_EVENT_MAX_NESTLEVEL (10)

/* utility */
enum {
	SLIM_DOM_SEARCH_MODE_LENGTH,
	SLIM_DOM_SEARCH_MODE_NTH,
	SLIM_DOM_SEARCH_MODE_ID,
	SLIM_DOM_SEARCH_MODE_NAME,
	SLIM_DOM_SEARCH_MODE_OBJ,
	SLIM_DOM_SEARCH_MODES
};
	
enum {
	SLIM_DOM_TRAVERSE_MODE_ATTR,
	SLIM_DOM_TRAVERSE_MODE_TAG,
	SLIM_DOM_TRAVERSE_MODE_CHILD,
	SLIM_DOM_TRAVERSE_MODE_INPUT,
	SLIM_DOM_TRAVERSE_MODE_FORM_IMAGE,
	SLIM_DOM_TRAVERSE_MODE_ELEMENT_CHILDREN,
	SLIM_DOM_TRAVERSE_MODE_ROWS,
	SLIM_DOM_TRAVERSE_MODE_CELLS,
	SLIM_DOM_TRAVERSE_MODE_TAGNAME,
	SLIM_DOM_TRAVERSE_MODE_DOCPROP,
	SLIM_DOM_TRAVERSE_MODES
};

slim_int DOMUtil_GetNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMObj *out_obj);
slim_int DOMUtil_SetNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMString in_value);
slim_int DOMUtil_GetNamedItemNS(TScriptEngine in_engine, TDOMObj in_map_obj, TDOMString in_uri, TDOMString in_localname,
	TDOMObj *out_attr_obj);
slim_int DOMUtil_SetNamedItemNS(TScriptEngine in_engine, TDOMObj in_map_obj, slim_split_ss *in_uri_ss, slim_split_ss *in_prefix_ss,
	slim_split_ss *in_localname_ss, TDOMString in_value);
slim_int DOMUtil_SetAttrNodeMapNode(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	TDOMObj in_node_obj, TDOMObj *out_old_obj);
slim_int DOMUtil_RemoveAttrNodeMapByObj(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	TDOMObj in_attr_obj, TDOMObj *out_attr_obj);
slim_int DOMUtil_RemoveNamedItem(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_char *in_name_s, slim_int in_name_len, TDOMObj *out_attr_obj);
slim_int DOMUtil_RemoveNamedItemNS(TScriptEngine in_engine, TDOMObj in_nodemap_obj,
	slim_split_ss *in_uri_ss, slim_split_ss *in_localname_ss, TDOMObj *out_attr_obj);
slim_int DOMUtil_StyleSheetListLength(TScriptEngine in_engine, TDOMObj in_obj, slim_int *out_length);
slim_int DOMUtil_StyleSheetListItem(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj, slim_int in_index, TDOMObj *out_obj);
slim_int DOMUtil_GetFrameWindow(TDOMBind *in_bind, TScriptEngine in_engine, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_bool in_need_sop, TDOMValue *out_val);
slim_bool DOMUtil_CheckExistenceGetSpecialCase(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop);
slim_int DOMUtil_GetSpecialCase(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop, TDOMValue *out_val);
slim_int DOMUtil_SetSpecialCaseX(TScriptEngine self, TDOMObj in_obj, jsbFString *in_prop, TDOMValue *in_val, slim_bool in_set_DC);
#define DOMUtil_SetSpecialCase(self, in_obj, in_prop, in_val) DOMUtil_SetSpecialCaseX((self), (in_obj), (in_prop), (in_val), (slim_false))
slim_int DOMUtil_ChangeSelectLength(TScriptEngine in_engine, TDOMObj in_col_obj, slim_int in_new_length, TInvokerInfo *in_invoker);
slim_int DOMUtil_SearchNodeList(TScriptEngine in_engine, TDOMObj in_obj,
					   slim_int in_mode, slim_int *inout_nth, slim_char *in_str, TDOMObj *out_result);
slim_int DOMUtil_SearchNodeFromHere(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_mode,
						   slim_char *in_attr_str, slim_int in_attr_len, slim_char *in_name_str, slim_int in_name_len, TDOMObj *out_obj);
slim_int DOMUtil_getElementById(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_value_str, slim_int in_value_len, TDOMObj *out_obj);
TDOMObj DOMUtil_SearchNodeMap(TScriptEngine in_engine, TDOMObj in_obj,
							  slim_int in_mode, slim_int *inout_nth, slim_char *in_name);
TDOMObj DOMUtil_GetAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name);
TDOMObj DOMUtil_GetAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname);

TDOMString DOMUtil_MakeAttributeNameAttrNode(TScriptEngine in_engine, TDOMObj in_obj);
slim_int DOMUtil_SetAttrNodeValue(TScriptEngine in_engine, TDOMObj in_attr_obj, TDOMString in_value);
TDOMString DOMUtil_GetSetAttributeStrAttrNode(TScriptEngine in_engine, TDOMObj in_obj,
											  TDOMValue *inout_val,	slim_bool in_get, slim_bool in_symbol);
TDOMString DOMUtil_GetSetAttributeStr(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name,
									  TDOMValue *inout_val, slim_bool in_get, slim_bool in_symbol);
slim_int DOMUtil_GetSetAttributeStr2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get, slim_bool in_symbol);
slim_int DOMUtil_MakeAbsoluteURLDOMValue(TScriptEngine in_engine, TNetDoc *in_netdoc, slim_char *in_s, slim_int in_len, TDOMValue *out_val, slim_bool in_base);
slim_int DOMUtil_GetSetAttributeURL2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get, slim_bool in_base);
slim_int DOMUtil_GetSetAttributeInt(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name,
									TDOMValue *inout_val, slim_bool in_get);
slim_int DOMUtil_GetSetAttributeInt2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get);
slim_int DOMUtil_GetSetAttributeExistence2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get);
slim_int DOMUtil_GetSetAttributeColor2(TScriptEngine in_engine, TDOMObj in_obj, THTMLAttrInfo *in_token,
	TDOMValue *inout_val, slim_bool in_get);
slim_int DOMUtil_GetImageWidthHeightAttr(TScriptEngine in_engine, TDOMObj in_obj,
										 slim_char *in_name, slim_bool in_width, TDOMValue *out_val);
TDOMObj DOMUtil_GetParentTaggedNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, TDOMObj in_obj,
									THTMLElementInfo *in_info, TDOMValue *out_val);
slim_bool DOMUtil_GetChildTextNodeText(TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val);
void DOMUtil_GetSetSelectValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetOptionDisabled(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetOptionSelected(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetInputChecked(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetInputValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							  TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_SetOutputUpdated(TScriptEngine in_engine, TDOMObj in_obj);
slim_int DOMUtil_GetSetOutputValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							  TToken *in_info, TDOMValue *out_val, slim_bool in_get);
slim_int DOMUtil_GetSetProgValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
								 TDOMValue *out_val, slim_bool in_get);
slim_int DOMUtil_GetSetProgMax(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							   TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetProgPosition(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							 TDOMValue *out_val);
slim_int DOMUtil_GetInputMaxLength(TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val);
slim_int DOMUtil_SelectInput(TScriptEngine in_engine, TDOMObj in_obj);
slim_bool DOMUtil_SetLocation(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue* out_val);
slim_int DOMUtil_CreateTextNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, slim_pix *out_outline_pix, TDOMObj *out_obj);
slim_int DOMUtil_CreateComment(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj);
slim_int DOMUtil_CreateCDATASection(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj);
slim_int DOMUtil_CreateProcessingInstruction(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_target_s, slim_int in_target_len, slim_char *in_data_s, slim_int in_data_len, TDOMObj *out_obj);
slim_int DOMUtil_CreateElement(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_char *in_name_s, slim_int in_name_len, slim_pix *out_outline_pix, TDOMObj *out_obj);

slim_int DOMUtil_CreateHbbTvElement(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
							   slim_int in_iftype, slim_pix *out_outline_pix, TDOMObj *out_obj);

slim_int DOMUtil_CreateElementNS(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_pix *out_outline_pix, TDOMObj *out_obj);
void DOMUtil_Method_NewImage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void DOMUtil_Method_NewOption(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
slim_int DOMUtil_ClonePix(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix, TNetDoc *in_target_netdoc, slim_pix in_tree_pix, slim_bool in_deep, slim_pix *out_pix);
slim_int DOMUtil_CloneNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix, TNetDoc *in_target_netdoc, slim_pix in_tree_pix, slim_bool in_deep, TDOMObj *out_obj);
slim_int DOMUtil_ImportNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix, TNetDoc *in_target_netdoc, TNetDoc *in_src_netdoc, slim_pix in_src_tree_pix, slim_bool in_deep, TDOMObj *out_obj);
slim_bool DOMUtil_IsWaitForEditor(TNetDoc *in_netdoc, slim_pix in_outline_pix);
slim_int DOMUtil_FindEventType(slim_char **inout_str, slim_int *inout_len, slim_bool in_remove_prefix);
slim_int DOM822Util_DelayCall(TScriptEngine in_engine, TDOMObj in_obj);
slim_bool DOMUtil_AddEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag);
slim_int DOMUtil_RemoveEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag);
slim_bool DOMUtil_AddStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_url_s, slim_int in_event_url_len, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag);
slim_int DOMUtil_RemoveStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_listener_obj,
	slim_int in_event_type, slim_char *in_event_url_s, slim_int in_event_url_len, slim_char *in_event_name_s, slim_int in_event_name_len, slim_int in_flag);
slim_bool DOMUtil_GetSetEventListener(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
	slim_int in_event_type, TDOMValue *out_val, slim_bool in_get);
slim_int DOMUtil_AppendTextData(TNetDoc *in_netdoc, slim_pix in_pix, slim_char *in_data, slim_int in_data_len, TInvokerInfo *in_invoker);
slim_int DOMUtil_ReplaceTextData(TDOMBind *in_bind, TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_offset, slim_int in_count,
	slim_char *in_data, slim_int in_data_len, TInvokerInfo *in_invoker);
slim_int DOMUtil_MakeTextDataSS(TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_offset, slim_int in_count, TDOMString *out_ss);
slim_int DOMUtil_SplitText(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_offset, TDOMObj *out_obj);
slim_int DOMUtil_SetElementAttributeSS(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token,
	slim_char *in_value, slim_int in_value_len);
slim_int DOMUtil_SetElementAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token, TDOMValue *in_val);
slim_int DOMUtil_RemoveElementAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_ml, TToken *in_token);
slim_int DOMUtil_GetSetTitleStr(TDOMBind *in_bind, TScriptEngine in_engine, TBrowserPane *in_pane,
	TDOMValue *out_val, slim_bool in_get);
slim_int TScriptEngine_MakeAnchorHrefURL(TScriptEngine in_engine, TDOMObj in_obj, TURLString *out_url);
slim_int TScriptEngine_setAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name_s, slim_int in_name_len, TDOMString in_value);
slim_int TScriptEngine_setAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname,
	TDOMString in_value);
void TScriptEngine_setAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs *in_argv);
slim_int TScriptEngine_UpdateAttrNodeValue(TScriptEngine in_engine, TDOMObj in_obj);
#ifdef SLIM_CONFIG_USE_MEDIA
slim_int DOMUtil_GetMediaInterface(TScriptEngine in_engine, TDOMObj in_obj, MIFuncs **out_mi, slim_opaque *out_userdata);
TDOM1AttrInfo *DOMUtil_GetDOM1AttrInfoOfSimpleObj(TScriptEngine in_engine, TDOMObj in_obj);
#endif /* SLIM_CONFIG_USE_MEDIA */
slim_bool DOMUtil_IsValidQualifiedName(slim_split_ss *in_uri, slim_split_ss *in_qname, slim_split_ss *out_prefix, slim_split_ss *out_localname);
#ifdef SLIM_CONFIG_USE_WEBGL
slim_bool DOMUtil_IsDirtyImage(TScriptEngine in_engine, TDOMObj self);
#endif
slim_int DOMUtil_SerializeToString(TScriptEngine in_engine, TDOMArgs* in_argv, TDOMString *out_string);
void DOMUtil_GCUnlockEventListenerObj(TBrowser *in_browser, TPageEventListener_Script *in_listener);
slim_bool DOMUtil_Replace_Attr(TScriptEngine in_engine, TDOMObj in_obj, jsbFString *in_prop, TDOMValue in_val);
slim_bool DOMUtil_IsInvalidCharInName(slim_char *in_name, slim_int in_name_len);
slim_bool DOMUtil_IsPaneWaitingReply(TBrowserPane *in_pane);
slim_bool DOMUtil_CheckSameOriginPolicy(TURLSchemeInfoClass *in_scheme_class, TURLString in_obj_url, TURLString in_ref_url, slim_bool in_check_path);
slim_bool DOMUtil_RangePartiallySelectsNodes(TPageOutline *in_outline, slim_pix in_start_pix, slim_pix in_end_pix);

#define DOMUtil_NewUTF16SSFromArchCharSetSS(in_s, in_s_len, in_charset, out_utf16_len) JSUtil_NewUTF16SSFromArchCharSetSS((in_s), (in_s_len), (in_charset), (out_utf16_len))
#define DOMUtil_DeleteUTF16SS(s) JSUtil_DeleteUTF16SS((s))
#define DOMUtil_NewArchCharSetSSFromUTF16SS(in_s, in_s_len, in_charset, out_arch_charset_len) JSUtil_NewArchCharSetSSFromUTF16SS((in_s), (in_s_len), (in_charset), (out_arch_charset_len))
#define DOMUtil_NewArchCharSetSSFromUTF16FS(in_fcs, in_charset, out_arch_charset_len) JSUtil_NewArchCharSetSSFromUTF16FS((in_fcs), (in_charset), (out_arch_charset_len))
#define DOMUtil_DeleteArchCharSetSS(s) JSUtil_DeleteArchCharSetSS((s))
#define DOMUtil_GetArchCharSet(in_class) JS_GetArchCharSet((in_class))
#define DOMUtil_ConvertCharSetToSII(charset) JSUtil_ConvertCharSetToSII((charset))

/* XMLHttpRequest */

slim_int DOMBind_NewXMLDocumentWindow(TDOMBindClass *in_class, TBrowserPane *in_pane, TDOMBind *in_bind,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_int in_charset,
	slim_pix *out_window_pix, slim_pix *out_root_pix);
slim_int DOMBind_NewXMLHttpRequest(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val);
void DOMBind_XMLHttpRequest_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class);
void DOMBind_PermitHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object);
void DOMBind_AbortHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object);
void TScriptEngine_parseFromString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);

/* [Loom] common implementation for progressive method */
void DOMUtil_SilkwormToLoom(jsFState *in_js, TScriptEngine *out_engine, TDOMObj *out_this, TDOMObj *out_func);
sii_bool jsbFBindObject_DOMMethodCommon_PrepareFrameData(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMMethodCommon_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMMethodCommon_DOM0_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMMethodCommon_DOM1_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMMethodCommon_DOM2_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#if defined SLIM_CONFIG_USE_WEBGL || defined SLIM_CONFIG_USE_TYPEDARRAYS
sii_bool jsbFBindObject_DOMMethodCommon_DOM712_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#endif
sii_bool jsbFBindObject_DOMMethodCommon_DOM822_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#define jsbFBindObject_DOMAttrCommon_GetPrepareFrameData jsbFBindObject_DOMMethodCommon_PrepareFrameData
#define jsbFBindObject_DOMAttrCommon_PutPrepareFrameData jsbFBindObject_DOMMethodCommon_PrepareFrameData
sii_bool jsbFBindObject_DOMAttrCommon_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMAttrCommon_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_CCodeProcCommon_Call(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMSpecialAttr_PreCheck(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMSpecialAttr_Get(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMSpecialAttr_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMSpecialAttr_GetterReturn(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_DOMSpecialAttr_PutIfNodeDeleted(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#define jsbFBindObject_DOMSpecialAttr_SetterReturn jsbFBindObject_DOMSpecialAttr_GetterReturn
#ifndef STB_PATCHES_246 /* code moved from loom_dom_util.c to slim_nsplugin_dom.c */
#define jsbFBindObject_DOMNDCAttr_Get jsbFBindObject_DOMSpecialAttr_Get
sii_bool jsbFBindObject_DOMNDCAttr_Put(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#endif /* STB_PATCHES_246 */

/* [loom] common implementation for attribute accessor */
sii_bool DOMUtil_AttrPreCheck(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *info, slim_int in_type);

#ifdef SLIM_CONFIG_LOOM_DEBUG
TDOMAttrProc DOMUtil_FindAttrProcX(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_attr, slim_char *in_purpose);
#define DOMUtil_FindAttrProc(e,o,m,p) DOMUtil_FindAttrProcX((e),(o),(m),(p))
#else
TDOMAttrProc DOMUtil_FindAttrProcX(TScriptEngine in_engine, TDOMObj in_obj, TDOMAttrInfo *in_attr);
#define DOMUtil_FindAttrProc(e,o,m,p) DOMUtil_FindAttrProcX((e),(o),(m))
#endif

/* [loom] call getter/setter in stack mode. */
sii_bool DOMUtil_DoCallGetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj);
sii_bool DOMUtil_DoCallSetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj, jsFValue in_value);

/* [loom] progress methods for loom */
sii_bool DOMUtil_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressiveX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index);
#if defined SLIM_CONFIG_USE_WEBGL || defined SLIM_CONFIG_USE_TYPEDARRAYS
sii_bool DOMUtil_ToStringAndObjProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index,sii_int in_objindex);
sii_bool DOMUtil_ToStringAndObjProgressive0_1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive0_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive0_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive1_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive1_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_PushArgumentsForAttachShader(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive2_3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive3_4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToStringAndObjProgressive3_5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#endif
sii_bool DOMUtil_ToNumberProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToNumberProgressive13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

sii_bool DOMUtil_ToBooleanProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_ToBooleanProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

sii_bool DOMUtil_JustPushProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressive14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool DOMUtil_JustPushProgressiveX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

sii_bool DOMUtil_Common_DOMMethodRetry(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

slim_int DOMUtil_FormatDOMObject(TScriptEngine in_engine, TDOMObj in_obj, slim_char *out_s);

slim_bool DOMUtil_PropDomAttr(jsFPropertyRef *in_propref);
slim_bool DOMUtil_PropDomMethod(jsFState *self, jsFPropertyRef *in_propref);

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
slim_bool DOMUtil_GetSetObjectDataAttr(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TDOMValue *inout_val, slim_bool in_get);
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

/* debug */

#ifdef SLIM_CONFIG_DOM_DEBUG
#define SLIM_DOM_DPW(self,args) { \
	if ((self)->fClass->fPrintfProc) { \
		(*(self)->fClass->fPrintfProc) args ;\
}}
#define SLIM_DOM_DP_INFO(self,if_num,info,args) { \
	if ((self)->fClass->fPrintfProc) { \
		(*(self)->fClass->fPrintfProc)("%s.%s, ", DOMBind_GetIFName((self)->fClass, (if_num)), (info)) ;\
		(*(self)->fClass->fPrintfProc) args ;\
		(*(self)->fClass->fPrintfProc)("\r\n");\
}}
#define SLIM_DOM_DP(self,args) { \
	if ((self)->fClass->fPrintfProc) { \
		(*(self)->fClass->fPrintfProc) args ;\
		(*(self)->fClass->fPrintfProc)("\r\n");\
}}
void TDOMBindEntry_DebugDump(TDOMBindEntry *self, TDOMBind *in_bind);

enum {
	SLIM_DOM_NOTIFY_INITIALIZE,
	SLIM_DOM_NOTIFY_ADD_BIND,
	SLIM_DOM_NOTIFY_REMOVE_BIND,
	SLIM_DOM_NOTIFY_NA_ATTR,
	SLIM_DOM_NOTIFY_NA_METHOD,
	SLIM_DOM_NOTIFY_FEW_ARG,
	SLIM_DOM_NOTIFY_INVALID_WINDOW,
	SLIM_DOM_NOTIFY_FINALIZE,
	SLIM_DOM_NOTIFIES
};

#define SLIM_DOM_NOTIFY(bind, op, arg1, arg2) { \
	if ((bind)->fClass->fNotifyProc) { \
		(*(bind)->fClass->fNotifyProc)(bind, op, (slim_opaque)arg1, (slim_opaque)arg2);\
}}

#define SLIM_DOM_CLASS_NOTIFY(bind_class, op, arg1, arg2) { \
	if ((bind_class)->fNotifyProc) { \
		(*(bind_class)->fNotifyProc)(slim_nil, op, (slim_opaque)arg1, (slim_opaque)arg2);\
}}

#else
#define SLIM_DOM_DP(self,args)					{}
#define SLIM_DOM_DPW(self,args)					{}
#define SLIM_DOM_DP_INFO(self,if_num,info,args) {}
#define TDOMBindEntry_DebugDump(self, bind)		{}
#define SLIM_DOM_NOTIFY(bind, op, arg1, arg2) 	{}
#define SLIM_DOM_CLASS_NOTIFY(bind_class, op, arg1, arg2)	{}

#endif /* SLIM_CONFIG_DOM_DEBUG */

/* TDOMObj_DOMObj */

#define TDOMObj_DOMObj__ValueVTable JSObject__ValueVTable

#define TDOMObj_DOMObj__Tidy JSObject__Tidy

#define TDOMObj_DOMObj__CountChildCells JSObject__CountChildCells

#define TDOMObj_DOMObj__GetNthField JSObject__GetNthField

#define TDOMObj_DOMObj__DefaultValue JSObject__DefaultValue

#define TDOMObj_DOMObj__Construct JSObject__Construct

#define TDOMObj_DOMObj__Call JSObject__Call

#define TDOMObj_DOMObj__ExecProgress JSObject__ExecProgress

sii_bool TDOMObj_DOMObj__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, slim_bool in_keys_prototype);

#define TDOMObj_DOMObj__HasInstance JSObject__HasInstance

#define TDOMObj_DOMObj__GetEqValue JSObject__GetEqValue

jsFCellObject *TDOMObj_DOMObj__InitialPrototype(jsFCellObject *self, jsFState *in_js);

jsFPropertyRef_EError TDOMObj_DOMObj__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);

jsFPropertyRef_EError TDOMObj_DOMObj__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);

slim_bool TDOMObj_DOMObj_CheckPropSameOriginPolicy(jsFCellObject *self, jsFState *in_js, jsFPropertyRef_EError *out_ref_err, jsFOwnPropertyRef *out_ownpropref);

slim_bool TDOMObj_DOMObj_CheckEnumSameOriginPolicy(jsFCellObject *self, jsFState *in_js);

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* end SLIM_CONFIG_LOOM */
#endif
