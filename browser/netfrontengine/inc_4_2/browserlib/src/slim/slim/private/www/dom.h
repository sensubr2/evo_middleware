/*
	dom.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM_H_PRIVATE
#define SLIM_DOM_H_PRIVATE

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#include <slim/private/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */

#include <slim/private/token/htel.h>
#include <slim/private/token/domfeature.h>

SLIM_BEGIN_C_LINKAGE
#ifdef SLIM_CONFIG_DOM

/*                        */
/* JavaScript-DOM binding */
/*                        */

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
#define TDOMObj_SetGCGray(classe, obj) TJSObject_SetGCGray((classe), (obj))
#define TDOMObj_ResetClass(classe, obj, final) TJSObject_ResetClass((classe), (obj), (final))
#define TDOMObj_SetClass(classe, obj, objclass) TJSObject_SetClass((classe), (obj), (objclass))
#define TDOMObj_Class(classe, obj) (TJSObject_Class((classe), (obj)))
#define TDOMObj_SetDOMValue(classe, obj, vp) (TJSObject_SetValue((classe),(obj),(vp)))
#define TDOMObj_DOMValue(classe, obj, vp) (TJSObject_Value((classe),(obj),(vp)))
#define TDOMObj_SetPrototype(classe, obj, prototype) (TJSObject_SetPrototype((classe), (obj), (prototype)))
#define iTDOMObj_SetClass(iobj, classe) (iTJSObject_SetClass((iobj), (classe)))
#define iTDOMObj_SetPrototype(iobj, prototype) (iTJSObject_SetPrototype((iobj), (prototype)))

#define iTDOMObj_IsDOMObjX(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_OBJECT)
#define iTDOMObj_IsClassObj(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_CLASS)
#define iTDOMObj_IsProtoObj(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_PROTO)
#define iTDOMObj_IsRedirectObj(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_REDIRECT)
#define iTDOMObj_IsDormantObjX(iobj) ((iobj)->fClass->fID == SLIM_OBJCLASS_DOM_DORMANT)
#define iTDOMObj_CheckGetBind(iobj) (iTDOMObj_IsDOMObjX(iobj) || iTDOMObj_IsClassObj(iobj) || iTDOMObj_IsProtoObj(iobj) || iTDOMObj_IsRedirectObj(iobj))
#define iTDOMObj_CheckGetBindPix(iobj) (iTDOMObj_CheckGetBind(iobj))
#define iTDOMObj_CheckGetInterface(iobj) (iTDOMObj_CheckGetBind(iobj) || iTDOMObj_IsDormantObjX(iobj))
#define iTDOMObj_CheckGetWindowPix(iobj) (iTDOMObj_CheckGetBind(iobj) || iTDOMObj_IsDormantObjX(iobj))

#define iTDOMObj_SetInterface(iobj, iftype)	{SLIM_ASSERT_TYPE((iobj)->fUserData1, slim_short); (iobj)->fUserData1 = (slim_short)(iftype);}
#define iTDOMObj_GetInterface(iobj)			(SLIM_ASSERT(iTDOMObj_CheckGetInterface(iobj)), (iobj)->fUserData1)
#define iTDOMObj_SetBind(iobj, dom)			((iobj)->fValue.uBase.fType = (slim_int)(dom))
#define iTDOMObj_GetBind(iobj)				(SLIM_ASSERT(iTDOMObj_CheckGetBind(iobj)), (TDOMBind*)((iobj)->fValue.uBase.fType))
/* we assume sizeof(*), sizeof(slim_pix) <= sizeof(slim_int) */
/* in case method object, do not SetBindPix, becauce it will over write JavaScript managment info */
#define iTDOMObj_SetBindPix(iobj, pix)		((iobj)->fValue.uIntpair.fInt1 = (slim_int)(pix))
#define iTDOMObj_GetBindPix(iobj)			(SLIM_ASSERT(iTDOMObj_CheckGetBindPix(iobj)), (slim_pix)((iobj)->fValue.uIntpair.fInt1))
#define iTDOMObj_SetWindowPix(iobj, pix)	((iobj)->fValue.uIntpair.fInt2 = (slim_int)(pix))
#define iTDOMObj_GetWindowPix(iobj)			(SLIM_ASSERT(iTDOMObj_CheckGetWindowPix(iobj)), (slim_pix)((iobj)->fValue.uIntpair.fInt2))

