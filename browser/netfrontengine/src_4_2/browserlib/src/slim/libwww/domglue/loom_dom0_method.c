/*
	loom_dom0_method.c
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
#include <slim/private/version.h>

#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM

static void
DOMBind_AlertConfirmPrompt(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, TDOM0MethodInfo *in_info)
{
	TDOMBind *bind;
	TDOMString str;
	TScriptEngineClass *engine_class;
	TDOMString message, positive_label, negative_label, default_reply;
	TString value_s;
	slim_bool confirm;
	slim_char *positive_label_str, *negative_label_str;
	slim_int positive_label_len, negative_label_len, args;
	slim_char *msg_str;
	slim_int msg_str_len;

	engine_class = TScriptEngine_Class(in_engine);
	if (in_engine->fWorker) {
		/* CAUTION: [loom] This function is called from worker progress */
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);
	/* WOULDBLOCK */
	if (TDOMBind_IsBlockingByDialog(bind, (slim_opaque)in_engine)) {
		/* if alert dialog, retry */
		TScriptEngine_IOSleep(in_engine);
		return;
	}
	if (in_info == SLIM_TOKEN_DOM0M_alert) {
		SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method alert()"));
	} else if (in_info == SLIM_TOKEN_DOM0M_confirm) {
		SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method confirm()"));
	} else if (in_info == SLIM_TOKEN_DOM0M_prompt) {
		SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method prompt()"));
	} else {
		SLIM_ASSERT(slim_false);
	}
	/* RETURN form Dialog */
	if (TDOMBind_IsReturnFromAlertDialog(bind)) {
		/* alert, just return */
		TScriptEngine_SetReturn_void(in_engine);
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}
	if (TDOMBind_IsReturnFromConfirmDialog(bind)) {
		/* confirm, set return value as boolean */
		confirm = (slim_bool)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		TScriptEngine_SetReturn_boolean(in_engine, confirm);
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}
	if (TDOMBind_IsReturnFromPromptDialog(bind)) {
		/* prompt, set return value as string */
		value_s = (TString)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		/* do not delete value_s (it is reference) */
		if (value_s) {
			str = DOMString_NewTS(value_s);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
					SLIM_ASSERT(0); /* ugh!; nothing to do ? */
				}
			}
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}

	/* Dialog processing */
	/* ToString will set error, when occurred */
	message = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!message)
		return;
	msg_str = TDOMString_Lock(message);
	msg_str_len = TDOMString_Length(message);

	if (in_info == SLIM_TOKEN_DOM0M_alert) {
		TScriptEngine_Alert(in_engine, in_obj, bind, msg_str, msg_str_len);
	} else if (in_info == SLIM_TOKEN_DOM0M_confirm) {
		positive_label = negative_label = slim_nil;
		positive_label_str = negative_label_str = slim_nil;
		positive_label_len = negative_label_len = 0;
		args = TDOMArgs_Length(in_argv);

		if (args >= 2) {
			/* confirm method has been passed more than 2 arguments (message, positive label, ...) */
			positive_label = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!positive_label) {
				goto free_memory;
			}
			positive_label_str = TDOMString_Lock(positive_label);
			positive_label_len = TDOMString_Length(positive_label);

			if (args >= 3) {
				/* confirm method has been passed more than 3 arguments (message, positive label, negative label, ...) */
				negative_label = TDOMArgs_ToString(in_engine, in_argv, 2); /* Loom: this argument should be converted to primitive in the previous progressive phase */
				if (!negative_label) {
					TDOMString_Unlock(positive_label);
					TDOMString_Delete(positive_label);
					goto free_memory;
				}
				negative_label_str = TDOMString_Lock(negative_label);
				negative_label_len = TDOMString_Length(negative_label);
			}
		}

		TScriptEngine_Confirm(in_engine, in_obj, bind, msg_str, msg_str_len,
			positive_label_str, positive_label_len, negative_label_str, negative_label_len);
		if (positive_label != slim_nil) {
			TDOMString_Unlock(positive_label);
			TDOMString_Delete(positive_label);
		}
		if (negative_label != slim_nil) {
			TDOMString_Unlock(negative_label);
			TDOMString_Delete(negative_label);
		}
	} else {
		default_reply = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!default_reply) {
			goto free_memory;
		}

		TScriptEngine_Prompt(in_engine, in_obj, bind, msg_str, msg_str_len,
			TDOMString_Lock(default_reply), TDOMString_Length(default_reply));
		TDOMString_Unlock(default_reply);
		TDOMString_Delete(default_reply);
	}

free_memory:
	TDOMString_Unlock(message);
	TDOMString_Delete(message);
	return;
}

void
DOM0_Method_AddFavorite(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMString url_str, title_str;
	slim_char *url, *title;
	slim_int url_len, title_len, argc, charset;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TBrowserPane *pane;

	engine_class = TScriptEngine_Class(in_engine);
	
    SLIM_ENTER(DOM0_Method_AddFavorite);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method AddFavorite()"));
	/*
      External                  retval = void, args = {in DOMString URL,  in DOMString title}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_AddFavorite->fArgs) {
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		charset = TBrowserPane_InternalCharSet(pane);
		argc = TDOMArgs_Length(in_argv);

		url_str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!url_str) {
			return;
		}

		title_str = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!title_str) {
			TDOMString_Delete(url_str);
			return;
		}

		url = TDOMString_Lock(url_str);
		url_len = TDOMString_Length(url_str);

		title = TDOMString_Lock(title_str);
		title_len = TDOMString_Length(title_str);

		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = TDOMBind_LockEntry(bind, entry_pix);

		if (argc == SLIM_TOKEN_DOM0M_AddFavorite->fArgs) {
			TDOMBindExternalObjEntry_AddFavorite(&entry->fExternalObj, url, url_len, slim_nil, 0, charset);
		} else {
			TDOMBindExternalObjEntry_AddFavorite(&entry->fExternalObj, url, url_len, title, title_len, charset);
		}

		TDOMBind_UnlockEntry(bind, entry_pix);
		TDOMString_Unlock(title_str);
		TDOMString_Delete(title_str);
		TDOMString_Unlock(url_str);
		TDOMString_Delete(url_str);
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "AddFavorite()");
	}
	TScriptEngine_SetReturn_void(in_engine);
#else /* SLIM_CONFIG_USE_DOM_EXTERNAL */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "AddFavorite()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
}

void
DOM0_Method_addEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len;
	slim_char *s;
	slim_bool use_capture, b;

    SLIM_ENTER(DOM0_Method_addEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addEventListener()"));
    /*
      Window                    retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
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
	flag = SLIM_PAGELISTENER_FLAG_WINDOWOBJ;
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	if (use_capture)
		flag |= SLIM_PAGELISTENER_FLAG_USECAPTURE;

	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM0_Method_alert(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_alert);
    /*
      Window                    retval = void, args = {in DOMString message}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_alert->fArgs) {
		DOMBind_AlertConfirmPrompt(in_engine, in_obj, in_argv, SLIM_TOKEN_DOM0M_alert);
	} else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "alert()");
		TScriptEngine_SetReturn_void(in_engine);
    }
}


void
DOM0_Method_attachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len;
	slim_char *s;
	slim_bool b;

    SLIM_ENTER(DOM0_Method_attachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method attachEvent()"));
    /*
      Window                    retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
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
DOM0_Method_confirm(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_confirm);
    /*
      Window                    retval = boolean, args = {in DOMString message}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_confirm->fArgs) {
		DOMBind_AlertConfirmPrompt(in_engine, in_obj, in_argv, SLIM_TOKEN_DOM0M_confirm);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "confirm()");
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
    }
}
void
DOM0_Method_debug(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    TDOMString message;
    slim_char* p_msg = slim_nil;
    SLIM_ENTER(DOM0_Method_debug);
    /*
	Window                    retval = void, args = {in DOMString arg}, exceptions = {}
    */
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_debug->fArgs) {
		message = TDOMArgs_ToString(in_engine, in_argv, 0);
		if (!message)
			return;
		p_msg = TDOMString_Lock(message);
		//SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), p_msg);	

#ifndef STB_PATCHES_ST20
		SLIM_DP((p_msg));
#else
		SLIM_DP(((char*) p_msg));
#endif

    }else{
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "debug()");
    }
    TScriptEngine_SetReturn_void(in_engine);
    return;
}
void
DOM0_Method_prompt(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_prompt);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method prompt()"));
    /*
      Window                    retval = DOMString, args = {in DOMString message,  in DOMString inputDefault / in DOMString message,  in long inputDefault}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_prompt->fArgs) {
		DOMBind_AlertConfirmPrompt(in_engine, in_obj, in_argv, SLIM_TOKEN_DOM0M_prompt);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "prompt()");
		TScriptEngine_SetReturn_void(in_engine);
    }
}


void
DOM0_Method_blur(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_blur);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blur()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_blur->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "blur()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "blur()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_captureEvents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_captureEvents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method captureEvents()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_captureEvents->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "captureEvents()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "captureEvents()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_clear(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	slim_int result;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindEntry *entry;

    SLIM_ENTER(DOM0_Method_clear);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clear()"));
    /*
	Storage                   retval = void, args = {}, exceptions = {}
    */

	result = SLIM_E_OK;

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		goto exit;
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || entry->fBase.fType == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	TDOMBindWebStorageObjEntry_Clear(&entry->fWebStorageObj, bind, in_engine);

	TDOMBind_UnlockEntry(bind, entry_pix);

