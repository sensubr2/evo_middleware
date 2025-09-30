/*
	ebljsext.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/dombind.h>
#include "ebl.h"

#ifdef EBL_USE_JAVASCRIPT_EXT
#include "eblprivate.h"

slim_int TBrowserPane_StartJSExt(TBrowserPane *self)
{
	TPageDepotScriptEngine *page_depot_script_engine;
	TJSContext jscontext;
	TJSObject global_object;
	TJSThread thread;
	TNF3JSExtClassFactory* factory = slim_nil;
	TNF3JSExtClass *nf3JsClassArray;
	slim_int classCount = 0;
	slim_int i = 0;
	slim_char* propertyText = slim_nil; 
	
	SLIM_DP(("start Javascript Extension"));
	page_depot_script_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(self), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (!page_depot_script_engine || !page_depot_script_engine->fContext)
		return SLIM_E_NOMEM;
	jscontext = (TJSContext)page_depot_script_engine->fContext;
	
	global_object = TJSContext_GObj(jscontext);
	thread = JSThread_New(jscontext);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	if(thread)
	{
		thread->fPageDepotScriptEngine = (slim_opaque)page_depot_script_engine;
	}
#endif
	factory = GetNF3JSExtClassFactory(TJSContext_JSClass(jscontext));
	nf3JsClassArray = factory->fClassArray;
	classCount = factory->fClassCount;
	propertyText =(slim_char*) factory->fRelationships;
	
	if (!thread)
		return SLIM_E_NOMEM;
	
	for(; i < classCount; ++i)
	{
		if (!TJSObject_PutDelayCConsObj(thread, global_object, &nf3JsClassArray[i].fDelayCConsObject))
			goto memory_error;
	}
	
	TJSThread_Delete(thread);
	if (propertyText)
	{
		thread = JSThread_NewSS((TJSContext)jscontext, propertyText, slim_strlen(propertyText), 1, JS_CODETYPE_GLOBAL, slim_nil);
		if (thread)
		{
			while(TJSThread_Progress(thread, 100) != SLIM_E_OK);
			TJSThread_Delete(thread);
		}
	}
	
	return SLIM_E_OK;
	
memory_error:
	TJSThread_Delete(thread);
	return SLIM_E_NOMEM;	
}

#endif