#define TDOMArgsContainer_Initialize(self)	(TLinearArray_Initialize(&(self)->fBase, sizeof(TDOMValue)))
void TDOMArgsContainer_Finalize(TDOMArgsContainer *self);
#define TDOMArgsContainer_Length(self)		(TLinearArray_Length(&(self)->fBase))
#define TDOMArgsContainer_LocateItem(self,i)	((TDOMValue*)TLinearArray_LocateItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_UnlocateItem(self,i)	(TLinearArray_UnlocateItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_LockItem(self,i)		((TDOMValue*)TLinearArray_LockItem(&(self)->fBase, (i)))
#define TDOMArgsContainer_UnlockItem(self,i)	(TLinearArray_UnlockItem(&(self)->fBase, (i)))
slim_int TDOMArgsContainer_Append(TDOMArgsContainer *self, TDOMValue *in_value);
#define TDOMArgsContainer_BeginVisit(self,ix,visit) (TLinearArray_BeginVisit(&(self)->fBase,(ix),(visit)))
#define TDOMArgsContainer_EndVisit(self,visit)		(TLinearArray_EndVisit(&(self)->fBase,(visit)))
#define TDOMArgsContainer_VisitAt(self,ix,visit)	(TLinearArray_VisitAt(&(self)->fBase,(ix),(visit)))

#define TDOMArgs_Length(arg)				TJSRegArray_Length(arg)
#define TDOMArgs_LockItem(arg,i)			TJSRegArray_LockItem((arg),(i))
#define TDOMArgs_UnlockItem(arg,i)			TJSRegArray_UnlockItem((arg),(i))
#define TDOMArgs_LocateItem(arg,i)			TJSRegArray_LocateItem((arg),(i))
#define TDOMArgs_UnlocateItem(arg,i)		TJSRegArray_UnlocateItem((arg),(i))
#define TDOMArgs_Display(arg)				TJSRegArray_Display(arg)
#define TDOMArgs_ToPrimitive(engine,arg,i)	TJSRegArray_ToPrimitive((engine), (arg), (i), JS_HINT_NOHINT)
#define TDOMArgs_ToString(se,arg,i)			TJSRegArray_ToString((se),(arg),(i))
#define TDOMArgs_ToStringDefaultSS(se,arg,i,str,len) TJSRegArray_ToStringDefaultSS(se,arg,i,str,len)
#define TDOMArgs_ToBoolean(se,arg,i)		TJSRegArray_ToBoolean((arg),(i))
slim_int TDOMArgs_GetDOMObj(TDOMArgs *self, slim_int in_i, TDOMObj *out_obj);
slim_bool TDOMArgs_GetDOMString(TScriptEngine in_engine, TDOMArgs *self, slim_int in_i, TDOMString *out_uri);
slim_bool TDOMArgs_ToNumber(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_int *out_n);
slim_bool TDOMArgs_ToDouble(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_n, slim_double *out_n, slim_bool *out_finite);
#define TDOMArgs_Move(dst,src)				TJSRegArray_Move((dst),(src))
#define TDOMArgs_GetItem(args, index, value) (TJSRegArray_GetItem((args), (index), (value)))
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
void TDOMArgs_GetItemAfterToString(TDOMArgs *self, slim_int in_index, slim_int in_obji,TDOMValue *out_value);
#endif

#define TDOMValue_SetNull(val)				TJSValue_SetNull(val)
#define TDOMValue_IsNull(val)				TJSValue_IsNull(val)
#define TDOMValue_SetBool(val,bool)			TJSValue_SetBool((val),(bool))
#define TDOMValue_GetBool(val)				TJSValue_Bool(val)
#define TDOMValue_IsBool(val)				TJSValue_IsBool(val)
#define TDOMValue_IsTrue(val)				TJSValue_IsTrue(val)
#define TDOMValue_IsFalse(val)				TJSValue_IsFalse(val)
#define TDOMValue_SetInt(val,obj)			TJSValue_SetInt((val),(obj))
#define TDOMValue_GetInt(val)				TJSValue_Int(val)
#define TDOMValue_IsInt(val)				TJSValue_IsInt(val)
#define TDOMValue_SetDouble(val,obj)		TJSValue_SetDouble((val),(obj))
#define TDOMValue_GetDouble(val)			TJSValue_Double(val)
#define TDOMValue_IsDouble(val)				TJSValue_IsDouble(val)
#define TDOMValue_IsFinite(val)				TJSValue_IsFinite(val)
#define TDOMValue_IsNumber(val)				TJSValue_IsNumber(val)
#define TDOMValue_SetObj(val,classe,obj)	TJSValue_SetObj((val),(classe),(obj))
#define TDOMValue_GetObj(val)				TJSValue_Obj(val)
#define TDOMValue_GetObjClass(value)		TJSValue_ObjClass(value)
#define TDOMValue_IsObj(val)				TJSValue_IsObj(val)
#define TDOMValue_IsDOMString(val)			TJSValue_IsString(val)
#define TDOMValue_SetDOMString(val,str)		TJSValue_SetJS((val),(str))
#define TDOMValue_GetDOMString(val)			TJSValue_JS(val)
#define TDOMValue_SetNewDOMString(val,str)	TJSValue_SetNTS((val),(str))
#define TDOMValue_SetUndefined(val)			TJSValue_SetUndefined(val)
#define TDOMValue_IsUndefined(val)			TJSValue_IsUndefined(val)
#define TDOMValue_SetUserData(vp, data) TJSValue_SetUserData((vp), (data))
#define TDOMValue_UserData(vp) (TJSValue_UserData(vp))