exit:
	if (result == SLIM_E_OK) {
		TScriptEngine_SetReturn_void(in_engine);
	} else {
		TScriptEngine_SetFatalError(in_engine);
	}
#else /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clear()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_clearWatch(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	slim_int argc;
	slim_int result;
	slim_int watch_id;

    SLIM_ENTER(DOM0_Method_clearWatch);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearWatch()"));
    /*
      Geolocation               retval = void, args = {in long watchId}, exceptions = {}
    */

	result = SLIM_E_OK;

	argc = TDOMArgs_Length(in_argv);
    if (argc < 1) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearWatch()");
		goto exit;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		goto exit;
	}

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &watch_id)) {
		goto exit;
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT);
	result = TDOMBindGeolocationObjEntry_ClearWatch(&entry->fGeolocationObj, bind, in_engine, watch_id);
	TDOMBind_UnlockEntry(bind, entry_pix);

exit:
	if (result == SLIM_E_OK || result == SLIM_E_NOTFOUND) {
		TScriptEngine_SetReturn_void(in_engine);
	} else {
		TScriptEngine_SetFatalError(in_engine);
	}
#else /* SLIM_CONFIG_USE_GEOLOCATION */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearWatch()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
}


void
DOM0_Method_close(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_close);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method close()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_close->fArgs) {
		if (TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TScriptEngine_CloseWindow(in_engine, in_obj, pane->fBrowserWindow, pane);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "close()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_detachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len, err;
	slim_char *s;

    SLIM_ENTER(DOM0_Method_detachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method detachEvent()"));
    /*
      Window                    retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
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


void
DOM0_Method_find(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_find);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method find()"));
    /*
      Window                    retval = boolean, args = {in DOMString string,  in boolean caseSensitive,  in boolean backward}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_find->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "find()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "find()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM0_Method_focus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_focus);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method focus()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

	if (TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TBrowserWindow_SetFocusX(pane->fBrowserWindow, pane, slim_pix_nil, 0, 0,
			SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
	}
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_disableExternalCapture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_disableExternalCapture);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method disableExternalCapture()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_disableExternalCapture->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "disableExternalCapture()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "disableExternalCapture()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_dispatchEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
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
	TBrowserPane *pane;

	SLIM_ENTER(DOM0_Method_dispatchEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method dispatchEvent()"));
    /*
	Window                    retval = boolean, args = {in Event evt}, exceptions = {}
    */

	if (!TDOMObj_GetPane(TScriptEngine_Class(in_engine), in_obj, &pane)) {
		SLIM_ASSERT(slim_false);
		/* for safety */
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	editor = TBrowserPane_PageEditor(pane);
	element_pix = TPageEditor_ElementRoot(editor);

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
	TPageEditor_FireEventAtElement(editor, element_pix, &event);
	/* Ugh!: not supported return value */
	TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM0_Method_enableExternalCapture(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_enableExternalCapture);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method enableExternalCapture()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_enableExternalCapture->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "enableExternalCapture()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "enableExternalCapture()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_back(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;

    SLIM_ENTER(DOM0_Method_back);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method back()"));
    /*
      History                   retval = void, args = {}, exceptions = {}
      Window                    retval = void, args = {}, exceptions = {}
    */

	err = TScriptEngine_HistoryBackForw(in_engine, in_obj, -1);
	if (err == SLIM_E_NOMEM) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);

	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_forward(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;

    SLIM_ENTER(DOM0_Method_forward);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method forward()"));
    /*
      History                   retval = void, args = {}, exceptions = {}
      Window                    retval = void, args = {}, exceptions = {}
    */

	err = TScriptEngine_HistoryBackForw(in_engine, in_obj, 1);
	if (err == SLIM_E_NOMEM) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);
	
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_genEnrollReq(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMString name_info, key_id, auth_code, str;
	slim_char *enroll_req;
	slim_int key_type, key_len, key_usage, key_id_type, result, enrollreq_len;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TDOMBindCrypoGenEnrollReqInfo info;
	engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

    SLIM_ENTER(DOM0_Method_genEnrollReq);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method genEnrollReq()"));
    /*
      Crypto                    retval = DOMString, args = {in DOMString nameInfo,  in long keyType,  in long keyLen,  in long keyUsage,  in long keyIDType,  in DOMString keyID,  in DOMString authCode,  in DOMString Other}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_genEnrollReq->fArgs) {
		if (!TScriptEngine_CheckSupportESMP(in_engine) || !TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);

		entry = TDOMBind_LockEntry(bind, entry_pix);
		if (!TDOMBindCryptoObjEntry_CheckMethodStarted(&entry->fCryptoObj, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_ALL)) {
			TBrowserPane *pane;
			TDOMBindCryptoGenEnrollReqInfo_Initialize(&info);
			name_info = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!name_info)
				goto exit;
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &key_type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(name_info);
				goto exit;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &key_len)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(name_info);
				goto exit;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &key_usage)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(name_info);
				goto exit;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 4, &key_id_type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(name_info);
				goto exit;
			}
			key_id = TDOMArgs_ToString(in_engine, in_argv, 5); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!key_id) {
				TDOMString_Delete(name_info);
				goto exit;
			}
			auth_code = TDOMArgs_ToString(in_engine, in_argv, 6); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!auth_code) {
				TDOMString_Delete(key_id);
				TDOMString_Delete(name_info);
				goto exit;
            }
			if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
				TDOMString_Delete(auth_code);
				TDOMString_Delete(key_id);
				TDOMString_Delete(name_info);
				TScriptEngine_SetReturn_void(in_engine);
				goto exit;
			}
			info.fCharset = TBrowserPane_InternalCharSet(pane);
			info.fNameInfo = TDOMString_Lock(name_info);
			info.fNameInfoLength = TDOMString_Length(name_info);
			if (key_type == 0x0000)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYTYPE_RSA;
			else if (key_type == 0x0003)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYTYPE_ECC;
			info.fKeyLen = (key_type == 0x0000) ? SLIM_DOM_BIND_CRYPTO_UNSPECIFIED : key_len;
			if (key_usage == 0x0004)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYUSAGE_AUTHKEY;
			else if (key_usage == 0x0100)
				info.fKeyUsage = SLIM_DOM_BIND_CRYPTO_KEYUSAGE_NONREPKEY;
			if (key_id_type == 0)
				info.fKeyIDType = SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_NONE;
			else if (key_id_type == 1)
				info.fKeyIDType = SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_USERKEYHASH;
			else if (key_id_type == 2)
				info.fKeyIDType = SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_KEYLABEL;
			info.fKeyID = TDOMString_Lock(key_id);
			info.fKeyIDLength = TDOMString_Length(key_id);
			info.fAuthCode = TDOMString_Lock(auth_code);
			info.fAuthCodeLength = TDOMString_Length(auth_code);

			result = TDOMBindCryptoObjEntry_NotifyStartGenEnrollReq(&entry->fCryptoObj, &info);
			TDOMString_Unlock(name_info);
			TDOMString_Delete(name_info);
			TDOMString_Unlock(key_id);
			TDOMString_Delete(key_id);
			TDOMString_Unlock(auth_code);
			TDOMString_Delete(auth_code);

			if (result != SLIM_E_OK) {
				if (result == SLIM_E_NOTSUPPORTED)
					TScriptEngine_SetReturn_void(in_engine);
				else if (result == SLIM_E_NOMEM)
					TScriptEngine_SetMemoryError(in_engine);
				else {
					SLIM_ASSERT(slim_false);
					TScriptEngine_SetReturn_void(in_engine);
				}
				goto exit;
			}
		}

		result = TDOMBindCryptoObjEntry_GenEnrollReq(&entry->fCryptoObj, &enroll_req, &enrollreq_len);
		switch (result) {
		case SLIM_E_WOULDBLOCK:
			TScriptEngine_WouldBlock(in_engine);
			break;
		case SLIM_E_NOMEM:
			TDOMBindCryptoObjEntry_NotifyEndGenEnrollReq(&entry->fCryptoObj);
			TScriptEngine_SetMemoryError(in_engine);
			break;
		case SLIM_E_OK:
			str = DOMString_NewSS(enroll_req, enrollreq_len);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
					SLIM_ASSERT(0); /* ugh!; nothing to do ? */
				}
			}
			TDOMBindCryptoObjEntry_NotifyEndGenEnrollReq(&entry->fCryptoObj);
			break;
		default:
			SLIM_ASSERT(slim_false);
			TDOMBindCryptoObjEntry_NotifyEndGenEnrollReq(&entry->fCryptoObj);
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
exit:
		TDOMBind_UnlockEntry(bind, entry_pix);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "genEnrollReq()");
		TScriptEngine_SetReturn_void(in_engine);
    }
#else /* SLIM_CONFIG_USE_DOM_CRYPTO */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "genEnrollReq()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */
}


