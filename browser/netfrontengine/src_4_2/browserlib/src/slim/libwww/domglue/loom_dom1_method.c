/*
	loom_dom1_method.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/www/domevent.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/domevent.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/domev.h>
#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/webgl/webgl_instance_peer.h>
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/mediaplayer/mp_peer.h>
#include <slim/www/npglue.h>
#ifdef SLIM_CONFIG_USE_WEBGL
#include <slim/private/www/canvas.h>
#endif
#endif /* SLIM_CONFIG_USE_MEDIA */

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#include "../dom/slim_dom_ext_framework.h"
#endif /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
/* VideoBroadcast object function prototypes */
void OIPFVideoBroadcastPrototype_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* AVControlObject function prototypes */
void OIPFAVControlPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
#ifdef STB_PATCHES_HBBTV_QUEUE
void OIPFAVControlPrototype_queue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
#endif /* STB_PATCHES_HBBTV_QUEUE */
void OIPFAVControlPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
slim_bool OIPFAVControlPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v);
/* oipfDrmAgent function prototypes */
void OIPFDrmAgentPrototype_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDrmAgentPrototype_sendContentPurchaseMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv);
/* oipfDownloadManager function prototypes */
void OIPFDownloadManagerPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfDownloadTrigger */
void OIPFDownloadTriggerPrototype_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadTriggerPrototype_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfParentalControlManager */
void OIPFParentalControlManagerPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfCapabilities */
void OIPFCapabilitiesPrototype_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfApplicationManager */
void OIPFApplicationManagerPrototype_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

slim_int TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#if (defined SLIM_CONFIG_USE_HBBTV) || (defined SLIM_CONFIG_USE_MEDIA)
slim_int
TDOMExt_GetInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID** out_instanceID)
{
	slim_int ret;
	slim_pix plugin_pix;
	TNSPlugin* plugin;
	TNSPlugin_Instance* pluginInstance;

	ret = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_pix); 
	if (ret != SLIM_E_OK) {
		return ret;
	}

	if (!plugin || !plugin_pix) {
		return SLIM_E_GENERIC;
	}

	pluginInstance = TNSPlugin_LocateItem(plugin, plugin_pix);
    *out_instanceID = &pluginInstance->fOIPFInstanceID;
	TNSPlugin_UnlocateItem(plugin, plugin_pix);

	return SLIM_E_OK;
}
#endif /* (defined SLIM_CONFIG_USE_HBBTV) || (defined SLIM_CONFIG_USE_MEDIA) */
#else
#ifdef SLIM_CONFIG_USE_MEDIA
extern slim_int
MP_GetInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID** out_instanceID);
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
extern TOIPFInstanceID* gVideoInstanceId ;
#endif
#endif
#endif


static void
DOMUtil_SetDOMRangeInvoker(TScriptEngine in_engine, TDOMObj in_range, slim_int in_invoker)
{
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindRangeObjEntry *entry;

	TDOMObj_GetBindAndBindPix(TScriptEngine_Class(in_engine), in_range, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	entry->fInvoker = in_invoker;
	TDOMBind_UnlocateEntry(bind, entry_pix);
}

#define DOMUtil_ResetDOMRangeInvoker(engine, range) DOMUtil_SetDOMRangeInvoker((engine),(range),(SLIM_DOMRANGE_METHOD_NONE))

static TDOMObj
DOMUtil_GetDOMObj(TScriptEngine in_engine, TDOMValue *in_value)
{
	TScriptEngineClass *engine_class;
	TDOMObj obj;

	engine_class = TScriptEngine_Class(in_engine);

	if (!jsFValue_IsObject(*in_value)) {
		return TDOMObj_Nil;
	}
	obj = TDOMValue_GetObj(in_value);
	if (!TDOMObj_IsDOMObj(engine_class, obj)) {
		return TDOMObj_Nil;
	}
	
	return obj;
}

static slim_int
DOMUtil_CreateDocumentFragmentObj(TScriptEngine in_engine, TDOMObj in_document_obj, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix window_pix, pix;

	if (!TDOMObj_GetNetDoc(engine_class, in_document_obj, &netdoc)) {
		TDOMValue_SetNull(out_val);
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	pix = TPageOutline_NewRoot(outline);
	if (pix == slim_pix_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_document_obj);
	if (TDOMObj_IsNil(DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, pix, slim_false, SLIM_DOM1_IF_DocumentFragment, out_val))) {
		TPageOutline_DeleteNode(outline, pix);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

/* [loom] Context object of DOM traversal and DOM range */

struct jsFCellContext_ {
	jsFCell b;
	slim_pix fPix0;
	slim_pix fPix1;
	slim_pix fPix2;
	slim_pix fPix3;
	slim_pix fPix4;
	slim_pix fPix5;
	slim_bool fBool0;
	slim_bool fBool1;
	slim_bool fBool2;
	slim_int fInt0;
	slim_int fInt1;
};
typedef struct jsFCellContext_ jsFCellContext;

#define jsFValueContext__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueContext__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueContext__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueContext__ToObject jsFValue__ToObject

#define jsFCellContext__ValueVTable { jsFValue_TYPE_CONTEXT, jsFValueContext__BooleanValueOf, jsFValueContext__PrimitiveToNumber, jsFValueContext__PrimitiveToString, jsFValueContext__ToObject, }

static void
jsFCellContext__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
}

static sii_int
jsFCellContext__CountChildCells(jsFCell *self)
{
    return 0;
}

static jsFCell **
jsFCellContext__GetNthField(jsFCell *self, sii_int in_n)
{
	return sii_nil;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellContext_gVTable = {
    jsFCellContext__ValueVTable,
    jsFCellContext__Tidy,
    jsFCellContext__CountChildCells,
    jsFCellContext__GetNthField,
    sii_nil,
};

jsFCellContext *
jsFState_NewCellContext(jsFState *self)
{
    jsFCellContext *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellContext_gVTable);
    return obj;
}

#define jsFValue_IsCellContext_(self) (jsFValue_IsCell(self) && jsFValue_GetCell(self)->fValueType == jsFValue_TYPE_CONTEXT)
#define jsFValue_ValueOfCellContext_(ctx) jsFValue_ValueOfCell(ctx)
#define jsFStack_PushCellContext_(self, ctx, js) ((void)((self)->fBuffer[(self)->fCurrentLength] = jsFValue_ValueOfCellContext(ctx), (self)->fCurrentLength++))
#define jsFState_PushCellContext_(self, ctx) jsFStack_PushCellContext(&(self)->fStack, ctx, self)
#define jsFValue_GetCellContext_(self) sii_down_cast(jsFCellContext *, jsFValue_RawGetCell(self))

#ifdef SII_CONFIG_DEBUG

static sii_bool
jsFValue_IsCellContext(jsFValue self)
{
	return jsFValue_IsCellContext_(self);
}

static jsFValue
jsFValue_ValueOfCellContext(void *in_ctx)
{
	return jsFValue_ValueOfCellContext_(sii_reint_cast(jsFCellContext *, in_ctx));
}

static void 
jsFStack_PushCellContext(jsFStack *self, jsFCellContext *in_ctx, jsFState *in_js)
{
	jsFStack_PushCellContext_(self, in_ctx, in_js);
}

static void
jsFState_PushCellContext(jsFState *self, jsFCellContext *in_ctx)
{
	jsFState_PushCellContext_(self, in_ctx);
}

static jsFCellContext *
jsFValue_GetCellContext(jsFValue self)
{
	SII_ASSERT(jsFValue_IsCellContext(self));
	return jsFValue_GetCellContext_(self);
}

#else

#define jsFValue_IsCellContext(self) jsFValue_IsCellContext_(self)
#define jsFValue_ValueOfCellContext(ctx) jsFValue_ValueOfCellContext_(ctx)
#define jsFStack_PushCellContext(self, ctx, js) jsFStack_PushCellContext_(self, ctx, js)
#define jsFState_PushCellContext(self, ctx) jsFState_PushCellContext_(self, ctx)
#define jsFValue_GetCellContext(self) jsFValue_GetCellContext_(self)

#endif

void
DOM1_Method_addColorStop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double offset;
	TDOMString color_str;
	TScriptEngineClass *engine_class;
	TColor color;
	slim_bool valid_color, finite;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindCanvasGradientObjEntry *entry;
	TCanvasGradient gradient;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_addColorStop);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addColorStop()"));
    /*
      CanvasGradient            retval = void, args = {in float offset,  in DOMString color}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_addColorStop->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "addColorStop()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &offset, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	color_str = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!color_str) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TDOMString_Delete(color_str);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasGradient) {
		TDOMString_Delete(color_str);
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	valid_color = slim_www_read_css3_color(TDOMString_Lock(color_str), TDOMString_Length(color_str), &color);
	TDOMString_Unlock(color_str);
	TDOMString_Delete(color_str);
	if (!valid_color) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = (TDOMBindCanvasGradientObjEntry *) TDOMBind_LocateEntry(bind, entry_pix);
	gradient = (TCanvasGradient) entry->fUserData;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	err = TCanvasGradient_AddColorStop(gradient, offset, color);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "addColorStop()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
DOM1_Method_addEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len;
	slim_char *s;
	slim_bool use_capture, b;

    SLIM_ENTER(DOM1_Method_addEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addEventListener()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_false);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	flag = use_capture ? SLIM_PAGELISTENER_FLAG_USECAPTURE : SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type))
		flag = SLIM_FLAG_NONE;
#endif
	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}
#ifdef SLIM_CONFIG_USE_HBBTV
slim_int StreamEventListenerArgumentParsing(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool enable, TDOMString *out_domus, TDOMObj *out_fobj)
{
	TVideoBroadcastObjectValue	*pData = slim_nil;
	TDOMStringFormatCookie		cookie;
	TDOMString		dom_url, dom_str, domus;
	TDOMObj			fobj;
	TDOMValue		v;
	TOIPFInstanceID	*instanceId = slim_nil;
	TDOMValue		arg0;
	TDOMValue		arg1;
	slim_char		*u = slim_nil;
	slim_char		*s = slim_nil;
	slim_int		ulen, slen, err = SLIM_E_OK;
	slim_handle		hndl = slim_nil;

#ifdef STB_PATCHES_231
	slim_bool use_args_url = slim_false;
#endif /* STB_PATCHES_231 */
	
	if(!out_fobj || !out_domus) {
		return SLIM_E_INVAL;
	}
	TDOMArgs_GetItem(in_argv, 0, &arg0);
	if (!TDOMValue_IsDOMString(&arg0)) {
		return SLIM_E_INVAL;
	}
	dom_url = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (!dom_url) {
		return SLIM_E_INVAL;
	}
	TDOMArgs_GetItem(in_argv, 1, &arg1);
	if (!TDOMValue_IsDOMString(&arg1)) {
		return SLIM_E_INVAL;
	}
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 1);
	if (!dom_str) {
		return SLIM_E_INVAL;
	}
	TDOMArgs_GetItem(in_argv, 2, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		return SLIM_E_INVAL;
	}

	/* added typecast to satisfy ST20 compiler */
	/* (TScriptEngineClass *in_class, TDOMObj self) */
	hndl = TDOMObj_GetObjectValue((TScriptEngineClass *) in_engine, in_obj);
	if (!hndl)
	{
		return SLIM_E_NOTFOUND;
	}
	
	pData = slim_handle_lock(hndl);
	if ( slim_nil == pData) {
		slim_handle_unlock(hndl);
		return SLIM_E_NOMEM;
	}
	instanceId = &pData->fOipfInstanceID;
	slim_handle_unlock(hndl);

	/* SLIM_DP(("StreamEventListenerArgumentParsing instance fType = %d  fUserData = %x\n", instanceId.fType, instanceId->fUserData)); */
	u = TDOMString_Lock(dom_url);
	s = TDOMString_Lock(dom_str);
	ulen = TDOMString_Length(dom_url);
	slen = TDOMString_Length(dom_str);
#ifdef STB_PATCHES_231
	/* in case of a incomplete URL the base URL of the actual app is added */	
	if ((ulen >= 7) && (0 == slim_strncmp_nocase(u, SLIM_T("http://"), 7))){
		/* no change needed because it is a complete http URL */
		use_args_url = slim_true;
	}
	else if ((ulen >= 6) && (0 == slim_strncmp_nocase(u, SLIM_T("dvb://"), 6))){
		/* no change needed because it is a complete dvb URL */
		use_args_url = slim_true;
	}
	else{
		/* create a new string with base url + u */
		
		slim_int complete_url_len = 0;
		slim_char *complete_url;
		TURLString location;
		
		location = TDOMObj_GetLocation(in_engine->fClass, in_obj);
		if (location != slim_nil){
			complete_url_len = TURLString_Length(location) + ulen;					
			SLIM_ASSERT(complete_url_len > 0);
			complete_url = (slim_char*)slim_memory_alloc(complete_url_len+1);
			if (s != slim_nil) {
				complete_url[0] = SLIM_C('\0');
				slim_strcat(complete_url, TURLString_Lock(location));
				TURLString_Unlock(location);
				slim_strcat(complete_url, u);
				
				/* Peer filtering notification */
				/* SLIM_DP(("StreamEventListenerArgumentParsing complete_url = %s  s = %s  enable = %d\n", complete_url, s, enable)); */
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, instanceId, complete_url, s, enable);
				slim_memory_free(complete_url);
			}
		}
	}
	if (use_args_url == slim_true){
#endif /* STB_PATCHES_231 */
		/* Peer filtering notification */
		/* SLIM_DP(("StreamEventListenerArgumentParsing url = %s  s = %s  enable = %d\n", u, s, enable)); */
		OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, instanceId, u, s, enable);
#ifdef STB_PATCHES_231
	}
#endif /* STB_PATCHES_231 */
	/* Create a user event with the eventType set to "StreamEventListener::targetURL::eventName" */
	domus = DOMString_NewCS(SLIM_T("StreamEventListener::"));
	if(domus) {
		slim_bool format;
		TDOMString_StartFormat(domus, &cookie);
		format = TDOMString_FormatSS(domus, &cookie, u, ulen);
		format = format && TDOMString_FormatCS(domus, &cookie, SLIM_T("::"));
		format = format && TDOMString_FormatSS(domus, &cookie, s, slen);
		TDOMString_EndFormat(domus, &cookie);
		if(format) {
			*out_domus = domus;
			*out_fobj = fobj;
			err = SLIM_E_OK;
		} else {
			TDOMString_Delete(domus);
			err = SLIM_E_NOMEM;
		}
	} else {
		err = SLIM_E_NOMEM;
	}
	TDOMString_Unlock(dom_str);
	TDOMString_Unlock(dom_url);
	return err;
}
#endif

void
DOM1_Method_addStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TDOMString dom_us;
	TDOMObj fobj;
	slim_int err, uslen;
	slim_char *us;
	slim_bool b;
    SLIM_ENTER(DOM1_Method_addStreamEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addStreamEventListener()"));
    SLIM_DP(("DOM1_Method_addStreamEventListener"));
    /*
      VideoBroadcast            retval = void, args = {DOMString targetURL,  DOMString eventName,  EventListener listener}, exceptions = {}
    */

	err = StreamEventListenerArgumentParsing(in_engine, in_obj, in_argv, slim_true, &dom_us, &fobj);
	if (err == SLIM_E_NOTFOUND || err == SLIM_E_INVAL) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if(err != SLIM_E_OK) {
    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	us = TDOMString_Lock(dom_us);
	uslen = TDOMString_Length(dom_us);
	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, us, uslen, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_us);
	TDOMString_Delete(dom_us);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void DOMBind_Ext_AddAttributesToAppendedObject(TScriptEngine in_engine, TDOMObj in_obj, slim_pix in_tree_pix, TPageOutline *outline);


#ifdef SLIM_CONFIG_USE_HBBTV
void DOMBind_Ext_UpgradeHTMLObjectToHbbTVPlugin(TScriptEngine in_engine, TScriptEngineClass *engine_class, TDOMObj child_obj, TNetDoc *child_netdoc, slim_pix child_start_pix)
{
	slim_int child_ifTypeId = TDOMObj_GetInterface(engine_class, child_obj);

	if (child_ifTypeId == SLIM_DOM1_IF_HTMLObjectElement) {

		TPageOutline *outline;
		slim_pix tree_pix;

#ifndef STB_PATCHES_241
		slim_handle handleJSData = slim_nil;
		THbbTvGenericObjectValue * pluginJSData = slim_nil;
#endif

		outline = TNetDoc_PageOutline(child_netdoc);
		tree_pix = TPageOutline_ParentItem(outline, child_start_pix);
		DOMBind_Ext_AddAttributesToAppendedObject(in_engine, child_obj, child_start_pix, outline);
	
#ifndef STB_PATCHES_241
		handleJSData = TDOMObj_GetObjectValue(engine_class, child_obj);
		if (handleJSData) {
			pluginJSData = (THbbTvGenericObjectValue*)slim_handle_lock(handleJSData);
			if (pluginJSData) {
				pluginJSData->fIsAppendedToDOM = slim_true;
			}
			slim_handle_unlock(handleJSData);
		}
#endif
	}
}
#endif


void
DOM1_Method_appendChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix;
	slim_int err, iftype, child_iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_appendChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method appendChild()"));
    /*
      Node                      retval = Node, args = {in Node newChild}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix, &child_iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}
	if (child_netdoc != this_netdoc) {
#ifdef STB_PATCHES_IGNORE_SOP
		slim_pix	window_pix, child_tree_pix;
		TDOMObj		target_obj;

		if (!TDOMObj_GetNetDocPix(engine_class, child_obj, &child_netdoc, &child_tree_pix)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}

		/* import node with subtree (deep is true) */
		/* target_obj is the new node */
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		err = DOMUtil_ImportNode(bind_class, in_engine, window_pix, this_netdoc, child_netdoc, child_tree_pix, slim_true, &target_obj);
		if ( err != SLIM_E_OK ) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		
		/* update child_obj information after import */
		child_obj = target_obj;
		if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix, &child_iftype)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}
#else
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;	
#endif /* STB_PATCHES_IGNORE_SOP */
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		SLIM_ASSERT(child_start_pix == child_end_pix);
		TScriptEngine_PrepareInterruptScript(in_engine, this_netdoc, child_start_pix, invoker.fInvoker);
	}

#ifdef SLIM_CONFIG_USE_HBBTV
	DOMBind_Ext_UpgradeHTMLObjectToHbbTVPlugin(in_engine, engine_class, child_obj, child_netdoc, child_start_pix);
#endif /* SLIM_CONFIG_USE_HBBTV */
	err = TNetDoc_AppendChildNode(this_netdoc, this_tree_pix, child_start_pix, child_end_pix, &invoker);
#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
	TScriptEngine_NotifyUpdateWindowByAppendChild(in_engine, in_obj);
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).appendChild(%x-%x)", this_tree_pix, child_start_pix, child_end_pix));
#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
		TScriptEngine_SkipUpdateWindowByAppendChild(in_engine, in_obj);
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
		if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
			if (this_netdoc->fScriptType & SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED) {
				in_engine->fThreadFlag |= JSTHREAD_FLAG_RESTARTPROGRESS;
			}
		}
#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef STB_PATCHES_241
		else if (child_iftype == SLIM_DOM1_IF_HTMLObjectElement) {
			slim_handle handleJSData = slim_nil;
			THbbTvGenericObjectValue * pluginJSData = slim_nil;
			handleJSData = TDOMObj_GetObjectValue(engine_class, child_obj);
			if (handleJSData) {
				pluginJSData = (THbbTvGenericObjectValue*)slim_handle_lock(handleJSData);
				if (pluginJSData) {
					pluginJSData->fIsAppendedToDOM = slim_true;
				}
				slim_handle_unlock(handleJSData);
			}
		}
#endif /* STB_PATCHES_241 */
#endif /* SLIM_CONFIG_USE_HBBTV */
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		TScriptEngine_ClearInterruptScript(in_engine, this_netdoc);
	}
	if (iftype == SLIM_DOM1_IF_HTMLOutputElement && child_iftype == SLIM_DOM1_IF_Text) {
		DOMUtil_SetOutputUpdated(in_engine, in_obj);
	}
}


void
DOM1_Method_appendData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TDOMString dom_str;
	slim_char *str;
	slim_int len, err, iftype;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_appendData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method appendData()"));
    /*
      CharacterData             retval = void, args = {in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_AppendTextData(netdoc, tree_pix, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_arc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, radius, startAngle, endAngle;
	slim_bool anticlockwise, finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_arc);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method arc()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float radius,  in float startAngle,  in float endAngle,  in boolean anticlockwise}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_arc->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "arc()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &radius, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &startAngle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &endAngle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	anticlockwise = TDOMArgs_ToBoolean(in_engine, in_argv, 5);

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Arc(canvas, x, y, radius, startAngle, endAngle, anticlockwise);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "arc()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_arcTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_arcTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method arcTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x1,  in float y1,  in float x2,  in float y2,  in float radius}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_arcTo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "arcTo()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "arcTo()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_attachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len;
	slim_char *s;
	slim_bool b;

    SLIM_ENTER(DOM1_Method_attachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method attachEvent()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_true);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, event_type, s, len, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_beginPath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_beginPath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method beginPath()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_BeginPath(canvas);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "beginPath()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_bezierCurveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double cp1x, cp1y, cp2x, cp2y, x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_bezierCurveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bezierCurveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float cp1x,  in float cp1y,  in float cp2x,  in float cp2y,  in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_bezierCurveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bezierCurveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &cp1x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &cp1y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &cp2x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &cp2y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_BezierCurveTo(canvas, cp1x, cp1y, cp2x, cp2y, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bezierCurveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_bindToCurrentChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindToCurrentChannel()"));
    SLIM_DP(("DOM1_Method_bindToCurrentChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_bindToCurrentChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindToCurrentChannel()");
    }

	OIPFVideoBroadcastPrototype_bindToCurrentChannel(in_engine, in_obj, in_function, in_argv);
	return;
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindToCurrentChannel()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}
void
DOM1_Method_canPlayType(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{

	SLIM_ENTER(DOM1_Method_canPlayType);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method canPlayType()"));
	SLIM_DP(("DOM1_Method_canPlayType"));
    
	/*
      HTMLMediaElement          retval = DOMString, args = {in DOMString type}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_canPlayType->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "canPlayType()");
		TScriptEngine_SetReturn_void(in_engine); /* ? */
		return; /* czek dzis sz!t - czy moze byc return*/
	}

#ifdef SLIM_CONFIG_USE_MEDIA
	if (slim_true)
	{
		TOIPFInstanceID *instanceId = slim_nil;
		MP_E mp_err = MP_E_OK;
		slim_int slim_err = SLIM_E_OK;
		TDOMString domstring;
		slim_char* in_strval;
		MPString out_strval = slim_nil;

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		/*
		 * WHATWG HTML5 spec - 4.8.10.3 MIME types
		 * 
		 *   The canPlayType(type) method must return the empty string
		 *   if type is a type that the user agent knows it cannot render or
		 *   is the type "application/octet-stream".
		 *
		 * URL: http://www.whatwg.org/specs/web-apps/current-work/multipage/video.html#mime-types
		 */

		domstring = TDOMArgs_ToString(in_engine, in_argv, 0);
		if (!domstring) {
			/* mp_err = MP_E_INVALID_VALUE; */
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}

		in_strval = TDOMString_Lock(domstring);
		if (!in_strval) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		
		mp_err = MP_CanPlayTypePeer(instanceId, in_strval, &out_strval);

		if (out_strval == slim_nil) {
		/* # TDOMValue_SetUndefined(&domvalue); */
			TScriptEngine_SetReturn_null(in_engine);
			return;
		} else {
			/* re-use domstring */
			TDOMString_Unlock(domstring);
			TDOMString_Delete(domstring);
			domstring = DOMString_NewTS(((TString)out_strval));
			TString_Delete(out_strval); /* FROM PEER */
		}
		
		if (!domstring) {
			mp_err = SLIM_E_NOMEM;
		}

		switch (mp_err) {
		case MP_E_OK:
			TScriptEngine_SetReturn_DOMString(in_engine, domstring);
			break;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		}
		
		return;
	}

#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "canPlayType()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* !SLIM_CONFIG_USE_MEDIA */

}


void
DOM1_Method_clearRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_clearRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_clearRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_ClearRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_clip(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_clip);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clip()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_clip->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clip()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clip()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_contains(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_pix element_pix, this_pix;
	TDOMObj element_obj;
	TNetDoc *netdoc, *element_netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int iftype;
	slim_int err;
	slim_bool result;
	
    SLIM_ENTER(DOM1_Method_contains);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method contains()"));
    /*
      Element                   retval = boolean, args = {in Element element}, exceptions = {}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
	    TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);

	iftype = TDOMObj_GetInterface(engine_class, element_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &this_pix) ||
		!TDOMObj_GetNetDocPix(engine_class, element_obj, &element_netdoc, &element_pix)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}

	if (element_netdoc != netdoc) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	
	outline = TNetDoc_PageOutline(netdoc);
	result = TPageOutline_IsAncestorOf(outline, this_pix, element_pix);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}

void
DOM1_Method_cloneContents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix window_pix, pix, entry_pix, start_cont, end_cont, start_pix, end_pix;
	slim_pix frag_pix, text_pix, write_pix, clone_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool detached, skip_start, collapse_end;
	slim_int err, start_offset, end_offset, type_id, start_dir, end_dir, dir, cmp;
	slim_opaque start_bound, end_bound;
	TPageOutlineTraverse trav;
	TInvokerInfo invoker;
	TDOMValue value;
	TDOMObj frag_obj;

    SLIM_ENTER(DOM1_Method_cloneContents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method cloneContents()"));
    /*
      Range                     retval = DocumentFragment, args = {}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

	iTDOMObj_GetBindAndBindPixAndWindowPix(in_obj, (slim_opaque *)&bind, &entry_pix, &window_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	start_cont = entry->fStartContainer;
	start_offset = entry->fStartOffset;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	err = DOMUtil_CreateDocumentFragmentObj(in_engine, in_obj, &value);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		return;
	}

	if (!TDOMValue_IsObj(&value)) {
		return;
	}

	frag_obj = TDOMValue_GetObj(&value);
	frag_pix = TDOMObj_GetTreePix(engine_class, frag_obj);
	SLIM_ASSERT(frag_pix != slim_pix_nil);

	if (start_cont == end_cont &&	start_offset == end_offset) {
		TScriptEngine_SetReturn_value(in_engine, &value);
		return;
	}

	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

	skip_start = slim_false;
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		start_pix = (slim_pix)start_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		{
			TOutlineItem *item;
			slim_char *str;
			slim_int len;

			item = TPageOutline_LockItem(outline, start_cont);
			str = TPageOutline_LockContentString(outline, item->uText.fOffset);
			str += (slim_int)start_bound;
			if (start_cont == end_cont) {
				skip_start = slim_false;
				len = (slim_int)end_bound - (slim_int)start_bound;
			} else {
				skip_start = slim_true;
				len = item->uText.fLength - (slim_int)start_bound;
			}
			SLIM_ASSERT(len >= 0);

			if (type_id == SLIM_OUTLINE_TYPEID_TEXT) {
				text_pix = TNetDoc_CreateTextNode(netdoc, str, len, SLIM_OUTLINE_TEXTFLAG_NONE);
			} else if (type_id == SLIM_OUTLINE_TYPEID_COMMENT) {
				text_pix = TNetDoc_CreateComment(netdoc, str, len);
			} else {
				text_pix = TNetDoc_CreateCDATASection(netdoc, str, len);
			}

			
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlockItem(outline, start_cont);
			if (text_pix == slim_pix_nil) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		/* Ugh! need use TNetDoc_AppendChildNode ? */
		TPageOutline_ChainChildLast(outline, frag_pix, text_pix);
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	text_pix = slim_pix_nil;
	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		end_pix = (slim_pix)end_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		if (!(start_cont == end_cont)) {
			TOutlineItem *item;
			slim_char *str;

			item = TPageOutline_LockItem(outline, end_cont);
			str = TPageOutline_LockContentString(outline, item->uText.fOffset);
			if (type_id == SLIM_OUTLINE_TYPEID_TEXT) {
				text_pix = TNetDoc_CreateTextNode(netdoc, str, (slim_int)end_bound, SLIM_OUTLINE_TEXTFLAG_NONE);
			} else if (type_id == SLIM_OUTLINE_TYPEID_COMMENT) {
				text_pix = TNetDoc_CreateComment(netdoc, str, (slim_int)end_bound);
			} else {
				text_pix = TNetDoc_CreateCDATASection(netdoc, str, (slim_int)end_bound);
			}
			
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlockItem(outline, end_cont);
			if (text_pix == slim_pix_nil) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}

	collapse_end = slim_false;
	write_pix = frag_pix;

	TPageOutlineTraverse_Initialize(&trav, start_pix, start_dir);
	if (skip_start) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	}
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		if (TPageOutlineTraverse_Visited(&trav, end_pix, end_dir))
			break;
		if (dir == SLIM_DOWN) {
			if (pix == end_pix) {
				/* for check end_cont is text node */
				slim_bool is_str;

				is_str = slim_false;
				type_id = TPageOutline_ItemTypeID(outline, pix);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					break;
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
				case SLIM_OUTLINE_TYPEID_TEXT:
					is_str = slim_true;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				if (is_str) {
					SLIM_ASSERT(end_dir == SLIM_UP && end_cont == end_pix);
					break;
				}
			}
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_UP, end_pix, end_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING || cmp == SLIM_NODE_CMP_EQUAL) {
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, end_pix));
				if (!collapse_end) {
					collapse_end = slim_true;
					write_pix = frag_pix;
				}
				err = DOMUtil_ClonePix(bind_class, in_engine, window_pix, netdoc, pix, slim_false, &clone_pix);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				/* Ugh! need use TNetDoc_AppendChildNode ? */
				TPageOutline_ChainChildLast(outline, write_pix, clone_pix);
				write_pix = clone_pix;
			} else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING);
				trav.fDirection = SLIM_UP;
				err = DOMUtil_ClonePix(bind_class, in_engine, window_pix, netdoc, pix, slim_true, &clone_pix);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				/* Ugh! need use TNetDoc_AppendChildNode ? */
				TPageOutline_ChainChildLast(outline, write_pix, clone_pix);
			}
		} else {
			SLIM_ASSERT(dir == SLIM_UP);
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_DOWN, start_pix, start_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING) {
				SLIM_ASSERT(slim_false);
				if (!collapse_end) {
					write_pix = frag_pix;
				}
				err = DOMUtil_ClonePix(bind_class, in_engine, window_pix, netdoc, pix, slim_true, &clone_pix);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				/* Ugh! need use TNetDoc_AppendChildNode ? */
				TPageOutline_ChainChildLast(outline, write_pix, clone_pix);
			} else if (cmp == SLIM_NODE_CMP_EQUAL) {
				SLIM_ASSERT(write_pix == frag_pix);
			} else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING);
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, start_pix));
				err = DOMUtil_ClonePix(bind_class, in_engine, window_pix, netdoc, pix, slim_false, &clone_pix);
				if (err != SLIM_E_OK) {
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				while (TPageOutline_FirstChild(outline, frag_pix) != slim_pix_nil) {
					/* Ugh! need use TNetDoc_AppendChildNode ? */
					TPageOutline_ChainChildLast(outline, clone_pix, TPageOutline_FirstChild(outline, frag_pix));
				}
				/* Ugh! need use TNetDoc_AppendChildNode ? */
				TPageOutline_ChainChildLast(outline, frag_pix, clone_pix);
			}
		}
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	}

	if (text_pix != slim_pix_nil) {
		/* Ugh! need use TNetDoc_AppendChildNode ? */
		TPageOutline_ChainChildLast(outline, write_pix, text_pix);
	}

    TScriptEngine_SetReturn_value(in_engine, &value);
}