#define TDOMValue_MakeDOMString(val)     	TJSValue_MakeString(val)
#define TDOMValue_ToDOMString(val)			TJSValue_ToString(val)
#define TDOMValue_ToBoolean(value)			TJSValue_ToBoolean(value)
#define TDOMValue_ToInt32(value, cnt)		TJSValue_ToInt32((value), (cnt))
#define TDOMValue_ToDouble(value)			TJSValue_ToDouble(value)
#define TDOMValue_ToNumber(src, cnt, dst)	TJSValue_ToNumber((src), (cnt), (dst))
#define TDOMValue_FObj(value)				TJSValue_FObj(value)
#define TDOMValue_DeleteNewDOMString(value)	TJSValue_DeleteNTS(value)

#define TDOMValue_SetReservedForFutureUse(val,bind)	TJSValue_SetJS((val),(bind)->fEmptyDOMString)

#define TDOMValueString_ToTString(val)			TJSValueString_ToTString(val)
#define DOMString_NewCS(s)					JSString_NewCS(s)
#define DOMString_NewSS(s,len)				JSString_NewSS((s),(len))
#define DOMString_NewTS(str)				JSString_NewTS(str)
#define DOMString_NewFS(s)					JSString_NewFS(s)
#define DOMString_NewUS(s)					JSString_NewUS(s)
#define DOMString_NewDS(s)					JSString_NewJS(s)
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
#define TDOMString_FormatIntX(str,cookie,n,radix,padding,min_width,upper) TJSString_FormatIntX((str),(cookie),(n),(radix),(padding),(min_width),(upper))
#define TDOMString_FormatChar(str,cookie,c)	TJSString_FormatChar((str),(cookie),(c))
#define TDOMString_EndFormat(str,cookie)	TJSString_EndFormat((str),(cookie))
#define TDOMString_FormatTDOMValue(str,cookie,val)	TJSString_FormatTJSValue((str),(cookie),(val))

/* methods */
#define TScriptEngineContext_ContextObject(context) (TJSContext_ContextObject(context))
#define TScriptEngineClass_GetBindClass(classe)	((TDOMBindClass*)JS_UserData(classe))
#define TScriptEngineClass_RemoveObject(in_class, in_obj) TJSObjectSet_RemoveObject((in_class), (in_obj))
#define TScriptEngine_CharSet(self) (TJSThread_CharSet(self))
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
#define TScriptEngine_DefaultCCodeCall TJSCCodeObject_Call
#define TScriptEngine_DefaultDefineGetterSetter TJSObjectObject_DefineGetterSetter

#define TScriptEngine_InvokeGet				TJSObject_InvokeGet
#define TScriptEngine_InvokePutX			TJSObject_InvokePutX
#define TScriptEngine_InvokePut				TJSObject_InvokePut
#define TScriptEngine_InvokeCanPut			TJSObject_InvokeCanPut
#define TScriptEngine_InvokeHasProperty		TJSObject_InvokeHasProperty
#define TScriptEngine_InvokeDelete			TJSObject_InvokeDelete
#define TScriptEngine_InvokeDefaultValue	TJSObject_InvokeDefaultValue
#define TScriptEngine_InvokeEnumerate		TJSObject_InvokeEnumerate
#define TScriptEngine_InvokeFinalize		TJSObject_InvokeFinalize
#define TScriptEngine_InvokeApplyOperator	TJSObject_InvokeApplyOperator
#define TScriptEngine_InvokeDefineGetterSetter	TJSObject_InvokeDefineGetterSetter