void
DOM0_Method_getComputedStyle(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TDOMObj element_obj;
	slim_int iftype;
	slim_int err;
	TDOMValue value;
    /*
      Window                    retval = ComputedStyle, args = {in Element elt, in DOMString pseudoElt}, exceptions = {}
    */

	/* Ugh!: The second argument is ignored by the current implementation. */

	SLIM_ENTER(DOM0_Method_getComputedStyle);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getComputedStyle()"));

	if (TDOMArgs_Length(in_argv) < 1) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getComputedStyle()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	/* check type of argument */
	iftype = TDOMObj_GetInterface(engine_class, element_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	/* ugh! Object IF is SLIM_DOM2_IF_ComputedStyle now. */
	if (!TDOMObj_IsNil(DOMBind_CreateStyleObj(bind->fClass, in_engine, TDOMObj_GetWindowPix(engine_class, element_obj), element_obj,
											  SLIM_DOM_READONLY, SLIM_DOM2_IF_ComputedStyle, &value))) {
		TScriptEngine_SetReturn_value(in_engine, &value);
	} else {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM0_Method_getCurrentPosition(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMValue v;
	TDOMObj fobj_success, fobj_error, obj_options;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	slim_int argc;
	slim_int result;

    SLIM_ENTER(DOM0_Method_getCurrentPosition);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getCurrentPosition()"));
    /*
      Geolocation               retval = void, args = {in PositionCallback successCallback, in PositionErrorCallback errorCallback, in PositionOptions options}, exceptions = {}
    */

	result = SLIM_E_OK;

	argc = TDOMArgs_Length(in_argv);
    if (argc < 1) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getCurrentPosition()");
		TScriptEngine_SetSyntaxError(in_engine);
		goto exit;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		goto exit;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	fobj_success = TDOMValue_FObj(&v);
	if (!fobj_success) {
		TScriptEngine_SetTypeError(in_engine);
		goto exit;
	}

	fobj_error = TDOMObj_Nil;
	if (2 <= argc) {
		TDOMArgs_GetItem(in_argv, 1, &v);
		fobj_error = TDOMValue_FObj(&v);
#ifndef STB_PATCHES_254
		if (!fobj_error) {
			if(!TDOMValue_IsNull(&v))
		 		TScriptEngine_SetTypeError(in_engine);
			goto exit;
		}
#endif
	}

	obj_options = TDOMObj_Nil;
	if (3 <= argc) {
		TDOMArgs_GetItem(in_argv, 2, &v);
#ifdef STB_PATCHES_254
		if (TDOMValue_IsObj(&v)) {
			obj_options = TDOMValue_GetObj(&v);
		}	
#else
		if (!TDOMValue_IsObj(&v)) {
			goto exit;
		}
		obj_options = TDOMValue_GetObj(&v);
#endif
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT);
	result = TDOMBindGeolocationObjEntry_PostGetCurrentPosition(&entry->fGeolocationObj, bind, in_engine, fobj_success, fobj_error, obj_options);
	TDOMBind_UnlockEntry(bind, entry_pix);
	if (result != SLIM_E_OK) {
		goto exit;
	}
	TScriptEngine_SetReturn_void(in_engine);
	return;

exit:
	if (result == SLIM_E_OK) {
		TScriptEngine_SetReturn_void(in_engine);
	} else if (result == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetFatalError(in_engine);
	}
#else /* SLIM_CONFIG_USE_GEOLOCATION */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getCurrentPosition()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
}


void
DOM0_Method_getItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	TDOMValue value, key;
	slim_int ret;

    SLIM_ENTER(DOM0_Method_getItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getItem()"));
    /*
	Storage                   retval = DOMString, args = {in DOMString key}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &key); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!TDOMValue_IsDOMString(&key)) {
		key = jsFValue_PrimitiveToString(key, in_argv);
		if (jsFValue_Failed(key)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || entry->fBase.fType == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	ret = TDOMBindWebStorageObjEntry_GetItem(&entry->fWebStorageObj, bind, in_engine, &key, &value);
	TDOMBind_UnlockEntry(bind, entry_pix);

	switch (ret) {
	case SLIM_E_OK:
	    TScriptEngine_SetReturn_value(in_engine, &value);
		break;
	case SLIM_E_NOTFOUND:
		TScriptEngine_SetReturn_null(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		break;
	case SLIM_E_GENERIC:
		TScriptEngine_SetFatalError(in_engine);
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}

	/* TDOMValue do not have to delete */

#else /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getItem()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_go(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_go);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method go()"));
    /*
      History                   retval = void, args = {in long delta / in DOMString location}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_go->fArgs) {
		slim_char *s;
		TBrowserPane *pane;
		TBrowserHistory *history;
		TDOMString str;
		slim_int delta, len, remain;
		TDOMValue value;
		slim_bool is_str;

		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		history = &pane->fBrowserWindow->fHistory;

		TDOMArgs_GetItem(in_argv, 0, &value);
		/* is_str = TDOMValue_IsDOMString(&value); */ /* this always return TRUE in Loom */
		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		
		s = TDOMString_Lock(str);
		len = TDOMString_Length(str);
		delta = slim_ss_atoi(s, len, slim_nil, &remain);
		if (remain == 0) {
			is_str = slim_false;
		} else {
			is_str = slim_true;
		}
		if (is_str) {
			/* do nothing when param is	url */
		} else {
			if (TBrowserHistory_CanBackForw(history, delta)) {
				/* all number and it is within boundary, treat as delta */
				slim_int err;
				err = TScriptEngine_HistoryBackForw(in_engine, in_obj, delta);
				if (err == SLIM_E_NOMEM) {
					TDOMString_Unlock(str);
					TDOMString_Delete(str);
					return;
				}
				SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);
			}
		}
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "go()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_handleEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_handleEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method handleEvent()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_handleEvent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "handleEvent()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "handleEvent()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_home(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_home);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method home()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_home->fArgs) {
		TBrowserPane *pane, *referer;
		TURLString home;
		TDOMBind *dom_bind = TScriptEngine_GetBind(in_engine);
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		/* prevent page hijack at onunload. */
		if ((dom_bind->fSelfPane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) && dom_bind->fSelfPane == pane) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		referer = TDOMObj_GetBind(engine_class, in_obj)->fSelfPane;
		home = TBrowserPane_BrowserPref(pane)->fStartPage;
		if (home) {
			slim_int err;
			err = TScriptEngine_ChangeContent(in_engine, in_obj, pane, referer, slim_nil /* no base */, SLIM_CONTENT_CACHE_USEDEFAULT,
										TURLString_Lock(home), TURLString_Length(home));
			TURLString_Unlock(home);
			if (err == SLIM_E_NOMEM) {
				return;
			}
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "home()");
    }

	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_javaEnabled(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_javaEnabled);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method javaEnabled()"));
    /*
      Navigator                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_javaEnabled->fArgs) {
		TDOMBindClass *bind_class;
		slim_bool enabled;

		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		enabled = TNSPlugin_IsMIMETypeEnabled(bind_class->fPlugin, SLIM_MIME_APPLICATION_X_JAVA);
		TScriptEngine_SetReturn_boolean(in_engine, enabled);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "javaEnabled()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "javaEnabled()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM0_Method_key(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	TDOMValue key;
	slim_int ret, index;
	slim_bool ok;

    SLIM_ENTER(DOM0_Method_key);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method key()"));
    /*
	Storage                   retval = DOMString, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM0M_getItem->fArgs) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getItem()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
    }

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}

	ok = TDOMArgs_ToNumber(in_engine, in_argv, 0, &index); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!ok) {
		/* If cannot convert to primitive number, set default value */
		index = 0;
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || entry->fBase.fType == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	ret = TDOMBindWebStorageObjEntry_Key(&entry->fWebStorageObj, bind, in_engine, index, &key);

	TDOMBind_UnlockEntry(bind, entry_pix);

	switch (ret) {
	case SLIM_E_OK:
		TScriptEngine_SetReturn_value(in_engine, &key);
		/* TDOMValue do not have to delete */
		break;
	case SLIM_E_NOTFOUND:
		TScriptEngine_SetReturn_null(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		break;
	case SLIM_E_GENERIC:
		TScriptEngine_SetFatalError(in_engine);
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}

#else /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "key()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_keyGen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMString key_label, enc_attrs, auth_code, str;
	slim_char *publickey_hash;
	slim_int key_type, key_len, key_usage, result, publickeyhash_len;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TDOMBindCryptoKeyGenInfo info;
	engine_class = TScriptEngine_Class(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

    SLIM_ENTER(DOM0_Method_keyGen);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method keyGen()"));
 
	/*
      Crypto                    retval = DOMString, args = {in DOMString keyLabel,  in long keyType,  in long keyLen,  in long keyUsage,  in DOMString EncryptedAttributes,  in DOMString authCode,  in DOMString other}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_keyGen->fArgs) {
		if (!TScriptEngine_CheckSupportESMP(in_engine) || !TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = TDOMBind_LockEntry(bind, entry_pix);
		if (!TDOMBindCryptoObjEntry_CheckMethodStarted(&entry->fCryptoObj, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_ALL)) {
			TBrowserPane *pane;
			TDOMBindCryptoKeyGenInfo_Initialize(&info);
			key_label = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!key_label)
				goto exit;
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &key_type)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(key_label);
				goto exit;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &key_len)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(key_label);
				goto exit;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 3, &key_usage)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				TDOMString_Delete(key_label);
				goto exit;
			}
			enc_attrs = TDOMArgs_ToString(in_engine, in_argv, 4); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!enc_attrs) {
				TDOMString_Delete(key_label);
				goto exit;
			}
			auth_code = TDOMArgs_ToString(in_engine, in_argv, 5); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!auth_code) {
				TDOMString_Delete(enc_attrs);
				TDOMString_Delete(key_label);
				goto exit;
			}
			if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
				TDOMString_Delete(auth_code);
				TDOMString_Delete(enc_attrs);
				TDOMString_Delete(key_label);
				TScriptEngine_SetReturn_void(in_engine);
				goto exit;
			}
			info.fCharset = TBrowserPane_InternalCharSet(pane);
			info.fKeyLabel = TDOMString_Lock(key_label);
			info.fKeyLabelLength = TDOMString_Length(key_label);
			if (key_type == 0x0000)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYTYPE_RSA;
			else if (key_type == 0x0003)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYTYPE_ECC;
			info.fKeyLen = (key_type == 0x0000) ? SLIM_DOM_BIND_CRYPTO_UNSPECIFIED : key_len;
			if (key_usage == 0x0004)
				info.fKeyLen = SLIM_DOM_BIND_CRYPTO_KEYUSAGE_AUTHKEY;
			else if (key_usage == 0x0100)
				info.fKeyUsage = SLIM_DOM_BIND_CRYPTO_KEYUSAGE_NONREPKEY;
			info.fEncAttrs = TDOMString_Lock(enc_attrs);
			info.fEncAttrsLength = TDOMString_Length(enc_attrs);
			info.fAuthCode = TDOMString_Lock(auth_code);
			info.fAuthCodeLength = TDOMString_Length(auth_code);

			result = TDOMBindCryptoObjEntry_NotifyStartKeyGen(&entry->fCryptoObj, &info);
			TDOMString_Unlock(key_label);
			TDOMString_Delete(key_label);
			TDOMString_Unlock(enc_attrs);
			TDOMString_Delete(enc_attrs);
			TDOMString_Unlock(auth_code);
			TDOMString_Delete(auth_code);

			if (result != SLIM_E_OK) {
				if (result == SLIM_E_NOTSUPPORTED)
					TScriptEngine_SetReturn_void(in_engine);
				else if (result == SLIM_E_NOMEM)
					TScriptEngine_SetMemoryError(in_engine);
				else {
					SLIM_ASSERT(slim_false);
					TScriptEngine_SetReturn_void(in_engine);
				}
				goto exit;
			}
		}

		result = TDOMBindCryptoObjEntry_KeyGen(&entry->fCryptoObj, &publickey_hash, &publickeyhash_len);
		switch (result) {
		case SLIM_E_WOULDBLOCK:
			TScriptEngine_WouldBlock(in_engine);
			break;
		case SLIM_E_NOMEM:
			TDOMBindCryptoObjEntry_NotifyEndKeyGen(&entry->fCryptoObj);
			TScriptEngine_SetMemoryError(in_engine);
			break;
		case SLIM_E_OK:
			str = DOMString_NewSS(publickey_hash, publickeyhash_len);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
					SLIM_ASSERT(0); /* ugh!; nothing to do ? */
				}
			}
			TDOMBindCryptoObjEntry_NotifyEndKeyGen(&entry->fCryptoObj);
			break;
		default:
			SLIM_ASSERT(slim_false);
			TDOMBindCryptoObjEntry_NotifyEndKeyGen(&entry->fCryptoObj);
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
exit:
		TDOMBind_UnlockEntry(bind, entry_pix);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "keyGen()");
		TScriptEngine_SetReturn_void(in_engine);
    }