void
DOM1_Method_cloneNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_bool deep;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	slim_pix window_pix, tree_pix;
	TDOMObj obj;
	slim_int err, iftype;

	SLIM_ENTER(DOM1_Method_cloneNode);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method cloneNode()"));
	/*
	  Node                      retval = Node, args = {in boolean deep}, exceptions = {}
	*/

	deep = TDOMArgs_ToBoolean(in_engine, in_argv, 0);

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		/* Ugh!: not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	err = DOMUtil_CloneNode(bind_class, in_engine, window_pix, netdoc, tree_pix, deep, &obj);
	if (err == SLIM_E_OK) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_SetReturn_null(in_engine);
	} else {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
	}
}

void
DOM1_Method_cloneRange(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_pix window_pix, entry_pix;
	TDOMBindRangeObjEntry *src_entry, entry;
	slim_bool detached;
	TDOMObj range, proto, obj;

    SLIM_ENTER(DOM1_Method_cloneRange);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method cloneRange()"));
    /*
      Range                     retval = Range, args = {}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_RANGE_OBJECT;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fParent = in_obj;	/* Ugh!: this is hash value. */
	entry.fInvoker = SLIM_DOMRANGE_METHOD_NONE;

    iTDOMObj_GetBindAndBindPixAndWindowPix(in_obj, (slim_opaque*)&bind, &entry_pix, &window_pix);
	src_entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(src_entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = src_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	entry.fStartContainer = src_entry->fStartContainer;
	entry.fStartOffset = src_entry->fStartOffset;
	entry.fStartBound = src_entry->fStartBound;
	entry.fEndContainer = src_entry->fEndContainer;
	entry.fEndOffset = src_entry->fEndOffset;
	entry.fEndBound = src_entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	proto = DOMBind_CreateClassObj(bind_class, in_engine, window_pix, SLIM_DOM1_IF_Range);
	if (TDOMObj_IsNil(proto)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	range = TDOMBind_CreateBind(bind, in_engine, (TDOMBindEntry*)&entry, window_pix,
						sizeof(TDOMBindRangeObjEntry), 	SLIM_DOM1_IF_Range, slim_nil);
	if (range) {
		obj = (TJSObject)range->u.CellObject.fPrototype;
		TDOMObj_SetPrototype(engine_class, range, proto);
		TDOMObj_SetPrototype(engine_class, proto, obj);
		TScriptEngine_SetReturn_obj(in_engine, range);
		return;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "cloneRange()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}

void
DOM1_Method_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_createChannelObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createChannelObject()"));
    SLIM_DP(("DOM1_Method_createChannelObject"));
    /*
      VideoBroadcast            retval = Channel, args = {in long idType,  in long onid,  in long tsid,  in long sid,  in long sourceID,  in DOMString dsd}, exceptions = {}
      VideoBroadcast            retval = Channel, args = {in long idType,  in long onid,  in long tsid,  in long sid,  in long sourceID,  in DOMString dsd}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createChannelObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createChannelObject()");
    }

	OIPFVideoBroadcastPrototype_createChannelObject(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}
void
DOM1_Method_closePath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_closePath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method closePath()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_ClosePath(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "closePath()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
DOM1_Method_collapse(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	slim_bool detached, to_start;

    SLIM_ENTER(DOM1_Method_collapse);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method collapse()"));
    /*
      Range                     retval = void, args = {in boolean toStart}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_collapse->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		to_start = TDOMArgs_ToBoolean(in_engine, in_argv, 0);

		entry = TDOMBind_LockEntry(bind, entry_pix);
		if (to_start) {
			entry->fRangeObj.fEndContainer = entry->fRangeObj.fStartContainer;
			entry->fRangeObj.fEndOffset = entry->fRangeObj.fStartOffset;
			entry->fRangeObj.fEndBound = entry->fRangeObj.fStartBound;
		} else {
			entry->fRangeObj.fStartContainer = entry->fRangeObj.fEndContainer;
			entry->fRangeObj.fStartOffset = entry->fRangeObj.fEndOffset;
			entry->fRangeObj.fStartBound = entry->fRangeObj.fEndBound;
		}
		TDOMBind_UnlockEntry(bind, entry_pix);

		TScriptEngine_SetReturn_void(in_engine);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "collapse()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "collapse()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_compareBoundaryPoints(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc, *source_netdoc;
	TPageOutline *outline;
	TDOMBind *bind, *source_bind;
	slim_pix entry_pix, source_pix, cont, source_cont, cmp_pix1, cmp_pix2;
	TDOMBindRangeObjEntry *entry, *source_entry;
	slim_bool detached, ok;
	slim_int cmp_how, err, offset, source_offset,type_id, dir1, dir2, cmp;
	TDOMObj source_range;
	slim_opaque bound, source_bound;
	TDOMValue value;

    SLIM_ENTER(DOM1_Method_compareBoundaryPoints);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method compareBoundaryPoints()"));
    /*
      Range                     retval = short, args = {in unsigned short how, in Range sourceRange}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_compareBoundaryPoints->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		ok = TDOMArgs_ToNumber(in_engine, in_argv, 0, &cmp_how);
		if (!ok) {
			return;
		}
		err = TDOMArgs_GetDOMObj(in_argv, 1, &source_range);
		if (err != SLIM_E_OK || TDOMObj_IsNil(source_range)) {
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		if (!TDOMObj_GetNetDoc(engine_class, source_range, &source_netdoc)) {
			return;
		}
		if (netdoc != source_netdoc) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}
		TDOMObj_GetBindAndBindPix(engine_class, source_range, &source_bind, &source_pix);
		source_entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(source_bind, source_pix);
		if (source_entry->fBase.fType != SLIM_DOM_BIND_TYPE_RANGE_OBJECT) {
			TDOMBind_UnlocateEntry(source_bind, source_pix);
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}
		if (source_entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH) {
			TDOMBind_UnlocateEntry(source_bind, source_pix);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		
		switch (cmp_how) {
		case SLIM_DOM_RANGE_START_TO_START:
			cont = entry->fStartContainer;
			offset = entry->fStartOffset;
			bound = entry->fStartBound;
			source_cont = source_entry->fStartContainer;
			source_offset = source_entry->fStartOffset;
			source_bound = source_entry->fStartBound;
			break;
		case SLIM_DOM_RANGE_START_TO_END:
			cont = entry->fEndContainer;
			offset = entry->fEndOffset;
			bound = entry->fEndBound;
			source_cont = source_entry->fStartContainer;
			source_offset = source_entry->fStartOffset;
			source_bound = source_entry->fStartBound;
			break;
		case SLIM_DOM_RANGE_END_TO_END:
			cont = entry->fEndContainer;
			offset = entry->fEndOffset;
			bound = entry->fEndBound;
			source_cont = source_entry->fEndContainer;
			source_offset = source_entry->fEndOffset;
			source_bound = source_entry->fEndBound;
			break;
		case SLIM_DOM_RANGE_END_TO_START:
			cont = entry->fStartContainer;
			offset = entry->fStartOffset;
			bound = entry->fStartBound;
			source_cont = source_entry->fEndContainer;
			source_offset = source_entry->fEndOffset;
			source_bound = source_entry->fEndBound;
			break;
		default:
			/* error case */
			TDOMBind_UnlocateEntry(bind, entry_pix);
			TDOMBind_UnlocateEntry(source_bind, source_pix);

			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
			return;
		}
		TDOMBind_UnlocateEntry(bind, entry_pix);
		TDOMBind_UnlocateEntry(source_bind, source_pix);

		if (cont == source_cont) {
			if (offset == source_offset) {
				TDOMValue_SetInt(in_engine, &value, 0);	
			} else if (offset > source_offset) {
				TDOMValue_SetInt(in_engine, &value, 1);	
			} else {
				TDOMValue_SetInt(in_engine, &value, -1);	
			}
			TScriptEngine_SetReturn_value(in_engine, &value);
			return;
		}

		type_id = TPageOutline_ItemTypeID(outline, cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			cmp_pix1 = (slim_pix)bound;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			cmp_pix1 = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		type_id = TPageOutline_ItemTypeID(outline, source_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			cmp_pix2 = (slim_pix)source_bound;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			cmp_pix2 = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		dir1 = dir2 = SLIM_DOWN;
		if (cmp_pix1 == slim_pix_nil) {
			cmp_pix1 = cont;
			dir1 = SLIM_UP;
		}
		if (cmp_pix2 == slim_pix_nil) {
			cmp_pix2 = source_cont;
			dir2 = SLIM_UP;
		}

		cmp = TPageOutline_NodeCmp(outline, cmp_pix1, dir1, cmp_pix2, dir2);
		switch (cmp) {
		case SLIM_NODE_CMP_PRECEDING:
			TDOMValue_SetInt(in_engine, &value, -1);
			break;
		case SLIM_NODE_CMP_FOLLOWING:
			TDOMValue_SetInt(in_engine, &value, 1);
			break;
		case SLIM_NODE_CMP_EQUAL:
			TDOMValue_SetInt(in_engine, &value, 0);
			break;
		case SLIM_NODE_CMP_DIFFERENT_TREE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}

		TScriptEngine_SetReturn_value(in_engine, &value);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "compareBoundaryPoints()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "compareBoundaryPoints()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}

void
DOM1_Method_createAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TDOMString name;
	slim_split_ss localname, value;
	slim_pix window_pix;
	TDOMObj attr_obj;
	slim_char *name_s;
	slim_int name_len;

    SLIM_ENTER(DOM1_Method_createAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createAttribute()"));
    /*
      Document                  retval = Attr, args = {in DOMString name}, exceptions = {DOMException}
    */

	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;
	name_s = TDOMString_Lock(name);
	name_len = TDOMString_Length(name);
	if(DOMUtil_IsInvalidCharInName(name_s, name_len)) {
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	SLIM_SPLIT_SS_SET(localname, name_s, name_len);
	SLIM_SPLIT_SS_SET(value, slim_nil, 0);
	attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, TDOMObj_Nil, slim_nil, slim_nil, &localname, &value, SLIM_FLAG_NONE, slim_nil);
	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	if (!attr_obj)
		return;
	TScriptEngine_SetReturn_obj(in_engine, attr_obj);
}

void
DOM1_Method_createAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMString uri, qname;
	slim_split_ss uri_ss, ss[2], value_ss;
	slim_pix window_pix;
	TDOMObj attr_obj;

    SLIM_ENTER(DOM1_Method_createAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createAttributeNS()"));
    /*
      Document                  retval = Attr, args = {in DOMString namespaceURI, in DOMString qualifiedName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	qname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!qname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	ss[0].s = TDOMString_Lock(qname);
	ss[0].len = TDOMString_Length(qname);

	if (!slim_splboth_char(&ss[0], SLIM_C(':'))) {
		ss[0] = ss[1];
		SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);
	}
	/* ss[1] is prefix and ss[0] is localname */
	if (!uri && ss[1].len > 0)
		goto namespace_err;

	SLIM_SPLIT_SS_SET(value_ss, slim_nil, 0);
	attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, TDOMObj_Nil, &uri_ss, &ss[1], &ss[0], &value_ss, SLIM_FLAG_NONE, slim_nil);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	if (!attr_obj)
		return;
	TScriptEngine_SetReturn_obj(in_engine, attr_obj);
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}


void
DOM1_Method_createCDATASection(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createCDATASection);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createCDATASection()"));
    /*
      Document                  retval = CDATASection, args = {in DOMString data}, exceptions = {DOMException}
    */

    text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateCDATASection(bind_class, in_engine, window_pix, text_data_s, text_data_len, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK) {
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}

void
DOM1_Method_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_createFilteredList);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createFilteredList()"));
    SLIM_DP(("DOM1_Method_createFilteredList"));
    /*
      DownloadManager           retval = DownloadCollection, args = {in boolean currentDomain,  in long states}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createFilteredList->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createFilteredList()");
    }

	OIPFDownloadManagerPrototype_createFilteredList(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}
void
DOM1_Method_createComment(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createComment);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createComment()"));
    /*
      Document                  retval = Comment, args = {in DOMString data}, exceptions = {}
    */

	text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data)
		return;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateComment(bind_class, in_engine, window_pix, text_data_s, text_data_len, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_obj(in_engine, obj);
}

void
DOM1_Method_createDocument(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix window_pix, root_pix;
	slim_split_ss uri_ss, qname_ss, prefix_ss, localname_ss;
	slim_int err, err_type;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createDocument);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocument()"));
    /*
      DOMImplementation         retval = Document, args = {in DOMString namespaceURI, in DOMString qualifiedName, in DocumentType doctype}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 1, &qname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		if (qname) {
			TDOMString_Delete(qname);
		}
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if ((uri != slim_nil) && (qname == slim_nil)) {
		TDOMString_Delete(uri);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
		return;
	}

	bind = TDOMObj_GetBind(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	if (qname) {
		qname_ss.s = TDOMString_Lock(qname);
		qname_ss.len = TDOMString_Length(qname);
	} else {
		qname_ss.s = slim_nil; qname_ss.len = 0;
	}

	if (!DOMUtil_IsValidQualifiedName(&uri_ss, &qname_ss, &prefix_ss, &localname_ss)) {
		err_type = SLIM_DOM_EXCEPTION_NAMESPACE_ERR;
		goto exception_err;
	}

	/* prefix can be null; if there is prefix, check if it is invalid */
	if (prefix_ss.len > 0 && DOMUtil_IsInvalidCharInName(prefix_ss.s, prefix_ss.len)) { 
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;

	}
	/* localname can be null; if there is localname, check if it is invalid */
	if (localname_ss.len > 0 && DOMUtil_IsInvalidCharInName(localname_ss.s, localname_ss.len)) {
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;
	}

	err = DOMBind_NewXMLDocumentWindow(bind_class, bind->fSelfPane, bind, &uri_ss, &prefix_ss, &localname_ss, TScriptEngine_CharSet(in_engine), &window_pix, &root_pix);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return;
	}
	obj = DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, root_pix, SLIM_DOM_READONLY, SLIM_DOM1_IF_Document, slim_nil);
	if (TDOMObj_IsNil(obj)) {
		DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
	return;

exception_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	TScriptEngine_ThrowException(in_engine, err_type);
}

void
DOM1_Method_createDocumentFragment(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_int err;

    SLIM_ENTER(DOM1_Method_createDocumentFragment);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocumentFragment()"));
    /*
      Document                  retval = DocumentFragment, args = {}, exceptions = {}
    */

	err = DOMUtil_CreateDocumentFragmentObj(in_engine, in_obj, &value);
	if (err != SLIM_E_OK)
		return;
    TScriptEngine_SetReturn_value(in_engine, &value);
}


void
DOM1_Method_createDocumentType(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString qname;
	TScriptEngineClass *engine_class;
	slim_split_ss qname_ss, prefix_ss, localname_ss;
	slim_int err_type;

	SLIM_ENTER(DOM1_Method_createDocumentType);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocumentType()"));
	/*
		DOMImplementation         retval = DocumentType, args = {in DOMString qualifiedName, in DOMString publicId, in DOMString systemId}, exceptions = {DOMException}
	*/

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createDocumentType->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createDocumentType()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &qname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (qname) {
			TDOMString_Delete(qname);
		}
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (qname) {
		qname_ss.s = TDOMString_Lock(qname);
		qname_ss.len = TDOMString_Length(qname);
	} else {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		return;
	}

	if (!DOMUtil_IsValidQualifiedName(slim_nil, &qname_ss, &prefix_ss, &localname_ss)) {
		err_type = SLIM_DOM_EXCEPTION_NAMESPACE_ERR;
		goto exception_err;
	}

	/* prefix can be null; if there is prefix, check if it is invalid */
	if (prefix_ss.len > 0 && DOMUtil_IsInvalidCharInName(prefix_ss.s, prefix_ss.len)) { 
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;

	}
	/* localname can not be null; if it is null, throw exception */
	if (DOMUtil_IsInvalidCharInName(localname_ss.s, localname_ss.len)) {
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;
	}

	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}

	/* Ugh!: N/A
		should call CreateNodeObj(), 
		but there is no DocumentType node in outline */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createDocumentType()");
	TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
	return;

exception_err:
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	TScriptEngine_ThrowException(in_engine, err_type);
}


void
DOM1_Method_createElement(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString tag_name;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *tag_name_s;
	slim_int tag_name_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createElement);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createElement()"));
    /*
      Document                  retval = Element, args = {in DOMString tagName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &tag_name)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	if (tag_name) {
		tag_name_s = TDOMString_Lock(tag_name);
		tag_name_len = TDOMString_Length(tag_name);
	} else {
		tag_name_s = slim_nil; tag_name_len = 0;
	}

	if (DOMUtil_IsInvalidCharInName(tag_name_s, tag_name_len)) {
		if (tag_name) {
			TDOMString_Unlock(tag_name);
			TDOMString_Delete(tag_name);
		}
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		return;
	}
	
	err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, tag_name_s, tag_name_len, slim_nil, &obj);
	if (tag_name) {
		TDOMString_Unlock(tag_name);
		TDOMString_Delete(tag_name);
	}
	if (err != SLIM_E_OK) {
		if (err != SLIM_E_NOMEM && err != SLIM_E_INVAL)
			TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}

void
DOM1_Method_createElementNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_split_ss uri_ss, qname_ss, prefix_ss, localname_ss;
	slim_int err, err_type;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createElementNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createElementNS()"));
    /*
      Document                  retval = Element, args = {in DOMString namespaceURI, in DOMString qualifiedName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 1, &qname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	if (qname) {
		qname_ss.s = TDOMString_Lock(qname);
		qname_ss.len = TDOMString_Length(qname);
	} else {
		qname_ss.s = slim_nil; qname_ss.len = 0;
	}

	if (!DOMUtil_IsValidQualifiedName(&uri_ss, &qname_ss, &prefix_ss, &localname_ss)) {
		err_type = SLIM_DOM_EXCEPTION_NAMESPACE_ERR;
		goto exception_err;
	}

	/* prefix can be null; if there is prefix, check if it is invalid */
	if (prefix_ss.len > 0 && DOMUtil_IsInvalidCharInName(prefix_ss.s, prefix_ss.len)) { 
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;

	}
	/* localname can not be null; if it is null, throw exception */
	if (DOMUtil_IsInvalidCharInName(localname_ss.s, localname_ss.len)) {
		err_type = SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR;
		goto exception_err;
	}

	err = DOMUtil_CreateElementNS(bind_class, in_engine, window_pix, &uri_ss, &prefix_ss, &localname_ss, slim_nil, &obj);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	if (err != SLIM_E_OK) {
		if (err != SLIM_E_NOMEM && err != SLIM_E_INVAL) {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return;

exception_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	TScriptEngine_ThrowException(in_engine, err_type);
}


void
DOM1_Method_createEntityReference(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createEntityReference);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createEntityReference()"));
    /*
      Document                  retval = EntityReference, args = {in DOMString name}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createEntityReference->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createEntityReference()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createEntityReference()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	slim_char *str;
	slim_int len, module;
	TDOMBind *bind;
	TDOMObj event_obj;
	TDOMValue v;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_Method_createEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createEvent()"));
    /*
      Document                  retval = Event, args = {in DOMString eventType}, exceptions = {DOMException}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	str = TDOMString_Locate(dom_str);
	len = TDOMString_Length(dom_str);
	module = DOMEvent_FindModule(str, len);
	TDOMString_Unlocate(dom_str);
	TDOMString_Delete(dom_str);
	if (module == SLIM_DOMEVENT_MODULE_NONE) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);
	event_obj = TScriptEngine_NewDOMEventObj(in_engine, module, bind);
	if (!event_obj)
		return;
    TScriptEngine_SetReturn_obj(in_engine, event_obj);
	TDOMObj_GCUnlock(engine_class, event_obj);
}


void
DOM1_Method_createLinearGradient(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x0, y0, x1, y1;
	slim_bool finite;
	TScriptEngineClass *engine_class;
	TCanvasGradient gradient;
	slim_int err;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObj obj;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_createLinearGradient);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createLinearGradient()"));
    /*
      CanvasRenderingContext2D  retval = CanvasGradient, args = {in float x0,  in float y0,  in float x1,  in float y1}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createLinearGradient->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createLinearGradient()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &x1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &y1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasRenderingContext2D) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	/* Create Linear Canvas Gradient */
	err = CanvasGradient_NewLinear(x0, y0, x1, y1, &gradient);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj = TDOMBind_CreateCanvasGradientObj(bind_class, in_engine, window_pix, (slim_opaque) gradient, slim_nil);
	if (obj) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		TCanvasGradient_Delete(gradient);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createLinearGradient()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_createPattern(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createPattern);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createPattern()"));
    /*
      CanvasRenderingContext2D  retval = CanvasPattern, args = {in HTMLCanvasElement image,  DOMString repetition}, exceptions = {}
      CanvasRenderingContext2D  retval = CanvasPattern, args = {in HTMLImageElement  image,  DOMString repetition}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createPattern->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createPattern()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createPattern()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createProcessingInstruction(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString target, data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *target_s, *data_s;
	slim_int target_len, data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createProcessingInstruction);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createProcessingInstruction()"));
    /*
      Document                  retval = ProcessingInstruction, args = {in DOMString target, in DOMString data}, exceptions = {DOMException}
    */
	
	target = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!target) {
		return;
	}

	data = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!data) {
		TDOMString_Delete(target);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	target_s = TDOMString_Lock(target);
	target_len = TDOMString_Length(target);
	data_s = TDOMString_Lock(data);
	data_len = TDOMString_Length(data);
	err = DOMUtil_CreateProcessingInstruction(bind_class, in_engine, window_pix, target_s, target_len, data_s, data_len, &obj);
	TDOMString_Unlock(data);
	TDOMString_Delete(data);
	TDOMString_Unlock(target);
	TDOMString_Delete(target);
	if (err != SLIM_E_OK) {
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_createRadialGradient(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x0, y0, r0, x1, y1, r1;
	slim_bool finite;
	TScriptEngineClass *engine_class;
	TCanvasGradient gradient;
	slim_int err;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObj obj;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_createRadialGradient);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createRadialGradient()"));
    /*
      CanvasRenderingContext2D  retval = CanvasGradient, args = {in float x0,  in float y0,  in float r0,  in float x1,  in float y1,  in float r1}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createRadialGradient->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createRadialGradient()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
    }

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &r0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &x1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &y1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &r1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasRenderingContext2D) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	/* Create Linear Canvas Gradient */
	err = CanvasGradient_NewRadial(x0, y0, r0, x1, y1, r1, &gradient);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj = TDOMBind_CreateCanvasGradientObj(bind_class, in_engine, window_pix, (slim_opaque) gradient, slim_nil);
	if (obj) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		TCanvasGradient_Delete(gradient);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createRadialGradient()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
DOM1_Method_createRange(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix root_pix, window_pix;
	TDOMBindRangeObjEntry entry;
	TDOMObj range;

    SLIM_ENTER(DOM1_Method_createRange);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createRange()"));
    /*
      Document                  retval = Range, args = {}, exceptions = {}
      DocumentRange             retval = Range, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

	root_pix = TDOMObj_GetTreePix(engine_class, in_obj);
	SLIM_ASSERT(root_pix == TPageOutline_Root(outline));

	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_RANGE_OBJECT;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fParent = in_obj;	/* Ugh!: this is hash value. */
	entry.fStartContainer = root_pix;
	entry.fEndContainer = root_pix;
	entry.fStartOffset = 0;
	entry.fEndOffset = 0;
	entry.fStartBound = (slim_opaque)TPageOutline_FirstChild(outline, root_pix);
	entry.fEndBound = (slim_opaque)TPageOutline_FirstChild(outline, root_pix);
	entry.fInvoker = SLIM_DOMRANGE_METHOD_NONE;

	range = TDOMBind_CreateBind(TDOMObj_GetBind(engine_class, in_obj), in_engine, (TDOMBindEntry*)&entry,
					window_pix, sizeof(TDOMBindRangeObjEntry), 	SLIM_DOM1_IF_Range, slim_nil);
	if (range) {
		TScriptEngine_SetReturn_obj(in_engine, range);
		return;
	}

	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createRange()");
	TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_createTextNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createTextNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTextNode()"));
    /*
      Document                  retval = Text, args = {in DOMString data}, exceptions = {}
    */

	text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data)
		return;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateTextNode(bind_class, in_engine, window_pix, text_data_s, text_data_len, slim_nil, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_deleteData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TNetDoc *netdoc;
	slim_int err, offset, count, iftype;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_deleteData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in unsigned long count}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = DOMUtil_ReplaceTextData(bind, netdoc, tree_pix, offset, count, slim_nil, 0, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_detachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len, err;
	slim_char *s;

    SLIM_ENTER(DOM1_Method_detachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method detachEvent()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_true);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, event_type, s, len, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_void(in_engine);
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_int dispatchEventParameters(TScriptEngine in_engine, TDOMObj event_obj, TPageEvent *event, TPageEditor *editor, slim_pix element_pix)
{
	slim_int i = 0;
	slim_int event_type = event->u.Object.fEventType->fID;
	slim_opaque values[HBBTV_MAX_PARAMS_NUMBER];
	slim_opaque pixes[HBBTV_MAX_PARAMS_NUMBER];
	slim_int nvalues = 0, npixes = 0;
	slim_int err = SLIM_E_OK;
	slim_char *event_name = slim_nil;
	TString string = slim_nil;
	/* TStringFormatCookie cookie; // not used */
	/* Parse events properties */
	for(i = 0; i<HBBTVEvent_GetNumberOfParameters(event_type); i++) {
		SLIM_ROM HBBTVParamsInfo *paramInfo = HBBTVEvent_GetParametersInfo(event_type, i);
		if(paramInfo) {
			TDOMValue out_v;
			slim_char* pars;
			slim_bool getret;
			TFixedString ts = FixedString_NewCS(paramInfo->attr);
			getret = TJSObject_Get(in_engine, event_obj, ts, JS_OBJECTGET_FLAG_NONE, &out_v);
			pars = TFixedString_Lock(ts);
			if (getret)
			{
				SLIM_DP(("Getting %s succeeded.",pars));
			}
			else
			{
				SLIM_DP(("Getting %s failed.",pars));
				TDOMValue_SetUndefined(&out_v);
				values[nvalues] = slim_nil;
			}
			TFixedString_Unlock(ts);
			TFixedString_Delete(ts);
/*			if(out_v.uInt.fType == JS_PRM_INT && paramInfo->type == HBBTV_EVENT_PARAM_INT) {
				values[nvalues] = (slim_opaque)out_v.uInt.fInt;
			} else if(out_v.uInt.fType == JS_PRM_STRING && paramInfo->type == HBBTV_EVENT_PARAM_STRING) {
				values[nvalues] = (slim_opaque)TJSString_Lock(out_v.uString.fString);
				pixes[npixes++] = values[nvalues];
			} else if(out_v.uInt.fType == JS_PRM_STRING && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = (slim_opaque)TJSString_Lock(out_v.uString.fString);
				pixes[npixes++] = values[nvalues];
			} else if(out_v.uInt.fType == JS_PRM_UNDEFINED && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = slim_nil;
			} else if(out_v.uInt.fType == JS_PRM_NULL && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = slim_nil;
			} else if(out_v.uInt.fType == JS_PRM_OBJECT && paramInfo->type == HBBTV_EVENT_PARAM_OBJ) {
				values[nvalues++] = (slim_opaque)out_v.uObject.fClass;
				values[nvalues] = (slim_opaque)out_v.uObject.fObject;
			} else {
				err = SLIM_E_INVAL;
				break;
			}
*/		}
		nvalues++;
	}
	/* For StreamEvent, check url and name */
/*	if(SLIM_PAGEEVENT_IS_STREAM_EVENT(event_type)) {
		TJSValue out_url;
		TJSValue out_name;
		TFixedString tsUrl, tsName;
		slim_char *se_url = slim_nil;
		slim_char *se_name = slim_nil;
		tsUrl = FixedString_NewCS(SLIM_T("url"));
		tsName = FixedString_NewCS(SLIM_T("name"));
		if(tsUrl) {
			if(TJSObject_Get(in_engine, event_obj, tsUrl, JS_OBJECTGET_FLAG_NONE, &out_url)) {
				if(out_url.uString.fType == JS_PRM_STRING) {
					se_url = TJSString_Lock(out_url.uString.fString);
				}
			}
			TFixedString_Delete(tsUrl);
		}
		if(tsName) {
			if(TJSObject_Get(in_engine, event_obj, tsName, JS_OBJECTGET_FLAG_NONE, &out_name)) {
				if(out_name.uString.fType == JS_PRM_STRING) {
					se_name = TJSString_Lock(out_name.uString.fString);
				}
			}
			TFixedString_Delete(tsName);
		}
		string = String_NewCS(SLIM_T("StreamEventListener::"));
		if(string && se_name && se_url) {
			slim_bool format;
			TString_StartFormat(string, &cookie);
			format = TString_FormatSS(string, &cookie, se_url, slim_strlen(se_url));
			format = format && TString_FormatCS(string, &cookie, SLIM_T("::"));
			format = format && TString_FormatSS(string, &cookie, se_name, slim_strlen(se_name));
			TString_EndFormat(string, &cookie);
			if(format) {
				event_name = TString_Lock(string);
			}
		}
		if(se_name) {
			TJSString_Unlock(out_name.uString.fString);
		}
		if(se_url) {
			TJSString_Unlock(out_url.uString.fString);
		}
	}
*/
	/* Dispatch the event to the element */
	if(SLIM_PAGEEVENT_IS_STREAM_EVENT(event_type)) {
		if(event_name) {
			TPageEditor_FireStreamEvent(editor, element_pix, event_type, event_name, values, nvalues);
		} else {
			 err = SLIM_E_NOMEM;
		}
	} else if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type)) {
		TPageEditor_FireStreamEvent(editor, element_pix, event_type, slim_nil, values, nvalues);
	} else {
		err = SLIM_E_INVAL;
	}
	/* Unlock strings, Free additional data */
	for(i = 0; i<npixes; i++) {
#ifndef STB_PATCHES_ST20
		TJSString_Unlock(pixes[i]);
#else
		TJSString_Unlock((TJSString) pixes[i]);
#endif
	}
	if(event_name) {
		TString_Unlock(string);
	}
	if(string) {
		TString_Delete(string);
	}
	return err;
}
#endif

void
DOM1_Method_dispatchEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue value;
	TDOMObj event_obj;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMEvent domevent;
	TPageEvent event;
	iTDOMEvent *idomevent;
	slim_pix element_pix;
	TPageEditor *editor;
	slim_int err;

    SLIM_ENTER(DOM1_Method_dispatchEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method dispatchEvent()"));
    /*
      Node                      retval = boolean, args = {in Event evt}, exceptions = {EventException}
    */

	/* get target element */
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return;
	if (!element_pix) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		return;
	}

	/* get event object */
	TDOMArgs_GetItem(in_argv, 0, &value);
	if (TDOMValue_IsObj(&value))
		event_obj = TDOMValue_GetObj(&value);
	else
		event_obj = TDOMObj_Nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!event_obj || !ScriptEngine_DOMEventObjPeekValue(engine_class, event_obj, &bind, &domevent)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	idomevent = TDOMBind_LocateDOMEvent(bind, domevent);
	event = idomevent->fPageEvent;
	TDOMBind_UnlocateDOMEvent(bind, domevent);
	if (!event.u.Object.fEventType) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event.u.Object.fEventType->fID)) {
		dispatchEventParameters(in_engine, event_obj, &event, editor, element_pix);
    } else {
#endif
	event.u.Object.fDispatchEventObj = (slim_opaque)event_obj;
	TPageEditor_FireEventAtElementFast(editor, element_pix, &event);
	event.u.Object.fDispatchEventObj = slim_nil;
#ifdef SLIM_CONFIG_USE_HBBTV
    }
#endif
	/* Ugh!: not supported return value */
	in_engine->fThreadFlag |= JSTHREAD_FLAG_RESTARTPROGRESS;

	TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}

static slim_bool
DOMUtil_GetAttrNodeHashValue(TScriptEngine in_engine, TDOMObj in_obj, slim_int *out_hash_value)
{
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;

	TDOMObj_GetBindAndBindPix(TScriptEngine_Class(in_engine), in_obj, &bind, &entry_pix);
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	if (entry->fBase.fType != SLIM_DOM_BIND_TYPE_ATTR_NODE) {
		TDOMBind_UnlocateEntry(bind, entry_pix);
		return slim_false;
	}
	if (out_hash_value != slim_nil) {
		*out_hash_value = entry->fAttrNode.fHashValue;
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);
	return slim_true;
}

static slim_int
DOMUtil_ConvertCompareDocumentPositionFlag(slim_int in_outline_position_flag)
{
	slim_int result;
	result = SLIM_DOM_DOCUMENT_POSITION_NONE;

	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_DISCONNECTED) {
		result |= SLIM_DOM_DOCUMENT_POSITION_DISCONNECTED;
	}
	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_PRECEDING) {
		result |= SLIM_DOM_DOCUMENT_POSITION_PRECEDING;
	}
	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_FOLLOWING) {
		result |= SLIM_DOM_DOCUMENT_POSITION_FOLLOWING;
	}
	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINS) {
		result |= SLIM_DOM_DOCUMENT_POSITION_CONTAINS;
	}
	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_CONTAINED_BY) {
		result |= SLIM_DOM_DOCUMENT_POSITION_CONTAINED_BY;
	}
	if (in_outline_position_flag & SLIM_OUTLINEITEM_DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC) {
		result |= SLIM_DOM_DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC;
	}
	return result;
}

void
DOM1_Method_compareDocumentPosition(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_pix element_pix, this_pix;
	slim_int element_attr_hash, this_attr_hash;
	TDOMObj element_obj;
	TNetDoc *netdoc, *element_netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int iftype;
	slim_int err;
	slim_bool result;

	element_attr_hash = this_attr_hash = 0;

	SLIM_ENTER(DOM1_Method_compareDocumentPosition);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method compareDocumentPosition()"));

	engine_class = TScriptEngine_Class(in_engine);

	/* check type of this object */
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		result = DOMUtil_GetAttrNodeHashValue(in_engine, in_obj, &this_attr_hash);
		if (!result) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	} else if (!(DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype) ||
				 DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
				 DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype))) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}

	/* get argument */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}

	/* check same object */
	if (in_obj == element_obj) {
		TScriptEngine_SetReturn_long(in_engine, SLIM_DOM_DOCUMENT_POSITION_NONE);
		return;
	}

	/* check type of argument */
	iftype = TDOMObj_GetInterface(engine_class, element_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		result = DOMUtil_GetAttrNodeHashValue(in_engine, element_obj, &element_attr_hash);
		if (!result) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	} else if (!(DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype) ||
				 DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
				 DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype))) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &this_pix) ||
		!TDOMObj_GetNetDocPix(engine_class, element_obj, &element_netdoc, &element_pix)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}

	if (element_netdoc != netdoc) {
		TScriptEngine_SetReturn_long(in_engine, SLIM_DOM_DOCUMENT_POSITION_IMPLEMENTATION_SPECIFIC | SLIM_DOM_DOCUMENT_POSITION_DISCONNECTED);
		return;
	}

	outline = TNetDoc_PageOutline(netdoc);
	result = TPageOutline_CompareDocumentPosition(outline, this_pix, this_attr_hash, element_pix, element_attr_hash);
	result = DOMUtil_ConvertCompareDocumentPositionFlag(result);

	TScriptEngine_SetReturn_long(in_engine, result);
}