#define TScriptEngine_WouldBlock(self)				TJSThread_WouldBlock(self)
#define TScriptEngine_IOSleep(self)					TJSThread_IOSleep(self)
#define TScriptEngine_CheckBreakProgress(self)		TJSThread_CheckBreakProgress(self)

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
TDOMObj TScriptEngine_NewNobindingObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype, TDOMObj in_prototype);
TDOMObj TScriptEngine_NewRedirectObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype);
TDOMObj TScriptEngine_NewClassObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype);
TDOMObj TScriptEngine_NewProtoObj(TScriptEngine self, TDOMBind *in_bind, slim_int in_iftype);
TDOMObj TScriptEngine_NewBoxObject(TScriptEngine in_engine, TDOMBind *in_bind, slim_int in_x, slim_int in_y, slim_int in_screen_x, slim_int in_screen_y, slim_int in_width, slim_int in_height);
void TScriptEngine_ThrowException(TScriptEngine self, slim_int in_code);
void TScriptEngine_ThrowSecurityException(TScriptEngine self);
slim_bool TScriptEngine_SetNewDOMStringSS(TScriptEngine self, TDOMValue *out_val, slim_char *in_s, slim_int in_len);
slim_bool TScriptEngine_DupArgv(TScriptEngine self, TDOMArgsContainer *out_dest, TDOMArgs *in_src, slim_int in_ofs);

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
void DOMBind_NotifyMutation(TDOMBindClass *in_class, TNetDoc *in_netdoc, slim_pix in_tree_pix, slim_pix in_tree2_pix);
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
void TDOMObj_GetBindAndInterface(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_int *out_iftype);
void TDOMObj_GetBindAndBindPix(TScriptEngineClass *in_class, TDOMObj self, TDOMBind **out_bind, slim_pix *out_pix);
slim_pix TDOMObj_GetBindPix(TScriptEngineClass *in_class, TDOMObj self);
slim_pix TDOMObj_GetTreePix(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_GetNetDocPix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix);
slim_bool TDOMObj_GetNetDoc(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc);
slim_bool TDOMObj_GetNodePix(TScriptEngineClass *in_class, TDOMObj self, TNetDoc **out_netdoc, slim_pix *out_pix, TDOMBindClass **out_bind_class, slim_int *out_iftype);
slim_bool TDOMObj_GetNodeOrDocumentFragmentPix(TScriptEngineClass *in_engine_class, TDOMObj in_obj, TNetDoc **out_netdoc, slim_pix *out_start_pix, slim_pix *out_end_pix);
slim_pix TDOMObj_GetDepotInputPix(TScriptEngine in_engine, TDOMObj self, TPageDepot **out_depot);
slim_int TDOMObj_GetDepotInputPix2(TScriptEngineClass *in_engine_class, TDOMObj self, TPageDepot** out_depot, slim_pix *out_pix);
slim_int TDOMObj_GetElementPix2(TScriptEngine in_engine, TDOMObj self, TPageEditor** out_editor, slim_pix *out_element_pix);
slim_pix TDOMObj_GetWindowPix(TScriptEngineClass *in_class, TDOMObj self);
slim_bool TDOMObj_GetPane(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane);
slim_int TDOMObj_GetPane2(TScriptEngineClass *in_engine_class, TDOMObj self, TBrowserPane **out_pane);
slim_bool TDOMObj_GetPane3(TScriptEngineClass *in_class, TDOMObj self, TBrowserPane **out_pane);
TURLString TDOMObj_GetURL(TScriptEngineClass *in_class, TDOMObj self);
TURLString TDOMObj_GetLocation(TScriptEngineClass *in_class, TDOMObj self);
TString TDOMObj_GetFragment(TScriptEngineClass *in_class, TDOMObj self);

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
#define DOMBind_AttrFind(self, in_mod, in_s, in_len, out_proc, out_name) \
	((*self->fModules.fEntry[in_mod].fAttrFind)(&self->fModules.fEntry[(in_mod)],(in_s),(in_len),(out_proc),(out_name)))
#define DOMBind_CheckIF(self, in_mod, in_flags, in_iftype) \
	((*self->fModules.fEntry[in_mod].fCheckIF)((in_flags), (in_iftype)))