#else /* SLIM_CONFIG_USE_DOM_CRYPTO */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "keyGen()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */
}


void
DOM0_Method_moveBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_moveBy);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method moveBy()"));
    /*
      Window                    retval = void, args = {in long horizontal,  in long vertical}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_moveBy->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "moveBy()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "moveBy()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_moveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_moveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method moveTo()"));
    /*
      Window                    retval = void, args = {in long x_coordinate,  in long y_coordinate}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_moveTo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "moveTo()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "moveTo()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_open(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int argc, err, chset, req_flag;
	TDOMBind *bind;
	TDOMValue value, new_window;
	TDOMString str, url;
	TURLString url_str;
	TBrowserPane *target, *src, *referer;
	TFixedString w_name, feature;
	TContentRequest req;
	TScriptEngineClass *engine_class;

	SLIM_ENTER(DOM0_Method_open);
	engine_class = TScriptEngine_Class(in_engine);
	/*
	  Window                    retval = Window, args = {in DOMString URL,  in DOMString windowName,  in DOMString windowFeatures}, exceptions = {}
	*/

	argc = TDOMArgs_Length(in_argv);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);

	if (TDOMBind_IsBlockingByDialog(bind, (slim_opaque)in_engine)) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	}
	if (TDOMBind_IsReturnFromNewWindow(bind)) {
		target = (TBrowserPane *)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		if (target) {
			if (!TDOMBind_CreateWindowObj(bind, in_engine, TDOMObj_Nil, &new_window, target,
				slim_false /* not the first self window object */)) {
				SLIM_LOG_FUNCENTER(AWS, DeleteWindow, 0, ("(DOM0_Method_open)"));
				(*target->fBrowserWindow->fAWSInterface->fDeleteWindowProc)(target->fBrowserWindow->fAWSWindow);
				SLIM_LOG_FUNCEXIT((""));
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				TScriptEngine_SetReturn_obj(in_engine, TDOMValue_GetObj(&new_window));
			}
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}

	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method open()"));

	if (!TDOMObj_GetPane(engine_class, in_obj, &src)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (src->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	if (argc > 0) {
		/* url, do as replace contents */
		url = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (url && TDOMString_Length(url) == 0) {
			TDOMString_Delete(url);
			url = slim_nil;		/* if length = 0, do not load content */
		}
	} else {
		url = slim_nil;
	}

	url_str = slim_nil;
	feature = slim_nil;
	w_name = slim_nil;
	chset = TBrowserPane_InternalCharSet(src);
	if (url) {
		err = slim_www_make_html_url_nocdata(TContent_URL(src->fContent),
			TDOMString_Lock(url), TDOMString_Length(url),
			chset, TBrowserPane_OriginalCharSet(src),
			&src->fClass->fBrowser->fURLSchemeInfoClass,
			&url_str, &chset);
		TDOMString_Unlock(url);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
			goto exit;
		} else if(err != SLIM_E_OK) {
			TScriptEngine_SetReturn_null(in_engine);
			goto exit;
		}
	}

	referer = bind->fSelfPane;
	target = slim_nil;
	if (argc > 1) {
		/* window name */
		TDOMString name;
		TDOMArgs_GetItem(in_argv, 1, &value);
		name = TDOMValue_ToDOMString(in_engine, &value);
		if (name) {
			if (TDOMString_Length(name) > 0) {
				w_name = FixedString_NewCS(TDOMString_Lock(name));
				if (w_name) {
					target = TBrowserWindow_FindNamedPane(src->fBrowserWindow, src, w_name);
				}
				TDOMString_Unlock(name);
			}
			TDOMString_Delete(name);
		}
	}

	str = slim_nil;
	if (argc > 2 && target == slim_nil) {
		/* feature of new window */
		TDOMArgs_GetItem(in_argv, 2, &value);
		str = TDOMValue_ToDOMString(in_engine, &value);
		if (str) {
			feature = FixedString_NewCS(TDOMString_Lock(str));
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
		}
	}

	if (target == slim_nil) {
		if (url) {
			req_flag = (SLIM_CONTENT_CACHE_USEDEFAULT | SLIM_CONTENT_BY_SCRIPT);
			err = TContentRequest_I18NInitializeUS(&req,
				&src->fClass->fBrowser->fContentClass, req_flag, SLIM_CONTENT_METHOD_GET,
				TBrowserPane_URL(referer), url_str, chset, slim_nil);
			if (err == SLIM_E_OK) {
				TScriptEngine_OpenWindow(in_engine, in_obj, bind, src, w_name, feature, &req);
				TContentRequest_Finalize(&req);
			} else if (err == SLIM_E_NOMEM) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				TScriptEngine_SetReturn_null(in_engine);
			}
		} else {
			TScriptEngine_OpenWindow(in_engine, in_obj, bind, src, w_name, feature, slim_nil);
		}
	} else {
		if (!TDOMBind_CreateWindowObj(bind, in_engine, TDOMObj_Nil, &new_window, target,
			slim_false /* not the first self window object */)) {
			TScriptEngine_SetMemoryError(in_engine);
		} else {
			if (url) {
				err = TScriptEngine_Replace(in_engine, TDOMValue_GetObj(&new_window), in_argv, 
					slim_true /* treat as blank */);
				if (err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK) {
					goto exit;
				}
				SLIM_ASSERT(err == SLIM_E_OK);
			}
			TScriptEngine_SetReturn_obj(in_engine, TDOMValue_GetObj(&new_window));
		}
	}

exit:
	if(url_str) {
		TURLString_Delete(url_str);
	}
	if (url) {
		TDOMString_Delete(url);
	}
	if (feature)
		TFixedString_Delete(feature);
	if (w_name)
		TFixedString_Delete(w_name);

	if (argc == 0)
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "open()");
}

static slim_int
CEADOM_CreateDocumentObj(TScriptEngine in_engine, TDOMBind *in_bind, TBrowserPane *in_target, TDOMValue *out_val)
{
	TDOMValue new_window;
	slim_int ret;
	SLIM_ENTER(CEADOM_CreateDocumentObj);
	if (!TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, &new_window, in_target,
		slim_false /* not the first self window object */)) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	ret = DOMBind_CreateDocumentObj(in_bind->fClass, in_engine, TDOMValue_GetObj(&new_window), slim_false, SLIM_DOM1_IF_HTMLDocument, out_val); 
	if (ret == SLIM_E_NOMEM) {
		/* Ugh!: need to delete window obj? */
		TScriptEngine_SetMemoryError(in_engine);
	}
	return ret;
}
void
DOM0_Method_parseFromString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_parseFromString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method parseFromString()"));
    /*
      DOMParser                 retval = Document, args = {in DOMString str,  in DOMString contentType}, exceptions = {}
    */

	TScriptEngine_parseFromString(in_engine, in_obj, in_function, in_argv);
}

