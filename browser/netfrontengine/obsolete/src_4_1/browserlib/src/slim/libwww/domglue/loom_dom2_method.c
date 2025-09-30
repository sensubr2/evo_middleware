/*
	slim_dom2_method.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

void
DOM2_Method_append(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_append);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method append()"));
    /*
      MediaList                 retval = void, args = {in DOMString newMedium}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_append->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "append()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "append()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_delete(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_delete);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method delete()"));
    /*
      MediaList                 retval = void, args = {in DOMString oldMedium}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_delete->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "delete()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "delete()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_int iftype, index, err;
	TDOMObj obj;

    SLIM_ENTER(DOM2_Method_item);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method item()"));
    /*
      StyleSheetList            retval = StyleSheet, args = {in unsigned long index}, exceptions = {}
      MediaList                 retval = DOMString, args = {in unsigned long index}, exceptions = {}
    */

	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM2_IF_StyleSheetList) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		err = DOMUtil_StyleSheetListItem(bind_class, in_engine, in_obj, index, &obj);
		if (err == SLIM_E_OK) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		} else if (err == SLIM_E_NOTFOUND) {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "item()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    /*
      CSS2Properties            retval = DOMString, args = {}, exceptions = {}
      CurrentStyle              retval = DOMString, args = {}, exceptions = {}
      StyleSheetList            retval = DOMString, args = {}, exceptions = {}
      StyleSheet                retval = DOMString, args = {}, exceptions = {}
      MediaList                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_toString->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM2_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM2_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    /*
      CSS2Properties            retval = DOMString, args = {}, exceptions = {}
      CurrentStyle              retval = DOMString, args = {}, exceptions = {}
      StyleSheetList            retval = DOMString, args = {}, exceptions = {}
      StyleSheet                retval = DOMString, args = {}, exceptions = {}
      MediaList                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM2M_valueOf->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__append__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__delete__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom2__item__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom2__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

SII_ROM jsbFNativeFunctionProc nivFHostWindow__method__dom2__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM2_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