TDOMObj TDOMBind_FindBind(TDOMBind *self, TDOMBindEntry *in_entry);
TDOMObj TDOMBind_FindNodeObj(TDOMBind *self, slim_pix in_window_pix, slim_pix in_tree_pix, slim_bool in_read_only);
void TDOMObj_GetListNodeObj(TScriptEngineClass *in_engine_class, TDOMObj in_simple_list_obj, TDOMObj *out_elem_obj, TToken **out_token);
TDOMMethodInfo *DOMBind_FindMethodInfo(TDOMBindClass *self, slim_int in_iftype, TFixedString in_prop, TDOMMethodProcInfo **out_proc_info);
TDOMIFInfo *DOMBind_GetIFInfo(TDOMBindClass *self, slim_int in_iftype);
slim_char *DOMBind_GetIFName(TDOMBindClass *self, slim_int in_iftype);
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

TDOMObj DOMBind_CreateProtoObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_int in_iftype);
TDOMObj TScriptEngine_CreateNobindingObjByConstructor(TScriptEngine in_engine, TDOMObj in_constructor);
TDOMObj TDOMBind_CreateBind(TDOMBind *self, TScriptEngine in_engine, TDOMBindEntry *in_entry, slim_pix in_window_pix,
					slim_int in_size, slim_int in_iftype, TDOMValue *out_val);
slim_bool TDOMBind_CreateWindowObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_obj, TDOMValue *out_val,
								   TBrowserPane *in_pane, slim_bool in_self);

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
slim_int TDOMObj_GetWWWCanvas(TScriptEngine in_engine, TDOMObj self, TWWWCanvas *out_wwwcanvas);
slim_int DOMUtil_GetCanvasWidthHeightAttr(TScriptEngine in_engine, TDOMObj in_obj,
										 slim_int in_default_value, slim_int in_tkid, TDOMValue *out_val);
TDOMString DOMUtil_ColorToString(TScriptEngine in_engine, TColor in_color);
slim_int DOMUtil_GetDrawImageRects(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs *in_argv, slim_int *out_args_len,
						  slim_double *out_sx, slim_double *out_sy, slim_double *out_sw, slim_double *out_sh,
						  slim_double *out_dx, slim_double *out_dy, slim_double *out_dw, slim_double *out_dh, slim_bool *out_finite);
slim_bool DOMUtil_GetWWWCanvasInfo(TScriptEngine in_engine, TDOMObj in_canvas_obj, TWWWCanvas *out_canvas, slim_double *out_width, slim_double *out_height);
slim_int DOMUtil_GetWWWImageInfo(TScriptEngineClass *in_engine_class, TDOMObj in_image_obj, TWWWImage *out_image, slim_double *out_width, slim_double *out_height);
TDOMObj TDOMBind_CreateCanvasGradientObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_opaque in_userdata, TDOMValue *out_val);
#ifdef SLIM_CONFIG_USE_WEBGL
TDOMObj TDOMBind_CreateTypedArraysObj(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, slim_handle in_userdata, TDOMValue *out_val,slim_int in_interface);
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
slim_bool DOMBind_CheckCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent);
TDOMObj DOMBind_PeekCreatedAttrNodeMap(TScriptEngine in_engine, TDOMObj in_parent);
void TDOMBind_RemoveHash(TDOMBind *self, slim_pix in_entry_pix);
TScriptEngineContext TDOMBind_Context(TDOMBind *self);
TDOMObj TDOMBind_ContextObject(TDOMBind *self);

void TScriptEngine_DetermineInvoker(TScriptEngine self, TDOMObj in_obj, TInvokerInfo *out_info);
void TDOMBind_ZapCommands(TDOMBind *self);
enum {
	SLIM_DOM_SOP_TYPE_PUT,
	SLIM_DOM_SOP_TYPE_GET,
	SLIM_DOM_SOP_TYPE_METHOD,
	SLIM_DOM_SOP_TYPES
};
slim_bool TScriptEngine_CheckXHRPolicy(TScriptEngine self, TURLString in_target_url);
slim_bool TScriptEngine_CheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url);
slim_bool TScriptEngine_CheckSameOriginPolicy(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type);
slim_bool TScriptEngine_DefaultCheckSameOriginPolicyUS(TScriptEngine self, TURLString in_target_url, slim_bool in_xhr);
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
void TScriptEngine_SubmitReset(TScriptEngine self, TDOMObj in_obj, slim_bool in_submit);
void TScriptEngine_Alert(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len);
void TScriptEngine_Confirm(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_positive_label, slim_int in_positive_label_len, slim_char *in_negative_label, slim_int in_negative_label_len);
void TScriptEngine_Prompt(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, slim_char *in_message, slim_int in_message_len, slim_char *in_default_reply, slim_int in_default_reply_len);
void TScriptEngine_OpenWindow(TScriptEngine self, TDOMObj in_obj, TDOMBind *in_bind, TBrowserPane *in_src_pane, TFixedString in_window_name, TFixedString in_feature, TContentRequest *in_req);
void TScriptEngine_CloseWindow(TScriptEngine self, TDOMObj in_obj, TBrowserWindow *in_window, TBrowserPane *in_src_pane);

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
#define TDomBind_IsLegalDomain(self,domain,domainlen)	(HTTPStream_IsLegalDomain(TBrowser_HTTPStreamClass((self)->fClass->fBrowser), (domain), (domainlen), (slim_true)))