void
DOM0_Method_postMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_XDM
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TPageEditor *editor;
	TPageEvent event;

    SLIM_ENTER(DOM0_Method_postMessage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method postMessage()"));
    /*
      Window                    retval = void, args = {in DOMObject message,  in DOMString targetOrigin,  [in DOMObject ports]}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM0M_postMessage->fArgs) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "postMessage()");
	   	TScriptEngine_SetReturn_void(in_engine);
		return;
    }

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;	
	}
	if (!TScriptEngine_CreateMessageEvent(in_engine, in_obj, in_argv, &event)) {
		return;
	}

	editor = TBrowserPane_PageEditor(pane);
	event.u.Message.fTarget = editor->fElementRoot;
	event.u.Message.fCurrentFlag = event.u.Object.fEventType->fFlag;
	TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
	TPageEvent_Tidy(pane, &event);

   	TScriptEngine_SetReturn_void(in_engine);
	return;
#else /* SLIM_CONFIG_USE_XDM */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "postMessage()");
    TScriptEngine_SetReturn_void(in_engine);
#endif 

}

void
DOM0_Method_openURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMBind *bind;
	TScriptEngineClass *engine_class;
	TDOMValue new_doc;
	TBrowserPane *src, *target;
	slim_int argc, ret, err, chset, req_flag;
	TContentRequest req;
	TDOMString url;
	TURLString url_str;
	/* openURL(String url) : Document */
	SLIM_ENTER(CEADOM_Method_openURL);
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);
	if (TDOMBind_IsBlockingByDialog(bind, (slim_opaque)in_engine)) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	}
	if (TDOMBind_IsReturnFromNewWindow(bind)) {
		target = (TBrowserPane *)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		if (target) {
			ret = CEADOM_CreateDocumentObj(in_engine, bind, target, &new_doc);
			if (ret == SLIM_E_OK) {
				TScriptEngine_SetReturn_value(in_engine, &new_doc);
			} else if (ret == SLIM_E_NOMEM) {
				(*target->fBrowserWindow->fAWSInterface->fDeleteWindowProc)(target->fBrowserWindow->fAWSWindow);
			} else if (ret == SLIM_E_WOULDBLOCK) {
				return;
    } else {
				TScriptEngine_SetReturn_null(in_engine);
			}
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}
	argc = TDOMArgs_Length(in_argv);
	if (argc < 1) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
				"window.openURL()");
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMObj_GetPane(engine_class, in_obj, &src)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	url = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (url == slim_nil || TDOMString_Length(url) == 0) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	chset = TBrowserPane_InternalCharSet(src);
	err = slim_www_make_html_url_nocdata(TContent_URL(src->fContent),
			TDOMString_Lock(url), TDOMString_Length(url),
			chset, TBrowserPane_OriginalCharSet(src),
			&src->fClass->fBrowser->fURLSchemeInfoClass,
			&url_str, &chset);
	TDOMString_Unlock(url);
	if (err == SLIM_E_OK) {
		req_flag = (SLIM_CONTENT_CACHE_USEDEFAULT | SLIM_CONTENT_BY_SCRIPT);
		err = TContentRequest_I18NInitializeUS(&req,
				&src->fClass->fBrowser->fContentClass, req_flag, SLIM_CONTENT_METHOD_GET,
				TBrowserPane_URL(bind->fSelfPane), url_str, chset, slim_nil);
		TURLString_Delete(url_str);
	}
	if (err == SLIM_E_OK) {
		TScriptEngine_OpenWindow(in_engine, in_obj, bind, src, slim_nil, slim_nil, &req);
		TContentRequest_Finalize(&req);
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_null(in_engine);
	}
}

void
DOM0_Method_preference(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_preference);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method preference()"));
    /*
      Navigator                 retval = booleanlong, args = {in DOMString prefName [,  in DOMString setValue]}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_preference->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "preference()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "preference()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM0_Method_print(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_print);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method print()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_print->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "print()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "print()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_pushState(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_pushState);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method pushState()"));
    /*
      History                   retval = void, args = {in DOMObject data,  in DOMString title,  in DOMString URL}, exceptions = {}
    */
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
    if (TDOMArgs_Length(in_argv) >= (SLIM_TOKEN_DOM0M_pushState->fArgs)) {
        slim_int err;

		err = TScriptEngine_PushState(in_engine, in_obj, in_argv);
		switch (err) {
		case SLIM_E_OK:
			TScriptEngine_SetReturn_void(in_engine);
			break;
		case SLIM_E_NOMEM:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		case SLIM_E_EXCEPTION:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_SECURITY_ERR);
			break;
		default:
			/* for other error safety */
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "pushState()");
    }
    TScriptEngine_SetReturn_void(in_engine);
#else /* SLIM_CONFIG_USE_SESSIONHISTORY */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "pushState()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
}


void
DOM0_Method_random(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_random);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method random()"));
    /*
      Crypto                    retval = , args = {in long}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_random->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "random()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "random()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM0_Method_refresh(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_bool reload;
	TDOMBind *bind;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_refresh);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method refresh()"));
    /*
      PluginArray               retval = void, args = {in boolean reload}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_refresh->fArgs) {
		reload = TDOMArgs_ToBoolean(in_engine, in_argv, 0);
		bind = TDOMObj_GetBind(engine_class, in_obj);
		TNSPlugin_Refresh(&bind->fSelfPane->fBrowserWindow->fApp->fNSPlugin, reload);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "refresh()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "refresh()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_releaseEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_releaseEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method releaseEvent()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_releaseEvent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "releaseEvent()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "releaseEvent()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_reload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;

    SLIM_ENTER(DOM0_Method_reload);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method reload()"));
    /*
      Location                  retval = void, args = {[in boolean forceGet]}, exceptions = {}
    */

	err = TScriptEngine_Reload(in_engine, in_obj, in_argv);
    if (err == SLIM_E_NOMEM) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);

	/* Reload does not set return value */
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_removeItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	TDOMValue key;
	slim_int ret;

    SLIM_ENTER(DOM0_Method_removeItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeItem()"));
    /*
	Storage                   retval = void, args = {in DOMString key}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &key); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!TDOMValue_IsDOMString(&key)) {
		key = jsFValue_PrimitiveToString(key, in_argv);
		if (jsFValue_Failed(key)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || entry->fBase.fType == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	ret = TDOMBindWebStorageObjEntry_RemoveItem(&entry->fWebStorageObj, bind, in_engine, &key);

	TDOMBind_UnlockEntry(bind, entry_pix);

	switch (ret) {
	case SLIM_E_OK:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		break;
	case SLIM_E_GENERIC:
		TScriptEngine_SetFatalError(in_engine);
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}

	/* TDOMValue do not have to delete */

#else /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clear()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_replace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_replace);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replace()"));
    /*
      Location                  retval = void, args = {in DOMString URL}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_replace->fArgs) {
		slim_int err;
		err = TScriptEngine_Replace(in_engine, in_obj, in_argv, slim_false /* DO NOT treat as blank */);
		if (err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK) {
			return;
		}
		SLIM_ASSERT(err == SLIM_E_OK);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "replace()");
    }
	/* Replace does not set return value */
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_requestFocus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TBrowserPane *pane;
	TBrowserWindow *window;
	TScriptEngineClass *engine_class;
	slim_bool result = slim_false;
	/* requestFocus() : Boolean */
	SLIM_ENTER(CEADOM_Method_requestFocus);
	engine_class = TScriptEngine_Class(in_engine);
	if (TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		window = pane->fBrowserWindow;
		TBrowserWindow_SetFocusX(window, pane, slim_pix_nil, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
		result = (TBrowserWindow_FocusedPane(window) == pane);
	}
    TScriptEngine_SetReturn_boolean(in_engine, result);
}
void
DOM0_Method_removeEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len, err;
	slim_char *s;
	slim_bool use_capture;

    SLIM_ENTER(DOM0_Method_removeEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeEventListener()"));
    /*
      Window                    retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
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
	flag = SLIM_PAGELISTENER_FLAG_WINDOWOBJ;
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	if (use_capture)
		flag |= SLIM_PAGELISTENER_FLAG_USECAPTURE;

	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_replaceState(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_replaceState);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceState()"));
    /*
      History                   retval = void, args = {in DOMObject data,  in DOMString title,  in DOMString URL}, exceptions = {}
    */
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
    if (TDOMArgs_Length(in_argv) >= (SLIM_TOKEN_DOM0M_pushState->fArgs)) {
		slim_int err;

		err = TScriptEngine_ReplaceState(in_engine, in_obj, in_argv);
		switch (err) {
		case SLIM_E_OK:
			TScriptEngine_SetReturn_void(in_engine);
			break;
		case SLIM_E_NOMEM:
			TScriptEngine_SetMemoryError(in_engine);
			break;
		case SLIM_E_EXCEPTION:
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_SECURITY_ERR);
			break;
		default:
			/* for other error safety */
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "replaceState()");
    }
    TScriptEngine_SetReturn_void(in_engine);