void
DOM1_Method_drawImage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int args_len, err, iftype;
	TDOMObj src_obj;
	slim_double sx, sy, sw, sh, dx, dy, dw, dh, intrinsic_width, intrinsic_height;
	slim_bool finite;
	/* HTMLCanvasElement */
	TWWWCanvas src_canvas, target_canvas;
	/* HTMLImageElement */
	TWWWImage src_image;
	iTWWWImage *i_image;
	TWWWPixelMap *src_pixmap;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_drawImage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method drawImage()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float dx,  in float dy}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float sx,  in float sy,  in float sw,  in float sh,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float dx,  in float dy}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float sx,  in float sy,  in float sw,  in float sh,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < 3) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "drawImage()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	src_canvas = target_canvas = slim_nil;
	src_image = slim_nil;

	/* get arguments */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &src_obj);
	if (err != SLIM_E_OK || !src_obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	/* if successfull, args_len is updated and should be 3, 5, or 9 */
	err = DOMUtil_GetDrawImageRects(in_engine, in_obj, in_argv, &args_len, &sx, &sy, &sw, &sh, &dx, &dy, &dw, &dh, &finite);
	if (err == SLIM_E_NOTFOUND) {
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &target_canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	iftype = TDOMObj_GetInterface(engine_class, src_obj);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		if (!DOMUtil_GetWWWCanvasInfo(in_engine, src_obj, &src_canvas, &intrinsic_width, &intrinsic_height)) {
			return;
		}
	} else if (iftype == SLIM_DOM1_IF_HTMLImageElement) {
#ifdef SLIM_CONFIG_USE_WEBGL
		iTWWWCanvas* itarget_canvas=TWWWCanvas_Lock(target_canvas);
		itarget_canvas->fDirtyFlag=DOMUtil_IsDirtyImage(in_engine,src_obj);
		TWWWCanvas_Unlock(target_canvas);
#endif
		err = DOMUtil_GetWWWImageInfo(engine_class, src_obj, &src_image, &intrinsic_width, &intrinsic_height);
		if (err == SLIM_E_GENERIC) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		} else if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
		SLIM_ASSERT(err == SLIM_E_OK);

	} else {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	/* assign intrinsic dimensions */
	if (args_len != 9) {
		sw = intrinsic_width;
		sh = intrinsic_height;
	}

	/* prepare destination dimensions */
	if (args_len == 3) {
		dw = sw;
		dh = sh;
	}

	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		err = TWWWCanvas_DrawImageByCanvas(target_canvas, src_canvas, sx, sy, sw, sh, dx, dy, dw, dh);
	} else {
		i_image = TWWWImage_Lock(src_image);
		src_pixmap = TWWWImage_LockPixelMap(src_image, i_image->fCurFrame);
		err = TWWWCanvas_DrawImage(target_canvas, src_pixmap, sx, sy, sw, sh, dx, dy, dw, dh);
		TWWWImage_UnlockPixelMap(src_image, i_image->fCurFrame);
		TWWWImage_Unlock(src_image);
	}
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_NOTFOUND) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "drawImage()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getBlockUnrated);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getBlockUnrated()"));
    SLIM_DP(("DOM1_Method_getBlockUnrated"));
    /*
      ParentalControlManager    retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getBlockUnrated->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getBlockUnrated()");
    }

	OIPFParentalControlManagerPrototype_getBlockUnrated(in_engine, in_obj, in_function, in_argv);
    return;
#endif
}


void
DOM1_Method_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getChannelConfig);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getChannelConfig()"));
    SLIM_DP(("DOM1_Method_getChannelConfig"));
    /*
      VideoBroadcast            retval = ChannelConfig, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getChannelConfig->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getChannelConfig()");
    }

    OIPFVideoBroadcastPrototype_getChannelConfig(in_engine, in_obj, in_function, in_argv);
    return;
#endif
}

void
DOM1_Method_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_getComponents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getComponents()"));
    SLIM_DP(("DOM1_Method_getComponents"));
    /*
      AVControl                 retval = AVComponent, args = {in long componentType}, exceptions = {}
      VideoBroadcast            retval = AVComponent, args = {in long componentType}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getComponents->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getComponents()");
    }

    switch (interfaceType) {
        case SLIM_DOM1_IF_AVControl:
            OIPFAVControlPrototype_getComponents(in_engine, in_obj, in_function, in_argv);
            return;
        case SLIM_DOM1_IF_VideoBroadcast:
            OIPFVideoBroadcastPrototype_getComponents(in_engine, in_obj, in_function, in_argv);
            return;
		default:
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getComponents()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}
#endif
}


void
DOM1_Method_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_setTransportStateVariables);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setTransportStateVariables()"));
    SLIM_DP(("DOM1_Method_setTransportStateVariables"));
    /*
      AVControl                 retval = DOMString, args = {in DOMString stateVariableValuePairs}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setTransportStateVariables->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setTransportStateVariables()");
    }

    OIPFAVControlPrototype_setTransportStateVariables(in_engine, in_obj, in_function, in_argv);
#endif
    return;
}

void
DOM1_Method_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_setVolume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setVolume()"));
    SLIM_DP(("DOM1_Method_setVolume"));
    /*
      AVControl                 retval = boolean, args = {in long volume}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {in long volume}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setVolume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setVolume()");
    }

    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
	    OIPFAVControlPrototype_setVolume(in_engine, in_obj, in_function, in_argv);
        return;
    case SLIM_DOM1_IF_VideoBroadcast:
	    OIPFVideoBroadcastPrototype_setVolume(in_engine, in_obj, in_function, in_argv);
	    return;
    }
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setVolume()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}

void
DOM1_Method_queue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_queue);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method queue()"));
    SLIM_DP(("DOM1_Method_queue"));
    /*
      AVControl                 retval = boolean, args = {in DOMString url}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_queue->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "queue()");
    }

#ifdef STB_PATCHES_HBBTV_QUEUE
	OIPFAVControlPrototype_queue(in_engine, in_obj, in_function, in_argv); 
	return;
#endif /*STB_PATCHES_HBBTV_QUEUE*/

#endif

    /* Ugh!: N/A */
    TScriptEngine_SetReturn_void(in_engine); 
}


void
DOM1_Method_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_recordNow);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method recordNow()"));
    SLIM_DP(("DOM1_Method_recordNow"));
    /*
      VideoBroadcast            retval = DOMString, args = {in long duration}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_recordNow->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "recordNow()");
    }

	OIPFVideoBroadcastPrototype_recordNow(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}
void
DOM1_Method_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_next);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method next()"));
    SLIM_DP(("DOM1_Method_next"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_next->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "next()");
    }

    OIPFAVControlPrototype_next(in_engine, in_obj, in_function, in_argv);
#endif
    return;
}


void
DOM1_Method_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_nextChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method nextChannel()"));
    SLIM_DP(("DOM1_Method_nextChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_nextChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "nextChannel()");
    }

	OIPFVideoBroadcastPrototype_nextChannel(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}

void
DOM1_Method_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getSinkProtocolInfo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getSinkProtocolInfo()"));
    SLIM_DP(("DOM1_Method_getSinkProtocolInfo"));
    /*
      AVControl                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getSinkProtocolInfo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getSinkProtocolInfo()");
    }

    OIPFAVControlPrototype_getSinkProtocolInfo(in_engine, in_obj, in_function, in_argv);
    return;
#endif
}

void
DOM1_Method_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getOwnerApplication);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getOwnerApplication()"));
    SLIM_DP(("DOM1_Method_getOwnerApplication"));
    /*
      ApplicationManager        retval = Application, args = {in Document document}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getOwnerApplication->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getOwnerApplication()");
    }

	OIPFApplicationManagerPrototype_getOwnerApplication(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}

void
DOM1_Method_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getDownloads);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getDownloads()"));
    SLIM_DP(("DOM1_Method_getDownloads"));
    /*
      DownloadManager           retval = DownloadCollection, args = {in DOMString id}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getDownloads->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getDownloads()");
    }

	OIPFDownloadManagerPrototype_getDownloads(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}
void
DOM1_Method_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_getCurrentActiveComponents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getCurrentActiveComponents()"));
    SLIM_DP(("DOM1_Method_getCurrentActiveComponents"));
    /*
      AVControl                 retval = AVComponent, args = {in long componentType}, exceptions = {}
      VideoBroadcast            retval = AVComponent, args = {in long componentType}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getCurrentActiveComponents->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getCurrentActiveComponents()");
    }

    switch (interfaceType) {
        case SLIM_DOM1_IF_AVControl:
            OIPFAVControlPrototype_getCurrentActiveComponents(in_engine, in_obj, in_function, in_argv);
            return;
        case SLIM_DOM1_IF_VideoBroadcast:
            OIPFVideoBroadcastPrototype_getCurrentActiveComponents(in_engine, in_obj, in_function, in_argv);
            return;
    }
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getCurrentActiveComponents()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif
}

void
DOM1_Method_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_previous);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method previous()"));
    SLIM_DP(("DOM1_Method_previous"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_previous->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "previous()");
    }

    OIPFAVControlPrototype_previous(in_engine, in_obj, in_function, in_argv);
    return;
#endif
}

void
DOM1_Method_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getTransportStateVariables);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getTransportStateVariables()"));
    SLIM_DP(("DOM1_Method_getTransportStateVariables"));
    /*
      AVControl                 retval = DOMString, args = {in DOMString stateVariableList}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getTransportStateVariables->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getTransportStateVariables()");
    }

    OIPFAVControlPrototype_getTransportStateVariables(in_engine, in_obj, in_function, in_argv);
    return;
#endif
}

void
DOM1_Method_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_registerDownload);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method registerDownload()"));
    SLIM_DP(("DOM1_Method_registerDownload"));
    /*
      DownloadTrigger           retval = DOMString, args = {in DOMString contentAccessDownloadDescriptor,  in Date downloadStart}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_registerDownload->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "registerDownload()");
    }

	OIPFDownloadTriggerPrototype_registerDownload(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}


void
DOM1_Method_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_registerDownloadURL);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method registerDownloadURL()"));
    SLIM_DP(("DOM1_Method_registerDownloadURL"));
    /*
      DownloadTrigger           retval = DOMString, args = {in DOMString URL,  in DOMString contentType,  in Date downloadStart}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_registerDownloadURL->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "registerDownloadURL()");
    }

	OIPFDownloadTriggerPrototype_registerDownloadURL(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}


void
DOM1_Method_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_release);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method release()"));
    SLIM_DP(("DOM1_Method_release"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_release->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "release()");
    }

	OIPFVideoBroadcastPrototype_release(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}

void
DOM1_Method_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_setSource);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setSource()"));
    SLIM_DP(("DOM1_Method_setSource"));
    /*
      AVControl                 retval = boolean, args = {in DOMString id}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setSource->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setSource()");
    }

    OIPFAVControlPrototype_setSource(in_engine, in_obj, in_function, in_argv);
#endif 
    return;
}


void
DOM1_Method_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_setSpeed);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setSpeed()"));
    SLIM_DP(("DOM1_Method_setSpeed"));
    /*
      VideoBroadcast            retval = boolean, args = {in float speed}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setSpeed->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setSpeed()");
    }

	OIPFVideoBroadcastPrototype_setSpeed(in_engine, in_obj, in_function, in_argv);
	return;
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setSpeed()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}


void
DOM1_Method_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_prevChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method prevChannel()"));
    SLIM_DP(("DOM1_Method_prevChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_prevChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "prevChannel()");
    }

	OIPFVideoBroadcastPrototype_prevChannel(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}

void
DOM1_Method_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_hasCapability);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasCapability()"));
    SLIM_DP(("DOM1_Method_hasCapability"));
    /*
      Capabilities              retval = boolean, args = {in DOMString profileName}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_hasCapability->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hasCapability()");
    }

	OIPFCapabilitiesPrototype_hasCapability(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}


void
DOM1_Method_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_getVolume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getVolume()"));
    SLIM_DP(("DOM1_Method_getVolume"));
    /*
      VideoBroadcast            retval = long, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getVolume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getVolume()");
    }

	OIPFVideoBroadcastPrototype_getVolume(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}

void
DOM1_Method_removeStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TDOMString dom_us;
	TDOMObj fobj;
	slim_int uslen, err;
	slim_char *us;
    SLIM_ENTER(DOM1_Method_removeStreamEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeStreamEventListener()"));
    SLIM_DP(("DOM1_Method_removeStreamEventListener"));
    /*
      VideoBroadcast            retval = void, args = {DOMString eventURL,  DOMString eventName,  EventListener listener}, exceptions = {}
    */

	err = StreamEventListenerArgumentParsing(in_engine, in_obj, in_argv, slim_false, &dom_us, &fobj);
	if (err == SLIM_E_NOTFOUND || err == SLIM_E_INVAL) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if(err != SLIM_E_OK) {
    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	us = TDOMString_Lock(dom_us);
	uslen = TDOMString_Length(dom_us);
	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, us, uslen, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_us);
	TDOMString_Delete(dom_us);

	if (err == SLIM_E_OK) {






    TScriptEngine_SetReturn_void(in_engine);
}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM1_Method_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_setChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setChannel()"));
    SLIM_DP(("DOM1_Method_setChannel"));
    /*
      VideoBroadcast            retval = void, args = {in Channel channel,  in boolean trickplay,  in DOMString contentAccessDescriptorURL,  in long offset}, exceptions = {}
      VideoBroadcast            retval = void, args = {in Channel channel,  in boolean trickplay,  in DOMString contentAccessDescriptorURL,  in long offset}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setChannel()");
    }

	OIPFVideoBroadcastPrototype_setChannel(in_engine, in_obj, in_function, in_argv);
	return;
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setChannel()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM1_Method_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_setFullScreen);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setFullScreen()"));
    SLIM_DP(("DOM1_Method_setFullScreen"));
    /*
      AVControl                 retval = void, args = {in boolean fullscreen}, exceptions = {}
      VideoBroadcast            retval = void, args = {in boolean fullscreen}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setFullScreen->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setFullScreen()");
    }

    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
    	OIPFAVControlPrototype_setFullScreen(in_engine, in_obj, in_function, in_argv);
	    return;
    case SLIM_DOM1_IF_VideoBroadcast:
    	OIPFVideoBroadcastPrototype_setFullScreen(in_engine, in_obj, in_function, in_argv);
	    return;
    }
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setFullScreen()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM1_Method_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_selectComponent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method selectComponent()"));
    SLIM_DP(("DOM1_Method_selectComponent"));
    /*
      AVControl                 retval = void, args = {in AVComponent component}, exceptions = {}
      VideoBroadcast            retval = void, args = {in AVComponent component}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_selectComponent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "selectComponent()");
    }

    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
    	OIPFAVControlPrototype_selectComponent(in_engine, in_obj, in_function, in_argv);
	    return;
    case SLIM_DOM1_IF_VideoBroadcast:
    	OIPFVideoBroadcastPrototype_selectComponent(in_engine, in_obj, in_function, in_argv);
	    return;
	default:
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "selectComponent()");
    TScriptEngine_SetReturn_void(in_engine);
}
#endif
}

void
DOM1_Method_sendContentPurchaseMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_sendContentPurchaseMessage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method sendContentPurchaseMessage()"));
    SLIM_DP(("DOM1_Method_sendContentPurchaseMessage"));
    /*
      DrmAgent                  retval = unsignedshort, args = {in unsigned short messageNb,  in String messageBytes,  in String DRMSystemID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_sendContentPurchaseMessage->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "sendContentPurchaseMessage()");
    }

	OIPFDrmAgentPrototype_sendContentPurchaseMessage(in_engine, in_obj, in_function, in_argv);
	return;
#endif
    /* Ugh!: N/A */  /* created by generator!
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "sendContentPurchaseMessage()");
    TScriptEngine_SetReturn_void(in_engine);*/ /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_sendDRMMessage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method sendDRMMessage()"));
    SLIM_DP(("DOM1_Method_sendDRMMessage"));
    /*
      DrmAgent                  retval = DOMString, args = {in DOMString msgType,  in DOMString msg,  in DOMString DRMSystemID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_sendDRMMessage->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "sendDRMMessage()");
    }

	OIPFDrmAgentPrototype_sendDRMMessage(in_engine, in_obj, in_function, in_argv);
#endif
	return;
}


void
DOM1_Method_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_seek);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method seek()"));
    SLIM_DP(("DOM1_Method_seek"));
    /*
      AVControl                 retval = boolean, args = {in long pos}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {in long offset,  in long reference}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_seek->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "seek()");
    }

    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
        OIPFAVControlPrototype_seek(in_engine, in_obj, in_function, in_argv);
        return; 
    case SLIM_DOM1_IF_VideoBroadcast:
	    OIPFVideoBroadcastPrototype_seek(in_engine, in_obj, in_function, in_argv);
        return;
    }
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "seek()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}


void
DOM1_Method_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_resume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method resume()"));
    SLIM_DP(("DOM1_Method_resume"));
    /*
      DownloadManager           retval = boolean, args = {in Download download}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_resume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "resume()");
    }

	switch (interfaceType) {
	case SLIM_DOM1_IF_DownloadManager:
		OIPFDownloadManagerPrototype_resume(in_engine, in_obj, in_function, in_argv);
		return;		
	case SLIM_DOM1_IF_VideoBroadcast:
		OIPFVideoBroadcastPrototype_resume(in_engine, in_obj, in_function, in_argv);
		return;
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "resume()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_int
DOMUtil_GetTimeRangesStartEnd(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_index, slim_double *out_start, slim_double *out_end)
{
	/* UNUSED FUNCTION */
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

void
DOM1_Method_end(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_MEDIA
	slim_int interfaceType = TDOMObj_GetInterface(TScriptEngine_Class(in_engine), in_obj);
	TDOM1AttrInfo *attrInfo = DOMUtil_GetDOM1AttrInfoOfSimpleObj(in_engine, in_obj);
#endif /* SLIM_CONFIG_USE_MEDIA */
	
    SLIM_ENTER(DOM1_Method_end);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method end()"));
    /*
      TimeRanges                retval = float, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_end->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "end()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_MEDIA
	switch (interfaceType) {
	case SLIM_DOM1_IF_TimeRanges:
		{
			TOIPFInstanceID *instanceId;
			MP_E mp_err = MP_E_OK;
			slim_int slim_err = SLIM_E_OK;		
			TDOMValue value_dom;
			slim_int index = 0;
			slim_double start = 0.0f;
			slim_double end = 0.0f;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TDOMValue_SetNull(&value_dom);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TDOMValue_SetNull(&value_dom);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			/* DOMUtil_GetTimeRangesStartEnd */
			if (TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) {
				if (index < 0) {
					mp_err = MP_E_INVALID_VALUE;
				} else if (mp_err == MP_E_OK) {
					if (attrInfo == SLIM_TOKEN_DOM1A_buffered) {
						mp_err = MP_BufferedRangePeer(instanceId, index, &start, &end);
					} else if (attrInfo == SLIM_TOKEN_DOM1A_played) {
						mp_err = MP_PlayedRangePeer(instanceId, index, &start, &end);
					} else { SLIM_ASSERT(attrInfo == SLIM_TOKEN_DOM1A_seekable);
						mp_err = MP_SeekableRangePeer(instanceId, index, &start, &end);
					}
				}
			} else {
				TScriptEngine_SetTypeError(in_engine);
				return;
			}
					
			switch (mp_err) {
			case MP_E_OK:
				TDOMValue_SetDouble(in_engine, &value_dom, end);
				TScriptEngine_SetReturn_value(in_engine, &value_dom);
				return;
			case MP_E_INVALID_VALUE:
			   /*
				* WHATWG HTML5 spec - 4.8.10.13 Time ranges
				*
				*   These methods must raise INDEX_SIZE_ERR exceptions if called
				*   with an index argument greater than or equal to the number
				*   of ranges represented by the object.
				*
				* URL: http://www.whatwg.org/specs/web-apps/current-work/multipage/video.html#dom-timeranges-length
				*/
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			return;
			break;
		}
	default:
#endif /* !SLIM_CONFIG_USE_MEDIA */
	    /* Ugh!: N/A */
	    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "end()");
	    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#ifdef SLIM_CONFIG_USE_MEDIA
	} /* end of switch */
#endif /* SLIM_CONFIG_USE_MEDIA */
	
	return;
}

static slim_int
DOMUtil_DOMRange_GetParam(TScriptEngineClass *in_engine_class, TDOMObj in_range_obj, TPageOutline *in_outline,
						  slim_pix *out_start_pix, slim_int *out_start_dir, slim_bool *out_skip_start,
						  slim_pix *out_end_pix, slim_int *out_end_dir)
{
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindRangeObjEntry *entry;
	slim_opaque start_bound, end_bound;
	slim_bool skip_start;
	slim_int type_id, start_dir, end_dir;

	TDOMObj_GetBindAndBindPix(in_engine_class, in_range_obj, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fStartContainer;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	skip_start = slim_false;
	type_id = TPageOutline_ItemTypeID(in_outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		start_pix = (slim_pix)start_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		if (start_cont != end_cont) {
			skip_start = slim_true;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	type_id = TPageOutline_ItemTypeID(in_outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		end_pix = (slim_pix)end_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}

	if (out_start_pix != slim_nil) {
		*out_start_pix = start_pix;
	}
	if (out_start_dir != slim_nil) {
		*out_start_dir = start_dir;
	}
	if (out_skip_start != slim_nil) {
		*out_skip_start = skip_start;
	}
	if (out_end_pix != slim_nil) {
		*out_end_pix = end_pix;
	}
	if (out_end_dir != slim_nil) {
		*out_end_dir = end_dir;
	}
	
	return SLIM_E_OK;
}

void
DOM1_Method_extractContents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	jsFState *js;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix window_pix, entry_pix, start_cont, end_cont;
	slim_pix frag_pix, text_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool detached;
	slim_int err, start_offset, end_offset, type_id;
	TInvokerInfo invoker;
	TDOMValue value;
	TDOMObj frag_obj;
	jsFCellContext *ctx;

    SLIM_ENTER(DOM1_Method_extractContents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method extractContents()"));
    /*
      Range                     retval = DocumentFragment, args = {}, exceptions = {DOMException}
    */

	js = sii_reint_cast(jsFState *, in_engine->fThread);
	engine_class = TScriptEngine_Class(in_engine);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

	iTDOMObj_GetBindAndBindPixAndWindowPix(in_obj, (slim_opaque *)&bind, &entry_pix, &window_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	start_cont = entry->fStartContainer;
	start_offset = entry->fStartOffset;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	err = DOMUtil_CreateDocumentFragmentObj(in_engine, in_obj, &value);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		return;
	}

	if (!TDOMValue_IsObj(&value)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	frag_obj = TDOMValue_GetObj(&value);
	frag_pix = TDOMObj_GetTreePix(engine_class, frag_obj);
	SLIM_ASSERT(frag_pix != slim_pix_nil);

	if (start_cont == end_cont &&	start_offset == end_offset) {
		TScriptEngine_SetReturn_value(in_engine, &value);
		return;
	}

	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		/* ========================================== 
		 * |<--------------- Text ---------------->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 * |<---  |       start_cont           --->|
		 *        |
		 *      start
		 * ==========================================
		 */
		err = TNetDoc_SplitText(netdoc, start_cont, start_offset, &text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.extractContents in DOM1_Method_extractContents"));
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		/* ========================================== 
		 * |<--------------- Text ---------------->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *       |<---         text_pix        --->|
		 *     start
		 * ==========================================
		 */
		/* Stack Image */
		/* ... */
		/* context  obj:		Stack(-2) */
		/* fragment obj:		Stack(-1) */
		/* ... */
		/* Context Image */
		/* fragment pix:		fPix0      */
		jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, frag_obj));	/* fragment obj */
		ctx = jsFState_NewCellContext(js);
		if (!ctx) /* error is set in jsFState_NewCellContext */
			return;
		ctx->fPix0 = frag_pix;	/* fragment pix */
		jsFState_PushCellContext(js, ctx);
		if (start_cont != end_cont) {
			/* Context Image */
			/* text pix :			fPix1      */
			/* fragment pix:		fPix0      */
			ctx->fPix1 = text_pix;	/* text pix */
			jsFState_DoJumpRel(js, 2);
		}
		return;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* fragment pix:		fPix0      */
	jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, frag_obj));	/* fragment obj */
	ctx = jsFState_NewCellContext(js);
	if (!ctx) /* error is set in jsFState_NewCellContext */
		return;
	ctx->fPix0 = frag_pix;	/* fragment pix */
	jsFState_PushCellContext(js, ctx);
	jsFState_DoJumpRel(js, 3);
	return;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_extractContents1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TDOMBind *bind;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix entry_pix, start_cont, end_cont, text_pix;
	TDOMBindEntry *entry;
	slim_int end_offset, type_id, err;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFValue v;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* fragment pix:		fPix0      */

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fRangeObj.fStartContainer;
	end_cont = entry->fRangeObj.fEndContainer;
	end_offset = entry->fRangeObj.fEndOffset;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	SLIM_ASSERT(TPageOutline_NextItem(outline, start_cont) == end_cont);

	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		/* ========================================== 
		 * |<--- start_cont --->|<---- end_cont--->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 * ==========================================
		 */
		err = TNetDoc_SplitText(netdoc, end_cont, end_offset, &text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.extractContents in DOM1_Method_extractContents1"));
			/* Stack Image */
			/* ... */
			/* context  obj:		Stack(-2) */
			/* fragment obj:		Stack(-1) */
			/* ... */
			/* Context Image */
			/* fragment pix:		fPix0      */
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
		/* ========================================== 
		 * |<-- start_cont -->|<----  end_cont --->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *                    |   |<-- text_pix -->|
		 *                       end
		 * ==========================================
		 */
		text_pix = TPageOutline_PrevItem(outline, text_pix);
		SLIM_ASSERT(text_pix != slim_pix_nil);
		/* ========================================== 
		 * |<-- start_cont -->|<----  end_cont --->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *                    |<-- text_pix -->|   |
		 *                                    end
		 * ==========================================
		 */
		/* collapse */
		entry->fRangeObj.fEndContainer = entry->fRangeObj.fStartContainer;
		entry->fRangeObj.fEndOffset = entry->fRangeObj.fStartOffset;
		entry->fRangeObj.fEndBound = entry->fRangeObj.fStartBound;
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix:			fPix1     */
	/* write pix:			fPix0     */ /* frag_pix */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	ctx->fPix1 = text_pix;
	jsFState_PushCellContext(in_js, ctx);
	jsFState_DoJumpRel(in_js, 4);
	
	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_extractContents2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, frag_pix, text_pix;
	TDOMBindRangeObjEntry *entry;
	slim_int err, type_id;
	TInvokerInfo invoker;
	TDOMObj range_obj;
	jsFCellContext *ctx;

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :			fPix1     */
	/* fragment pix:		fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	text_pix = ctx->fPix1;
	frag_pix = ctx->fPix0;

    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fStartContainer;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		SLIM_ASSERT(text_pix != slim_pix_nil);
		err = TNetDoc_AppendChildNode(netdoc, frag_pix, text_pix, text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.extractContents in jsbFBindObject_DOMMethod_DOMRange_extractContents2"));
			/* Stack Image */
			/* ... */
			/* context  obj:		Stack(-2) */
			/* fragment obj:		Stack(-1) */
			/* ... */
			/* Context Image */
			/* text pix :			fPix1     */
			/* fragment pix:		fPix0     */
			ctx->fPix0 = frag_pix;	/* fragment pix */
			ctx->fPix1 = text_pix;	/* text pix */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* fragment pix:		fPix0      */
	ctx->fPix0 = frag_pix;	/* fragment pix */
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_extractContents3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix frag_pix, text_pix, window_pix, entry_pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindRangeObjEntry *entry;
	slim_int err, end_offset, type_id, start_dir, end_dir;
	slim_opaque start_bound, end_bound;
	TInvokerInfo invoker;
	TDOMObj range_obj;
	slim_bool skip_start;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* fragment pix:		fPix0      */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	frag_pix = ctx->fPix0;
	
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);
	
	iTDOMObj_GetBindAndBindPixAndWindowPix(range_obj, (slim_opaque *)&bind, &entry_pix, &window_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fStartContainer;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	text_pix = slim_pix_nil;
	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		end_pix = (slim_pix)end_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		if (start_cont != end_cont) {
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 *                       |
			 *                      end
			 * ==========================================
			 */
			err = TNetDoc_SplitText(netdoc, end_cont, end_offset, &text_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.extractContents in jsbFBindObject_DOMMethod_DOMRange_extractContents3"));
				/* Stack Image */
				/* ... */
				/* context  obj:		Stack(-2) */
				/* fragment obj:		Stack(-1) */
				/* ... */
				/* Context Image */
				/* fragment pix:		fPix0      */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_DoJumpRel(in_js, 0);
				in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
				return slim_true;
			}
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 *                       |<-- text_pix -->|
			 *                      end
			 * ==========================================
			 */
			text_pix = TPageOutline_PrevItem(outline, text_pix);
			SLIM_ASSERT(text_pix != slim_pix_nil);
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 * |<--    text_pix   -->|
			 *                      end
			 * ==========================================
			 */
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	skip_start = slim_false;
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		start_pix = (slim_pix)start_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		if (start_cont != end_cont) {
			skip_start = slim_true;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* collapse pix:		fPix5     */
	/* collapse end:		fBool2    */
	/* collapse start:		fBool1    */
	/* write pix:			fPix4     */
	/* text pix:			fPix3     */
	/* end dir:				fInt1     */
	/* end pix:				fPix2     */
	/* start dir:			fInt0     */
	/* start pix:			fPix1     */
	/* fragment pix:		fPix0     */
	/* skip start:			fBool0    */
	ctx->fBool0 = skip_start;	/* skip start */
	ctx->fPix0 = frag_pix;	/* fragment pix */
	ctx->fPix1 = start_pix;	/* start pix */
	ctx->fInt0 = start_dir;	/* start dir */
	ctx->fPix2 = end_pix;	/* end pix */
	ctx->fInt1 = end_dir;	/* end dir */
	ctx->fPix3 = text_pix;	/* text pix */
	ctx->fPix4 = frag_pix;	/* write pix */
	ctx->fBool1 = slim_false;	/* collapse start */
	ctx->fBool2 = slim_false;	/* collapse end */
	ctx->fPix5 = slim_pix_nil;	/* collapse pix */
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_extractContents4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix window_pix, pix, entry_pix, start_pix, end_pix, prev_pix, collapse_pix;
	slim_pix frag_pix, text_pix, write_pix, clone_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool skip_start, partially_selected, collapse_start, collapse_end;
	slim_int err, type_id, start_dir, end_dir, dir, cmp, collapse_offset, prev_dir;
	TPageOutlineTraverse trav;
	TInvokerInfo invoker;
	TDOMObj range_obj;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* collapse pix:		fPix5     */
	/* collapse end:		fBool2    */
	/* collapse start:		fBool1    */
	/* write pix:			fPix4     */
	/* text pix:			fPix3     */
	/* end dir:				fInt1     */
	/* end pix:				fPix2     */
	/* start dir:			fInt0     */
	/* start pix:			fPix1     */
	/* fragment pix:		fPix0     */
	/* skip start:			fBool0    */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	collapse_pix = ctx->fPix5;
	collapse_end = ctx->fBool2;
	collapse_start = ctx->fBool1;
	write_pix = ctx->fPix4;
	text_pix = ctx->fPix3;
	end_dir = ctx->fInt1;
	end_pix = ctx->fPix2;
	start_dir = ctx->fInt0;
	start_pix = ctx->fPix1;
	frag_pix = ctx->fPix0;
	skip_start = ctx->fBool0;
	
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);
	
	iTDOMObj_GetBindAndBindPixAndWindowPix(range_obj, (slim_opaque *)&bind, &entry_pix, &window_pix);

	TPageOutlineTraverse_Initialize(&trav, start_pix, start_dir);
	if (skip_start) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	}
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		prev_pix = pix;
		prev_dir = dir;
		if (TPageOutlineTraverse_Visited(&trav, end_pix, end_dir))
			break;
		if (dir == SLIM_DOWN) {
			if (pix == end_pix) {
				/* for check end_cont is text node */
				slim_bool is_str;

				is_str = slim_false;
				type_id = TPageOutline_ItemTypeID(outline, pix);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					break;
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
				case SLIM_OUTLINE_TYPEID_TEXT:
					is_str = slim_true;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				if (is_str) {
					SLIM_ASSERT(end_dir == SLIM_UP);
					break;
				}
			}
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_UP, end_pix, end_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING || cmp == SLIM_NODE_CMP_EQUAL) {
				partially_selected = slim_true;
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, end_pix));
				if (!collapse_end) {
					collapse_pix = pix;
					collapse_end = slim_true;
					write_pix = frag_pix;
				}
				err = DOMUtil_ClonePix(bind_class, engine, window_pix, netdoc, pix, slim_false, &clone_pix);
				if (err != SLIM_E_OK) {
					jsFState_SetLastError(in_js, jsFState_E_FATAL);
					return slim_false;
				}
				TPageOutline_ChainChildLast(outline, write_pix, clone_pix);
				write_pix = clone_pix;
			} else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING);
				partially_selected = slim_false;
				trav.fDirection = SLIM_UP;
			}
		} else {
			SLIM_ASSERT(dir == SLIM_UP);
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_DOWN, start_pix, start_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING) {
				SLIM_ASSERT(slim_false);
				partially_selected = slim_false;
			} else if (cmp == SLIM_NODE_CMP_EQUAL) {
				partially_selected = slim_true;
				SLIM_ASSERT(write_pix == frag_pix);
			}else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING);
				partially_selected = slim_true;
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, start_pix));
				collapse_start = slim_true;
				collapse_pix = pix;

				err = DOMUtil_ClonePix(bind_class, engine, window_pix, netdoc, pix, slim_false, &clone_pix);
				if (err != SLIM_E_OK) {
					jsFState_SetLastError(in_js, jsFState_E_FATAL);
					return slim_false;
				}
				while (TPageOutline_FirstChild(outline, frag_pix) != slim_pix_nil) {
					TPageOutline_ChainChildLast(outline, clone_pix, TPageOutline_FirstChild(outline, frag_pix));
				}
				TPageOutline_ChainChildLast(outline, frag_pix, clone_pix);
			}
		}

		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);

		if (!partially_selected) {
			if (!collapse_end) {
				write_pix = frag_pix;
			}
			err = TNetDoc_AppendChildNode(netdoc, write_pix, prev_pix, prev_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.extractContents() in jsbFBindObject_DOMMethod_DOMRange_extractContents4"));
				/* Stack Image */
				/* ... */
				/* context  obj:		Stack(-2) */
				/* fragment obj:		Stack(-1) */
				/* ... */
				/* Context Image */
				/* collapse pix:		fPix5     */
				/* collapse end:		fBool2    */
				/* collapse start:		fBool1    */
				/* write pix:			fPix4     */
				/* text pix:			fPix3     */
				/* end dir:				fInt1     */
				/* end pix:				fPix2     */
				/* start dir:			fInt0     */
				/* start pix:			fPix1     */
				/* fragment pix:		fPix0     */
				/* skip start:			fBool0    */
				ctx->fBool0 = slim_false;	/* skip start */
				ctx->fPix0 = frag_pix;	/* fragment pix */
				ctx->fPix1 = prev_pix;	/* start pix */
				ctx->fInt0 = prev_dir;	/* start dir */
				ctx->fPix2 = end_pix;	/* end pix */
				ctx->fInt1 = end_dir;	/* end dir */
				ctx->fPix3 = text_pix;	/* text pix */
				ctx->fPix4 = write_pix;	/* write pix */
				ctx->fBool1 = collapse_start;	/* collapse start */
				ctx->fBool2 = collapse_end;	/* collapse end */
				ctx->fPix5 = collapse_pix;	/* collapse pix */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_DoJumpRel(in_js, 0);
				in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
				return slim_true;
			} else if (err != SLIM_E_OK) {
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
			/* start_pix and start_dir may be changed. */
			err = DOMUtil_DOMRange_GetParam(engine_class, range_obj, outline, &start_pix, &start_dir, slim_nil, &end_pix, &end_dir);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(slim_false);
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
		}
	}

	/* collapse */
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	if (collapse_pix != slim_pix_nil) {
#ifdef SLIM_CONFIG_LOOM_DEBUG
		type_id = TPageOutline_ItemTypeID(outline, collapse_pix);
		SLIM_ASSERT(type_id == SLIM_OUTLINE_TYPEID_ELEMENT ||
					type_id == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
#endif /* SLIM_CONFIG_LOOM_DEBUG */
		pix = TPageOutline_ParentItem(outline, collapse_pix);
		entry->fStartContainer = entry->fEndContainer = pix;

		pix = TPageOutline_FirstChild(outline, pix);
		collapse_offset = 0;
		while (pix != slim_nil) {
			if (pix == collapse_pix) {
				break;
			}
			pix = TPageOutline_NextItem(outline, pix);
			collapse_offset++;
		}
		if (collapse_end) {
			entry->fStartOffset = entry->fEndOffset = collapse_offset;
			entry->fStartBound = entry->fEndBound = (slim_opaque)collapse_pix;
		} else if (collapse_start) {
			entry->fStartOffset = entry->fEndOffset = collapse_offset + 1;
			entry->fStartBound = entry->fEndBound = (slim_opaque)TPageOutline_NextItem(outline, collapse_pix);
		}
	} else {
		SLIM_ASSERT(!collapse_start && !collapse_end);
		
		type_id = TPageOutline_ItemTypeID(outline, entry->fStartContainer);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			pix = TPageOutline_FirstChild(outline, entry->fStartContainer);
			collapse_offset = 0;
			while (pix != slim_nil) {
				if (collapse_offset == entry->fStartOffset) {
					break;
				}
				pix = TPageOutline_NextItem(outline, pix);
				collapse_offset++;
			}
			entry->fStartBound = (slim_opaque)pix;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			if (entry->fStartContainer == entry->fEndContainer) {
				break;
			}
			/*
			 * <a>xxxx<b>yyyy</b>zzzz</a>
			 *     |<--- range --->|
			 *
			 * <a>xxzz</a>
			 *      |
			 * collapse position
			 * startContainer = <a> startOffset = 1
			 */
			pix = TPageOutline_ParentItem(outline, entry->fStartContainer);
			pix = TPageOutline_FirstChild(outline, pix);
			collapse_offset = 0;
			while (pix != slim_nil) {
				if (pix == entry->fStartContainer) {
					break;
				}
				pix = TPageOutline_NextItem(outline, pix);
				collapse_offset++;
			}
			collapse_offset++;
			entry->fStartOffset = collapse_offset;
			entry->fStartBound = (slim_opaque)TPageOutline_NextItem(outline, entry->fStartContainer);
			entry->fStartContainer = TPageOutline_ParentItem(outline, entry->fStartContainer);
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		entry->fEndContainer = entry->fStartContainer;
		entry->fEndOffset = entry->fStartOffset;
		entry->fEndBound = entry->fStartBound;
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);

	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix:			fPix1 */
	/* write pix:			fPix0 */
	ctx->fPix0 = write_pix;
	ctx->fPix1 = text_pix;
	jsFState_PushCellContext(in_js, ctx);
	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_extractContents5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	slim_pix text_pix, write_pix;
	slim_int err;
	TInvokerInfo invoker;
	TDOMObj range_obj, frag_obj;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-2) */
	/* fragment obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix:			fPix1 */
	/* write pix:			fPix0 */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	text_pix = ctx->fPix1;
	write_pix = ctx->fPix0;
	v = jsFState_StackPop(in_js);
	SLIM_ASSERT(jsFValue_IsObject(v));
	frag_obj = (TDOMObj)jsFValue_GetObject(v);
	
    engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}

	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	if (text_pix != slim_pix_nil) {
		err = TNetDoc_AppendChildNode(netdoc, write_pix, text_pix, text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.extractContents in jsbFBindObject_DOMMethod_DOMRange_extractContents5"));
			/* Stack Image */
			/* ... */
			/* context  obj:		Stack(-2) */
			/* fragment obj:		Stack(-1) */
			/* ... */
			/* Context Image */
			/* write pix:			fPix1 */
			/* text pix:			fPix0 */
			jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, frag_obj));	/* fragment obj */
			ctx->fPix0 = text_pix;	/* text pix */
			ctx->fPix1 = write_pix;	/* write pix */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfCell(sii_reint_cast(jsFCellObject *, frag_obj)));
}

