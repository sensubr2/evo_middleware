/*
	loom_dom_external.c
	Copyright(c) 2007-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL

/* Ugh!: default implementation */

static slim_int
ExternalBind_NotifyNew(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata)
{
	SLIM_DP(("ExternalBind::create external binding."));
	return SLIM_E_OK;
}

static void
ExternalBind_NotifyDelete(slim_opaque in_userdata)
{
	SLIM_DP(("ExternalBind::delete external binding."));
}

void 
TDOMBindExternalInterface_Initialize(TDOMBindExternalInterface *in_external_if)
{
	in_external_if->fNotifyNewProc = ExternalBind_NotifyNew;
	in_external_if->fNotifyDeleteProc = ExternalBind_NotifyDelete;
	in_external_if->fAddFavoriteProc = slim_nil;
}

void
DOMBind_SetExternalInterface(TDOMBindClass *in_class, TDOMBindExternalInterface *in_external_if)
{
	slim_memcpy(&in_class->fExternalIF, in_external_if, sizeof(TDOMBindExternalInterface));
}

slim_bool
TDOMBind_CreateExternalObj(TDOMBind *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val)
{
	slim_pix window_pix;
	TDOMBindEntry dummy;
	TDOMBindExternalObjEntry *entry;
	TDOMObj external_obj;
	slim_int result;
	slim_pix entry_pix;
	TScriptEngineClass *engine_class;

	engine_class = TDOMBind_ScriptEngineClass(self);

	dummy.fBase.fType = SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT;
	dummy.fBase.fFlag = SLIM_DOM_READWRITE;
	dummy.fBase.fObj = TDOMObj_Nil;
	dummy.fExternalObj.fWindowPix = in_window_pix;

	external_obj = TDOMBind_FindBind(self, &dummy);
	if (external_obj) {
		TDOMValue_SetObj(out_val, engine_class, external_obj);
		return slim_true;
	}

	/* allocate new script object, DOM binding object and register binding table */
	external_obj = TDOMBind_CreateBind(self, in_engine, &dummy, in_window_pix,
				sizeof(TDOMBindExternalObjEntry), SLIM_DOM0_IF_External, out_val);

	if (TDOMObj_IsNil(external_obj))
		return slim_false;

	entry_pix = TDOMObj_GetBindPix(engine_class, external_obj);
	entry = (TDOMBindExternalObjEntry *)TDOMBind_LockEntry(self, entry_pix);
	entry->fExternalIF = &self->fClass->fExternalIF;
	entry->fFlag = SLIM_FLAG_NONE;
	entry->fUserData = slim_nil; /* for safety */
	SLIM_ASSERT(entry->fExternalIF->fNotifyNewProc);
	result = (*entry->fExternalIF->fNotifyNewProc)(self->fClass->fBrowser, self->fSelfPane, &entry->fUserData);
	if (result != SLIM_E_OK) {
		external_obj = entry->fBase.fObj;
		window_pix = entry->fWindowPix;
		TDOMBind_UnlockEntry(self, entry_pix);
		TDOMBind_RemoveHash(self, entry_pix);
		TDOMBind_RemoveEntry(self, entry_pix);

		TDOMObj_ResetClass(self->fScriptEngineClass, external_obj, slim_false);
		DOMBind_DeleteDOMBindWindow(self->fClass, window_pix);
		TScriptEngine_SetMemoryError(in_engine);
		if(out_val)		/* if error, reset out_val */
			TDOMValue_SetUndefined(out_val);
		return slim_false;
	}
	TDOMBind_UnlockEntry(self, entry_pix);

	return slim_true;
}

/* TDOMBindExternalObjEntry */
void
TDOMBindExternalObjEntry_Delete(TDOMBindExternalObjEntry *self, TDOMBind *in_bind)
{
	DOMBindExternal_NotifyDeleteProc delete_proc;
	slim_opaque userdata;

	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);
	delete_proc = self->fExternalIF->fNotifyDeleteProc;
	userdata = self->fUserData;

	SLIM_ASSERT(delete_proc);
	(*delete_proc)(userdata);
	
	if (self->fWindowPix != slim_pix_nil)
		DOMBind_DeleteDOMBindWindow(in_bind->fClass, self->fWindowPix);
}

void 
TDOMBindExternalObjEntry_AddFavorite(TDOMBindExternalObjEntry *self, slim_char *in_url, slim_int in_url_len, slim_char *in_title, slim_int in_title_len, slim_int in_charset)
{
	DOMBindExternal_AddFavoriteProc addfavorite_proc;
	slim_opaque userdata;

	addfavorite_proc = self->fExternalIF->fAddFavoriteProc;
	userdata = self->fUserData;

	SLIM_ASSERT(addfavorite_proc);
	(*addfavorite_proc)(userdata, in_url, in_url_len, in_title, in_title_len, in_charset);
}

#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