#else /* SLIM_CONFIG_USE_SESSIONHISTORY */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "replaceState()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_assign(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_assign);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method assign()"));
    /*
      Location                  retval = void, args = {in DOMString URL}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_assign->fArgs) {
		slim_int err;
		if (TScriptEngine_CheckSupportESMP(in_engine)) {
			TDOMString dom_str;
			slim_byte *url_s;
			slim_int slen, scheme;
			slim_split_ss ss;
			TBrowserPane *pane;

			dom_str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!dom_str)
				return;
			if (!TDOMObj_GetPane(TScriptEngine_Class(in_engine), in_obj, &pane)) {
				TDOMString_Delete(dom_str);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			url_s = TDOMString_Lock(dom_str);
			slen = TDOMString_Length(dom_str);
			slim_ss_zapwhite(&url_s, &slen);
			err = slim_url_ss_scheme(url_s, slen, &ss);
			if (err == SLIM_E_OK) {
				scheme = URLSchemeInfo_IDFindSS(&pane->fClass->fBrowser->fURLSchemeInfoClass, ss.s, ss.len);
				if (scheme == SLIM_URL_SCHEME_UNKNOWN)
					err = SLIM_E_INVAL;
			}
			TDOMString_Unlock(dom_str);
			TDOMString_Delete(dom_str);
			if (err == SLIM_E_INVAL) {
				TScriptEngine_SetURIError(in_engine);
				return;
			}
		}
		err = TScriptEngine_Replace(in_engine, in_obj, in_argv, slim_true /* treat as blank */);
		if (err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK) {
			return;
		}
		SLIM_ASSERT(err == SLIM_E_OK);
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "assign()");
    }
	/* Replace does not set return value */
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_resizeBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_resizeBy);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method resizeBy()"));
    /*
      Window                    retval = void, args = {in long horizontal,  in long vertical}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_resizeBy->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "resizeBy()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "resizeBy()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_resizeTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_resizeTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method resizeTo()"));
    /*
      Window                    retval = void, args = {in long outerWidth,  in long outerHeight}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_resizeTo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "resizeTo()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "resizeTo()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_routeEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_routeEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method routeEvent()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_routeEvent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "routeEvent()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "routeEvent()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_savePreferences(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_savePreferences);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method savePreferences()"));
    /*
      Navigator                 retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_savePreferences->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "savePreferences()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "savePreferences()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_scroll(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int x, y;

    SLIM_ENTER(DOM0_Method_scroll);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scroll()"));
    /*
      Window                    retval = void, args = {in long x_coordinate,  in long y_coordinate}, exceptions = {}
    */

	x = y = 0;
    if (TDOMArgs_Length(in_argv) >= 1) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
    if (TDOMArgs_Length(in_argv) >= 2) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
	if (TScriptEngine_Scroll(in_engine, in_obj, x, y, slim_true /* To */)) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM0_Method_scrollBy(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int x, y;

    SLIM_ENTER(DOM0_Method_scrollBy);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scrollBy()"));
    /*
      Window                    retval = void, args = {in long horizontal,  in long vertical}, exceptions = {}
    */

	x = y = 0;
    if (TDOMArgs_Length(in_argv) >= 1) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
    if (TDOMArgs_Length(in_argv) >= 2) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
	if (TScriptEngine_Scroll(in_engine, in_obj, x, y, slim_false /* By */)) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM0_Method_scrollTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int x, y;

    SLIM_ENTER(DOM0_Method_scrollTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scrollTo()"));
    /*
      Window                    retval = void, args = {in long x_coordinate,  in long y_coordinate}, exceptions = {}
    */

	x = y = 0;
    if (TDOMArgs_Length(in_argv) >= 1) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &x)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
    if (TDOMArgs_Length(in_argv) >= 2) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &y)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
	}
	if (TScriptEngine_Scroll(in_engine, in_obj, x, y, slim_true /* To */)) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM0_Method_serializeToString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;
	TDOMString domstring;

    SLIM_ENTER(DOM0_Method_serializeToString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method serializeToString()"));
    /*
      XMLSerializer             retval = DOMString, args = {in Node root}, exceptions = {}
    */

	err = DOMUtil_SerializeToString(in_engine, in_argv, &domstring);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK || err == SLIM_E_NOMEM || err == SLIM_E_GENERIC);
	switch (err) {
	case SLIM_E_OK:
		if (!TScriptEngine_SetReturn_DOMString(in_engine, domstring)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
		return;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		return;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		return;
	case SLIM_E_GENERIC:
		TScriptEngine_SetTypeError(in_engine);
		return;
	case SLIM_E_EXCEPTION:
		TScriptEngine_ThrowSOPSecurityException(in_engine);
		return;
	default:
		TScriptEngine_SetFatalError(in_engine);
		return;
	}
}

sii_bool
DOM0_Method_setIntervalProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue arg0;

	if (in_nargs < 1) {
		jsFState_PushUndefined(in_js);
		return sii_true;
	}

	/* arg0 is FunctionObject or SourceCode String */
	arg0 = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsObject(arg0) && jsFCellObject_ImplementsCall(jsFValue_GetObject(arg0))) {
		/* FunctionObject */
		jsFState_PushValue(in_js, arg0);
		return sii_true;
	}
	/* SourceCode String */
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
	jsFState_PushValue(in_js, arg0);
	return jsFState_DoCall(in_js, 0);
}

void
DOM0_Method_setInterval(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_setInterval);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setInterval()"));
    /*
      Window                    retval = long, args = {in DOMString expression,  in long msec, in Function function,  in long msec,  in arg1,  argN}, exceptions = {}
    */

	TScriptEngine_SetTimer(in_engine, in_obj, in_argv, slim_true /* periodic */);
}

void
DOM0_Method_setTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_int delay;
	
	/* setTimer(String function, Number delayInSeconds) : Number */
	SLIM_ENTER(CEADOM_Method_setTimer);
	
    if (TDOMArgs_Length(in_argv) >= 2) {
		TDOMArgs_GetItem(in_argv, 1, &value);
		if (TDOMValue_IsInt(&value)) {
			delay = TDOMValue_GetInt(&value);
			delay = (delay > SLIM_INT_MAX / 1000) ? SLIM_INT_MAX : delay * 1000; /* [sec] to [msec] */
			TDOMValue_SetInt(in_engine, &value, delay);
			TDOMArgs_SetItem(in_argv, 1, &value);
		}
		TScriptEngine_SetTimer(in_engine, in_obj, in_argv, slim_false /* one shot */);
    } else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
			"window.setTimer()");
		TScriptEngine_SetReturn_void(in_engine);
	}
    }

void
DOM0_Method_setItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	TDOMValue value, key;
	slim_int ret;
    SLIM_ENTER(DOM0_Method_setItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setItem()"));
    /*
	Storage                   retval = void, args = {in DOMString key,  in DOMString value}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetFatalError(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 0, &key); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!TDOMValue_IsDOMString(&key)) {
		key = jsFValue_PrimitiveToString(key, in_argv);
		if (jsFValue_Failed(key)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	}
	TDOMArgs_GetItem(in_argv, 1, &value);
	if (!TDOMValue_IsDOMString(&value)) {
		value = jsFValue_PrimitiveToString(value, in_argv);
		if (jsFValue_Failed(value)) {
			TScriptEngine_SetFatalError(in_engine);
			return;
		}
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT || entry->fBase.fType == SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT);

	ret = TDOMBindWebStorageObjEntry_SetItem(&entry->fWebStorageObj, bind, in_engine, &key, &value);

	TDOMBind_UnlockEntry(bind, entry_pix);

	switch (ret) {
	case SLIM_E_OK:
		TScriptEngine_SetReturn_void(in_engine);
		break;
	case SLIM_E_WOULDBLOCK:
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_EXCEPTION:
		TScriptEngine_ThrowQuoteExceededException(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		break;
	case SLIM_E_GENERIC:
		TScriptEngine_SetFatalError(in_engine);
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		TScriptEngine_SetReturn_void(in_engine);
		break;
	}
	/* TDOMValue do not have to delete */

#else /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clear()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
}


void
DOM0_Method_setTimeout(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_setTimeout);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setTimeout()"));
    /*
      Window                    retval = long, args = {in DOMString expression,  in long msec, in Function function,  in long msec,  in arg1,  argN}, exceptions = {}
    */

	TScriptEngine_SetTimer(in_engine, in_obj, in_argv, slim_false /* one shot */);
}


void
DOM0_Method_clearInterval(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_clearInterval);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearInterval()"));
    /*
      Window                    retval = void, args = {in long intervalID}, exceptions = {}
    */

	TScriptEngine_ClearTimer(in_engine, in_obj, in_argv);
}


void
DOM0_Method_clearTimeout(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_clearTimeout);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearTimeout()"));
    /*
      Window                    retval = void, args = {in long timeoutID}, exceptions = {}
    */

	TScriptEngine_ClearTimer(in_engine, in_obj, in_argv);
}
void
DOM0_Method_clearTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	/* clearTimer(Number timerID) */
	SLIM_ENTER(CEADOM_Method_clearTimer);
	TScriptEngine_ClearTimer(in_engine, in_obj, in_argv);
}