void
DOM1_Method_fill(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_fill);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method fill()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Fill(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "fill()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_fillRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_fillRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method fillRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_fillRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "fillRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_FillRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "fillRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
DOM1_Method_fillText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int arg_len;
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, max_width = 0;
	slim_bool finite;
	TDOMString dom_str;
	slim_char *text;
	slim_int charset;
	
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */
    SLIM_ENTER(DOM1_Method_fillText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method fillText()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in DOMString text,  in float x,  in float y,  in optional float maxWidth}, exceptions = {}
    */
	arg_len = TDOMArgs_Length(in_argv);
    if (arg_len < SLIM_TOKEN_DOM1M_fillText->fArgs - 1) { /*the last argument is optional*/
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "fillText()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
    }
#ifdef SLIM_CONFIG_USE_CANVAS
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (!dom_str)
		return;
	charset = TScriptEngine_CharSet(in_engine);
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &x, &finite)) {
		TDOMString_Delete(dom_str);
		return;
	}
	if (!finite) {
		TDOMString_Delete(dom_str);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &y, &finite)) {
		TDOMString_Delete(dom_str);
		return;
	}
	if (!finite) {
		TDOMString_Delete(dom_str);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (arg_len == SLIM_TOKEN_DOM1M_fillText->fArgs) { /*if the last argument is set*/
		if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &max_width, &finite)) {
			TDOMString_Delete(dom_str);
			return;
		}
		if (!finite) {
			TDOMString_Delete(dom_str);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
	}
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		TDOMString_Delete(dom_str);
		return;
	}

	text = TDOMString_Lock(dom_str);
	err = TWWWCanvas_FillText(canvas, text, charset, x, y, max_width);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "fillText()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

static slim_int
TScriptEngine_getAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_name, TDOMString *out_str)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	slim_int name_len, off, len;
	slim_char *name_s, *str;
	TDOMString value;
	slim_bool found;

	SLIM_INT_UNINITIALIZE(off);
	SLIM_INT_UNINITIALIZE(len);

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	name_s = TDOMString_Lock(in_name);
	name_len = TDOMString_Length(in_name);
	found = TPageOutline_FindElementAttributeBySS(outline, tree_pix, name_s, name_len, SLIM_xxML_ANON, &off, &len);
	TDOMString_Unlock(in_name);
	if (!found)
		return SLIM_E_NOTFOUND;
	str = TPageOutline_LockContentString(outline, off);
	value = DOMString_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!value) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	*out_str = value;
	return SLIM_E_OK;
}

void
DOM1_Method_getAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttribute()"));
    /*
      Element                   retval = DOMString, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttribute->fArgs) {
		TDOMObj attr;
		TDOMString name, attr_str;
		slim_int err;
		slim_char *name_s;

		name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!name) {
			return;
		}

		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
			name_s = TDOMString_Lock(name);
			attr = DOMUtil_GetAttributeNode(in_engine, in_obj, name_s);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			if (attr) {
				attr_str = DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr, slim_nil, slim_true /* get */, slim_false);
				if (!attr_str)
					return;
			} else {
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
		} else {
			err = TScriptEngine_getAttribute(in_engine, in_obj, name, &attr_str);
			TDOMString_Delete(name);
			if (err != SLIM_E_OK) {
				if (err == SLIM_E_NOTFOUND) {
					TScriptEngine_SetReturn_null(in_engine);
				}
				return;
			}
		}
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_str)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttribute()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}

static slim_int
TScriptEngine_getAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname, TDOMString *out_str)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	slim_int off, len;
	slim_char *str;
	TDOMString value;
	slim_bool found;
	slim_split_ss uri_ss, localname_ss;

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	
	if (in_uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(in_uri), TDOMString_Length(in_uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(in_localname), TDOMString_Length(in_localname));
	found = TPageOutline_FindElemAttrNS(outline, tree_pix, &uri_ss, &localname_ss, &off, &len);
	TDOMString_Unlock(in_localname);
	if (in_uri)
		TDOMString_Unlock(in_uri);
	if (!found)
		off = len = 0;
	str = TPageOutline_LockContentString(outline, off);
	value = DOMString_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!value) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	*out_str = value;
	return SLIM_E_OK;
}

void
DOM1_Method_getAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname, attr_value;
	slim_int err;
	TDOMObj attrnodemap, attr_obj;

    SLIM_ENTER(DOM1_Method_getAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNS()"));
    /*
      Element                   retval = DOMString, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
	if (attrnodemap) {
		err = DOMUtil_GetNamedItemNS(in_engine, attrnodemap, uri, localname, &attr_obj);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			return;
		} else if (!TDOMObj_IsNil(attr_obj)) {
			attr_value = DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr_obj, slim_nil, slim_true /* get */, slim_false);
			if (!attr_value)
				return;
		} else {
			attr_value = DOMString_NewSS(slim_nil, 0);
			if (!attr_value) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_value)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
	} else {
		err = TScriptEngine_getAttributeNS(in_engine, in_obj, uri, localname, &attr_value);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (err != SLIM_E_OK)
			return;
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_value)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
	}
}


void
DOM1_Method_getAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttributeNode->fArgs) {

		TDOMString str;
		TDOMObj attr;
		slim_char *s;

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		s = TDOMString_Lock(str);
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, s);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (attr) {
			TScriptEngine_SetReturn_obj(in_engine, attr);
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
		
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttributeNode()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttributeNodeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNodeNS()"));
    /*
      Element                   retval = Attr, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttributeNodeNS->fArgs) {
		TDOMString uri, localname;
		TDOMObj attr;

		if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!localname) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			return;
		}
		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			TDOMString_Delete(localname);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		attr = DOMUtil_GetAttributeNodeNS(in_engine, in_obj, uri, localname);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (attr) {
			TScriptEngine_SetReturn_obj(in_engine, attr);
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttributeNodeNS()");
    }

    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getContext(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TDOMString context_id;
	TDOMObj context;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_getContext);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getContext()"));
    /*
      HTMLCanvasElement         retval = DOMObject, args = {in DOMString contextID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_getContext->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getContext()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &context_id)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

#ifdef CONFIG_USE_COVERITY_OPTIMIZE
	if (context_id && TDOMString_EqualCS(context_id, SLIM_T("2d"))) {
#else
	if (TDOMString_EqualCS(context_id, SLIM_T("2d"))) {
#endif
		TDOMString_Delete(context_id);
		context = TDOMBind_CreateSimpleObj(TDOMObj_GetBind(TScriptEngine_Class(in_engine), in_obj), in_engine, in_obj, &SLIM_TOKEN_DOM1M_getContext->fBase,
					 SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_CanvasRenderingContext2D, slim_nil);
		if (context) {
			TScriptEngine_SetReturn_obj(in_engine, context);
		}
		return;
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	if (TDOMString_EqualCS(context_id, SLIM_T("experimental-webgl"))) {
		slim_int err=1;
		slim_int posx, posy, width, height,ret;
		slim_handle hwebGLContextInfo;
		TBrowserPane pane;
		slim_pix out_pix,out_stylePix;
		TDOMString_Delete(context_id);

		err=TDOMObj_GetCanvasCord(in_engine, in_obj, &posx,&posy,&width,&height,&pane,&out_pix,&out_stylePix);
		if(!err)
		{
			TDOMBind* in_bind;
			context = TDOMBind_CreateSimpleObj(TDOMObj_GetBind(TScriptEngine_Class(in_engine), in_obj), in_engine, in_obj, &SLIM_TOKEN_DOM1M_getContext->fBase,
			SLIM_DOM_READWRITE, slim_false, SLIM_DOM712_IF_WebGLRenderingContext, slim_nil);
			in_bind=TDOMObj_GetBind(TScriptEngine_Class(in_engine),in_obj);
			
			ret=WebGL_createWebGLInstancePeer(in_bind->fSelfPane,out_pix,out_stylePix,&hwebGLContextInfo,in_obj,width,height);
			if(ret==SLIM_E_NOMEM){
				slim_handle_unlock(hwebGLContextInfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			WebGL_setWebGLInstancePosPeer(hwebGLContextInfo,posx,posy,width,height);
			TDOMObj_SetCanvasWebGLiD(in_engine,in_obj,hwebGLContextInfo);
			TDOMObj_SetWebGLObjectValue(TScriptEngine_Class(in_engine),context,(slim_handle)hwebGLContextInfo);
			slim_handle_unlock(hwebGLContextInfo);
			TScriptEngine_SetReturn_obj(in_engine, context);
		}
		return;
	}
#endif  /*SLIM_CONFIG_USE_WEBGL*/
	if (context_id) {
		TDOMString_Delete(context_id);
	}

	/* Does not support other context type */
	TScriptEngine_SetReturn_null(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getContext()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_getElementsByTagName(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getElementsByTagName);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByTagName()"));
    /*
      Document                  retval = NodeList, args = {in DOMString tagname}, exceptions = {}
      Element                   retval = NodeList, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getElementsByTagName->fArgs) {

		TDOMString str;
		TDOMObj obj;
		slim_int iftype;
		slim_char *tagname;
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
		TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if (TDOMString_EqualCS(str, SLIM_T("*"))) {
			TDOMString_Delete(str);
			str = slim_nil;	/* wildcard */
		}
		if (str)
			tagname = TDOMString_Lock(str);
		else
			tagname = slim_nil;

		iftype = (TDOMObj_GetInterface(engine_class, in_obj));
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLDocument, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLElement, iftype))
			iftype = SLIM_DOM1_IF_HTMLCollection;
		else
			iftype = SLIM_DOM1_IF_NodeList;
		obj = DOMBind_CreateTagNameList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1M_getElementsByTagName->fBase,
			slim_nil, tagname, SLIM_FLAG_NONE, iftype, slim_nil);
		if (str) {
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
		}
		if (!TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
		return;

    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getElementsByTagName()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getElementsByTagNameNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, local;
	TDOMObj obj;
	slim_int iftype;
	slim_char *uri_s, *local_s;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);

    SLIM_ENTER(DOM1_Method_getElementsByTagNameNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByTagNameNS()"));
    /*
      Document                  retval = NodeList, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
      Element                   retval = NodeList, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	local = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!local) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(local);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!uri) {
		uri_s = SLIM_T("");
	} else if (TDOMString_EqualCS(uri, SLIM_T("*"))) {
		TDOMString_Delete(uri);
		uri = slim_nil;
		uri_s = slim_nil;	/* wildcard */
	} else {
		uri_s = TDOMString_Lock(uri);
	}
	if (TDOMString_EqualCS(local, SLIM_T("*"))) {
		TDOMString_Delete(local);
		local = slim_nil;
		local_s = slim_nil;	/* wildcard */
	} else {
		local_s = TDOMString_Lock(local);
	}

	iftype = (TDOMObj_GetInterface(engine_class, in_obj));
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLDocument, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLElement, iftype))
		iftype = SLIM_DOM1_IF_HTMLCollection;
	else
		iftype = SLIM_DOM1_IF_NodeList;
	obj = DOMBind_CreateTagNameList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1M_getElementsByTagName->fBase,
		uri_s, local_s, SLIM_FLAG_NONE, iftype, slim_nil);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (local) {
		TDOMString_Unlock(local);
		TDOMString_Delete(local);
	}
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	}
}


void
DOM1_Method_getImageData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getImageData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getImageData()"));
    /*
      CanvasRenderingContext2D  retval = ImageData, args = {in float sx,  in float sy,  in float sw,  in float sh}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getImageData->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getImageData()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getImageData()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString str;
	TDOMObj obj;
	slim_char *s;
	slim_int len, err;

    SLIM_ENTER(DOM1_Method_getNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString name}, exceptions = {}
    */

	str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!str) {
		return;
	}

	if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
		TDOMString_Delete(str);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	s = TDOMString_Lock(str);
	len = TDOMString_Length(str);
	err = DOMUtil_GetNamedItem(in_engine, in_obj, s, len, &obj);
	TDOMString_Unlock(str);
	TDOMString_Delete(str);
	if (err != SLIM_E_OK)
		return;
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		/* Ugh!: What value should be returned */
		TScriptEngine_SetReturn_null(in_engine);
	}
	return;
}


void
DOM1_Method_getNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMObj obj;
	slim_int err;

    SLIM_ENTER(DOM1_Method_getNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	err = DOMUtil_GetNamedItemNS(in_engine, in_obj, uri, localname, &obj);
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
	if (err != SLIM_E_OK)
		return;
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		/* Return null if uri-localname pair do not identify any node in this map */
		TScriptEngine_SetReturn_null(in_engine);
	}
	return;
}


void
DOM1_Method_hasAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype, name_len;
	TDOMString name;
	slim_char *name_s;
	TDOMObj map, attr;
	slim_bool found;

    SLIM_ENTER(DOM1_Method_hasAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttribute()"));
    /*
      Element                   retval = boolean, args = {in DOMString name}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetTypeError(in_engine);
		return;
	}
	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		name_s = TDOMString_Lock(name);
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, name_s);
		TDOMString_Unlock(name);
		found = !TDOMObj_IsNil(attr);
	} else {
		name_s = TDOMString_Lock(name);
		name_len = TDOMString_Length(name);
		found = TPageOutline_FindElementAttributeBySS(TNetDoc_PageOutline(netdoc), tree_pix, name_s, name_len, SLIM_xxML_ANON, slim_nil, slim_nil);
		TDOMString_Unlock(name);
	}
	TDOMString_Delete(name);
    TScriptEngine_SetReturn_boolean(in_engine, found);
}


void
DOM1_Method_hasAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype;
	TDOMString uri, localname;
	slim_split_ss uri_ss, localname_ss;
	TDOMObj map, attr;
	slim_bool found;

    SLIM_ENTER(DOM1_Method_hasAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttributeNS()"));
    /*
      Element                   retval = boolean, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		attr = DOMUtil_GetAttributeNodeNS(in_engine, in_obj, uri, localname);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		found = !TDOMObj_IsNil(attr);
	} else {
		if (uri) {
			SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(uri), TDOMString_Length(uri));
		} else {
			SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
		}
		SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
		found = TPageOutline_FindElemAttrNS(TNetDoc_PageOutline(netdoc), tree_pix, &uri_ss, &localname_ss, slim_nil, slim_nil);
		if (uri) {
			TDOMString_Unlock(uri);
			TDOMString_Delete(uri);
		}
		TDOMString_Unlock(localname);
		TDOMString_Delete(localname);
	}
    TScriptEngine_SetReturn_boolean(in_engine, found);
}


void
DOM1_Method_hasAttributes(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype, length;
	TDOMObj map;

    SLIM_ENTER(DOM1_Method_hasAttributes);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttributes()"));
    /*
      Node                      retval = boolean, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		DOMUtil_SearchNodeMap(in_engine, map, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil);
	} else {
		length = TPageOutline_ElemAttrsLength(TNetDoc_PageOutline(netdoc), tree_pix);
	}
    TScriptEngine_SetReturn_boolean(in_engine, length > 0);
}


void
DOM1_Method_hasChildNodes(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool result;
	TDOMBindClass *bind_class;
	slim_int iftype, tkid;
	slim_pix tree_pix, child_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TOutlineItem *item;

    SLIM_ENTER(DOM1_Method_hasChildNodes);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasChildNodes()"));
    /*
      Node                      retval = boolean, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		result = slim_false;
	} else {
		outline = TNetDoc_PageOutline(netdoc);
		child_pix = TPageOutline_DOMFirstChild(outline, tree_pix);
		if (child_pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(outline, child_pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(outline, child_pix);
			if (tkid == SLIM_TKID_HTEL__end_form) {
				child_pix = slim_pix_nil;
			}
		}
		result = (child_pix != slim_pix_nil);
	}
	TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_hasFocus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TBrowserPane *doc_pane, *focused_pane;
	TNetDoc *netdoc;
	slim_bool result;

    SLIM_ENTER(DOM1_Method_hasFocus);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasFocus()"));
    /*
      Document                  retval = boolean, args = {}, exceptions = {}
    */

	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);
	if (doc_pane != slim_nil) {
		focused_pane = TBrowserWindow_FocusedPane(TBrowserPane_BrowserWindow(doc_pane));
		result = (focused_pane != slim_nil) && TBrowserPane_IsDescendantPane(focused_pane, doc_pane);
	} else {
		result = slim_false;
	}
    TScriptEngine_SetReturn_boolean(in_engine, result);
}

static slim_bool
DOMUtil_CheckFeatureAndVersion(TDOMString in_feature, TDOMString in_version)
{
	TDOMFeatureInfo *feature_info;
	slim_bool result;

	feature_info = DOMFeatureInfo_FindSS(TDOMString_Lock(in_feature), TDOMString_Length(in_feature));
	TDOMString_Unlock(in_feature);
	if (feature_info) {
		if ((in_version == slim_nil) || (TDOMString_Length(in_version) == 0)) {
			/* NULL value: version = null  OR Empty value: version = '' */
			result = feature_info->fVersionFlag;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		} else if (TDOMString_EqualCS(in_version, SLIM_T("1.0")) || TDOMString_EqualCS(in_version, SLIM_T("1"))) {
#else
		} else if (TDOMString_EqualCS(in_version, SLIM_T("1.0"))) {
#endif /*SLIM_CONFIG_USE_HBBTV_ERRATA*/
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_1;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		} else if (TDOMString_EqualCS(in_version, SLIM_T("2.0")) || TDOMString_EqualCS(in_version, SLIM_T("2"))) {
#else
		} else if (TDOMString_EqualCS(in_version, SLIM_T("2.0"))) {
#endif /*SLIM_CONFIG_USE_HBBTV_ERRATA*/
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_2;
		} else if (TDOMString_EqualCS(in_version, SLIM_T("3.0"))) {
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_3;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		} else if (TDOMString_EqualCS(in_version, SLIM_T("1.1.1"))) {
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_1_1_1;
#endif /*SLIM_CONFIG_USE_HBBTV_ERRATA*/
		} else {
			result = slim_false;
		}
	} else {
		result = slim_false;
	}
	/* Need to handle SVG explicitly instead of using token */
	return result;
}

void
DOM1_Method_hasFeature(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_bool result;

    SLIM_ENTER(DOM1_Method_hasFeature);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasFeature()"));
    /*
      DOMImplementation         retval = boolean, args = {in DOMString feature, in DOMString version}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_hasFeature->fArgs) {
		TDOMString feature, version;
		TDOMValue value;
		slim_bool is_null;
		
		feature = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!feature) {
			return;
		}
		TDOMArgs_GetItem(in_argv, 1, &value);
		is_null = TDOMValue_IsNull(&value);
		if (!is_null) {
			version = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!version) {
				TDOMString_Delete(feature);
				return;
			}
		} else {
			/* Handling version = null */
			version = slim_nil;
		}
		result = DOMUtil_CheckFeatureAndVersion(feature, version);		
		TDOMString_Delete(feature);
		if (version) {
			TDOMString_Delete(version);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hasFeature()");
		result = slim_false;
    }
    TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_importNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	SLIM_ENTER(DOM1_Method_importNode);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method importNode()"));
	/*
	  Document                  retval = Node, args = {in Node importedNode, in boolean deep}, exceptions = {DOMException}
	*/
	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_importNode->fArgs) {
		TScriptEngineClass *engine_class;
		slim_bool deep;
		TDOMBindClass *bind_class;
		TNetDoc *src_netdoc, *target_netdoc;
		slim_pix window_pix, src_tree_pix, target_tree_pix;
		TDOMObj attr_obj, target_obj;
		slim_int err, iftype;

		err = TDOMArgs_GetDOMObj(in_argv, 0, &attr_obj);
		if (err != SLIM_E_OK || !attr_obj) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		deep = TDOMArgs_ToBoolean(in_engine, in_argv, 1);

		engine_class = TScriptEngine_Class(in_engine);
		/* Prepare source objects */
		if (!TDOMObj_GetNodePix(engine_class, attr_obj, &src_netdoc, &src_tree_pix, &bind_class, &iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			/* Ugh!: not yet implemented */
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		/* Prepare target objects */
		if (!TDOMObj_GetNodePix(engine_class, in_obj, &target_netdoc, &target_tree_pix, &bind_class, &iftype) ||
			!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		err = DOMUtil_ImportNode(bind_class, in_engine, window_pix, target_netdoc, src_netdoc, src_tree_pix, deep, &target_obj);
		if (err == SLIM_E_OK) {
			TScriptEngine_SetReturn_obj(in_engine, target_obj);
		} else {
			SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		}

		return;
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "importNode()");
	}

	TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_insertBefore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj, ref_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc, *ref_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix;
	slim_pix ref_tree_pix, next_ref_tree_pix;
	slim_int err, iftype, child_iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;
	TPageOutline *outline;

    SLIM_ENTER(DOM1_Method_insertBefore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertBefore()"));
    /*
      Node                      retval = Node, args = {in Node newChild, in Node refChild}, exceptions = {DOMException}
    */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 1, &ref_obj);
	if (err != SLIM_E_OK) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype)||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix, &child_iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (ref_obj) {
		if (!TDOMObj_GetNodePix(engine_class, ref_obj, &ref_netdoc, &ref_tree_pix, &bind_class, &iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}
	} else {
		ref_netdoc = this_netdoc;
		ref_tree_pix = slim_pix_nil;
	}

	if (child_netdoc != this_netdoc || ref_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	if (child_obj == ref_obj) {
		outline = TNetDoc_PageOutline(this_netdoc);
		next_ref_tree_pix = TPageOutline_NextItem(outline, ref_tree_pix);
		err = TNetDoc_RemoveChildNode(this_netdoc, this_tree_pix, ref_tree_pix, ref_tree_pix, &invoker);
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		} else if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock (%x).removeChild(%x)", this_tree_pix, ref_tree_pix));
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (err != SLIM_E_OK) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		} else {
			ref_tree_pix = next_ref_tree_pix;
		}
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		SLIM_ASSERT(child_start_pix == child_end_pix);
		TScriptEngine_PrepareInterruptScript(in_engine, this_netdoc, child_start_pix, invoker.fInvoker);
	}

#ifdef SLIM_CONFIG_USE_HBBTV
	DOMBind_Ext_UpgradeHTMLObjectToHbbTVPlugin(in_engine, engine_class, child_obj, child_netdoc, child_start_pix);
#endif

	err = TNetDoc_InsertBeforeNode(this_netdoc, this_tree_pix, ref_tree_pix, child_start_pix, child_end_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).insertBefore(%x-%x, %x)", this_tree_pix, child_start_pix, child_end_pix, ref_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
		if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
			if (this_netdoc->fScriptType & SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED) {
				in_engine->fThreadFlag |= JSTHREAD_FLAG_RESTARTPROGRESS;
			}
		}
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		TScriptEngine_ClearInterruptScript(in_engine, this_netdoc);
	}
	if (iftype == SLIM_DOM1_IF_HTMLOutputElement) {
		DOMUtil_SetOutputUpdated(in_engine, in_obj);
	}
}


void
DOM1_Method_insertData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TNetDoc *netdoc;
	slim_int err, offset, len, iftype;
	slim_pix tree_pix;
	TDOMString dom_str;
	slim_char *str;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_insertData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_ReplaceTextData(bind, netdoc, tree_pix, offset, 0, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}

void
DOM1_Method_insertNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	jsFState *js;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc, *element_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, parent_pix, tree_pix, before_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool detached;
	slim_int err, start_offset, type_id, iftype;
	slim_opaque start_bound;
	TInvokerInfo invoker;
	TDOMObj obj;
	jsFCellContext *ctx;

    SLIM_ENTER(DOM1_Method_insertNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertNode()"));
    /*
      Range                     retval = void, args = {in Node newNode}, exceptions = {DOMException, RangeException}
    */

	js = sii_reint_cast(jsFState *, in_engine->fThread);
	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_insertNode->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		start_cont = entry->fStartContainer;
		start_offset = entry->fStartOffset;
		start_bound = entry->fStartBound;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		err = TDOMArgs_GetDOMObj(in_argv, 0, &obj);
		if (err != SLIM_E_OK || TDOMObj_IsNil(obj)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
			return;
		}

		iftype = TDOMObj_GetInterface(engine_class, obj);
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype)) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		if (!TDOMObj_GetNetDocPix(engine_class, obj, &element_netdoc, &tree_pix)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}

		SLIM_ASSERT(tree_pix != slim_pix_nil);

		if (element_netdoc != netdoc) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}

		/* TODO: 
		 * DOMException: NO_MODIFICATION_ALLOWED_ERR
		 * Raised if an ancestor container of the start of the Range is read-only.
		 */

		if (TPageOutline_IsAncestorOf(outline, tree_pix, start_cont)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}

		TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
		DOMUtil_SetDOMRangeInvoker(in_engine, in_obj, SLIM_DOMRANGE_METHOD_INSERTNOE);

		type_id = TPageOutline_ItemTypeID(outline, start_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
			if (start_cont == TPageOutline_Root(outline) && TPageOutline_ItemTypeID(outline, tree_pix) != SLIM_OUTLINE_TYPEID_COMMENT) {
				/*
				 * DOMException: HIERARCHY_REQUEST_ERR case 1
				 *
				 * The start container is a Document. NFB can add no more children under a Document.
				 */
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
				DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
				return;
			}
			/* The start container is a DocumentFragment. NFB can add children under a DocumentFragment. */
			/* through */
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			parent_pix = start_cont;
			before_pix = (slim_pix)start_bound;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			parent_pix = TPageOutline_ParentItem(outline, start_cont);
			err = TNetDoc_SplitText(netdoc, start_cont, start_offset, &before_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.insertNode in DOM1_Method_insertNode"));
				TScriptEngine_WouldBlock(in_engine);
				return;
			}
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				TScriptEngine_SetMemoryError(in_engine);
				DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
				return;
			}
			break;
		case SLIM_OUTLINE_TYPEID_COMMENT:
			/* DOMException: HIERARCHY_REQUEST_ERR */
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
			return;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_null(in_engine);
			DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
			return;
		}
		/* TODO: 
		 * DOMException: HIERARCHY_REQUEST_ERR
		 * Raised if the container of the start of the Range is of a type that does not allow children of the type of newNode.
		 */
		SLIM_ASSERT(parent_pix != slim_pix_nil);

		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* parent_pix:		fPix2     */
		/* before_pix:		fPix1     */
		/* newNode pix:		fPix0     */
		ctx = jsFState_NewCellContext(js);
		if (!ctx) { /* error is set in jsFState_NewCellContext */
			TScriptEngine_SetMemoryError(in_engine);
			DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
			return;
		}
		ctx->fPix0 = tree_pix;	/* newNode pix */
		ctx->fPix1 = before_pix;	/* before_pix */
		ctx->fPix2 = parent_pix;	/* parent_pix */
		jsFState_PushCellContext(js, ctx);

		if (iftype == SLIM_DOM1_IF_DocumentFragment) {
			/* ... */
			/* Context Image */
			/* child of tree_pix:		fPix3 */
			ctx->fPix3 = slim_pix_nil;	/* Ugh! must slim_pix_nil for check state */
			jsFState_DoJumpRel(js, 2);
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "insertNode()");
    }

	DOMUtil_ResetDOMRangeInvoker(in_engine, in_obj);
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "insertNode()");
    TScriptEngine_SetReturn_void(in_engine);
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_insertNode1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	slim_pix parent_pix, tree_pix, before_pix;
	slim_int err;
	TInvokerInfo invoker;
	TDOMObj range_obj;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* parent_pix:		fPix2     */
	/* before_pix:		fPix1     */
	/* newNode pix:		fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	parent_pix = ctx->fPix2;
	before_pix = ctx->fPix1;
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return slim_false;
	}

	if (before_pix == tree_pix) {
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	err = TNetDoc_InsertBeforeNode(netdoc, parent_pix, before_pix, tree_pix, tree_pix, &invoker);
	if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock Range.insertNode in jsbFBindObject_DOMMethod_DOMRange_insertNode1"));
		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* parent_pix:		fPix2     */
		/* before_pix:		fPix1     */
		/* newNode pix:		fPix0     */
		ctx->fPix0 = tree_pix;	/* newNode pix */
		ctx->fPix1 = before_pix;	/* before_pix */
		ctx->fPix2 = parent_pix;	/* parent_pix */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;
	}
	if (err != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return slim_false;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* before_pix:		fPix0 */
	ctx->fPix0 = before_pix;	/* before_pix */
	jsFState_PushCellContext(in_js, ctx);

	jsFState_DoJumpRel(in_js, 2);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_insertNode2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix parent_pix, tree_pix, before_pix, pix, next;
	slim_int err;
	TInvokerInfo invoker;
	TDOMObj range_obj;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:		Stack(-1) */
	/* ... */
	/* Context Image */
	/* child of tree_pix:	fPix3     */
	/* parent_pix:			fPix2     */
	/* before_pix:			fPix1     */
	/* newNode pix:			fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	pix = ctx->fPix3;
	parent_pix = ctx->fPix2;
	before_pix = ctx->fPix1;
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	if (pix == slim_pix_nil) {
		pix = TPageOutline_FirstChild(outline, tree_pix);
	}
	if (pix == slim_pix_nil) {
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}
	next = TPageOutline_NextItem(outline, pix);
	err = TNetDoc_InsertBeforeNode(netdoc, parent_pix, before_pix, pix, pix, &invoker);
	if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock Range.insertNode in jsbFBindObject_DOMMethod_DOMRange_insertNode2"));
		/* Stack Image */
		/* ... */
		/* context  obj:		Stack(-1) */
		/* ... */
		/* Context Image */
		/* child of tree_pix:	fPix3     */
		/* parent_pix:			fPix2     */
		/* before_pix:			fPix1     */
		/* newNode pix:			fPix0     */
		ctx->fPix0 = tree_pix;	/* newNode pix */
		ctx->fPix1 = before_pix;	/* before_pix */
		ctx->fPix2 = parent_pix;	/* parent_pix */
		ctx->fPix3 = pix;	/* append pix */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
	}
	if (err != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return slim_false;
	}

	if (next != slim_pix_nil) {
		/* Stack Image */
		/* ... */
		/* context  obj:		Stack(-1) */
		/* ... */
		/* Context Image */
		/* child of tree_pix:	fPix3     */
		/* parent_pix:			fPix2     */
		/* before_pix:			fPix1     */
		/* newNode pix:			fPix0     */
		ctx->fPix0 = tree_pix;	/* newNode pix */
		ctx->fPix1 = before_pix;	/* before_pix */
		ctx->fPix2 = parent_pix;	/* parent_pix */
		ctx->fPix3 = next;	/* append pix */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* before_pix:		fPix0 */
	ctx->fPix0 = before_pix;
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_insertNode3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, end_cont, before_pix;
	TDOMBindRangeObjEntry *entry;
	slim_int start_offset, end_offset, type_id;
	slim_opaque start_bound, end_bound;
	TDOMObj range_obj;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* before_pix:		fPix0 */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	before_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	SLIM_ASSERT(!(entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH));
	start_cont = entry->fStartContainer;
	start_offset = entry->fStartOffset;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (end_cont == start_cont) {
		type_id = TPageOutline_ItemTypeID(outline, end_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			end_cont = before_pix;
			end_offset = end_offset - start_offset;
			end_bound = (slim_opaque)((slim_int)end_bound - (slim_int)start_bound);
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			DOMUtil_ResetDOMRangeInvoker(engine, range_obj);
			return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
		}
		entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
		entry->fEndContainer = end_cont;
		entry->fEndOffset = end_offset;
		entry->fEndBound = end_bound;
		TDOMBind_UnlocateEntry(bind, entry_pix);
	}

	return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

void
DOM1_Method_isPointInPath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_isPointInPath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isPointInPath()"));
    /*
      CanvasRenderingContext2D  retval = boolean, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_isPointInPath->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isPointInPath()");
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
    }

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_IsPointInPath(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_boolean(in_engine, err == SLIM_E_OK ? slim_true : slim_false);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isPointInPath()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_isSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_bool result;

    SLIM_ENTER(DOM1_Method_isSupported);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isSupported()"));
    /*
      Node                      retval = boolean, args = {in DOMString feature, in DOMString version}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_isSupported->fArgs) {
		TDOMString feature, version;
		TDOMValue value;
		slim_bool is_null;
		
		feature = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!feature) {
			return;
		}
		TDOMArgs_GetItem(in_argv, 1, &value);
		is_null = TDOMValue_IsNull(&value);
		if (!is_null) {
			version = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!version) {
				TDOMString_Delete(feature);
				return;
			}
		} else {
			/* Handling version = null */
			version = slim_nil;
		}
		result = DOMUtil_CheckFeatureAndVersion(feature, version);
		TDOMString_Delete(feature);
		if (version) {
			TDOMString_Delete(version);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isSupported()");
		result = slim_false;
    }

    TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_item);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method item()"));
    /*
      NodeList                  retval = Node, args = {in unsigned long index}, exceptions = {}
      NamedNodeMap              retval = Node, args = {in unsigned long index}, exceptions = {}
      HTMLCollection            retval = Node, args = {in unsigned long index}, exceptions = {}
      HTMLOptionsCollection     retval = Node, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_item->fArgs) {
		slim_int iftype;
		slim_int nth, err;
		TScriptEngineClass *engine_class;
		TDOMObj obj = TDOMObj_Nil;
		TDOMValue v;
		TDOMString str;
		slim_char *s;
		
		engine_class = TScriptEngine_Class(in_engine);
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		if ((iftype == SLIM_DOM1_IF_HTMLCollection) || (iftype == SLIM_DOM1_IF_HTMLOptionsCollection)) {
#if 0 /* Loom: the argument should be converted in previous progressive methods */
			if (!TDOMArgs_ToPrimitive(in_engine, in_argv, 0)) {
				return;
			}
