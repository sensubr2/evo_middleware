/*
	loom_jserr.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

#ifndef STB_PATCHES_131
/* STB_PATCHES_131 because newer version of JSErrorObject_New in loom_jsutil.c exists */
/* TJSErrorObject */
TJSObject
JSErrorObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_int in_type)
{
	jsFCellObject *o = sii_nil;
	jsbFThread *thread = sii_reint_cast(jsbFThread *, in_thrd->fThread);

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_ERROROBJECT);
	switch (in_type)
	{
	case JS_ERR_ERROR:
		o = jsFState_NewCellErrorObject(thread);
		break;
	case JS_ERR_TYPEERROR:
		o = jsFState_NewCellTypeErrorObject(thread, jsFState_ERROR_NO_MESSAGE, sii_nil);
		break;
	case JS_ERR_URIERROR:
		o = jsFState_NewCellURIErrorObject(thread, jsFState_ERROR_NO_MESSAGE);
		break;
	default:
		SLIM_ASSERT(0);
	}
	/* error object is locked in Loom GC root until the object will be set to Silkworm stack. */
	if (o) {
		o->fPrototype = iTJSObject_CellObject(TJSContextObject_ObjectPrototype(TJSThread_JSClass(in_thrd), in_context_object));
		if (!TJSObject_GCLock(in_thrd->fClass, sii_reint_cast(TJSObject, o)))
			o = sii_nil;
	}
	if (o == sii_nil) {
		TJSThread_SetMemoryError(in_thrd);
	}
	SLIM_FROM_POP();
	return sii_reint_cast(TJSObject, o); /* Ugh!: [loom] error object is not a TJSObject!!! */
}
#endif /* STB_PATCHES_131 */
#endif /* end SLIM_CONFIG_LOOM */