void
DOM0_Method_signText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMString text_to_sign = slim_nil, options = slim_nil, ca_list, str;
	TDOMStringFormatCookie cookie;
	slim_char *options_str, *signed_text;
	slim_int argc, i, result, signed_text_len;
	slim_split_ss ss[2];
	slim_bool select_cert, no_cert, b;
	slim_pix entry_pix;
	TDOMBindEntry *entry;
	TDOMBindCryptoSignTextInfo info;
	engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

    SLIM_ENTER(DOM0_Method_signText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method signText()"));
    /*
      Crypto                    retval = , args = {in DOMString text,  in DOMString selectionStyle,  [in DOMString authority1,  ... N]}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_signText->fArgs) {
		TBrowserPane *pane;
		if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = TDOMBind_LockEntry(bind, entry_pix);
		if (!TDOMBindCryptoObjEntry_CheckMethodStarted(&entry->fCryptoObj, SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_ALL)) {

			TDOMBindCryptoSignTextInfo_Initialize(&info);

			argc = TDOMArgs_Length(in_argv);
			text_to_sign = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!text_to_sign)
				goto exit;
			options = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!options)
				goto exit;
	
			options_str = TDOMString_Locate(options);
			SLIM_SPLIT_SS_SET(ss[0], options_str, TDOMString_Length(options));

			select_cert = slim_true; /* means defaut is "ask" */
			no_cert = slim_false;
			while (slim_spltoken_delim_ctype(&ss[0], SLIM_CLIB_CTYPE_WHITE)){
				if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("auto"), 4))
					select_cert = slim_false;
				else if (slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T("nocert"), 6))
					no_cert = slim_true;
			}
			TDOMString_Unlocate(options);
		
			if (select_cert)
				info.fOptions |= SLIM_DOM_BIND_CRYPTO_OPTION_ASK;
			else
				info.fOptions |= SLIM_DOM_BIND_CRYPTO_OPTION_AUTO;
			if (no_cert)
				info.fOptions |= SLIM_DOM_BIND_CRYPTO_OPTION_NOCERT;

			ca_list = slim_nil;
			if (argc > 2) {
				/* convert each argument to string */
				for (i=2; i<argc; i++) {
					if (!TDOMArgs_ToString(in_engine, in_argv, i)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
						goto exit;
					}
				}
	
				ca_list = DOMString_NewSS(slim_nil, 0);
				if (!ca_list) {
					TScriptEngine_SetMemoryError(in_engine);
					goto exit;
				}

				TDOMString_StartFormat(ca_list, &cookie);
				for (i=2; i<argc; i++) {
					v = TDOMArgs_GetItem(in_argv, i);
					b = TDOMString_FormatTDOMValue(ca_list, &cookie, &v);
					if (!b) {
						TDOMString_EndFormat(ca_list, &cookie);
						TDOMString_Delete(ca_list);
						TScriptEngine_SetMemoryError(in_engine);
						goto exit;
					}
					if (i < argc-1) { 
						b = TDOMString_FormatCS(ca_list, &cookie, SLIM_T(', '));
						if (!b) {
							TDOMString_EndFormat(ca_list, &cookie);
							TDOMString_Delete(ca_list);
							TScriptEngine_SetMemoryError(in_engine);
							goto exit;
						}
					}
				}
				TDOMString_EndFormat(ca_list, &cookie);
			}

			info.fText = TDOMString_Lock(text_to_sign);
			info.fTextLength = TDOMString_Length(text_to_sign);
			if (ca_list) {
				info.fCAList = TDOMString_Lock(ca_list);
				info.fCAListLen = TDOMString_Length(ca_list);
			}
			info.fCharset = TBrowserPane_InternalCharSet(pane);
			result = TDOMBindCryptoObjEntry_NotifyStartSignText(&entry->fCryptoObj, &info);
			if (ca_list) {
				TDOMString_Unlock(ca_list);
				TDOMString_Delete(ca_list);
			}
			TDOMString_Unlock(text_to_sign);
			if (result != SLIM_E_OK) {
				if (result == SLIM_E_NOTSUPPORTED)
					TScriptEngine_SetReturn_void(in_engine);
				else if (result == SLIM_E_NOMEM)
					TScriptEngine_SetMemoryError(in_engine);
				else {
					SLIM_ASSERT(slim_false);
					TScriptEngine_SetReturn_void(in_engine);
				}
				goto exit;
			}

		}

		result = TDOMBindCryptoObjEntry_SignText(&entry->fCryptoObj, &signed_text, &signed_text_len);
		switch (result) {
		case SLIM_E_WOULDBLOCK:
			TScriptEngine_WouldBlock(in_engine);
			break;
		case SLIM_E_NOMEM:
			TDOMBindCryptoObjEntry_NotifyEndSignText(&entry->fCryptoObj);
			TScriptEngine_SetMemoryError(in_engine);
			break;
		case SLIM_E_OK:
			str = DOMString_NewSS(signed_text, signed_text_len);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
			} else {
				if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
					SLIM_ASSERT(0); /* ugh!; nothing to do ? */
				}
			}
			TDOMBindCryptoObjEntry_NotifyEndSignText(&entry->fCryptoObj);
			break;
		default:
			SLIM_ASSERT(slim_false);
			TDOMBindCryptoObjEntry_NotifyEndSignText(&entry->fCryptoObj);
			TScriptEngine_SetReturn_void(in_engine);
			break;
		}
exit:
		if (options) {
			TDOMString_Delete(options);
		}
		if (text_to_sign) {
			TDOMString_Delete(text_to_sign);
		}
		TDOMBind_UnlockEntry(bind, entry_pix);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "signText()");
		TScriptEngine_SetReturn_void(in_engine);
    }
#else /* SLIM_CONFIG_USE_DOM_CRYPTO */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "signText()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */
}


void
DOM0_Method_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_stop);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stop()"));
    /*
      Window                    retval = void, args = {}, exceptions = {}
    */

	if (TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TBrowserPane_Abort(pane, SLIM_PANE_ABORT_CONTENT);
	}
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_taintEnabled(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_taintEnabled);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method taintEnabled()"));
    /*
      Navigator                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_taintEnabled->fArgs) {
		/* data taint is disabled */
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "taintEnabled()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "taintEnabled()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM0_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_bool ret;
	engine_class = TScriptEngine_Class(in_engine);

    SLIM_ENTER(DOM0_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    /*
      Bar                       retval = DOMString, args = {}, exceptions = {}
      History                   retval = DOMString, args = {}, exceptions = {}
      Location                  retval = DOMString, args = {}, exceptions = {}
      MimeTypeArray             retval = DOMString, args = {}, exceptions = {}
      MimeType                  retval = DOMString, args = {}, exceptions = {}
      PositionError             retval = DOMString, args = {}, exceptions = {}
      Geolocation               retval = DOMString, args = {}, exceptions = {}
      Navigator                 retval = DOMString, args = {}, exceptions = {}
      PluginArray               retval = DOMString, args = {}, exceptions = {}
      Plugin                    retval = DOMString, args = {}, exceptions = {}
      Screen                    retval = DOMString, args = {}, exceptions = {}
      WindowCollection          retval = DOMString, args = {}, exceptions = {}
      Crypto                    retval = DOMString, args = {}, exceptions = {}
      Window                    retval = DOMString, args = {}, exceptions = {}
      Storage                   retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_toString->fArgs) {
		
		slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
		TDOMString str;

		if (iftype == SLIM_DOM0_IF_Location) {
			/* location object is displayed as URL */
			TURLString url;
			TString fragment;
			
			url = TDOMObj_GetLocation(engine_class, in_obj);
			fragment = url ? TDOMObj_GetFragment(engine_class, in_obj) : slim_nil;
			if (url)
				str = DOMString_NewUS(url);
			else
				str = DOMString_NewSS(slim_nil, 0);
			if (!str)
				goto to_string_nomemory;
			if (fragment) {
				TDOMStringFormatCookie cookie;
				TDOMString_StartFormat(str, &cookie);
				ret = TDOMString_FormatCS(str, &cookie, TString_Lock(fragment));
				TString_Unlock(fragment);
				TDOMString_EndFormat(str, &cookie);
				if (!ret) {
					TDOMString_Delete(str);
					goto to_string_nomemory;
				}
			}
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
			return;
		} else {
			TDOMStringFormatCookie cookie;
			TDOMBindClass *bind_class;
			TDOMBind *bind;
			slim_char *cs;
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
			bind = TDOMObj_GetBind(engine_class, in_obj);
			str = DOMString_NewCS(SLIM_T("[object "));
			if (!str)
				goto to_string_nomemory;
			TDOMString_StartFormat(str, &cookie);
			cs = slim_nil;
			if (bind_class->fObjNameProc)
				cs = (*bind_class->fObjNameProc)(bind, in_obj);
			if (!cs)
				cs = DOMBind_GetIFName(bind_class, iftype);
			if (!TDOMString_FormatCS(str, &cookie, cs))
				goto to_string_format_nomemory;
			if (!TDOMString_FormatCS(str, &cookie, SLIM_T("]")))
				goto to_string_format_nomemory;
			TDOMString_EndFormat(str, &cookie);
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
			return;

		to_string_format_nomemory:
			TDOMString_EndFormat(str, &cookie);
			TDOMString_Delete(str);
		to_string_nomemory:
			TScriptEngine_SetMemoryError(in_engine);
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    /*
      Bar                       retval = DOMString, args = {}, exceptions = {}
      History                   retval = DOMString, args = {}, exceptions = {}
      Location                  retval = DOMString, args = {}, exceptions = {}
      MimeTypeArray             retval = DOMString, args = {}, exceptions = {}
      MimeType                  retval = DOMString, args = {}, exceptions = {}
      PositionError             retval = DOMString, args = {}, exceptions = {}
      Geolocation               retval = DOMString, args = {}, exceptions = {}
      Navigator                 retval = DOMString, args = {}, exceptions = {}
      PluginArray               retval = DOMString, args = {}, exceptions = {}
      Plugin                    retval = DOMString, args = {}, exceptions = {}
      Screen                    retval = DOMString, args = {}, exceptions = {}
      WindowCollection          retval = DOMString, args = {}, exceptions = {}
      Crypto                    retval = DOMString, args = {}, exceptions = {}
      Window                    retval = DOMString, args = {}, exceptions = {}
      Storage                   retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_valueOf->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_version(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TVersionInfo ver;
	TDOMStringFormatCookie cookie;
	TDOMString str;

    SLIM_ENTER(DOM0_Method_version);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method version()"));
    /*
      NetFront                  retval = DOMString, args = {}, exceptions = {}
    */

	str = DOMString_NewSS(slim_nil, 0);
	if (!str) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	slim_get_version(&ver);
	TDOMString_StartFormat(str, &cookie);
	if (!TDOMString_FormatInt(str, &cookie, ver.fMajor)) {
		goto format_memory_error;
	}
	if (!TDOMString_FormatCS(str, &cookie, SLIM_T("."))) {
		goto format_memory_error;
	}
	if (!TDOMString_FormatInt(str, &cookie, ver.fMinor)) {
		goto format_memory_error;
	}
	TDOMString_EndFormat(str, &cookie);
	if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
		SLIM_ASSERT(0); /* ugh!; nothing to do ? */
	}
	return;