#endif
			TDOMArgs_GetItem(in_argv, 0, &v);
			if (TDOMValue_IsNumber(&v)) {
				if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
					return;
				}
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
				if (err != SLIM_E_OK) {
					return;
				}
			} else {
				str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
				if (!str) {
					return;
				}
				s = TDOMString_Lock(str);
				/* first try id, second try name */
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_ID, slim_nil, s, &obj);
				if (err == SLIM_E_OK && !obj) {
					err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
				}
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				if (err != SLIM_E_OK) {
					return;
				}
				if (!TDOMObj_IsNil(obj)) {
					TScriptEngine_SetReturn_obj(in_engine, obj);
					return;
				}
				if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
					return;
				}
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
				if (err != SLIM_E_OK) {
					return;
				}
			}
		} else if (iftype == SLIM_DOM1_IF_NodeList) {
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return;
			}
			err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
			if (err != SLIM_E_OK) {
				return;
			}
		} else if (iftype == SLIM_DOM1_IF_NamedNodeMap) {
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return;
			}
			obj = DOMUtil_SearchNodeMap(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
		}

		if (TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_null(in_engine);
		} else {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "item()");
	    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
    }
}


void
DOM1_Method_lineTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_lineTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method lineTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_lineTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "lineTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_LineTo(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "lineTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_load(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_load);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method load()"));
    /*
      HTMLMediaElement          retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_load->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "load()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	switch (interfaceType) {
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
		{
			TOIPFInstanceID *instanceId = slim_nil;
			MP_E mp_err = MP_E_OK;
			slim_int slim_err = SLIM_E_OK;
			
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TScriptEngine_SetReturn_void(in_engine);
				return;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			
			mp_err = MP_LoadPeer(instanceId);
			
			switch (mp_err) {
			case MP_E_OK:
				TScriptEngine_SetReturn_void(in_engine);
				return;
			case MP_E_INVALID_VALUE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			return;
			break;
		}
#endif /* !SLIM_CONFIG_USE_MEDIA */
		default:
			/* Ugh!: N/A */
			SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "load()");
			TScriptEngine_SetReturn_void(in_engine);
			break;
	} /* end of switch */

}


void
DOM1_Method_moveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_moveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method moveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_moveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "moveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_MoveTo(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "moveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_namedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_namedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method namedItem()"));
    /*
      HTMLCollection            retval = Node, args = {in DOMString name}, exceptions = {}
      HTMLOptionsCollection     retval = Node, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_namedItem->fArgs) {
		TDOMString str;
		slim_char *s;
		TDOMObj obj;
		TScriptEngineClass *engine_class;
		slim_int err;
		slim_int type;

		engine_class = TScriptEngine_Class(in_engine);
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		type = TDOMObj_GetInterface(engine_class, in_obj);
		if(type != SLIM_DOM1_IF_NodeList && type != SLIM_DOM1_IF_HTMLCollection && type != SLIM_DOM1_IF_HTMLOptionsCollection) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		s = TDOMString_Lock(str);
		/* first try id, second try name */
		err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_ID, slim_nil, s, &obj);
		if (err == SLIM_E_OK && !obj) {
			err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
		}
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (err != SLIM_E_OK) {
			return;
		}
		if (TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_null(in_engine);
		} else {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "namedItem()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
    }
}


void
DOM1_Method_normalize(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;
	slim_int limit_time;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_normalize);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method normalize()"));
    /*
      Node                      retval = void, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	limit_time = TScriptEngine_ProgressLimitTime(in_engine);
	do {
		err = TNetDoc_Normalize(netdoc, tree_pix, &invoker);
		if (SLIM_E_WOULDBLOCK != err) {
			break;
		}
	} while (limit_time - slimGetTickCount() > 0);

	if (SLIM_E_WOULDBLOCK == err || SLIM_E_IOSLEEP == err) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	} else if (SLIM_E_NOMEM == err) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
    TScriptEngine_SetReturn_void(in_engine);
}

#ifdef SLIM_CONFIG_USE_MEDIA
static slim_pix
TScriptEngine_GetMediaPluginPix(TScriptEngine self, TDOMObj in_obj)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	THTMLBox *box;
	slim_pix outline_pix, page_embed_pix, plugin_pix;
	THTMLElementInfo *elem_info;
	TPageEmbed *page_embed;
	
	engine_class = TScriptEngine_Class(self);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
		return slim_pix_nil;
	}
	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	box = TPageOutline_LocateItem(outline, outline_pix);
	elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
	SLIM_ASSERT(elem_info == SLIM_TOKEN_HTEL_video || elem_info == SLIM_TOKEN_HTEL_audio);
	
	page_embed_pix = box->uEmbedElement.fPageEmbed;
	SLIM_ASSERT(page_embed_pix != slim_pix_nil);
	
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);
	TPageOutline_UnlocateItem(outline, outline_pix);

	return plugin_pix;
}
#endif /* SLIM_CONFIG_USE_MEDIA */

void
DOM1_Method_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
    SLIM_ENTER(DOM1_Method_pause);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method pause()"));
    SLIM_DP(("DOM1_Method_pause"));
    /*
	DownloadManager           retval = boolean, args = {in Download download}, exceptions = {}
	VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */
	
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_pause->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "pause()");
    }
	
	switch (interfaceType) {
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM1_IF_DownloadManager:
		OIPFDownloadManagerPrototype_pause(in_engine, in_obj, in_function, in_argv);
		return;		
	case SLIM_DOM1_IF_VideoBroadcast:
		OIPFVideoBroadcastPrototype_pause(in_engine, in_obj, in_function, in_argv);
		return;
#endif
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId;
		MP_E mp_err = MP_E_OK;
		slim_int slim_err = SLIM_E_OK;

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
			instanceId = gVideoInstanceId;
			if (!instanceId){
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
#endif
#endif
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		
		mp_err = MP_PausePeer(instanceId);
		//gVideoInstanceId = slim_nil;
		switch (mp_err) {
		case MP_E_OK:
			TScriptEngine_SetReturn_void(in_engine);
			return;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		}
		return;
		break;
	}
#endif /* !SLIM_CONFIG_USE_MEDIA */
	default:
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "pause()");
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		break;
	} /* end of switch */

}


void
DOM1_Method_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA
	slim_int interfaceType = TDOMObj_GetInterface(TScriptEngine_Class(in_engine), in_obj);
#endif /* !SLIM_CONFIG_USE_HBBTV || SLIM_CONFIG_USE_MEDIA */

	SLIM_ENTER(DOM1_Method_play);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method play()"));
    SLIM_DP(("DOM1_Method_play"));
    /*
	AVControl                 retval = boolean, args = {in float speed}, exceptions = {}
    */
	
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_play->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "play()");
    }
#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA
	switch (interfaceType) {
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM1_IF_AVControl:
		OIPFAVControlPrototype_play(in_engine, in_obj, in_function, in_argv);
		break;
#endif /* !SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_USE_MEDIA
	case SLIM_DOM1_IF_HTMLAudioElement:
	case SLIM_DOM1_IF_HTMLVideoElement:
	{
		TOIPFInstanceID *instanceId = slim_nil;
		MP_E mp_err = MP_E_OK;
		slim_int slim_err = SLIM_E_OK;		
		TDOMValue value_dom;
		slim_double value_double = 0.0f;

#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
		slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
		slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
		if (slim_err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (slim_err != SLIM_E_OK) {
			/* other errors... */
#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
			if (!instanceId)
				instanceId = gVideoInstanceId;
#endif
#endif
			//TDOMValue_SetNull(&value_dom);
			//TScriptEngine_SetReturn_void(in_engine);
			//return;
		} else if (instanceId->fUserData == slim_nil) {
			/* null userData */
			TDOMValue_SetNull(&value_dom);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		if (TDOMArgs_Length(in_argv) > 0) {
			TDOMArgs_GetItem(in_argv, 0, &value_dom);
			TDOMValue_ToNumber(&value_dom, in_engine, &value_dom);
			
			if (!TDOMValue_IsNumber(&value_dom)) {
				TScriptEngine_SetTypeError(in_engine);
				return;
			}
		
			value_double = TDOMValue_ToDouble(&value_dom);
			if (value_double == 0.0f) {
				mp_err = MP_GetPlaybackRatePeer(instanceId, &value_double);
			}
		}
		else {
			/* use normal speed when no speed value is given */
			value_double = 1.0;
		}

		if (mp_err == MP_E_OK) {
			mp_err = MP_PlayPeer(instanceId, value_double);
		}

		switch (mp_err) {
		case MP_E_OK:
			TScriptEngine_SetReturn_void(in_engine);
			return;
		case MP_E_INVALID_VALUE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			break;
		case MP_E_INVALID_STATE:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			break;
		default:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		}
		return;
		break;
	}
#endif /* !SLIM_CONFIG_USE_MEDIA */
	default:
	{
#endif /* defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA */
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "play()");
		TScriptEngine_SetReturn_void(in_engine);
#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA
		break;
	}
	} /* end of switch */
#endif /* defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA */
}


void
DOM1_Method_putImageData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_putImageData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method putImageData()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in ImageData image,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_putImageData->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "putImageData()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "putImageData()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_quadraticCurveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double cpx, cpy, x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_quadraticCurveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method quadraticCurveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float cpx,  in float cpy,  in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_quadraticCurveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "quadraticCurveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &cpx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &cpy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_QuadraticCurveTo(canvas, cpx, cpy, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "quadraticCurveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_rect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_rect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method rect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_rect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "rect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Rect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "rect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


static slim_int
TScriptEngine_removeAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name_s, slim_int in_name_len)
{
	slim_int err;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_split_ss name_ss;
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}
	SLIM_SPLIT_SS_SET(name_ss, in_name_s, in_name_len);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveElemAttrNS(netdoc, tree_pix, slim_nil, &name_ss, &invoker);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return err;
}

void
DOM1_Method_removeAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj map;
	TDOMString name;
	slim_char *name_s;
	slim_int err, name_len;

    SLIM_ENTER(DOM1_Method_removeAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttribute()"));
    /*
      Element                   retval = void, args = {in DOMString name}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_removeAttribute->fArgs) {
		name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!name) {
			return;
		}
		name_s = TDOMString_Lock(name);
		name_len = TDOMString_Length(name);
		err = TScriptEngine_removeAttribute(in_engine, in_obj, name_s, name_len);
		TDOMString_Unlock(name);
		if (err == SLIM_E_GENERIC) {
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err == SLIM_E_NOMEM) {
			TDOMString_Delete(name);
			return;
		} else {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
			/* success to remove attribute */
			if ((err == SLIM_E_NOTSUPPORTED) ||
				DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
				map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
				SLIM_ASSERT(!TDOMObj_IsNil(map));
				name_s = TDOMString_Lock(name);
				name_len = TDOMString_Length(name);
				err = DOMUtil_RemoveNamedItem(in_engine, map, name_s, name_len, slim_nil);
				TDOMString_Unlock(name);
				if (err == SLIM_E_NOMEM) {
					TDOMString_Delete(name);
					return;
				}
			}
			TDOMString_Delete(name);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "removeAttribute()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}

static slim_int
TScriptEngine_removeAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	slim_int err;
	slim_split_ss uri_ss, localname_ss;
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}

	if (in_uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(in_uri), TDOMString_Length(in_uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(in_localname), TDOMString_Length(in_localname));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveElemAttrNS(netdoc, tree_pix, &uri_ss, &localname_ss, &invoker);
	if (in_uri)
		TDOMString_Unlock(in_uri);
	TDOMString_Unlock(in_localname);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return err;
}


void
DOM1_Method_removeAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname;
	slim_int err;
	TDOMObj attrnodemap;
	slim_split_ss uri_ss, localname_ss;

    SLIM_ENTER(DOM1_Method_removeAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttributeNS()"));
    /*
      Element                   retval = void, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	err = TScriptEngine_removeAttributeNS(in_engine, in_obj, uri, localname);
	if (err == SLIM_E_GENERIC) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	} else if (err == SLIM_E_NOMEM) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);

	attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
	if (!TDOMObj_IsNil(attrnodemap)) {
		if (uri) {
			uri_ss.s = TDOMString_Lock(uri);
			uri_ss.len = TDOMString_Length(uri);
		} else {
			uri_ss.s = slim_nil; uri_ss.len = 0;
		}
		SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
		err = DOMUtil_RemoveNamedItemNS(in_engine, attrnodemap, &uri_ss, &localname_ss, slim_nil);
		if (uri)
			TDOMString_Unlock(uri);
		TDOMString_Unlock(localname);
		if (err == SLIM_E_NOMEM) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			TDOMString_Delete(localname);
			return;
		}
	}
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_removeAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc, *attr_netdoc;
	slim_char *name_s;
	slim_int err, iftype, name_len;
	TDOMObj attr_obj, old_attr_obj, nodemap_obj, elem_obj;
	slim_pix tree_pix;
	TFixedString name;
	TDOMString value;

    SLIM_ENTER(DOM1_Method_removeAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in Attr oldAttr}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &attr_obj);
	if (err != SLIM_E_OK || !attr_obj) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, attr_obj, &attr_netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (netdoc != attr_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	nodemap_obj = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
	if (!nodemap_obj)
		return;
	err = DOMUtil_RemoveAttrNodeMapByObj(in_engine, nodemap_obj, attr_obj, &old_attr_obj);
	if (err == SLIM_E_NOMEM) {
		return;
	}
	if (TDOMObj_IsNil(old_attr_obj)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}
	TDOMObj_GetAttrNameValue(engine_class, old_attr_obj, &elem_obj, slim_nil, slim_nil, &name, &value);
	name_s = TFixedString_Lock(name);
	name_len = TFixedString_Length(name);
	err = TScriptEngine_removeAttribute(in_engine, in_obj, name_s, name_len);
	SLIM_ASSERT(err != SLIM_E_GENERIC);
	TFixedString_Unlock(name);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_removeChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc;
	slim_pix child_tree_pix, this_tree_pix;
	slim_int err, iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;
#ifdef SLIM_CONFIG_USE_MEDIA
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
	TOIPFInstanceID*	instanceId;
	slim_int			interfaceType;
#endif
#endif

    SLIM_ENTER(DOM1_Method_removeChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeChild()"));
    /*
      Node                      retval = Node, args = {in Node oldChild}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);

#ifdef SLIM_CONFIG_USE_MEDIA
#ifndef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
#ifdef ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
	interfaceType = TDOMObj_GetInterface(engine_class, child_obj);
	switch (interfaceType) {
		case SLIM_DOM1_IF_HTMLVideoElement:
		case SLIM_DOM1_IF_HTMLAudioElement:
			instanceId = gVideoInstanceId;	
			if ( instanceId != slim_nil ) {
				MP_RemoveInstancePeer(instanceId->fBrowserWindow, instanceId);
				gVideoInstanceId = slim_nil;
			}
			break;

		default:
			break;
	}
#endif
#endif
#endif

	if (!TDOMObj_GetNodePix(engine_class, child_obj, &child_netdoc, &child_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}
	if (child_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveChildNode(this_netdoc, this_tree_pix, child_tree_pix, child_tree_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).removeChild(%x)", this_tree_pix, child_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		if (iftype == SLIM_DOM1_IF_HTMLOutputElement) {
			DOMUtil_SetOutputUpdated(in_engine, in_obj);
		}
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
	}
}


void
DOM1_Method_removeEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len, err;
	slim_char *s;
	slim_bool use_capture;

    SLIM_ENTER(DOM1_Method_removeEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeEventListener()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_false);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	flag = use_capture ? SLIM_PAGELISTENER_FLAG_USECAPTURE : SLIM_FLAG_NONE;

	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_removeNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_char *name_s;
	slim_int iftype, name_len, err;
	TDOMObj elem_obj, old_attr_obj;
	TToken *token;
	TDOMString name;

    SLIM_ENTER(DOM1_Method_removeNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString name}, exceptions = {DOMException}
    */

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token != &SLIM_TOKEN_DOM1A_attributes->fBase) {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;
	name_s = TDOMString_Lock(name);
	name_len = TDOMString_Length(name);
	err = DOMUtil_RemoveNamedItem(in_engine, in_obj, name_s, name_len, &old_attr_obj);
	TDOMString_Unlock(name);
	if (err == SLIM_E_NOMEM) {
		TDOMString_Delete(name);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (TDOMObj_IsNil(old_attr_obj)) {
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}
	name_s = TDOMString_Lock(name);
	name_len = TDOMString_Length(name);
	err = TScriptEngine_removeAttribute(in_engine, elem_obj, name_s, name_len);
	SLIM_ASSERT(err != SLIM_E_GENERIC);
	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_removeNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
	slim_int iftype, err;
	TDOMString uri, localname;
	slim_split_ss uri_ss, localname_ss;
	TDOMObj elem_obj, old_attr_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_removeNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {DOMException}
    */

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token != &SLIM_TOKEN_DOM1A_attributes->fBase) {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
	err = DOMUtil_RemoveNamedItemNS(in_engine, in_obj, &uri_ss, &localname_ss, &old_attr_obj);
	if (uri)
		TDOMString_Unlock(uri);
	TDOMString_Unlock(localname);
	if (err == SLIM_E_NOMEM) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (TDOMObj_IsNil(old_attr_obj)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	err = TScriptEngine_removeAttributeNS(in_engine, elem_obj, uri, localname);
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_replaceChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj, old_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc, *old_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix, old_tree_pix;
	slim_int err, iftype, child_iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_replaceChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceChild()"));
    /*
      Node                      retval = Node, args = {in Node newChild, in Node oldChild}, exceptions = {DOMException}
    */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 1, &old_obj);
	if (err != SLIM_E_OK || !old_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix, &child_iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, old_obj, &old_netdoc, &old_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}

	if (child_netdoc != this_netdoc || old_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		SLIM_ASSERT(child_start_pix == child_end_pix);
		TScriptEngine_PrepareInterruptScript(in_engine, this_netdoc, child_start_pix, invoker.fInvoker);
	}
	err = TNetDoc_ReplaceChildNode(this_netdoc, this_tree_pix, child_start_pix, child_end_pix, old_tree_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).replaceChild(%x-%x, %x)", this_tree_pix, child_start_pix, child_end_pix, old_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, old_obj);
		if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
			if (this_netdoc->fScriptType & SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED) {
				in_engine->fThreadFlag |= JSTHREAD_FLAG_RESTARTPROGRESS;
			}
		}
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		TScriptEngine_ClearInterruptScript(in_engine, this_netdoc);
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLOutputElement) {
		DOMUtil_SetOutputUpdated(in_engine, child_obj);
	}
}


void
DOM1_Method_replaceData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TNetDoc *netdoc;
	slim_int err, offset, count, len, iftype;
	slim_pix tree_pix;
	TDOMString dom_str;
	slim_char *str;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_replaceData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in unsigned long count, in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 2); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_ReplaceTextData(bind, netdoc, tree_pix, offset, count, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV	
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
    slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
	
    SLIM_ENTER(DOM1_Method_stop);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stop()"));
    SLIM_DP(("DOM1_Method_stop"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stop->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stop()");
    }

	switch (interfaceType) {
	case SLIM_DOM1_IF_AVControl:
	    OIPFAVControlPrototype_stop(in_engine, in_obj, in_function, in_argv);
        return;
	case SLIM_DOM1_IF_VideoBroadcast:
	    OIPFVideoBroadcastPrototype_stop(in_engine, in_obj, in_function, in_argv);
	    return;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stop()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}


void
DOM1_Method_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_stopRecording);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stopRecording()"));
    SLIM_DP(("DOM1_Method_stopRecording"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stopRecording->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stopRecording()");
    }

	OIPFVideoBroadcastPrototype_stopRecording(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}


void
DOM1_Method_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_stopTimeshift);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stopTimeshift()"));
    SLIM_DP(("DOM1_Method_stopTimeshift"));
    /*
      VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stopTimeshift->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stopTimeshift()");
    }

	OIPFVideoBroadcastPrototype_stopTimeshift(in_engine, in_obj, in_function, in_argv);
	return;
#endif
}

void
DOM1_Method_restore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_restore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method restore()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Restore(canvas);

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "restore()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_rotate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double angle;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_rotate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method rotate()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float angle}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_rotate->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "rotate()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &angle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Rotate(canvas, angle);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "rotate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_save(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_save);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method save()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	if (!TWWWCanvas_Save(canvas)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "save()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_scale(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_scale);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scale()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_scale->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "scale()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Scale(canvas, x, y);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "scale()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
DOM1_Method_scrollIntoView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool top = slim_true;
	TBrowserPane *pane;
	TPageEditor *editor;
	TEditorItem_Block *block;
	slim_pix element_pix, view_pix, box_pix;
	slim_int err, scroll_amount;
	TRect element_r, view_r;
	slim_bool ok = slim_true;
	
	SLIM_ENTER(DOM1_Method_scrollIntoView);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scrollIntoView()"));

	if (TDOMArgs_Length(in_argv) > 0) {
		top = TDOMArgs_ToBoolean(in_engine, in_argv, 0);
	}
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if ((editor == slim_nil) && (element_pix != slim_pix_nil)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (element_pix == slim_pix_nil || TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
		editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
		TScriptEngine_WouldBlock(in_engine);
		return;
	}
	if (TPageEditor_IsDisplayNone(editor, element_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
	block = TPageEditor_LocateItem(editor, box_pix);
	TRect_SetRect(&element_r, &block->fRect);
	scroll_amount = element_r.fY;
	TPageEditor_UnlocateItem(editor, box_pix);
	view_pix = TPageEditor_ParentItem(editor, element_pix);
	if (view_pix == TPageEditor_FirstChild(editor, editor->fElementRoot)) {
		scroll_amount += element_r.fHeight;
		if (!top) {
			scroll_amount -= (editor->fPageLayout->fViewPortHeight - element_r.fHeight);
		}
		ok = TScriptEngine_Scroll(in_engine, in_obj, editor->fPageLayout->fDisplayLeft, scroll_amount, slim_true /* To */);
	} else {
		if (!top) {
			TPageEditor_ElementRect(editor, view_pix, 0, &view_r);
			scroll_amount -= (view_r.fHeight - element_r.fHeight);
		}
		TPageEditor_ScrollElement(editor, view_pix, scroll_amount, slim_false);
	}
	if (ok)
		TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_selectNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *range_netdoc, *node_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, parent_pix, start_bound, end_bound;
	TDOMBindEntry *entry;
	slim_bool detached;
	TDOMObj ref_node;
	slim_int iftype, type_id, err, start_offset, end_offset;

    SLIM_ENTER(DOM1_Method_selectNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method selectNode()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &range_netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(range_netdoc);

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_selectNode->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);

		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		err = TDOMArgs_GetDOMObj(in_argv, 0, &ref_node);
		if (err != SLIM_E_OK || TDOMObj_IsNil(ref_node)) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		if (!TDOMObj_GetNetDocPix(engine_class, ref_node, &node_netdoc, &tree_pix)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
		if (range_netdoc != node_netdoc) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}
		SLIM_ASSERT(tree_pix != slim_pix_nil);

		iftype = TDOMObj_GetInterface(engine_class, ref_node);
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype) ) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		/* TODO:
		 * RangeException INVALID_NODE_TYPE_ERR:
		 * Raised if an ancestor of refNode is an Entity, Notation or DocumentType node .
		 */

		parent_pix = TPageOutline_ParentItem(outline, tree_pix);
		SLIM_ASSERT(parent_pix != slim_pix_nil);
		if (parent_pix == outline->fUnchainRoot || parent_pix == outline->fDeleteRoot) {
			/* refNode is removed */
			/* TODO:
			 * RangeException INVALID_NODE_TYPE_ERR:
			 * Raised if the root container of refNode is not an Attr, Document, or DocumentFragment node.
			 */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		start_offset = end_offset = 0;
		type_id = TPageOutline_ItemTypeID(outline, parent_pix);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
			start_bound = TPageOutline_FirstChild(outline, parent_pix);
			SLIM_ASSERT(start_bound != slim_pix_nil);
			while (start_bound != tree_pix) {
				start_offset++;
				start_bound = TPageOutline_NextItem(outline, start_bound);
				SLIM_ASSERT(start_bound != slim_pix_nil);
			}
			end_bound = TPageOutline_NextItem(outline, start_bound);
			end_offset = start_offset + 1;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		entry = TDOMBind_LocateEntry(bind, entry_pix);
		entry->fRangeObj.fStartContainer = parent_pix;
		entry->fRangeObj.fStartOffset = start_offset;
		entry->fRangeObj.fStartBound = (slim_opaque)start_bound;
		entry->fRangeObj.fEndContainer = parent_pix;
		entry->fRangeObj.fEndOffset = end_offset;
		entry->fRangeObj.fEndBound = (slim_opaque)end_bound;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		TScriptEngine_SetReturn_void(in_engine);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "selectNode()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "selectNode()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_selectNodeContents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *range_netdoc, *node_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, pix;
	TDOMBindEntry *entry;
	slim_bool detached;
	TDOMObj ref_node;
	slim_int iftype, type_id, err, end_offset;
	slim_opaque start_bound, end_bound;

    SLIM_ENTER(DOM1_Method_selectNodeContents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method selectNodeContents()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

    engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &range_netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(range_netdoc);

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_selectNodeContents->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);

		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		err = TDOMArgs_GetDOMObj(in_argv, 0, &ref_node);
		if (err != SLIM_E_OK || TDOMObj_IsNil(ref_node)) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}
		if (!TDOMObj_GetNetDocPix(engine_class, ref_node, &node_netdoc, &tree_pix)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
		if (range_netdoc != node_netdoc) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}
		SLIM_ASSERT(tree_pix != slim_pix_nil);

		iftype = TDOMObj_GetInterface(engine_class, ref_node);
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentType, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype)) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		/* TODO:
		 * RangeException INVALID_NODE_TYPE_ERR:
		 * Raised if an ancestor of refNode is an Entity, Notation or DocumentType node .
		 */

		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			/* Not Support */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		end_offset = 0;
		type_id = TPageOutline_ItemTypeID(outline, tree_pix);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			{
				TOutlineItem *item;
				TI18NString i18n_str;
				slim_int charset, len;
				slim_char *str;

				charset = TPageOutline_ContentStringCharSet(outline);
				item = TPageOutline_LocateItem(outline, tree_pix);
				len = item->uText.fLength;
				str = TPageOutline_LockContentString(outline, item->uCharacterData.fOffset);
				TI18NString_Init(&i18n_str, (slim_byte *)str, len, charset);
				end_offset = TI18NString_Chars(&i18n_str);
				TPageOutline_UnlockContentString(outline);
				TPageOutline_UnlocateItem(outline, tree_pix);
				start_bound = (slim_opaque)0;
				end_bound = (slim_opaque)len;
				break;
			}
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			pix = TPageOutline_FirstChild(outline, tree_pix);
			start_bound = (slim_opaque)pix;
			while (pix != slim_pix_nil) {
				end_offset++;
				pix = TPageOutline_NextItem(outline, pix);
			}
			end_bound = slim_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		entry = TDOMBind_LocateEntry(bind, entry_pix);
		entry->fRangeObj.fStartContainer = tree_pix;
		entry->fRangeObj.fStartOffset = 0;
		entry->fRangeObj.fStartBound = start_bound;
		entry->fRangeObj.fEndContainer = tree_pix;
		entry->fRangeObj.fEndOffset = end_offset;
		entry->fRangeObj.fEndBound = end_bound;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		TScriptEngine_SetReturn_void(in_engine);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "selectNodeContents()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "selectNodeContents()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;
	TDOMCanPutInfo canput;
	TDOMObj attrnodemap;

    SLIM_ENTER(DOM1_Method_setAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttribute()"));
    /*
      Element                   retval = void, args = {in DOMString name, in DOMString value}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setAttribute->fArgs) {
		TDOMString str;
		TDOMValue v;
		TFixedString prop;
		slim_char *s, *name_s;
		slim_int name_len;
		TDOMString arg1;
		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		arg1 = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!arg1) {
			TDOMString_Delete(str);
			return;
		}
		name_s = TDOMString_Lock(str);
		name_len = TDOMString_Length(str);
		if(DOMUtil_IsInvalidCharInName(name_s, name_len)) {
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
			return;
		}
		err = TScriptEngine_setAttribute(in_engine, in_obj, name_s, name_len, arg1);
		TDOMString_Unlock(str);
		if (err == SLIM_E_OK) {
			attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
			if (!TDOMObj_IsNil(attrnodemap)) {
				name_s = TDOMString_Lock(str);
				name_len = TDOMString_Length(str);
				err = DOMUtil_SetNamedItem(in_engine, attrnodemap, name_s, name_len, arg1);
				TDOMString_Unlock(str);
			}
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
		    TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err == SLIM_E_GENERIC) {
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err == SLIM_E_WOULDBLOCK) {
			/* would block */
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			return;
		} else if (err != SLIM_E_NOTSUPPORTED) {
			/* error */
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			return;
		}
		s = TDOMString_Lock(str);
		prop = FixedString_NewSS(s, TDOMString_Length(str));
		if (prop) {
			err = DOMBind_ObjCanPut(in_engine, in_obj, prop, &canput);
			if (err == SLIM_E_NOTFOUND) {
				canput.fAttrFlag = JS_A_NORMAL;
			} else if (err != SLIM_E_OK) {
				TFixedString_Delete(prop);
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				return;
			}
			if (canput.fAttrFlag & JS_A_READONLY) {
				TFixedString_Delete(prop);
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
				return;
			} 
			if (!TDOMValue_SetDOMString(in_engine, &v, arg1)) {
				SLIM_ASSERT(0); /* ugh!; */
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			if (DOMBind_ObjPut(in_engine, in_obj, prop, &v, canput.fAttrFlag & JS_A_HOST)) {
				/* do nothing */
			} else {
				TDOMArgs_GetItem(in_argv, 1, &v);
				DOMUtil_GetSetAttributeStr(in_engine, in_obj, s,
										   &v, slim_false /* set */, slim_false);
			}
			TFixedString_Delete(prop);
		}
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		TDOMString_Delete(arg1);
		/* Ugh!: side effect !!! */
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setAttribute()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname, value;
	slim_split_ss uri_ss, ss[2];
	slim_int err;
	TDOMObj attrnodemap;

    SLIM_ENTER(DOM1_Method_setAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNS()"));
    /*
      Element                   retval = void, args = {in DOMString namespaceURI, in DOMString qualifiedName, in DOMString value}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	qname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!qname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	value = TDOMArgs_ToString(in_engine, in_argv, 2); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!value) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(qname);
		return;
	}

	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	ss[0].s = TDOMString_Lock(qname);
	ss[0].len = TDOMString_Length(qname);

	if (!slim_splboth_char(&ss[0], SLIM_C(':'))) {
		ss[0] = ss[1];
		SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);
	}
	/* ss[1] is prefix and ss[0] is localname */
	if (!uri && ss[1].len > 0)
		goto namespace_err;

	err = TScriptEngine_setAttributeNS(in_engine, in_obj, &uri_ss, &ss[1], &ss[0], value);
	if (err == SLIM_E_OK) {
		attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
		if (attrnodemap) {
			err = DOMUtil_SetNamedItemNS(in_engine, attrnodemap, &uri_ss, &ss[1], &ss[0], value);
		}
	}
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TDOMString_Delete(value);

	if (err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_GENERIC) {
		TScriptEngine_SetReturn_void(in_engine);
	} else if (err == SLIM_E_WOULDBLOCK) {
		/* would block */
		return;
	} else {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
	}
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TDOMString_Delete(value);
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}

void
DOM1_Method_setAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in Attr newAttr}, exceptions = {DOMException}
    */

	TScriptEngine_setAttributeNodeNS(in_engine, in_obj, in_argv);
}


void
DOM1_Method_setAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setAttributeNodeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNodeNS()"));
    /*
      Element                   retval = Attr, args = {in Attr newAttr}, exceptions = {DOMException}
    */

    TScriptEngine_setAttributeNodeNS(in_engine, in_obj, in_argv);
}

static void
DOM1_Method_DOMRange_setStartEnd(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv, slim_bool in_start)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *range_netdoc, *node_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool detached, ok, collapse;
	slim_int err, iftype, offset, type_id, i, start_offset, end_offset, start_dir, end_dir, cmp;
	TDOMObj ref_node;
	slim_opaque start_bound, end_bound;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &range_netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(range_netdoc);

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	start_cont = entry->fStartContainer;
	start_offset = entry->fStartOffset;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	err = TDOMArgs_GetDOMObj(in_argv, 0, &ref_node);
	if (err != SLIM_E_OK || TDOMObj_IsNil(ref_node)) {
		/* RangeException INVALID_NODE_TYPE_ERR */
		TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
		return;
	}
	if (!TDOMObj_GetNetDoc(engine_class, ref_node, &node_netdoc)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}
	if (range_netdoc != node_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}

	iftype = TDOMObj_GetInterface(engine_class, ref_node);
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentType, iftype)) {
		/* RangeException INVALID_NODE_TYPE_ERR */
		TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
		return;
	}

	/* TODO:
	 * RangeException INVALID_NODE_TYPE_ERR:
	 * Raised if an ancestor of refNode is an Entity, Notation, or DocumentType node
	 */

	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		/* Not Support */
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (in_start) {
		start_cont = TDOMObj_GetTreePix(engine_class, ref_node);
		SLIM_ASSERT(start_cont != slim_pix_nil);
	} else {
		end_cont = TDOMObj_GetTreePix(engine_class, ref_node);
		SLIM_ASSERT(end_cont != slim_pix_nil);
	}

	ok = TDOMArgs_ToNumber(in_engine, in_argv, 1, &offset);
	if (!ok || offset < 0) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	if (in_start) {
		start_bound = slim_nil;
	} else {
		end_bound = slim_nil;
	}

	i = 0;
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		if (in_start) {
			i = 0;
			start_pix = TPageOutline_FirstChild(outline, start_cont);
			while (start_pix != slim_nil) {
				if (i == offset) {
					break;
				}
				start_pix = TPageOutline_NextItem(outline, start_pix);
				i++;
			}
			start_bound = (slim_opaque)start_pix;
		} else {
			start_pix = (slim_pix)start_bound;
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		if (in_start) {
			TOutlineItem *item;
			TI18NString i18n_str;
			slim_int charset, len;
			slim_char *str;

			charset = TPageOutline_ContentStringCharSet(outline);
			item = TPageOutline_LocateItem(outline, start_cont);
			len = item->uText.fLength;
			str = TPageOutline_LockContentString(outline, item->uText.fOffset);
			TI18NString_Init(&i18n_str, (slim_byte *)str, len, charset);
			i = TI18NString_Chars(&i18n_str);
			if (offset <= i) {
				start_bound = (slim_opaque)TI18NString_CharsToBytes(&i18n_str, offset, slim_nil, slim_nil);
			}
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlocateItem(outline, start_cont);
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		if (in_start) {
			end_pix = (slim_pix)end_bound;
		} else {
			i = 0;
			end_pix = TPageOutline_FirstChild(outline, end_cont);
			while (end_pix != slim_nil) {
				if (i == offset) {
					break;
				}
				end_pix = TPageOutline_NextItem(outline, end_pix);
				i++;
			}
			end_bound = (slim_opaque)end_pix;
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		if (!in_start) {
			TOutlineItem *item;
			TI18NString i18n_str;
			slim_int charset, len;
			slim_char *str;

			charset = TPageOutline_ContentStringCharSet(outline);
			item = TPageOutline_LocateItem(outline, end_cont);
			len = item->uText.fLength;
			str = TPageOutline_LockContentString(outline, item->uCharacterData.fOffset);
			TI18NString_Init(&i18n_str, (slim_byte *)str, len, charset);	
			i = TI18NString_Chars(&i18n_str);
			if (offset <= i) {
				end_bound = (slim_opaque)TI18NString_CharsToBytes(&i18n_str, offset, slim_nil, slim_nil);
			}
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlocateItem(outline, end_cont);
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	
	if (i < offset) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	collapse = slim_false;
	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}
	cmp = TPageOutline_NodeCmp(outline, start_pix, start_dir, end_pix, end_dir);
	switch (cmp) {
	case SLIM_NODE_CMP_PRECEDING:
		break;
	case SLIM_NODE_CMP_FOLLOWING:
		collapse = slim_true;
		break;
	case SLIM_NODE_CMP_EQUAL:
		if (in_start) {
			if (offset > end_offset) {
				collapse = slim_true;
			}
		} else {
			if (offset < start_offset) {
				collapse = slim_true;
			}
		}
		break;
	case SLIM_NODE_CMP_DIFFERENT_TREE:
		collapse = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	if (in_start) {
		entry->fStartContainer = start_cont;
		entry->fStartOffset = offset;
		entry->fStartBound = (slim_opaque)start_bound;
		if (collapse) {
			entry->fEndContainer = entry->fStartContainer;
			entry->fEndOffset = entry->fStartOffset;
			entry->fEndBound = entry->fStartBound;
		}
	} else {
		entry->fEndContainer = end_cont;
		entry->fEndOffset = offset;
		entry->fEndBound = (slim_opaque)end_bound;
		if (collapse) {
			entry->fStartContainer = entry->fEndContainer;
			entry->fStartOffset = entry->fEndOffset;
			entry->fStartBound = entry->fEndBound;
		}
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);

	TScriptEngine_SetReturn_void(in_engine);
	return;
}


void
DOM1_Method_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    SLIM_ENTER(DOM1_Method_unselectComponent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method unselectComponent()"));
    SLIM_DP(("DOM1_Method_unselectComponent"));
    /*
      AVControl                 retval = void, args = {in AVComponent component}, exceptions = {}
      VideoBroadcast            retval = void, args = {in AVComponent component}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_unselectComponent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "unselectComponent()");
    }

	{
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
		slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
		switch (interfaceType) {
		case SLIM_DOM1_IF_AVControl:
			OIPFAVControlPrototype_unselectComponent(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		case SLIM_DOM1_IF_VideoBroadcast:
			OIPFVideoBroadcastPrototype_unselectComponent(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		default:
			/* this case must not occur */
			SLIM_ASSERT(slim_false);
		}
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "unselectComponent()");
    TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM1_Method_setEnd(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setEnd);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setEnd()"));
    /*
      Range                     retval = void, args = {in Node refNode, in long offset}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setEnd->fArgs) {
		DOM1_Method_DOMRange_setStartEnd(in_engine, in_obj, in_function, in_argv, slim_false);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setEnd()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setEnd()");
    TScriptEngine_SetReturn_void(in_engine);
}

static void
DOM1_Method_DOMRange_setStartEndAfterBefore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv, slim_bool in_start, slim_bool in_after)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *range_netdoc, *node_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, parent_pix, pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindEntry *entry;
	slim_bool detached, collapse;
	slim_int start_offset, end_offset, offset, err, iftype, start_dir, end_dir, type_id, cmp;
	TDOMObj ref_node;
	slim_opaque start_bound, end_bound;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &range_netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(range_netdoc);

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	start_cont = entry->fRangeObj.fStartContainer;
	start_offset = entry->fRangeObj.fStartOffset;
	start_bound = entry->fRangeObj.fStartBound;
	end_cont = entry->fRangeObj.fEndContainer;
	end_offset = entry->fRangeObj.fEndOffset;
	end_bound = entry->fRangeObj.fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	err = TDOMArgs_GetDOMObj(in_argv, 0, &ref_node);
	if (err != SLIM_E_OK || TDOMObj_IsNil(ref_node)) {
		TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
		return;
	}

	if (!TDOMObj_GetNetDocPix(engine_class, ref_node, &node_netdoc, &tree_pix)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}
	if (range_netdoc != node_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}

	SLIM_ASSERT(tree_pix != slim_pix_nil);

	iftype = TDOMObj_GetInterface(engine_class, ref_node);
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype)) {
		/* RangeException INVALID_NODE_TYPE_ERR */
		TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
		return;
	}

	pix = tree_pix;
	parent_pix = TPageOutline_ParentItem(outline, tree_pix);
	while (parent_pix != slim_pix_nil) {
		if (parent_pix == outline->fUnchainRoot || parent_pix == outline->fDeleteRoot) {
			parent_pix = pix;
			break;
		}
		pix = parent_pix;
		parent_pix = TPageOutline_ParentItem(outline, parent_pix);
	}
	type_id = TPageOutline_ItemTypeID(outline, pix);
	if (type_id != SLIM_OUTLINE_TYPEID_ROOT) {
		/* RangeException INVALID_NODE_TYPE_ERR:
		 * Raised if the root container of refNode is not an Document, or DocumentFragment node
		 */
		TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
		return;
	}

	/* TODO:
	 * RangeException INVALID_NODE_TYPE_ERR:
	 * Raised if the root container of refNode is not an Attr
	 */

	parent_pix = TPageOutline_ParentItem(outline, tree_pix);

	start_pix = end_pix = slim_pix_nil; 
	offset = 0;
	type_id = TPageOutline_ItemTypeID(outline, tree_pix);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		pix = TPageOutline_FirstChild(outline, parent_pix);
		SLIM_ASSERT(pix != slim_pix_nil);
		while (pix != tree_pix) {
			offset++;
			pix = TPageOutline_NextItem(outline, pix);
			SLIM_ASSERT(pix != slim_pix_nil);
		}
		if (in_after) {
			tree_pix = TPageOutline_NextItem(outline, tree_pix);
			offset++;
		}
		if (in_start) {
			start_pix = tree_pix;
		} else {
			end_pix = tree_pix;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (in_start) {
		start_offset = offset;
		type_id = TPageOutline_ItemTypeID(outline, end_cont);
	} else {
		end_offset = offset;
		type_id = TPageOutline_ItemTypeID(outline, start_cont);
	}
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		if (in_start) {
			end_pix = (slim_pix)end_bound;
		} else {
			start_pix = (slim_pix)start_bound;
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		if (in_start) {
			end_pix = slim_pix_nil;
		} else {
			start_pix = slim_pix_nil;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		if (in_start) {
			start_pix = parent_pix;
		} else {
			start_pix = start_cont;
		}
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		if (in_start) {
			end_pix = end_cont;
		} else {
			end_pix = parent_pix;
		}
		end_dir = SLIM_UP;
	}

	collapse = slim_false;
	cmp = TPageOutline_NodeCmp(outline, start_pix, start_dir, end_pix, end_dir);
	switch (cmp) {
	case SLIM_NODE_CMP_PRECEDING:
		break;
	case SLIM_NODE_CMP_FOLLOWING:
		collapse = slim_true;
		break;
	case SLIM_NODE_CMP_EQUAL:
		if (start_offset > end_offset) {
			collapse = slim_true;
		}
		break;
	case SLIM_NODE_CMP_DIFFERENT_TREE:
		collapse = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	if (in_start) {
		entry->fRangeObj.fStartContainer = parent_pix;
		entry->fRangeObj.fStartOffset = start_offset;
		entry->fRangeObj.fStartBound = (slim_opaque)tree_pix;
		if (collapse) {
			entry->fRangeObj.fEndContainer = entry->fRangeObj.fStartContainer;
			entry->fRangeObj.fEndOffset = entry->fRangeObj.fStartOffset;
			entry->fRangeObj.fEndBound = entry->fRangeObj.fStartBound;
		}
	} else {
		entry->fRangeObj.fEndContainer = parent_pix;
		entry->fRangeObj.fEndOffset = end_offset;
		entry->fRangeObj.fEndBound = (slim_opaque)tree_pix;
		if (collapse) {
			entry->fRangeObj.fStartContainer = entry->fRangeObj.fEndContainer;
			entry->fRangeObj.fStartOffset = entry->fRangeObj.fEndOffset;
			entry->fRangeObj.fStartBound = entry->fRangeObj.fEndBound;
		}
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);

	TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setEndAfter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setEndAfter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setEndAfter()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setEndAfter->fArgs) {
		DOM1_Method_DOMRange_setStartEndAfterBefore(in_engine, in_obj, in_function, in_argv, slim_false, slim_true);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setEndAfter()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setEndAfter()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setEndBefore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setEndBefore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setEndBefore()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setEndBefore->fArgs) {
		DOM1_Method_DOMRange_setStartEndAfterBefore(in_engine, in_obj, in_function, in_argv, slim_false, slim_false);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setEndBefore()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setEndBefore()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_int iftype;
	TDOMObj elem_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_setNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in Node arg}, exceptions = {DOMException}
    */

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token == &SLIM_TOKEN_DOM1A_attributes->fBase) {
		TScriptEngine_setAttributeNodeNS(in_engine, elem_obj, in_argv);
	} else {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
	}
}


void
DOM1_Method_setNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
	slim_int iftype;
	TDOMObj elem_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_setNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in Node arg}, exceptions = {DOMException}
    */

	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token == &SLIM_TOKEN_DOM1A_attributes->fBase) {
		TScriptEngine_setAttributeNodeNS(in_engine, elem_obj, in_argv);
	} else {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
	}
}

void
DOM1_Method_setStart(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setStart);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setStart()"));
    /*
      Range                     retval = void, args = {in Node refNode, in long offset}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setStart->fArgs) {
		DOM1_Method_DOMRange_setStartEnd(in_engine, in_obj, in_function, in_argv, slim_true);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setStart()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setStart()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setStartAfter(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setStartAfter);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setStartAfter()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setStartAfter->fArgs) {
		DOM1_Method_DOMRange_setStartEndAfterBefore(in_engine, in_obj, in_function, in_argv, slim_true, slim_true);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setStartAfter()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setStartAfter()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setStartBefore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setStartBefore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setStartBefore()"));
    /*
      Range                     retval = void, args = {in Node refNode}, exceptions = {RangeException, DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setStartBefore->fArgs) {
		DOM1_Method_DOMRange_setStartEndAfterBefore(in_engine, in_obj, in_function, in_argv, slim_true, slim_false);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setStartBefore()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setStartBefore()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_setTransform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double m11, m12, m21, m22, dx, dy;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_setTransform);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setTransform()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float m11,  in float m12,  in float m21,  in float m22,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_setTransform->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setTransform()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &m11, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &m12, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &m21, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &m22, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_SetTransform(canvas, m11, m12, m21, m22, dx, dy);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setTransform()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_splitText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int offset;
	slim_int err;
	TDOMObj new_obj;

    SLIM_ENTER(DOM1_Method_splitText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method splitText()"));
    /*
      Text                      retval = Text, args = {in unsigned long offset}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_splitText->fArgs) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if (offset < 0) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}

		SLIM_ASSERT(offset >= 0);
		err = DOMUtil_SplitText(in_engine, in_obj, offset, &new_obj);
		if (SLIM_E_GENERIC == err) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (SLIM_E_OK != err) {
			return;
		}

		TScriptEngine_SetReturn_obj(in_engine, new_obj);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "splitText()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_start(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_MEDIA
	slim_int interfaceType = TDOMObj_GetInterface(TScriptEngine_Class(in_engine), in_obj);
	TDOM1AttrInfo *attrInfo = DOMUtil_GetDOM1AttrInfoOfSimpleObj(in_engine, in_obj);
#endif /* SLIM_CONFIG_USE_MEDIA */
	
    SLIM_ENTER(DOM1_Method_start);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method start()"));
    /*
      TimeRanges                retval = float, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_start->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "start()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA
#ifdef SLIM_CONFIG_USE_MEDIA
	switch (interfaceType) {
	case SLIM_DOM1_IF_TimeRanges:
		{
			TOIPFInstanceID *instanceId = slim_nil;
			MP_E mp_err = MP_E_OK;
			slim_int slim_err = SLIM_E_OK;		
			TDOMValue value_dom;
			slim_int index = 0;
			slim_double start = 0.0f;
			slim_double end = 0.0f;
		
#ifdef SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD
			slim_err = TDOMExt_GetInstanceID(in_engine, in_obj, &instanceId);
#else
			slim_err = MP_GetInstanceID(in_engine, in_obj, &instanceId);
#endif /* SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD */
			if (slim_err == SLIM_E_WOULDBLOCK) {
				TScriptEngine_WouldBlock(in_engine);
				return;
			} else if (slim_err != SLIM_E_OK) {
				/* other errors... */
				TDOMValue_SetNull(&value_dom);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			} else if (instanceId->fUserData == slim_nil) {
				/* null userData */
				TDOMValue_SetNull(&value_dom);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			/*DOMUtil_GetTimeRangesStartEnd*/
			if (TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) {
				if (index < 0) {
					mp_err = MP_E_INVALID_VALUE;
				} else if (mp_err == MP_E_OK) {
					if (attrInfo == SLIM_TOKEN_DOM1A_buffered) {
						mp_err = MP_BufferedRangePeer(instanceId, index, &start, &end);
					} else if (attrInfo == SLIM_TOKEN_DOM1A_played) {
						mp_err = MP_PlayedRangePeer(instanceId, index, &start, &end);
					} else { SLIM_ASSERT(attrInfo == SLIM_TOKEN_DOM1A_seekable);
						mp_err = MP_SeekableRangePeer(instanceId, index, &start, &end);
					}
				}
			} else {
				TScriptEngine_SetTypeError(in_engine);
				return;
			}
					
			switch (mp_err) {
			case MP_E_OK:
				TDOMValue_SetDouble(in_engine, &value_dom, start);
				TScriptEngine_SetReturn_value(in_engine, &value_dom);
				return;
			case MP_E_INVALID_VALUE:
			   /*
				* WHATWG HTML5 spec - 4.8.10.13 Time ranges
				*
				*   These methods must raise INDEX_SIZE_ERR exceptions if called
				*   with an index argument greater than or equal to the number
				*   of ranges represented by the object.
				*
				* URL: http://www.whatwg.org/specs/web-apps/current-work/multipage/video.html#dom-timeranges-length
				*/
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				break;
			case MP_E_INVALID_STATE:
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
				break;
			default:
				TScriptEngine_SetMemoryError(in_engine);
				break;
			}
			return;
			break;
		}
	default:
#endif /* !SLIM_CONFIG_USE_MEDIA */
#endif /* defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_USE_MEDIA */
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "start()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#if defined SLIM_CONFIG_USE_MEDIA
		break;
	} /* end of switch */
#endif /* defined SLIM_CONFIG_USE_MEDIA */

	return;
}


void
DOM1_Method_stroke(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_stroke);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stroke()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Stroke(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stroke()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_strokeRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_strokeRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method strokeRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_strokeRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "strokeRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_StrokeRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "strokeRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_substringData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
    
	SLIM_ENTER(DOM1_Method_substringData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method substringData()"));
    /*
      CharacterData             retval = DOMString, args = {in unsigned long offset, in unsigned long count}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_substringData->fArgs) {
		slim_pix tree_pix;
		slim_int offset, count, err, iftype;
		TDOMString str;
		TNetDoc *netdoc;
		TDOMBindClass *bind_class;

		if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
			!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset) || !TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) {		 /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}
		err = DOMUtil_MakeTextDataSS(netdoc, tree_pix, offset, count, &str);
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		} else if(err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		} else {
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "substringData()");
		TScriptEngine_SetReturn_void(in_engine);
    }
}

void
DOM1_Method_surroundContents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	jsFState *js;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc, *new_parent_netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindEntry *entry;
	slim_bool detached;
	slim_int err, iftype, type_id;
	TDOMObj new_parent;
	slim_opaque start_bound, end_bound;
	TInvokerInfo invoker;
	jsFCellContext *ctx;

    SLIM_ENTER(DOM1_Method_surroundContents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method surroundContents()"));
    /*
      Range                     retval = void, args = {in Node newParent}, exceptions = {DOMException, RangeException}
    */

	js = sii_reint_cast(jsFState *, in_engine->fThread);
	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetFatalError(in_engine);
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_surroundContents->fArgs) {
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		
		entry = TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		start_cont = entry->fRangeObj.fStartContainer;
		start_bound = entry->fRangeObj.fStartBound;
		end_cont = entry->fRangeObj.fEndContainer;
		end_bound = entry->fRangeObj.fEndBound;
		TDOMBind_UnlocateEntry(bind, entry_pix);
		
		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		if (DOMUtil_RangePartiallySelectsNodes(outline, start_cont, end_cont)) {
			/* Range partially selects some non-text nodes */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_BAD_BOUNDARYPOINTS_ERR);
			return;
		}
		
		err = TDOMArgs_GetDOMObj(in_argv, 0, &new_parent);
		if (err != SLIM_E_OK || TDOMObj_IsNil(new_parent)) {
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		/* TODO: 
		 * DOMException: NO_MODIFICATION_ALLOWED_ERR
		 * Raised if an ancestor container of either boundary-point of the Range is read-only.
		 */

		if (!TDOMObj_GetNetDoc(engine_class, new_parent, &new_parent_netdoc)) {
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetFatalError(in_engine);
			return;
		}

		if (netdoc != new_parent_netdoc) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
			return;
		}

		tree_pix = TDOMObj_GetTreePix(engine_class, new_parent);
		SLIM_ASSERT(tree_pix != slim_pix_nil);
		
		iftype = TDOMObj_GetInterface(engine_class, new_parent);
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentFragment, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Entity, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Notation, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_DocumentType, iftype)) {
			/* RangeException INVALID_NODE_TYPE_ERR */
			TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_INVALID_NODE_TYPE_ERR);
			return;
		}

		if (start_cont == TPageOutline_Root(outline) && iftype != SLIM_DOM1_IF_Comment) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}

		type_id = TPageOutline_ItemTypeID(outline, start_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
			if (start_cont == TPageOutline_Root(outline)) {
				/*
				 * DOMException: HIERARCHY_REQUEST_ERR case 1
				 *
				 * The start container is a Document. NFB can add no more children under a Document.
				 */
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
				return;
			}
			/* The start container is a DocumentFragment. NFB can add children under a DocumentFragment. */
			/* through */
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			start_pix = (slim_pix)start_bound;
			break;
		case SLIM_OUTLINE_TYPEID_COMMENT:
			/* DOMException: HIERARCHY_REQUEST_ERR case 1 */
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			if (start_cont != end_cont) {
				TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_BAD_BOUNDARYPOINTS_ERR);
				return;
			}
			/* through */
		case SLIM_OUTLINE_TYPEID_TEXT:
			start_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		
		type_id = TPageOutline_ItemTypeID(outline, end_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
			if (end_cont == TPageOutline_Root(outline)) {
				/*
				 * DOMException: HIERARCHY_REQUEST_ERR case 1
				 *
				 * The end container is a Document. NFB can add no more children under a Document.
				 */
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
				return;
			}
			/* The end container is a DocumentFragment. NFB can add children under a DocumentFragment. */
			/* through */
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			end_pix = (slim_pix)end_bound;
			break;
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			if (start_cont != end_cont) {
				TScriptEngine_ThrowRangeException(in_engine, bind, SLIM_DOM_RANGE_BAD_BOUNDARYPOINTS_ERR);
				return;
			}
			/* through */
		case SLIM_OUTLINE_TYPEID_TEXT:
			end_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		
		if (start_pix == slim_pix_nil) {
			start_pix = start_cont;
		}
		if (end_pix == slim_pix_nil) {
			end_pix = end_cont;
		}

		/* TODO: 
		 * DOMException: HIERARCHY_REQUEST_ERR
		 * 1. if the container of the start of the Range is of a type that does not allow children of the type of newParent
		 * 2. if newParent is an ancestor of the container
		 * 3. if node would end up with a child node of a type not allowed by the type of node
		 */
		/* DOMException: HIERARCHY_REQUEST_ERR case 2 */
		if (TPageOutline_IsAncestorOf(outline, tree_pix, start_pix)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		} else if (TPageOutline_IsAncestorOf(outline, tree_pix, end_pix)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}

		TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

		pix = TPageOutline_FirstChild(outline, tree_pix);
		if (pix != slim_pix_nil) {
			err = TNetDoc_RemoveChildNode(netdoc, tree_pix, pix, TPageOutline_LastChild(outline, tree_pix), &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.surroundContents in DOM1_Method_surroundContents"));
				TScriptEngine_WouldBlock(in_engine);
				return;
			}
			if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		} else {
			type_id = TPageOutline_ItemTypeID(outline, tree_pix);
			switch (type_id) {
			case SLIM_OUTLINE_TYPEID_ROOT:
			case SLIM_OUTLINE_TYPEID_ELEMENT:
			case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
				break;
			case SLIM_OUTLINE_TYPEID_COMMENT:
			case SLIM_OUTLINE_TYPEID_CDATASECTION:
			case SLIM_OUTLINE_TYPEID_TEXT:
				/* DOMException: HIERARCHY_REQUEST_ERR case 1 */
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
				return;
			case SLIM_OUTLINE_TYPEID_PI:
			default:
				SLIM_ASSERT(slim_false);
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
		}

		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* newParent:		fPix0 */
		ctx = jsFState_NewCellContext(js);
		if (!ctx) /* error is set in jsFState_NewCellContext */
			return;
		ctx->fPix0 = tree_pix;	/* newParent pix */
		jsFState_PushCellContext(js, ctx);
		return;
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "surroundContents()");
	}

	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "surroundContents()");
    TScriptEngine_SetReturn_void(in_engine);
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, start_cont, end_cont, text_pix;
	TDOMBindEntry *entry;
	slim_int start_offset, err, type_id;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* newParent:		fPix0 */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fRangeObj.fStartContainer;
	start_offset = entry->fRangeObj.fStartOffset;
	end_cont = entry->fRangeObj.fEndContainer;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);
	
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* newParent pix:	fPix0     */
		ctx->fPix0 = tree_pix;	/* newParent pix */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 3);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		/* ========================================== 
		 * |<--------------- Text ---------------->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 * |<---  |       start_cont           --->|
		 *        |
		 *      start
		 * ==========================================
		 */
		err = TNetDoc_SplitText(netdoc, start_cont, start_offset, &text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents1"));
			/* Stack Image */
			/* ... */
			/* context  obj:	Stack(-1) */
			/* ... */
			/* Context Image */
			/* newParent pix:	fPix0     */
			ctx->fPix0 = tree_pix;	/* newParent pix */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
		/* ========================================== 
		 * |<--------------- Text ---------------->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *       |<---         text_pix        --->|
		 *     start
		 * ==========================================
		 */
		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* newParent pix:	fPix0 */
		ctx->fPix0 = tree_pix;	/* newParent pix */
		jsFState_PushCellContext(in_js, ctx);
		if (start_cont != end_cont) {
			/* Context Image */
			/* text pix :		fPix1     */
			ctx->fPix1 = text_pix;	/* newParent pix */
			jsFState_DoJumpRel(in_js, 2);
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}
	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TDOMBind *bind;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix, entry_pix, end_cont, text_pix;
	TDOMBindEntry *entry;
	slim_int end_offset, type_id, err;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFCellContext *ctx;

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* newParent pix:	fPix0 */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	end_cont = entry->fRangeObj.fEndContainer;
	end_offset = entry->fRangeObj.fEndOffset;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		/* ========================================== 
		 * |<--- start_cont --->|<---- end_cont--->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 * ==========================================
		 */
		err = TNetDoc_SplitText(netdoc, end_cont, end_offset, &text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.extractContents in DOM1_Method_extractContents1"));
			/* Stack Image */
			/* ... */
			/* context  obj:	Stack(-1) */
			/* ... */
			/* Context Image */
			/* newParent pix:	fPix0 */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
		/* ========================================== 
		 * |<-- start_cont -->|<----  end_cont --->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *                    |   |<-- text_pix -->|
		 *                       end
		 * ==========================================
		 */
		text_pix = TPageOutline_PrevItem(outline, text_pix);
		SLIM_ASSERT(text_pix != slim_pix_nil);
		/* ========================================== 
		 * |<-- start_cont -->|<----  end_cont --->|
		 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
		 *                    |<-- text_pix -->|   |
		 *                                    end
		 * ==========================================
		 */
		/* collapse */
		entry->fRangeObj.fEndContainer = entry->fRangeObj.fStartContainer;
		entry->fRangeObj.fEndOffset = entry->fRangeObj.fStartOffset;
		entry->fRangeObj.fEndBound = entry->fRangeObj.fStartBound;
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix1     */
	/* newParent pix:	fPix0     */
	ctx->fPix0 = tree_pix;	/* newParent pix */
	ctx->fPix1 = slim_pix_nil;	/* text pix */
	jsFState_PushCellContext(in_js, ctx);
	jsFState_DoJumpRel(in_js, 4);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix, text_pix;
	slim_int err;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFCellContext *ctx;

	/* startBoundary == text(comment, CData) */

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix1     */
	/* newParent pix:	fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	text_pix = ctx->fPix1;
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);
	
	err = TNetDoc_AppendChildNode(netdoc, tree_pix, text_pix, text_pix, &invoker);
	if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents3"));
		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* text pix :		fPix1     */
		/* newParent pix:	fPix0     */
		ctx->fPix0 = tree_pix;	/* newParent pix */
		ctx->fPix1 = text_pix;	/* text pix */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;
	}
	if (err != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* newParent pix:	fPix0     */
	ctx->fPix0 = tree_pix;	/* newParent pix */
	jsFState_PushCellContext(in_js, ctx);
	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, start_cont, end_cont, text_pix, start_pix, end_pix;
	TDOMBindEntry *entry;
	slim_int end_offset, err, type_id, start_dir, end_dir;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	slim_opaque start_bound, end_bound;
	slim_bool skip_start;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* newParent pix:	fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fRangeObj.fStartContainer;
	start_bound = entry->fRangeObj.fStartBound;
	end_cont = entry->fRangeObj.fEndContainer;
	end_offset = entry->fRangeObj.fEndOffset;
	end_bound = entry->fRangeObj.fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	text_pix = slim_pix_nil;
	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		end_pix = (slim_pix)end_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		if (start_cont != end_cont) {
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 *                       |
			 *                      end
			 * ==========================================
			 */
			err = TNetDoc_SplitText(netdoc, end_cont, end_offset, &text_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents4"));
				/* Stack Image */
				/* ... */
				/* context  obj:	Stack(-1) */
				/* ... */
				/* Context Image */
				/* newParent pix:	fPix0     */
				ctx->fPix0 = tree_pix;	/* newParent pix */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_DoJumpRel(in_js, 0);
				in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
				return slim_true;
			}
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 *                       |<-- text_pix -->|
			 *                      end
			 * ==========================================
			 */
			text_pix = TPageOutline_PrevItem(outline, text_pix);
			SLIM_ASSERT(text_pix != slim_pix_nil);
			/* ========================================== 
			 * |<--------------- Text ---------------->|
			 *  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
			 * |<--    text_pix   -->|
			 *                      end
			 * ==========================================
			 */
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}

	skip_start = slim_false;
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		start_pix = (slim_pix)start_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		if (start_cont != end_cont) {
			skip_start = slim_true;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix3     */
	/* newParent pix:	fPix2     */
	/* skip start:		fBool0    */
	/* end dir:			fInt1     */
	/* end pix:			fPix1     */
	/* start dir:		fInt0     */
	/* start pix:		fPix0     */
	ctx->fPix0 = start_pix;	/* start pix */
	ctx->fInt0 = start_dir;	/* start dir */
	ctx->fPix1 = end_pix;	/* end pix */
	ctx->fInt1 = end_dir;	/* end dir */
	ctx->fBool0 = skip_start;	/* skip start */
	ctx->fPix2 = tree_pix;	/* newParent pix */
	ctx->fPix3 = text_pix;	/* text pix */
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix start_pix, end_pix, tree_pix, text_pix, pix, prev_pix;
	slim_int start_dir, end_dir, err, dir, prev_dir;
	slim_bool skip_start;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	TPageOutlineTraverse trav;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix3     */
	/* newParent pix:	fPix2     */
	/* skip start:		fBool0    */
	/* end dir:			fInt1     */
	/* end pix:			fPix1     */
	/* start dir:		fInt0     */
	/* start pix:		fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	text_pix = ctx->fPix3;
	tree_pix = ctx->fPix2;
	skip_start = ctx->fBool0;
	end_dir = ctx->fInt1;
	end_pix = ctx->fPix1;
	start_dir = ctx->fInt0;
	start_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	TPageOutlineTraverse_Initialize(&trav, start_pix, start_dir);
	if (skip_start) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	}
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		slim_bool append = slim_false;

		if (TPageOutlineTraverse_Visited(&trav, end_pix, end_dir))
			break;
		prev_pix = pix;
		prev_dir = dir;

		if (dir == SLIM_DOWN) {
			if (pix == end_pix) {
				/* for check end_cont is text node */
				slim_bool is_str;
				slim_int type_id;

				is_str = slim_false;
				type_id = TPageOutline_ItemTypeID(outline, pix);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					break;
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
				case SLIM_OUTLINE_TYPEID_TEXT:
					is_str = slim_true;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				if (is_str) {
					SLIM_ASSERT(end_dir == SLIM_UP);
					break;
				}
			}
			trav.fDirection = SLIM_UP;
			append = slim_true;
		}
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);

		if (append) {
			err = TNetDoc_AppendChildNode(netdoc, tree_pix, prev_pix, prev_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents5"));
				/* Stack Image */
				/* ... */
				/* context  obj:	Stack(-1) */
				/* ... */
				/* Context Image */
				/* text pix :		fPix3     */
				/* newParent pix:	fPix2     */
				/* skip start:		fBool0    */
				/* end dir:			fInt1     */
				/* end pix:			fPix1     */
				/* start dir:		fInt0     */
				/* start pix:		fPix0     */
				ctx->fPix0 = prev_pix;	/* start pix */
				ctx->fInt0 = prev_dir;	/* start dir */
				ctx->fPix1 = end_pix;	/* end pix */
				ctx->fInt1 = end_dir;	/* end dir */
				ctx->fBool0 = slim_false;	/* skip start */
				ctx->fPix2 = tree_pix;	/* newParent pix */
				ctx->fPix3 = text_pix;	/* text pix */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_DoJumpRel(in_js, 0);
				in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
				return slim_true;
			}
			if (err != SLIM_E_OK) {
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
		}
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix1     */
	/* newParent pix:	fPix0     */
	ctx->fPix0 = tree_pix;	/* newParent pix */
	ctx->fPix1 = text_pix;	/* text pix */
	jsFState_PushCellContext(in_js, ctx);
	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, start_cont, text_pix, before_pix;
	TDOMBindEntry *entry;
	slim_int start_offset, err, type_id, i;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* text pix :		fPix1     */
	/* newParent pix:	fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	text_pix = ctx->fPix1;
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);
	
	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	start_cont = entry->fRangeObj.fStartContainer;
	start_offset = entry->fRangeObj.fStartOffset;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	if (text_pix != slim_pix_nil) {
		/* append end cont text */
		err = TNetDoc_AppendChildNode(netdoc, tree_pix, text_pix, text_pix, &invoker);
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents6"));
			/* Stack Image */
			/* ... */
			/* context  obj:	Stack(-1) */
			/* ... */
			/* Context Image */
			/* text pix :		fPix1     */
			/* newParent pix:	fPix0     */
			ctx->fPix0 = tree_pix;	/* newParent pix */
			ctx->fPix1 = text_pix;	/* text pix */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0);
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (err != SLIM_E_OK) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
	}

	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		i = 0;
		before_pix = TPageOutline_FirstChild(outline, start_cont);
		while (before_pix != slim_nil) {
			if (i == start_offset) {
				break;
			}
			before_pix = TPageOutline_NextItem(outline, before_pix);
			i++;
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		before_pix = TPageOutline_NextItem(outline, start_cont);
		start_cont = TPageOutline_ParentItem(outline, start_cont);
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
	}
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* startContainer:	fPix2     */
	/* before pix:		fPix1     */
	/* newParent pix:	fPix0     */
	ctx->fPix0 = tree_pix;	/* newParent pix */
	ctx->fPix1 = before_pix;	/* before pix */
	ctx->fPix2 = start_cont;	/* startContainer */
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_surroundContents7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, tree_pix, start_cont, before_pix, pix;
	TDOMBindEntry *entry;
	slim_int start_offset, err;
	TDOMObj range_obj;
	TInvokerInfo invoker;
	jsFCellContext *ctx;
	
	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* startContainer:	fPix2     */
	/* before pix:		fPix1     */
	/* newParent pix:	fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	start_cont = ctx->fPix2;
	before_pix = ctx->fPix1;
	tree_pix = ctx->fPix0;
	
	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);
	
	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);

	err = TNetDoc_InsertBeforeNode(netdoc, start_cont, before_pix, tree_pix, tree_pix, &invoker);
	if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock Range.surroundContents in jsbFBindObject_DOMMethod_DOMRange_surroundContents7"));
		/* Stack Image */
		/* ... */
		/* context  obj:	Stack(-1) */
		/* ... */
		/* Context Image */
		/* startContainer:	fPix2     */
		/* before pix:		fPix1     */
		/* newParent pix:	fPix0     */
		ctx->fPix0 = tree_pix;	/* newParent pix */
		ctx->fPix1 = before_pix;	/* before pix */
		ctx->fPix2 = start_cont;	/* start Container */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_DoJumpRel(in_js, 0);
		in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
		return slim_true;;
	}
	if (err != SLIM_E_OK) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	start_offset = 0;
	pix = TPageOutline_FirstChild(outline, start_cont);
	while (pix != tree_pix) {
		start_offset++;
		pix = TPageOutline_NextItem(outline, pix);
	}

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fRangeObj.fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	entry->fRangeObj.fStartContainer = start_cont;
	entry->fRangeObj.fStartOffset = start_offset;
	entry->fRangeObj.fStartBound = (slim_opaque)tree_pix;
	entry->fRangeObj.fEndContainer = start_cont;
	entry->fRangeObj.fEndOffset = start_offset + 1;
	entry->fRangeObj.fEndBound = (slim_opaque)TPageOutline_NextItem(outline, tree_pix);
	TDOMBind_UnlocateEntry(bind, entry_pix);

	return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

void
DOM1_Method_tags(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_tags);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method tags()"));
    /*
	HTMLCollection            retval = NodeList, args = {in DOMString tagName}, exceptions = {}
    */
	
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_tags->fArgs) {
		DOM1_Method_getElementsByTagName(in_engine, in_obj, in_function, in_argv);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "tags()");
    }
}

void
DOM1_Method_toDataURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_toDataURL);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toDataURL()"));
    /*
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {in DOMString type}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_toDataURL->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toDataURL()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "toDataURL()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_int iftype;

    SLIM_ENTER(DOM1_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    /*
      DOMException              retval = DOMString, args = {}, exceptions = {}
      DOMImplementation         retval = DOMString, args = {}, exceptions = {}
      Node                      retval = DOMString, args = {}, exceptions = {}
      DocumentFragment          retval = DOMString, args = {}, exceptions = {}
      Document                  retval = DOMString, args = {}, exceptions = {}
      NodeList                  retval = DOMString, args = {}, exceptions = {}
      NamedNodeMap              retval = DOMString, args = {}, exceptions = {}
      CharacterData             retval = DOMString, args = {}, exceptions = {}
      Attr                      retval = DOMString, args = {}, exceptions = {}
      Element                   retval = DOMString, args = {}, exceptions = {}
      Text                      retval = DOMString, args = {}, exceptions = {}
      Comment                   retval = DOMString, args = {}, exceptions = {}
      CDATASection              retval = DOMString, args = {}, exceptions = {}
      DocumentType              retval = DOMString, args = {}, exceptions = {}
      Notation                  retval = DOMString, args = {}, exceptions = {}
      Entity                    retval = DOMString, args = {}, exceptions = {}
      EntityReference           retval = DOMString, args = {}, exceptions = {}
      ProcessingInstruction     retval = DOMString, args = {}, exceptions = {}
      HTMLCollection            retval = DOMString, args = {}, exceptions = {}
      HTMLOptionsCollection     retval = DOMString, args = {}, exceptions = {}
      HTMLDocument              retval = DOMString, args = {}, exceptions = {}
      HTMLElement               retval = DOMString, args = {}, exceptions = {}
      HTMLHtmlElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHeadElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLinkElement           retval = DOMString, args = {}, exceptions = {}
      HTMLTitleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMetaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLBaseElement           retval = DOMString, args = {}, exceptions = {}
      HTMLIsIndexElement        retval = DOMString, args = {}, exceptions = {}
      HTMLStyleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLBodyElement           retval = DOMString, args = {}, exceptions = {}
      HTMLFormElement           retval = DOMString, args = {}, exceptions = {}
      HTMLSelectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLOptGroupElement       retval = DOMString, args = {}, exceptions = {}
      HTMLOptionElement         retval = DOMString, args = {}, exceptions = {}
      HTMLInputElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTextAreaElement       retval = DOMString, args = {}, exceptions = {}
      HTMLProgressElement       retval = DOMString, args = {}, exceptions = {}
      HTMLButtonElement         retval = DOMString, args = {}, exceptions = {}
      HTMLLabelElement          retval = DOMString, args = {}, exceptions = {}
      HTMLFieldSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLLegendElement         retval = DOMString, args = {}, exceptions = {}
      HTMLUListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLOListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDirectoryElement      retval = DOMString, args = {}, exceptions = {}
      HTMLMenuElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLIElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBlockquoteElement     retval = DOMString, args = {}, exceptions = {}
      HTMLDivElement            retval = DOMString, args = {}, exceptions = {}
      HTMLParagraphElement      retval = DOMString, args = {}, exceptions = {}
      HTMLHeadingElement        retval = DOMString, args = {}, exceptions = {}
      HTMLQuoteElement          retval = DOMString, args = {}, exceptions = {}
      HTMLPreElement            retval = DOMString, args = {}, exceptions = {}
      HTMLBRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBaseFontElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFontElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLModElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAnchorElement         retval = DOMString, args = {}, exceptions = {}
      HTMLImageElement          retval = DOMString, args = {}, exceptions = {}
      HTMLObjectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLParamElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAppletElement         retval = DOMString, args = {}, exceptions = {}
      HTMLEmbedElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMapElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAreaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLScriptElement         retval = DOMString, args = {}, exceptions = {}
      HTMLTableElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTableCaptionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableColElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableSectionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableRowElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableCellElement      retval = DOMString, args = {}, exceptions = {}
      HTMLFrameSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFrameElement          retval = DOMString, args = {}, exceptions = {}
      HTMLIFrameElement         retval = DOMString, args = {}, exceptions = {}
	  HTMLOutputElement         retval = DOMString, args = {}, exceptions = {}
      XMLDocument               retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      CanvasRenderingContext2D  retval = DOMString, args = {}, exceptions = {}
      CanvasGradient            retval = DOMString, args = {}, exceptions = {}
      CanvasPattern             retval = DOMString, args = {}, exceptions = {}
      ImageData                 retval = DOMString, args = {}, exceptions = {}
      HTMLMediaElement          retval = DOMString, args = {}, exceptions = {}
      HTMLVideoElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAudioElement          retval = DOMString, args = {}, exceptions = {}
      HTMLSourceElement         retval = DOMString, args = {}, exceptions = {}
      MediaError                retval = DOMString, args = {}, exceptions = {}
      TimeRanges                retval = DOMString, args = {}, exceptions = {}
      NodeIterator              retval = DOMString, args = {}, exceptions = {}
      NodeFilter                retval = DOMString, args = {}, exceptions = {}
      TreeWalker                retval = DOMString, args = {}, exceptions = {}
      DocumentTraversal         retval = DOMString, args = {}, exceptions = {}
      HTMLDataListElement       retval = DOMString, args = {}, exceptions = {}
      ValidityState             retval = DOMString, args = {}, exceptions = {}
      HTMLTimeElement           retval = DOMString, args = {}, exceptions = {}
      Range                     retval = DOMString, args = {}, exceptions = {}
      DocumentRange             retval = DOMString, args = {}, exceptions = {}
      RangeException            retval = DOMString, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);

	if (iftype == SLIM_DOM1_IF_HTMLAnchorElement || iftype == SLIM_DOM1_IF_HTMLAreaElement) {
		slim_int err;
		TURLString url;
		TDOMString str;
		err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
		if (err != SLIM_E_OK) {
			return;
		}
		if (url == slim_nil) {
			str = DOMString_NewSS(slim_nil, 0);
		} else {
			str = DOMString_NewUS(url);
			TURLString_Delete(url);
		}
		if (str) {
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return;
	} else if (iftype == SLIM_DOM1_IF_Range) {
		TNetDoc *netdoc;
		TPageOutline *outline;
		TDOMBind *bind;
		slim_pix entry_pix, pix, start_cont, end_cont, start_pix, end_pix;
		TDOMBindRangeObjEntry *entry;
		slim_bool detached, ok, skip_start;
		slim_int start_offset, end_offset, type_id, start_dir, end_dir, dir, len;
		slim_opaque start_bound, end_bound;
		TOutlineItem *item;
		TPageOutlineTraverse trav;
		TDOMString str;
		TDOMStringFormatCookie cookie;
		slim_char *s;
		TString end_str;

		if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
			return;
		}
		outline = TNetDoc_PageOutline(netdoc);

		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
		SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
		detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
		start_cont = entry->fStartContainer;
		start_offset = entry->fStartOffset;
		start_bound = entry->fStartBound;
		end_cont = entry->fEndContainer;
		end_offset = entry->fEndOffset;
		end_bound = entry->fEndBound;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		if (detached) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		}

		str = DOMString_NewSS(slim_nil, 0);
		if (str == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}

		if (start_cont == end_cont && start_offset == end_offset) {
			goto range_exit;
		}

		TDOMString_StartFormat(str, &cookie);

		skip_start = slim_false;
		type_id = TPageOutline_ItemTypeID(outline, start_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			start_pix = (slim_pix)start_bound;
			break;
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
		case SLIM_OUTLINE_TYPEID_TEXT:
			item = TPageOutline_LockItem(outline, start_cont);
			len = item->uText.fLength;
			s = TPageOutline_LockContentString(outline, item->uText.fOffset);
			if (start_cont == end_cont) {
				skip_start = slim_false;
				len = (slim_int)end_bound - (slim_int)start_bound;
			} else {
				skip_start = slim_true;
				len = len - (slim_int)start_bound;
			}
			SLIM_ASSERT(len >= 0);
			ok = TDOMString_FormatSS(str, &cookie, s + (slim_int)start_bound, len);
			if (!ok) {
				TPageOutline_UnlockContentString(outline);
				TPageOutline_UnlockItem(outline, start_cont);
				TDOMString_EndFormat(str, &cookie);
				TDOMString_Delete(str);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlockItem(outline, start_cont);
			/* through */
		case SLIM_OUTLINE_TYPEID_COMMENT:
			start_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TDOMString_EndFormat(str, &cookie);
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		end_str = slim_nil;
		type_id = TPageOutline_ItemTypeID(outline, end_cont);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			end_pix = (slim_pix)end_bound;
			break;
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
		case SLIM_OUTLINE_TYPEID_TEXT:
			item = TPageOutline_LockItem(outline, end_cont);
			len = item->uText.fLength;
			s = TPageOutline_LockContentString(outline, item->uText.fOffset);
			if (start_cont != end_cont) {
				end_str = String_NewSS(s, (slim_int)end_bound);
				if (end_str == slim_nil) {
					TPageOutline_UnlockContentString(outline);
					TPageOutline_UnlockItem(outline, end_cont);
					TDOMString_EndFormat(str, &cookie);
					TDOMString_Delete(str);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
			}
			TPageOutline_UnlockContentString(outline);
			TPageOutline_UnlockItem(outline, end_cont);
			/* through */
		case SLIM_OUTLINE_TYPEID_COMMENT:
			end_pix = slim_pix_nil;
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			TDOMString_EndFormat(str, &cookie);
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		start_dir = end_dir = SLIM_DOWN;
		if (start_pix == slim_pix_nil) {
			start_pix = start_cont;
			start_dir = SLIM_UP;
		}
		if (end_pix == slim_pix_nil) {
			end_pix = end_cont;
			end_dir = SLIM_UP;
		}

		TPageOutlineTraverse_Initialize(&trav, start_pix, start_dir);
		if (skip_start) {
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		}
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		while (pix != slim_pix_nil) {
			if (TPageOutlineTraverse_Visited(&trav, end_pix, end_dir)) {
				break;
			}
			if (dir == SLIM_DOWN) {
				type_id = TPageOutline_ItemTypeID(outline, pix);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
				case SLIM_OUTLINE_TYPEID_COMMENT:
					break;
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
				case SLIM_OUTLINE_TYPEID_TEXT:
					if (pix == end_pix) {
						/* for check end_cont is text node */
						SLIM_ASSERT(end_dir == SLIM_UP && end_pix == end_cont);
						break;
					}
					item = TPageOutline_LockItem(outline, pix);
					len = item->uText.fLength;
					s = TPageOutline_LockContentString(outline, item->uText.fOffset);
					ok = TDOMString_FormatSS(str, &cookie, s, len);
					if (!ok) {
						TPageOutline_UnlockContentString(outline);
						TPageOutline_UnlockItem(outline, start_cont);
						TDOMString_EndFormat(str, &cookie);
						TDOMString_Delete(str);
						TScriptEngine_SetMemoryError(in_engine);
						return;
					}
					TPageOutline_UnlockContentString(outline);
					TPageOutline_UnlockItem(outline, pix);
					break;
				case SLIM_OUTLINE_TYPEID_PI:
				default:
					SLIM_ASSERT(slim_false);
					TDOMString_EndFormat(str, &cookie);
					TDOMString_Delete(str);
					TScriptEngine_SetReturn_null(in_engine);
					return;
				}
			}

			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		}

		if (end_str != slim_nil) {
			ok = TDOMString_FormatSS(str, &cookie, TString_Lock(end_str), TString_Length(end_str));
			TString_Unlock(end_str);
			TString_Delete(end_str);
			if (!ok) {
				TDOMString_EndFormat(str, &cookie);
				TDOMString_Delete(str);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		TDOMString_EndFormat(str, &cookie);
range_exit:
		if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
		return;
    } else if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_toString->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_transform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double m11, m12, m21, m22, dx, dy;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_transform);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method transform()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float m11,  in float m12,  in float m21,  in float m22,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_transform->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "transform()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &m11, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &m12, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &m21, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &m22, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Transform(canvas, m11, m12, m21, m22, dx, dy);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "transform()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_translate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_translate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method translate()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_translate->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "translate()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Translate(canvas, x, y);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "translate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    /*
      DOMException              retval = DOMString, args = {}, exceptions = {}
      DOMImplementation         retval = DOMString, args = {}, exceptions = {}
      Node                      retval = DOMString, args = {}, exceptions = {}
      DocumentFragment          retval = DOMString, args = {}, exceptions = {}
      Document                  retval = DOMString, args = {}, exceptions = {}
      NodeList                  retval = DOMString, args = {}, exceptions = {}
      NamedNodeMap              retval = DOMString, args = {}, exceptions = {}
      CharacterData             retval = DOMString, args = {}, exceptions = {}
      Attr                      retval = DOMString, args = {}, exceptions = {}
      Element                   retval = DOMString, args = {}, exceptions = {}
      Text                      retval = DOMString, args = {}, exceptions = {}
      Comment                   retval = DOMString, args = {}, exceptions = {}
      CDATASection              retval = DOMString, args = {}, exceptions = {}
      DocumentType              retval = DOMString, args = {}, exceptions = {}
      Notation                  retval = DOMString, args = {}, exceptions = {}
      Entity                    retval = DOMString, args = {}, exceptions = {}
      EntityReference           retval = DOMString, args = {}, exceptions = {}
      ProcessingInstruction     retval = DOMString, args = {}, exceptions = {}
      HTMLCollection            retval = DOMString, args = {}, exceptions = {}
      HTMLOptionsCollection     retval = DOMString, args = {}, exceptions = {}
      HTMLDocument              retval = DOMString, args = {}, exceptions = {}
      HTMLElement               retval = DOMString, args = {}, exceptions = {}
      HTMLHtmlElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHeadElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLinkElement           retval = DOMString, args = {}, exceptions = {}
      HTMLTitleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMetaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLBaseElement           retval = DOMString, args = {}, exceptions = {}
      HTMLIsIndexElement        retval = DOMString, args = {}, exceptions = {}
      HTMLStyleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLBodyElement           retval = DOMString, args = {}, exceptions = {}
      HTMLFormElement           retval = DOMString, args = {}, exceptions = {}
      HTMLSelectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLOptGroupElement       retval = DOMString, args = {}, exceptions = {}
      HTMLOptionElement         retval = DOMString, args = {}, exceptions = {}
      HTMLInputElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTextAreaElement       retval = DOMString, args = {}, exceptions = {}
      HTMLProgressElement       retval = DOMString, args = {}, exceptions = {}
      HTMLButtonElement         retval = DOMString, args = {}, exceptions = {}
      HTMLLabelElement          retval = DOMString, args = {}, exceptions = {}
      HTMLFieldSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLLegendElement         retval = DOMString, args = {}, exceptions = {}
      HTMLUListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLOListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDirectoryElement      retval = DOMString, args = {}, exceptions = {}
      HTMLMenuElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLIElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBlockquoteElement     retval = DOMString, args = {}, exceptions = {}
      HTMLDivElement            retval = DOMString, args = {}, exceptions = {}
      HTMLParagraphElement      retval = DOMString, args = {}, exceptions = {}
      HTMLHeadingElement        retval = DOMString, args = {}, exceptions = {}
      HTMLQuoteElement          retval = DOMString, args = {}, exceptions = {}
      HTMLPreElement            retval = DOMString, args = {}, exceptions = {}
      HTMLBRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBaseFontElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFontElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLModElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAnchorElement         retval = DOMString, args = {}, exceptions = {}
      HTMLImageElement          retval = DOMString, args = {}, exceptions = {}
      HTMLObjectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLParamElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAppletElement         retval = DOMString, args = {}, exceptions = {}
      HTMLEmbedElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMapElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAreaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLScriptElement         retval = DOMString, args = {}, exceptions = {}
      HTMLTableElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTableCaptionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableColElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableSectionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableRowElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableCellElement      retval = DOMString, args = {}, exceptions = {}
      HTMLFrameSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFrameElement          retval = DOMString, args = {}, exceptions = {}
      HTMLIFrameElement         retval = DOMString, args = {}, exceptions = {}
	  HTMLOutputElement         retval = DOMString, args = {}, exceptions = {}
      XMLDocument               retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      CanvasRenderingContext2D  retval = DOMString, args = {}, exceptions = {}
      CanvasGradient            retval = DOMString, args = {}, exceptions = {}
      CanvasPattern             retval = DOMString, args = {}, exceptions = {}
      ImageData                 retval = DOMString, args = {}, exceptions = {}
      HTMLMediaElement          retval = DOMString, args = {}, exceptions = {}
      HTMLVideoElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAudioElement          retval = DOMString, args = {}, exceptions = {}
      HTMLSourceElement         retval = DOMString, args = {}, exceptions = {}
      MediaError                retval = DOMString, args = {}, exceptions = {}
      TimeRanges                retval = DOMString, args = {}, exceptions = {}
      NodeIterator              retval = DOMString, args = {}, exceptions = {}
      NodeFilter                retval = DOMString, args = {}, exceptions = {}
      TreeWalker                retval = DOMString, args = {}, exceptions = {}
      DocumentTraversal         retval = DOMString, args = {}, exceptions = {}
      HTMLDataListElement       retval = DOMString, args = {}, exceptions = {}
      ValidityState             retval = DOMString, args = {}, exceptions = {}
      HTMLTimeElement           retval = DOMString, args = {}, exceptions = {}
      Range                     retval = DOMString, args = {}, exceptions = {}
      DocumentRange             retval = DOMString, args = {}, exceptions = {}
      RangeException            retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_valueOf->fArgs) {
		DOM1_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}

static slim_bool
DOMTraversal_CheckWhatToShowFlag(TPageOutline *in_outline, slim_pix in_pix, slim_word in_show_flag)
{
	TOutlineItem *item;
	THTMLElementInfo *info;
	slim_bool found;

	item = TPageOutline_LocateItem(in_outline, in_pix);
	info = TOutlineItem_GetHTMLElementInfo(item);
	if (info == SLIM_TOKEN_HTEL__end_form) {
		TPageOutline_UnlocateItem(in_outline, in_pix);
		return slim_false;
	}
	switch (item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		found = (in_show_flag & SLIM_DOM_SHOW_ELEMENT);
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
		found = (in_show_flag & SLIM_DOM_SHOW_TEXT);
		break;
	case SLIM_OUTLINE_TYPEID_COMMENT:
		found = (in_show_flag & SLIM_DOM_SHOW_COMMENT);
		break;
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		found = (in_show_flag & SLIM_DOM_SHOW_CDATA_SECTION);
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		found = (in_show_flag & SLIM_DOM_SHOW_PROCESSING_INSTRUCTION);
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		if (in_pix == TPageOutline_Root(in_outline)) {
			found = (in_show_flag & SLIM_DOM_SHOW_DOCUMENT);
			/* TODO: DocumentType ? 
			found = (in_show_flag & SLIM_DOM_SHOW_DOCUMENT_TYPE);
			*/
		} else {
			SLIM_ASSERT(slim_false);
			found = slim_false;
		}
		break;
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
	default:
		SLIM_ASSERT(slim_false);
		found = slim_false;
		break;
	}
	TPageOutline_UnlocateItem(in_outline, in_pix);

	return found;
}

static void
DOM1_Method_DOMTraversal_PrevNext(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv, slim_int in_dir)
{
	jsFState *js;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	slim_pix window_pix, entry_pix, pix, root_pix, current_pix, prev_pix, sub_pix, ancestor_pix;
	TDOMBindEntry *entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	slim_int type, dir, pos;
	slim_word show_flag;
	slim_bool found, detached, check;
	TDOMObj obj, filter;
	jsFCellContext *ctx;

	js = sii_reint_cast(jsFState *, in_engine->fThread);
	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	outline = TNetDoc_PageOutline(netdoc);
	iTDOMObj_GetBindAndBindPixAndWindowPix(in_obj, (slim_opaque*)&bind, &entry_pix, &window_pix);

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	type = entry->fBase.fType;
	if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
		show_flag = entry->fNodeIteratorObj.fWhatToShow;
		root_pix = entry->fNodeIteratorObj.fRootPix;
		current_pix = entry->fNodeIteratorObj.fCurrentPix;
		pos = entry->fNodeIteratorObj.fPosition;
		detached = entry->fNodeIteratorObj.fIsDetached;
		filter = entry->fNodeIteratorObj.fFilter;
		entry->fNodeIteratorObj.fCheckPix = slim_pix_nil;
		sub_pix = slim_pix_nil; /* for initialize */
	} else {
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		show_flag = entry->fTreeWalkerObj.fWhatToShow;
		root_pix = entry->fTreeWalkerObj.fRootPix;
		current_pix = entry->fTreeWalkerObj.fCurrentPix;
		filter = entry->fTreeWalkerObj.fFilter;
		detached = slim_false;
		pos = SLIM_UP;	/* for initialize */
		if (TPageOutline_IsAncestorOf(outline, root_pix, current_pix)) {
			sub_pix = root_pix;
		} else {
			if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), current_pix)) {
				ancestor_pix = TPageOutline_Root(outline);
			} else {
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, outline->fUnchainRoot, current_pix) ||
							TPageOutline_IsAncestorOf(outline, outline->fDeleteRoot, current_pix));
				ancestor_pix = pix = current_pix;
				while (pix != slim_pix_nil && pix != outline->fUnchainRoot && pix != outline->fDeleteRoot) {
					ancestor_pix = pix;
					pix = TPageOutline_ParentItem(outline, pix);
				}
			}
			SLIM_ASSERT(ancestor_pix != slim_pix_nil);
			sub_pix = ancestor_pix;
		}
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);
	if (detached) {
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	prev_pix = slim_pix_nil;

	switch (in_dir) {
	case SLIM_DOM_PARENT:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		pix = TPageOutline_ParentItem(outline, current_pix);
		break;
	case SLIM_DOM_FIRST_CHILD:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		pix = TPageOutline_FirstChild(outline, current_pix);
		break;
	case SLIM_DOM_LAST_CHILD:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		pix = TPageOutline_LastChild(outline, current_pix);
		break;
	case SLIM_DOM_NEXT_SIBLING:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		prev_pix = current_pix;
		pix = TPageOutline_NextItem(outline, current_pix);
		break;
	case SLIM_DOM_PREV_SIBLING:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		prev_pix = current_pix;
		pix = TPageOutline_PrevItem(outline, current_pix);
		break;
	case SLIM_DOM_NEXT_NODE:
		TPageOutlineTraverse_Initialize(&trav, current_pix, SLIM_DOWN);
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);	/* for skip pix */
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT && pos == SLIM_LEFT) {
			/* just change dir */
			SLIM_ASSERT(pix == current_pix);
			SLIM_ASSERT(dir == SLIM_DOWN);
			check = slim_true;
			goto check_flag;
		}
		break;
	case SLIM_DOM_PREV_NODE:
		TPageOutlineTraverse_Initialize(&trav, current_pix, SLIM_UP);
		TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);	/* for skip pix */
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT && pos == SLIM_RIGHT) {
			/* just change dir */
			SLIM_ASSERT(pix == current_pix);
			SLIM_ASSERT(dir == SLIM_UP);
			check = slim_true;
			goto check_flag;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		pix = slim_pix_nil;
		break;
	}

	while (pix) {
		if (TNetDoc_IsWaitForMutation(netdoc, pix)) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
			if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP)) {
				pix = slim_pix_nil;
				break;
			}
		} else {
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			if (in_dir == SLIM_DOM_NEXT_NODE || in_dir == SLIM_DOM_PREV_NODE) {
				if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP) ||
					TPageOutlineTraverse_Visited(&trav, sub_pix, SLIM_UP)) {
					pix = slim_pix_nil;
					break;
				}
			}
			if (!TPageOutline_IsAncestorOf(outline, root_pix, pix) &&
				!TPageOutline_IsAncestorOf(outline, sub_pix, pix) &&
				!TPageOutline_IsAncestorOf(outline, current_pix, pix)) {
				/* pix is outside of root_pix. && pix is outside of current_pix. */
				pix = slim_pix_nil;
				break;
			}
		}

		switch (in_dir) {
		case SLIM_DOM_PARENT:
		case SLIM_DOM_FIRST_CHILD:
		case SLIM_DOM_LAST_CHILD:
		case SLIM_DOM_NEXT_SIBLING:
		case SLIM_DOM_PREV_SIBLING:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			check = slim_true;
			break;
		case SLIM_DOM_NEXT_NODE:
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			check = (pix != slim_pix_nil) && (pix != outline->fUnchainRoot) &&
					(pix != outline->fDeleteRoot) && (dir == SLIM_DOWN);
			break;
		case SLIM_DOM_PREV_NODE:
			TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
			check = (pix != slim_pix_nil) && (pix != outline->fUnchainRoot) &&
					(pix != outline->fDeleteRoot) && (dir == SLIM_UP);
			break;
		default:
			SLIM_ASSERT(slim_false);
			pix = slim_pix_nil;
			check = slim_false;
			break;
		}
check_flag:
		if (check) {
			found = DOMTraversal_CheckWhatToShowFlag(outline, pix, show_flag);
		} else {
			found = slim_false;
		}
		if (found) {
			if (filter == slim_nil) {
				break;
			} else {
				obj = DOMBind_CreateNodeObj(TScriptEngineClass_GetBindClass(engine_class), in_engine,
								window_pix, pix, SLIM_DOM_READWRITE, -1, slim_nil);
				if (TDOMObj_IsNil(obj)) {
					return;
				}
				entry = TDOMBind_LocateEntry(bind, entry_pix);
				if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
					entry->fNodeIteratorObj.fCheckPix = pix;
				}
				TDOMBind_UnlocateEntry(bind, entry_pix);

				jsFState_PushNumberInteger(js, in_dir);	/* Direction */
				jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, in_obj));	/* Iterator|Walker Obj */
				ctx = jsFState_NewCellContext(js);
				if (!ctx) /* error is set in jsFState_NewCellContext */
					return;
				ctx->fPix0 = pix;	/* check pix */
				jsFState_PushCellContext(js, ctx);
				jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, obj));	/* node obj */
				jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, filter));	/* filter.accept function */
				jsFState_PushNull(js);	/* this */
				jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, obj));	/* argument of filter.accept(node obj) */
				return;
			}
		}
		switch (in_dir) {
		case SLIM_DOM_PARENT:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			pix = TPageOutline_ParentItem(outline, pix);
			break;
		case SLIM_DOM_FIRST_CHILD:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			/* first child is invisible so get next pix */
			pix = TPageOutline_NextItem(outline, pix);
			break;
		case SLIM_DOM_LAST_CHILD:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			/* last child is invisible so get prev pix */
			pix = TPageOutline_PrevItem(outline, pix);
			break;
		case SLIM_DOM_NEXT_SIBLING:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			prev_pix = pix;
			pix = TPageOutline_NextItem(outline, pix);
			break;
		case SLIM_DOM_PREV_SIBLING:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			prev_pix = pix;
			pix = TPageOutline_PrevItem(outline, pix);
			break;
		case SLIM_DOM_NEXT_NODE:
		case SLIM_DOM_PREV_NODE:
			/* do nothing */
			break;
		default:
			SLIM_ASSERT(slim_false);
			pix = slim_pix_nil;
			check = slim_false;
			break;
		}
	}

	if (pix != slim_pix_nil) {
		obj = DOMBind_CreateNodeObj(TScriptEngineClass_GetBindClass(engine_class), in_engine, window_pix,
						pix, SLIM_DOM_READWRITE, -1, slim_nil);
		if (TDOMObj_IsNil(obj)) {
			return;
		}

		entry = TDOMBind_LocateEntry(bind, entry_pix);
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
			entry->fNodeIteratorObj.fCurrentPix = pix;
			if (in_dir == SLIM_DOM_NEXT_NODE) {
				entry->fNodeIteratorObj.fPosition = SLIM_RIGHT;
			} else {
				SLIM_ASSERT(in_dir == SLIM_DOM_PREV_NODE);
				entry->fNodeIteratorObj.fPosition = SLIM_LEFT;
			}
		} else {
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			entry->fTreeWalkerObj.fCurrentPix = pix;
			entry->fTreeWalkerObj.fCurrentNode = obj;
		}
		TDOMBind_UnlocateEntry(bind, entry_pix);

		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		if (filter != slim_nil &&
			(in_dir == SLIM_DOM_NEXT_SIBLING ||
			 in_dir == SLIM_DOM_PREV_SIBLING)) {
			/* filter is called when parent is a child of root */
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			SLIM_ASSERT(prev_pix != slim_pix_nil);
			pix = TPageOutline_ParentItem(outline, prev_pix);
			if (pix == slim_pix_nil || pix == root_pix ||
				!TPageOutline_IsAncestorOf(outline, root_pix, pix)) {
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
			obj = DOMBind_CreateNodeObj(TScriptEngineClass_GetBindClass(engine_class), in_engine,
							window_pix, pix, SLIM_DOM_READWRITE, -1, slim_nil);
			if (TDOMObj_IsNil(obj)) {
				return;
			}

			jsFState_PushNumberInteger(js, in_dir);	/* Direction */
			jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, in_obj));	/* Iterator|Walker Obj */
			ctx = jsFState_NewCellContext(js);
			if (!ctx) /* error is set in jsFState_NewCellContext */
				return;
			ctx->fPix0 = slim_pix_nil;	/* check pix(slim_pix_nil) */
			jsFState_PushCellContext(js, ctx);
			jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, obj));	/* node obj */
			jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, filter));	/* filter.accept function */
			jsFState_PushNull(js);	/* this */
			jsFState_PushObject(js, sii_reint_cast(jsFCellObject *, obj));	/* argument of filter.accept(node obj) */
			return;
		}
		SLIM_ASSERT(prev_pix == slim_pix_nil);
		TScriptEngine_SetReturn_null(in_engine);
	}
}

static sii_bool
jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	return jsFState_DoCall(in_js, 1);
}

static sii_bool
jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;

	v = jsFState_StackPop(in_js);
	if (!jsFValue_IsNumber(v)) {
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
		jsFState_PushValue(in_js, v);
		return jsFState_DoCall(in_js, 0);
	}
	jsFState_PushValue(in_js, v);
	return slim_true;
}

static sii_bool
jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	slim_int result, dir, type;
	jsFCellObject *node_obj;
	TDOMObj obj;
	TDOMBind *bind;
	slim_pix pix, entry_pix;
	TDOMBindEntry *entry;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_bool is_first, reject;
	jsFCellContext *ctx;

	/* Stack Image */
	/* ... */
	/* Direction:			Stack(-5) */
	/* Iterator|Walker Obj:	Stack(-4) */
	/* check pix:			Stack(-3) */
	/* Node Object:			Stack(-2) */
	/* accept result:		Stack(-1) */

	v = jsFState_StackPop(in_js);
	SLIM_ASSERT(jsFValue_IsNumber(v));
	if (jsFValue_IsNumberInteger(v)) {
		result = jsFValue_GetNumberInteger(v);
	} else {
		result = SLIM_DOM_FILTER_SKIP;
	}
	v = jsFState_StackPop(in_js);
	SLIM_ASSERT(jsFValue_IsObject(v));
	node_obj = jsFValue_GetObject(v);
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	pix = ctx->fPix0;
	v = jsFState_StackPop(in_js);
	obj = (TDOMObj)jsFValue_GetObject(v);
	v = jsFState_StackPop(in_js);
	dir = jsFValue_NumberToInt32(v);

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	if (!TDOMObj_GetNetDoc(engine_class, obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	iTDOMObj_GetBindAndBindPix(obj, (slim_opaque*)&bind, &entry_pix);
	entry = (TDOMBindEntry *)TDOMBind_LockEntry(bind, entry_pix);
	type = entry->fBase.fType;

	if (pix == slim_pix_nil) {
		/* filter is called on parent when TreeWalker::nextSibling()/previousSibling() == null */
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		SLIM_ASSERT(dir == SLIM_DOM_NEXT_SIBLING || dir == SLIM_DOM_PREV_SIBLING);
		TDOMBind_UnlockEntry(bind, entry_pix);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfNull());
	}

	is_first = slim_false;
	reject = slim_false;
	SLIM_ASSERT(pix != slim_pix_nil);
	if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
		if (pix != entry->fNodeIteratorObj.fCheckPix) {
			/* pix unchained by TDOMBind_UnchainEntry */
			SLIM_ASSERT(entry->fNodeIteratorObj.fCheckPix == slim_pix_nil);
			pix = entry->fNodeIteratorObj.fCurrentPix;
			if (dir == SLIM_DOM_NEXT_NODE) {
				is_first = (entry->fNodeIteratorObj.fPosition == SLIM_LEFT);
			} else {
				is_first = (entry->fNodeIteratorObj.fPosition == SLIM_RIGHT);
			}
		}
	}

	switch (result) {
	case SLIM_DOM_FILTER_ACCEPT:
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
			entry->fNodeIteratorObj.fCurrentPix = pix;
			if (dir == SLIM_DOM_NEXT_NODE) {
				entry->fNodeIteratorObj.fPosition = SLIM_RIGHT;
			} else if (dir == SLIM_DOM_PREV_NODE) {
				entry->fNodeIteratorObj.fPosition = SLIM_LEFT;
			} else {
				SLIM_ASSERT(slim_false);
			}
		} else {
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			entry->fTreeWalkerObj.fCurrentPix = pix;
			entry->fTreeWalkerObj.fCurrentNode = sii_down_cast(TJSObject, node_obj);
		}
		TDOMBind_UnlockEntry(bind, entry_pix);
		return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(node_obj));
	case SLIM_DOM_FILTER_REJECT:
		reject = slim_true;
		break;
	case SLIM_DOM_FILTER_SKIP:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	jsFState_PushBoolean(in_js, reject);	/* reject */
	jsFState_PushBoolean(in_js, is_first);	/* is just change dir */
	jsFState_PushNumberInteger(in_js, dir);	/* Direction */
	jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, obj));	/* Iterator|Walker Obj */
	ctx->fPix0 = pix;
	jsFState_PushCellContext(in_js, ctx);	/* check pix */
	TDOMBind_UnlockEntry(bind, entry_pix);
	return slim_true;
}

static sii_bool
jsbFBindObject_DOMMethod_DOMTraversal_Continue(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	slim_pix check_pix, pix, entry_pix, window_pix, root_pix, current_pix, prev_pix, sub_pix, ancestor_pix;
	TDOMObj filter, obj, node_obj;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	slim_int type, dir, d;
	slim_word show_flag;
	slim_bool found, check, is_first, reject;
	jsFCellContext *ctx;

	/* Stack Image */
	/* ... */
	/* reject:				Stack(-5) */
	/* is just change dir:	Stack(-4) */
	/* Direction:			Stack(-3) */
	/* Iterator|Walker Obj:	Stack(-2) */
	/* check pix:			Stack(-1) */

	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	check_pix = ctx->fPix0;
	v = jsFState_StackPop(in_js);
	obj = (TDOMObj)jsFValue_GetObject(v);
	v = jsFState_StackPop(in_js);
	d = jsFValue_NumberToInt32(v);
	v = jsFState_StackPop(in_js);
	is_first = jsFValue_IsBooleanTrue(v);
	v = jsFState_StackPop(in_js);
	reject = jsFValue_IsBooleanTrue(v);

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	if (!TDOMObj_GetNetDoc(engine_class, obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	outline = TNetDoc_PageOutline(netdoc);
	iTDOMObj_GetBindAndBindPixAndWindowPix(obj, (slim_opaque*)&bind, &entry_pix, &window_pix);

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	type = entry->fBase.fType;
	SLIM_ASSERT((type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) || (type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT));
	if (!((type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) || (type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT))) {
		TDOMBind_UnlocateEntry(bind, entry_pix);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return sii_false;
	}

	if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
		SLIM_ASSERT(!entry->fNodeIteratorObj.fIsDetached);
		show_flag = entry->fNodeIteratorObj.fWhatToShow;
		root_pix = entry->fNodeIteratorObj.fRootPix;
		filter = entry->fNodeIteratorObj.fFilter;
		current_pix = entry->fNodeIteratorObj.fCurrentPix;
		entry->fNodeIteratorObj.fCheckPix = slim_pix_nil;
		sub_pix = slim_pix_nil; /* for initialize */
	} else {
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		show_flag = entry->fTreeWalkerObj.fWhatToShow;
		root_pix = entry->fTreeWalkerObj.fRootPix;
		filter = entry->fTreeWalkerObj.fFilter;
		current_pix = entry->fTreeWalkerObj.fCurrentPix;
		if (TPageOutline_IsAncestorOf(outline, root_pix, current_pix)) {
			sub_pix = root_pix;
		} else {
			if (TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), current_pix)) {
				ancestor_pix = TPageOutline_Root(outline);
			} else {
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, outline->fUnchainRoot, current_pix) ||
							TPageOutline_IsAncestorOf(outline, outline->fDeleteRoot, current_pix));
				ancestor_pix = pix = current_pix;
				while (pix != slim_pix_nil && pix != outline->fUnchainRoot && pix != outline->fDeleteRoot) {
					ancestor_pix = pix;
					pix = TPageOutline_ParentItem(outline, pix);
				}
			}
			SLIM_ASSERT(ancestor_pix != slim_pix_nil);
			sub_pix = ancestor_pix;
		}
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);

	/* for initialize pix */
	pix = check_pix;
	switch (d) {
	case SLIM_DOM_PARENT:
	case SLIM_DOM_FIRST_CHILD:
	case SLIM_DOM_NEXT_SIBLING:
	case SLIM_DOM_LAST_CHILD:
	case SLIM_DOM_PREV_SIBLING:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		break;
	case SLIM_DOM_NEXT_NODE:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT || type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		TPageOutlineTraverse_Initialize(&trav, check_pix, SLIM_DOWN);
		if ((type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT && !is_first) ||
			type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT) {
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);	/* for skip check_pix */
		}
		break;
	case SLIM_DOM_PREV_NODE:
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT || type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		TPageOutlineTraverse_Initialize(&trav, check_pix, SLIM_UP);
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT && !is_first ||
			type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT) {
			TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);	/* for skip check_pix */
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		pix = slim_pix_nil;
		break;
	}

	prev_pix = slim_pix_nil;
	while (pix){
		if (TNetDoc_IsWaitForMutation(netdoc, pix)) {
			jsFState_PushBoolean(in_js, reject);	/* reject */
			jsFState_PushBoolean(in_js, slim_false);	/* is just change dir */
			jsFState_PushNumberInteger(in_js, d);	/* Direction */
			jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, obj));	/* Iterator|Walker Obj */
			ctx->fPix0 = pix;	/* check pix */
			jsFState_PushCellContext(in_js, ctx);
			jsFState_DoJumpRel(in_js, 0); /* [loom] try again */
			in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
			return slim_true;
		}
		if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
			if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP)) {
				pix = slim_pix_nil;
				break;
			}
		} else {
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			if (d == SLIM_DOM_NEXT_NODE || d == SLIM_DOM_PREV_NODE) {
				if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP) ||
					TPageOutlineTraverse_Visited(&trav, sub_pix, SLIM_UP)) {
					pix = slim_pix_nil;
					break;
				}
			}
			if (!TPageOutline_IsAncestorOf(outline, root_pix, pix) &&
				!TPageOutline_IsAncestorOf(outline, sub_pix, pix) &&
				!TPageOutline_IsAncestorOf(outline, current_pix, pix)) {
				/* pix is outside of root_pix. && pix is outside of current_pix. */
				pix = slim_pix_nil;
				break;
			}
		}

		switch (d) {
		case SLIM_DOM_PARENT:
			pix = TPageOutline_ParentItem(outline, pix);
			check = (pix != slim_pix_nil);
			break;
		case SLIM_DOM_FIRST_CHILD:
			/* first child is invisible so get next pix */
			pix = TPageOutline_NextItem(outline, pix);
			check = (pix != slim_pix_nil);
			break;
		case SLIM_DOM_LAST_CHILD:
			/* last child is invisible so get prev pix */
			pix = TPageOutline_PrevItem(outline, pix);
			check = (pix != slim_pix_nil);
			break;
		case SLIM_DOM_NEXT_SIBLING:
			prev_pix = pix;
			pix = TPageOutline_NextItem(outline, pix);
			check = (pix != slim_pix_nil);
			break;
		case SLIM_DOM_PREV_SIBLING:
			prev_pix = pix;
			pix = TPageOutline_PrevItem(outline, pix);
			check = (pix != slim_pix_nil);
			break;
		case SLIM_DOM_NEXT_NODE:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT || type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			check = (pix != slim_pix_nil) && (dir == SLIM_DOWN);
			break;
		case SLIM_DOM_PREV_NODE:
			SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT || type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
			TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
			check = (pix != slim_pix_nil) && (dir == SLIM_UP);
			break;
		default:
			SLIM_ASSERT(slim_false);
			pix = slim_pix_nil;
			check = slim_false;
			break;
		}

		if (type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT) {
			if (reject && TPageOutline_IsAncestorOf(outline, check_pix, pix)) {
				/* continue next pix */
				check = slim_false;
			}
		}

		if (check) {
			found = DOMTraversal_CheckWhatToShowFlag(outline, pix, show_flag);
			if (found) {
				SLIM_ASSERT(filter);
				node_obj = DOMBind_CreateNodeObj(TScriptEngineClass_GetBindClass(engine_class), engine,
									window_pix, pix, SLIM_DOM_READWRITE, -1, slim_nil);
				if (TDOMObj_IsNil(node_obj)) {
					jsFState_SetLastError(in_js, jsFState_E_FATAL);
					return slim_false;
				}
				entry = TDOMBind_LocateEntry(bind, entry_pix);
				if (type == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
					entry->fNodeIteratorObj.fCheckPix = pix;
				}
				TDOMBind_UnlocateEntry(bind, entry_pix);

				jsFState_PushNumberInteger(in_js, d);	/* Direction */
				jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, obj));	/* Iterator|Walker Obj */
				ctx->fPix0 = pix;	/* check pix */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, node_obj));	/* node obj */
				jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, filter));	/* filter.accept function */
				jsFState_PushNull(in_js);	/* this */
				jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, node_obj));	/* argument of filter.accept(node obj) */
				return jsFState_DoJumpRel(in_js, -3);
			}
		}
	}
	SLIM_ASSERT(pix == slim_pix_nil);
	if (d == SLIM_DOM_NEXT_SIBLING) {
		/* filter is called when parent is a child of root */
		SLIM_ASSERT(filter);
		SLIM_ASSERT(type == SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT);
		SLIM_ASSERT(prev_pix != slim_pix_nil);
		pix = TPageOutline_ParentItem(outline, prev_pix);
		if (pix == slim_pix_nil || pix == root_pix ||
			!TPageOutline_IsAncestorOf(outline, root_pix, pix)) {
			return jsFState_DoReturn(in_js, jsFValue_ValueOfNull());
		}
		node_obj = DOMBind_CreateNodeObj(TScriptEngineClass_GetBindClass(engine_class), engine,
							window_pix, pix, SLIM_DOM_READWRITE, -1, slim_nil);
		if (TDOMObj_IsNil(node_obj)) {
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}

		jsFState_PushNumberInteger(in_js, d);	/* Direction */
		jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, obj));	/* Iterator|Walker Obj */
		ctx->fPix0 = slim_pix_nil;	/* check pix(slim_pix_nil) */
		jsFState_PushCellContext(in_js, ctx);
		jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, node_obj));	/* node obj */
		jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, filter));	/* filter.accept function */
		jsFState_PushNull(in_js);	/* this */
		jsFState_PushObject(in_js, sii_reint_cast(jsFCellObject *, node_obj));	/* argument of filter.accept(node obj) */
		return jsFState_DoJumpRel(in_js, -3);
	}
	SLIM_ASSERT(prev_pix == slim_pix_nil);
	return jsFState_DoReturn(in_js, jsFValue_ValueOfNull());
}

void
DOM1_Method_acceptNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_acceptNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method acceptNode()"));
    /*
      NodeFilter                retval = short, args = {in Node n}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_acceptNode->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "acceptNode()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "acceptNode()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}

void
DOM1_Method_createNodeIterator(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMValue value;
	slim_int err, what_show, iftype;
	slim_bool ok, expand;
	TDOMObj root, filter, iterator;
	TNetDoc *root_netdoc;
	slim_pix root_tree_pix;
	TDOMBindNodeIteratorObjEntry entry;
	TDOMBindClass *bind_class;

    SLIM_ENTER(DOM1_Method_createNodeIterator);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createNodeIterator()"));
    /*
      DocumentTraversal         retval = NodeIterator, args = {in Node root, in unsigned long whatToShow, in NodeFilter filter, in boolean entityReferenceExpansion}, exceptions = {DOMException}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createNodeIterator->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createNodeIterator()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	err = TDOMArgs_GetDOMObj(in_argv, 0, &root);
	if (err != SLIM_E_OK || !root) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	ok = TDOMArgs_ToNumber(in_engine, in_argv, 1, &what_show);
	if (!ok) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 2, &value);
	if (TDOMValue_IsNull(&value)) {
		filter = TDOMObj_Nil;
	} else if (!TDOMValue_IsObj(&value)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	} else {
		filter = TDOMValue_GetObj(&value);
	}

	expand = TDOMArgs_ToBoolean(in_engine, in_argv, 3);

	if (!TDOMObj_GetNodePix(engine_class, root, &root_netdoc, &root_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fCurrentPix = root_tree_pix;
	entry.fCheckPix = slim_pix_nil;
	entry.fExpandEntity = expand;
	entry.fFilter = filter;
	entry.fIsDetached = slim_false;
	entry.fPosition = SLIM_LEFT;
	entry.fRoot = root;
	entry.fRootPix = root_tree_pix;
	entry.fWhatToShow = what_show;

	iterator = TDOMBind_CreateBind(TDOMObj_GetBind(engine_class, root), in_engine, (TDOMBindEntry*)&entry,
					TDOMObj_GetWindowPix(engine_class, root), sizeof(TDOMBindNodeIteratorObjEntry), SLIM_DOM1_IF_NodeIterator, slim_nil);
	if (iterator) {
		TScriptEngine_SetReturn_obj(in_engine, iterator);
		return;
	}
}

void
DOM1_Method_createTreeWalker(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMValue value;
	slim_int err, what_show, iftype;
	slim_bool ok, expand;
	TDOMObj root, filter, walker;
	TNetDoc *root_netdoc;
	slim_pix root_tree_pix;
	TDOMBindTreeWalkerObjEntry entry;
	TDOMBindClass *bind_class;

    SLIM_ENTER(DOM1_Method_createTreeWalker);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTreeWalker()"));
    /*
      DocumentTraversal         retval = TreeWalker, args = {in Node root, in unsigned long whatToShow, in NodeFilter filter, in boolean entityReferenceExpansion}, exceptions = {DOMException}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createTreeWalker->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createTreeWalker()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	err = TDOMArgs_GetDOMObj(in_argv, 0, &root);
	if (err != SLIM_E_OK || !root) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	ok = TDOMArgs_ToNumber(in_engine, in_argv, 1, &what_show);
	if (!ok) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 2, &value);
	if (TDOMValue_IsNull(&value)) {
		filter = TDOMObj_Nil;
	} else if (!TDOMValue_IsObj(&value)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	} else {
		filter = TDOMValue_GetObj(&value);
	}

	expand = TDOMArgs_ToBoolean(in_engine, in_argv, 3);

	if (!TDOMObj_GetNodePix(engine_class, root, &root_netdoc, &root_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fBase.fFlag = SLIM_FLAG_NONE;
	entry.fRootPix = root_tree_pix;
	entry.fCurrentPix = root_tree_pix;
	entry.fExpandEntity = expand;
	entry.fFilter = filter;
	entry.fRoot = entry.fCurrentNode = root;
	entry.fWhatToShow = what_show;

	walker = TDOMBind_CreateBind(TDOMObj_GetBind(engine_class, root), in_engine, (TDOMBindEntry*)&entry,
					TDOMObj_GetWindowPix(engine_class, root), sizeof(TDOMBindTreeWalkerObjEntry),
					SLIM_DOM1_IF_TreeWalker, slim_nil);
	if (walker) {
		TScriptEngine_SetReturn_obj(in_engine, walker);
		return;
	}
}

void
DOM1_Method_deleteContents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	jsFState *js;
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, start_cont, end_cont, start_pix, end_pix;
	TDOMBindRangeObjEntry *entry;
	slim_bool detached, skip_start;
	slim_int err, start_offset, end_offset, type_id, start_dir, end_dir, len;
	slim_opaque start_bound, end_bound;
	TInvokerInfo invoker;
	jsFCellContext *ctx;

    SLIM_ENTER(DOM1_Method_deleteContents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteContents()"));
    /*
      Range                     retval = void, args = {}, exceptions = {DOMException}
    */

	js = sii_reint_cast(jsFState *, in_engine->fThread);
	engine_class = TScriptEngine_Class(in_engine);

	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_Range) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		return;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT);
	detached = entry->fInvoker == SLIM_DOMRANGE_METHOD_DETACH;
	start_cont = entry->fStartContainer;
	start_offset = entry->fStartOffset;
	start_bound = entry->fStartBound;
	end_cont = entry->fEndContainer;
	end_offset = entry->fEndOffset;
	end_bound = entry->fEndBound;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	if (detached) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

	skip_start = slim_false;
	type_id = TPageOutline_ItemTypeID(outline, start_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		start_pix = (slim_pix)start_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		start_pix = slim_pix_nil;
		len = SLIM_INT_MAX;
		if (start_cont == end_cont) {
			len = end_offset - start_offset;
		} else {
			skip_start = slim_true;
		}
		err = DOMUtil_ReplaceTextData(bind, netdoc, start_cont, start_offset, len, slim_nil, 0, &invoker);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	type_id = TPageOutline_ItemTypeID(outline, end_cont);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ROOT:
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		end_pix = (slim_pix)end_bound;
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		end_pix = slim_pix_nil;
		if (!(start_cont == end_cont)) {
			err = DOMUtil_ReplaceTextData(bind, netdoc, end_cont, 0, end_offset, slim_nil, 0, &invoker);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_NOMEM);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		break;
	case SLIM_OUTLINE_TYPEID_PI:
	default:
		SLIM_ASSERT(slim_false);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	start_dir = end_dir = SLIM_DOWN;
	if (start_pix == slim_pix_nil) {
		start_pix = start_cont;
		start_dir = SLIM_UP;
	}
	if (end_pix == slim_pix_nil) {
		end_pix = end_cont;
		end_dir = SLIM_UP;
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* collapse pix:	fPix2     */
	/* collapse end:	fBool2    */
	/* collapse start:	fBool1    */
	/* skip start:		fBool0    */
	/* end dir:			fInt1     */
	/* end pix:			fPix1     */
	/* start dir:		fInt0     */
	/* start pix:		fPix0     */
	ctx = jsFState_NewCellContext(js);
	if (!ctx) /* error is set in jsFState_NewCellContext */
		return;
	ctx->fPix0 = start_pix;	/* start pix */
	ctx->fInt0 = start_dir;	/* start dir */
	ctx->fPix1 = end_pix;	/* end pix */
	ctx->fInt1 = end_dir;	/* end dir */
	ctx->fBool0 = skip_start;	/* skip start */
	ctx->fBool1 = slim_false;	/* collapse start */
	ctx->fBool2 = slim_false;	/* collapse end */
	ctx->fPix2 = slim_pix_nil;	/* collapse pix */
	jsFState_PushCellContext(js, ctx);
	return;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_deleteContents1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix start_pix, end_pix, prev_pix, pix, collapse_pix;
	slim_int start_dir, end_dir, cmp, dir, prev_dir, err;
	TDOMObj range_obj;
	slim_bool skip_start, collapse_end, partially_selected, collapse_start;
	TPageOutlineTraverse trav;
	TInvokerInfo invoker;
	jsFCellContext *ctx;

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* Context Image */
	/* collapse pix:	fPix2     */
	/* collapse end:	fBool2    */
	/* collapse start:	fBool1    */
	/* skip start:		fBool0    */
	/* end dir:			fInt1     */
	/* end pix:			fPix1     */
	/* start dir:		fInt0     */
	/* start pix:		fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	collapse_pix = ctx->fPix2;
	collapse_end = ctx->fBool2;
	collapse_start = ctx->fBool1;
	skip_start = ctx->fBool0;
	end_dir = ctx->fInt1;
	end_pix = ctx->fPix1;
	start_dir = ctx->fInt0;
	start_pix = ctx->fPix0;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TScriptEngine_DetermineInvoker(engine, range_obj, &invoker);
	
	TPageOutlineTraverse_Initialize(&trav, start_pix, start_dir);
	if (skip_start) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	}
	TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
	while (pix != slim_pix_nil) {
		prev_pix = pix;
		prev_dir = dir;
		if (TPageOutlineTraverse_Visited(&trav, end_pix, end_dir))
			break;
		if (dir == SLIM_DOWN) {
			if (pix == end_pix) {
				/* for check end_cont is text node */
				slim_bool is_str;
				slim_int type_id;

				is_str = slim_false;
				type_id = TPageOutline_ItemTypeID(outline, pix);
				switch (type_id) {
				case SLIM_OUTLINE_TYPEID_ROOT:
				case SLIM_OUTLINE_TYPEID_ELEMENT:
				case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
					break;
				case SLIM_OUTLINE_TYPEID_COMMENT:
				case SLIM_OUTLINE_TYPEID_CDATASECTION:
				case SLIM_OUTLINE_TYPEID_TEXT:
					is_str = slim_true;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				if (is_str) {
					SLIM_ASSERT(end_dir == SLIM_UP);
					break;
				}
			}
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_UP, end_pix, end_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING || cmp == SLIM_NODE_CMP_EQUAL) {
				partially_selected = slim_true;
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, end_pix));
				if (!collapse_end) {
					collapse_pix = pix;
					collapse_end = slim_true;
				}
			} else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING);
				partially_selected = slim_false;
				trav.fDirection = SLIM_UP;
			}
		} else {
			SLIM_ASSERT(dir == SLIM_UP);
			cmp = TPageOutline_NodeCmp(outline, pix, SLIM_DOWN, start_pix, start_dir);
			if (cmp == SLIM_NODE_CMP_FOLLOWING) {
				SLIM_ASSERT(slim_false);
				partially_selected = slim_false;
			} else {
				SLIM_ASSERT(cmp == SLIM_NODE_CMP_PRECEDING || cmp == SLIM_NODE_CMP_EQUAL);
				partially_selected = slim_true;
				SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, pix, start_pix));
				collapse_start = slim_true;
				collapse_pix = pix;
			}
		}

		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);

		if (!partially_selected) {
			err = TNetDoc_RemoveChildNode(netdoc, TPageOutline_ParentItem(outline, prev_pix), prev_pix, prev_pix, &invoker);
			if (err == SLIM_E_WOULDBLOCK) {
				SLIM_DP(("wouldblock Range.deleteContents() in jsbFBindObject_DOMMethod_DOMRange_deleteContents1"));
				/* Stack Image */
				/* ... */
				/* context  obj:	Stack(-1) */
				/* ... */
				/* Context Image */
				/* collapse pix:	fPix2     */
				/* collapse end:	fBool2    */
				/* collapse start:	fBool1    */
				/* skip start:		fBool0    */
				/* end dir:			fInt1     */
				/* end pix:			fPix1     */
				/* start dir:		fInt0     */
				/* start pix:		fPix0     */
				ctx->fPix0 = prev_pix;	/* start pix */
				ctx->fInt0 = prev_dir;	/* start dir */
				ctx->fPix1 = end_pix;	/* end pix */
				ctx->fInt1 = end_dir;	/* end dir */
				ctx->fBool0 = slim_false;	/* skip start */
				ctx->fBool1 = collapse_start;	/* collapse start */
				ctx->fBool2 = collapse_end;	/* collapse end */
				ctx->fPix2 = collapse_pix;	/* collapse pix */
				jsFState_PushCellContext(in_js, ctx);
				jsFState_DoJumpRel(in_js, 0);
				in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
				return slim_true;
			} else if (err != SLIM_E_OK) {
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
			/* start_pix and start_dir may be changed. */
			err = DOMUtil_DOMRange_GetParam(engine_class, range_obj, outline, &start_pix, &start_dir, slim_nil, &end_pix, &end_dir);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(slim_false);
				jsFState_SetLastError(in_js, jsFState_E_FATAL);
				return slim_false;
			}
		}
	}

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* collapse end:	fBool1    */
	/* collapse start:	fBool0    */
	/* collapse pix:	fPix0     */
	ctx->fPix0 = collapse_pix;	/* collapse pix */
	ctx->fBool0 = collapse_start;	/* collapse start */
	ctx->fBool1 = collapse_end;	/* collapse end */
	jsFState_PushCellContext(in_js, ctx);

	return slim_true;
}

static slim_bool
jsbFBindObject_DOMMethod_DOMRange_deleteContents2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;
	TScriptEngine engine;
	TScriptEngineClass *engine_class;
	jsFCellObject *err_obj;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TDOMBind *bind;
	slim_pix entry_pix, pix, collapse_pix;
	TDOMBindRangeObjEntry *entry;
	slim_int type_id, collapse_offset;
	TDOMObj range_obj;
	slim_bool collapse_end, collapse_start;
	jsFCellContext *ctx;

	/* collapse */

	/* Stack Image */
	/* ... */
	/* context  obj:	Stack(-1) */
	/* ... */
	/* collapse end:	fBool1    */
	/* collapse start:	fBool0    */
	/* collapse pix:	fPix0     */
	v = jsFState_StackPop(in_js);
	ctx = jsFValue_GetCellContext(v);
	collapse_end = ctx->fBool1;
	collapse_start = ctx->fBool0;
	collapse_pix = ctx->fPix0;

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	engine_class = TScriptEngine_Class(engine);

	range_obj = DOMUtil_GetDOMObj(engine, in_this);
	if (range_obj == TDOMObj_Nil || TDOMObj_GetInterface(engine_class, range_obj) != SLIM_DOM1_IF_Range) {
		err_obj = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
		if (!err_obj) {
			return sii_false;
		}
		jsFState_PushObject(in_js, err_obj);
		return sii_false;
	}
	
	if (!TDOMObj_GetNetDoc(engine_class, range_obj, &netdoc)) {
		SLIM_ASSERT(slim_false);
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}
	outline = TNetDoc_PageOutline(netdoc);

	TDOMObj_GetBindAndBindPix(engine_class, range_obj, &bind, &entry_pix);

	entry = (TDOMBindRangeObjEntry *)TDOMBind_LocateEntry(bind, entry_pix);
	if (collapse_pix != slim_pix_nil) {
#ifdef SLIM_CONFIG_LOOM_DEBUG
		type_id = TPageOutline_ItemTypeID(outline, collapse_pix);
		SLIM_ASSERT(type_id == SLIM_OUTLINE_TYPEID_ELEMENT ||
					type_id == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT);
#endif /* SLIM_CONFIG_LOOM_DEBUG */
		pix = TPageOutline_ParentItem(outline, collapse_pix);
		entry->fStartContainer = entry->fEndContainer = pix;

		pix = TPageOutline_FirstChild(outline, pix);
		collapse_offset = 0;
		while (pix != slim_nil) {
			if (pix == collapse_pix) {
				break;
			}
			pix = TPageOutline_NextItem(outline, pix);
			collapse_offset++;
		}
		if (collapse_end) {
			entry->fStartOffset = entry->fEndOffset = collapse_offset;
			entry->fStartBound = entry->fEndBound = (slim_opaque)collapse_pix;
		} else if (collapse_start) {
			entry->fStartOffset = entry->fEndOffset = collapse_offset + 1;
			entry->fStartBound = entry->fEndBound = (slim_opaque)TPageOutline_NextItem(outline, collapse_pix);
		}
	} else {
		SLIM_ASSERT(!collapse_start && !collapse_end);
		type_id = TPageOutline_ItemTypeID(outline, entry->fStartContainer);
		switch (type_id) {
		case SLIM_OUTLINE_TYPEID_ROOT:
		case SLIM_OUTLINE_TYPEID_ELEMENT:
		case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
			pix = TPageOutline_FirstChild(outline, entry->fStartContainer);
			collapse_offset = 0;
			while (pix != slim_nil) {
				if (collapse_offset == entry->fStartOffset) {
					break;
				}
				pix = TPageOutline_NextItem(outline, pix);
				collapse_offset++;
			}
			entry->fStartBound = (slim_opaque)pix;
			break;
		case SLIM_OUTLINE_TYPEID_TEXT:
		case SLIM_OUTLINE_TYPEID_COMMENT:
		case SLIM_OUTLINE_TYPEID_CDATASECTION:
			if (entry->fStartContainer == entry->fEndContainer) {
				break;
			}
			/*
			 * <a>xxxx<b>yyyy</b>zzzz</a>
			 *     |<--- range --->|
			 *
			 * <a>xxzz</a>
			 *      |
			 * collapse position
			 * startContainer = <a> startOffset = 1
			 */
			pix = TPageOutline_ParentItem(outline, entry->fStartContainer);
			pix = TPageOutline_FirstChild(outline, pix);
			collapse_offset = 0;
			while (pix != slim_nil) {
				if (pix == entry->fStartContainer) {
					break;
				}
				pix = TPageOutline_NextItem(outline, pix);
				collapse_offset++;
			}
			collapse_offset++;
			entry->fStartOffset = collapse_offset;
			entry->fStartBound = (slim_opaque)TPageOutline_NextItem(outline, entry->fStartContainer);
			entry->fStartContainer = TPageOutline_ParentItem(outline, entry->fStartContainer);
			break;
		case SLIM_OUTLINE_TYPEID_PI:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		entry->fEndContainer = entry->fStartContainer;
		entry->fEndOffset = entry->fStartOffset;
		entry->fEndBound = entry->fStartBound;
	}
	TDOMBind_UnlocateEntry(bind, entry_pix);

	return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

void
DOM1_Method_detach(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMBind *bind;
	slim_pix pix;
	TDOMBindEntry *entry;

    SLIM_ENTER(DOM1_Method_detach);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method detach()"));
    /*
      NodeIterator              retval = void, args = {}, exceptions = {}
      Range                     retval = void, args = {}, exceptions = {DOMException}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_detach->fArgs);

	iTDOMObj_GetBindAndBindPix(in_obj, (slim_opaque*)&bind, &pix);
	entry = TDOMBind_LocateEntry(bind, pix);
	if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT) {
		entry->fNodeIteratorObj.fIsDetached = slim_true;
	} else if (entry->fBase.fType == SLIM_DOM_BIND_TYPE_RANGE_OBJECT) {
		if (entry->fRangeObj.fInvoker == SLIM_DOMRANGE_METHOD_DETACH) {
			TDOMBind_UnlocateEntry(bind, pix);
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		} else {
			entry->fRangeObj.fInvoker = SLIM_DOMRANGE_METHOD_DETACH;
		}
	}
	TDOMBind_UnlocateEntry(bind, pix);

	TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_firstChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_firstChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method firstChild()"));
    /*
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_firstChild->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_FIRST_CHILD);
}

void
DOM1_Method_lastChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_lastChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method lastChild()"));
    /*
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_lastChild->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_LAST_CHILD);
}

void
DOM1_Method_nextNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_nextNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method nextNode()"));
    /*
      NodeIterator              retval = Node, args = {}, exceptions = {DOMException}
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_nextNode->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_NEXT_NODE);
}

void
DOM1_Method_nextSibling(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_nextSibling);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method nextSibling()"));
    /*
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_nextSibling->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_NEXT_SIBLING);
}

void
DOM1_Method_parentNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_parentNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method parentNode()"));
    /*
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_parentNode->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_PARENT);
}

void
DOM1_Method_previousNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_previousNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method previousNode()"));
    /*
      NodeIterator              retval = Node, args = {}, exceptions = {DOMException}
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_previousNode->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_PREV_NODE);
}

void
DOM1_Method_previousSibling(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_previousSibling);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method previousSibling()"));
    /*
      TreeWalker                retval = Node, args = {}, exceptions = {}
    */

    SLIM_ASSERT(TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_previousSibling->fArgs);

	DOM1_Method_DOMTraversal_PrevNext(in_engine, in_obj, in_function, in_argv, SLIM_DOM_PREV_SIBLING);
}

SII_ROM jsbFNativeFunctionProc DOM1__method__acceptNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__addColorStop__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__addEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__appendChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__appendData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__arc__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToBooleanProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__arcTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__attachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__beginPath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__bezierCurveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__canPlayType__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__clearRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__clip__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__cloneContents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__cloneNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__cloneRange__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__closePath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__collapse__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__compareBoundaryPoints__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__compareDocumentPosition__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__contains__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createCDATASection__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createComment__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocument__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocumentFragment__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocumentType__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createElement__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createElementNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createEntityReference__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createLinearGradient__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createNodeIterator__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_JustPushProgressive2,
	DOMUtil_ToBooleanProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createPattern__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createProcessingInstruction__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createRadialGradient__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createRange__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createTextNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createTreeWalker__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_JustPushProgressive2,
	DOMUtil_ToBooleanProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteContents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMRange_deleteContents1,
	jsbFBindObject_DOMMethod_DOMRange_deleteContents2
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__detach__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__detachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__dispatchEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__drawImage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	DOMUtil_ToNumberProgressive6,
	DOMUtil_ToNumberProgressive7,
	DOMUtil_ToNumberProgressive8,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__end__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__extractContents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMRange_extractContents1,
	jsbFBindObject_DOMMethod_DOMRange_extractContents2,
	jsbFBindObject_DOMMethod_DOMRange_extractContents3,
	jsbFBindObject_DOMMethod_DOMRange_extractContents4,
	jsbFBindObject_DOMMethod_DOMRange_extractContents5,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__fill__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__fillRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__fillText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__firstChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNodeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getContext__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByTagName__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByTagNameNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getImageData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttributes__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasChildNodes__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasFeature__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasFocus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__importNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToBooleanProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertBefore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMRange_insertNode1,
	jsbFBindObject_DOMMethod_DOMRange_insertNode2,
	jsbFBindObject_DOMMethod_DOMRange_insertNode3,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__isPointInPath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getVolume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__unselectComponent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__bindToCurrentChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__createChannelObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_ToNumberProgressive3,
		DOMUtil_ToNumberProgressive4,
		DOMUtil_ToStringProgressive5,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__createFilteredList__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToBooleanProgressive0,
		DOMUtil_ToNumberProgressive1,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getBlockUnrated__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getChannelConfig__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getComponents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getCurrentActiveComponents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getDownloads__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getOwnerApplication__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__hasCapability__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__nextChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__pause__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__prevChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__queue__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__recordNow__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__registerDownload__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__registerDownloadURL__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__release__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__resume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__seek__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__selectComponent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__sendDRMMessage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__sendContentPurchaseMessage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0, /* Message number 8bit wraps 255 to 0(sec M.2.2 of CI+[13] that maps to message_nb in SAS_async_msg())*/
	DOMUtil_ToStringProgressive1, /* Message bytes as defined in section M.2.2 of CI Plus [13] that map to message_byte() in SAS_async_msg().
								     This shall be encoded in hexadecimal, for example: "0A10B81033" (for a message 5 bytes long). */
	DOMUtil_ToStringProgressive2, /* URN indicating the CASystemID to send the message to, as defined in clause 11.4.2.1. */
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToStringProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setFullScreen__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setSource__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setSpeed__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setVolume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__stop__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__stopRecording__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__stopTimeshift__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__isSupported__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__item__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__lastChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__lineTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__load__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__moveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__namedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__nextNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__previous__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__next__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getSinkProtocolInfo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__nextSibling__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__normalize__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__parentNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__addStreamEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__play__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__removeStreamEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__previousNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__previousSibling__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__putImageData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__quadraticCurveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__rect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__removeEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__replaceChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__replaceData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__restore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__rotate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__save__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__scale__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__scrollIntoView__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__selectNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__selectNodeContents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNodeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setEnd__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setEndAfter__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setEndBefore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setStart__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setStartAfter__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setStartBefore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setTransform__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__splitText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__start__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__stroke__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__setTransportStateVariables__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getTransportStateVariables__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__strokeRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__substringData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__surroundContents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents1,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents2,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents3,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents4,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents5,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents6,
	jsbFBindObject_DOMMethod_DOMRange_surroundContents7,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__tags__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__toDataURL__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__transform__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__translate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
	jsbFBindObject_DOMMethod_DOMTrabersal_CallAcceptNode,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResultToNumber,
	jsbFBindObject_DOMMethod_DOMTrabersal_AcceptNodeResult,
	jsbFBindObject_DOMMethod_DOMTraversal_Continue,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