/* dom1 */

#define SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD		0x00000001
#define SLIM_EDITOR_ELEMRECT_FLAG_CLIENT		0x00000002
#define SLIM_EDITOR_ELEMRECT_FLAG_SCROLL		0x00000004
#define SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY	0x00000008
slim_int TPageEditor_ElementRect(TPageEditor *self, slim_pix in_element_pix, slim_int in_flag, TRect *out_r);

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
slim_bool DOMUtil_GetSpecialCase(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_val);
slim_int DOMUtil_ChangeSelectLength(TScriptEngine in_engine, TDOMObj in_col_obj, slim_int in_new_length, TInvokerInfo *in_invoker);
slim_int DOMUtil_SetSpecialCase(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_val);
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
void DOMUtil_GetSetOptionSelected(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetInputChecked(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
						 TToken *in_info, TDOMValue *out_val, slim_bool in_get);
void DOMUtil_GetSetInputValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_objiftype,
							  TToken *in_info, TDOMValue *out_val, slim_bool in_get);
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
slim_int DOMUtil_CreateElementNS(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_pix *out_outline_pix, TDOMObj *out_obj);
void DOMUtil_Method_NewImage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
void DOMUtil_Method_NewOption(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
slim_int DOMUtil_CloneNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix, TNetDoc *in_target_netdoc, slim_pix in_tree_pix, slim_bool in_deep, TDOMObj *out_obj);
slim_int DOMUtil_ImportNode(TDOMBindClass *in_bind_class, TScriptEngine in_engine, slim_pix in_window_pix, TNetDoc *in_target_netdoc, TNetDoc *in_src_netdoc, slim_pix in_src_tree_pix, slim_bool in_deep, TDOMObj *out_obj);
slim_bool DOMUtil_IsWaitForEditor(TNetDoc *in_netdoc, slim_pix in_outline_pix);
slim_int DOMUtil_FindEventType(slim_char **inout_str, slim_int *inout_len, slim_bool in_remove_prefix);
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
slim_int DOMUtil_ReplaceTextData(TNetDoc *in_netdoc, slim_pix in_pix, slim_int in_offset, slim_int in_count,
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
slim_bool DOMUtil_IsValidQualifiedName(slim_split_ss *in_uri, slim_split_ss *in_qname, slim_split_ss *out_prefix, slim_split_ss *out_localname);
#ifdef SLIM_CONFIG_USE_WEBGL
slim_bool DOMUtil_IsDirtyImage(TScriptEngine in_engine, TDOMObj self);
#endif
slim_int DOMUtil_SerializeToString(TScriptEngine in_engine, TDOMArgs* in_argv, TDOMString *out_string);

/* XMLHttpRequest */

slim_int DOMBind_NewXMLDocumentWindow(TDOMBindClass *in_class, TBrowserPane *in_pane, TDOMBind *in_bind,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_int in_charset,
	slim_pix *out_window_pix, slim_pix *out_root_pix);
slim_int DOMBind_NewXMLHttpRequest(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val);
void DOMBind_XMLHttpRequest_Initialize(TDOMBindClass *in_class);
void DOMBind_PermitHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object);
void DOMBind_AbortHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object);
void TScriptEngine_parseFromString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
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

#else
#define SLIM_DOM_DP(self,args)					{}
#define SLIM_DOM_DPW(self,args)					{}
#define SLIM_DOM_DP_INFO(self,if_num,info,args) {}
#define TDOMBindEntry_DebugDump(self, bind)		{}
#define SLIM_DOM_NOTIFY(bind, op, arg1, arg2) 	{}

#endif /* SLIM_CONFIG_DOM_DEBUG */

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* end !SLIM_CONFIG_LOOM */
#endif