format_memory_error:
	TDOMString_EndFormat(str, &cookie);
	TDOMString_Delete(str);
	TScriptEngine_SetMemoryError(in_engine);
	return;
}


void
DOM0_Method_watchPosition(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMValue v;
	TDOMObj fobj_success, fobj_error, obj_options;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	slim_pix entry_pix;
	slim_int argc;
	slim_int result;
	slim_int watch_id;

    SLIM_ENTER(DOM0_Method_watchPosition);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method watchPosition()"));
    /*
      Geolocation               retval = long, args = {in PositionCallback successCallback, in PositionErrorCallback errorCallback, in PositionOptions options}, exceptions = {}
    */

	result = SLIM_E_OK;

	argc = TDOMArgs_Length(in_argv);
    if (argc < 1) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "watchPosition()");
		TScriptEngine_SetTypeError(in_engine);
		goto exit;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		goto exit;
	}

	TDOMArgs_GetItem(in_argv, 0, &v);
	fobj_success = TDOMValue_FObj(&v);
	if (!fobj_success) {
		TScriptEngine_SetTypeError(in_engine);
		goto exit;
	}

	fobj_error = TDOMObj_Nil;
	if (2 <= argc) {
		TDOMArgs_GetItem(in_argv, 1, &v);
		fobj_error = TDOMValue_FObj(&v);
#ifndef STB_PATCHES_254
		if (!fobj_error) {
			if(!TDOMValue_IsNull(&v))
				TScriptEngine_SetTypeError(in_engine);
			goto exit;
		}
#endif
	}

	obj_options = TDOMObj_Nil;
	if (3 <= argc) {
		TDOMArgs_GetItem(in_argv, 2, &v);
#ifdef STB_PATCHES_254
		if (TDOMValue_IsObj(&v)) {
			obj_options = TDOMValue_GetObj(&v);
		}	
#else
		if (!TDOMValue_IsObj(&v)) {
			goto exit;
		}
		obj_options = TDOMValue_GetObj(&v);
#endif
	}

	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = TDOMBind_LockEntry(bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT);
	result = TDOMBindGeolocationObjEntry_PostWatchPosition(&entry->fGeolocationObj, bind, in_engine, fobj_success, fobj_error, obj_options, &watch_id);
	TDOMBind_UnlockEntry(bind, entry_pix);
	if (result != SLIM_E_OK) {
		goto exit;
	}
	TScriptEngine_SetReturn_long(in_engine, watch_id);
	return;

exit:
	if (result == SLIM_E_OK) {
		TScriptEngine_SetReturn_void(in_engine);
	} else if (result == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetFatalError(in_engine);
	}
#else /* SLIM_CONFIG_USE_GEOLOCATION */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "watchPosition()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
}

void
DOM0_Method_log(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_log);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method log()"));
    SLIM_DP(("DOM0_Method_log"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_log->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "log()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "log()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_info(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_info);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method info()"));
    SLIM_DP(("DOM0_Method_info"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_info->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "info()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "info()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_warn(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_warn);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method warn()"));
    SLIM_DP(("DOM0_Method_warn"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_warn->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "warn()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "warn()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_error(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_error);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method error()"));
    SLIM_DP(("DOM0_Method_error"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_error->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "error()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "error()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_exception(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_exception);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method exception()"));
    SLIM_DP(("DOM0_Method_exception"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_exception->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "exception()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "exception()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_assert(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_assert);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method assert()"));
    SLIM_DP(("DOM0_Method_assert"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_assert->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "assert()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "assert()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_dir(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_dir);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method dir()"));
    SLIM_DP(("DOM0_Method_dir"));
    /*
      console                   retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_dir->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "dir()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "dir()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_dirxml(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_dirxml);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method dirxml()"));
    SLIM_DP(("DOM0_Method_dirxml"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_dirxml->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "dirxml()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "dirxml()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_trace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_trace);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method trace()"));
    SLIM_DP(("DOM0_Method_trace"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_trace->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "trace()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "trace()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_group(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_group);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method group()"));
    SLIM_DP(("DOM0_Method_group"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_group->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "group()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "group()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_groupCollapsed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_groupCollapsed);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method groupCollapsed()"));
    SLIM_DP(("DOM0_Method_groupCollapsed"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_groupCollapsed->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "groupCollapsed()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "groupCollapsed()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_groupEnd(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_groupEnd);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method groupEnd()"));
    SLIM_DP(("DOM0_Method_groupEnd"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_groupEnd->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "groupEnd()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "groupEnd()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_time(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_time);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method time()"));
    SLIM_DP(("DOM0_Method_time"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_time->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "time()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "time()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_timeEnd(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_timeEnd);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method timeEnd()"));
    SLIM_DP(("DOM0_Method_timeEnd"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_timeEnd->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "timeEnd()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "timeEnd()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_profile(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_profile);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method profile()"));
    SLIM_DP(("DOM0_Method_profile"));
    /*
      console                   retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_profile->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "profile()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "profile()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_profileEnd(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_profileEnd);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method profileEnd()"));
    SLIM_DP(("DOM0_Method_profileEnd"));
    /*
      console                   retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_profileEnd->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "profileEnd()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "profileEnd()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM0_Method_count(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_count);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method count()"));
    SLIM_DP(("DOM0_Method_count"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_count->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "count()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "count()");
    TScriptEngine_SetReturn_void(in_engine);
}

void
DOM0_Method_table(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM0_Method_table);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method table()"));
    SLIM_DP(("DOM0_Method_table"));
    /*
      console                   retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM0M_table->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "table()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "table()");
    TScriptEngine_SetReturn_void(in_engine);
}

SII_ROM jsbFNativeFunctionProc DOM0__method__log__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__info__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__warn__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__error__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__assert__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__dir__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__dirxml__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__trace__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__group__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__groupCollapsed__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__groupEnd__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__time__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__timeEnd__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__profile__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__profileEnd__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__count__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__exception__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__table__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__AddFavorite__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__addEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__alert__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__assign__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__attachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__back__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__blur__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__captureEvents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__debug__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__clear__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__clearInterval__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__clearTimeout__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__clearWatch__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__close__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__confirm__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__detachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__disableExternalCapture__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__dispatchEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__enableExternalCapture__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__find__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__focus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__forward__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__genEnrollReq__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToStringProgressive5,
	DOMUtil_ToStringProgressive6,
	DOMUtil_ToStringProgressive7,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__getComputedStyle__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__getCurrentPosition__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__getItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__go__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__handleEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__requestFocus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__home__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__javaEnabled__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__key__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__keyGen__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToStringProgressive4,
	DOMUtil_ToStringProgressive5,
	DOMUtil_ToStringProgressive6,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__moveBy__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__moveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__open__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__parseFromString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__postMessage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__preference__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__print__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__prompt__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__pushState__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__random__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__refresh__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__releaseEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__reload__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__removeEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__removeItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__replace__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__replaceState__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__resizeBy__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__resizeTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__routeEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__savePreferences__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__scroll__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__scrollBy__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__scrollTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__openURL__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__serializeToString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__setInterval__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOM0_Method_setIntervalProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_JustPushProgressiveX,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__setItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

#define DOM0_Method_setTimeoutProgressive0 DOM0_Method_setIntervalProgressive0

SII_ROM jsbFNativeFunctionProc DOM0__method__setTimeout__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOM0_Method_setTimeoutProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_JustPushProgressiveX,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__signText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressiveX,
	DOMUtil_Common_DOMMethodRetry,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__stop__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__taintEnabled__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__clearTimer__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};
SII_ROM jsbFNativeFunctionProc DOM0__method__version__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

SII_ROM jsbFNativeFunctionProc DOM0__method__watchPosition__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

/*cehtml window.setTimer */
SII_ROM jsbFNativeFunctionProc DOM0__method__setTimer__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOM0_Method_setIntervalProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM0_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */



