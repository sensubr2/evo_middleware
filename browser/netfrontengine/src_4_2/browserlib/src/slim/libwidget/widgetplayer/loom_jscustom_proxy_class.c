/*
	loom_jscustom_proxy_class.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  loom_jscustom_proxy_class.c
 */

#include <slim/widget/widgetplayer/widget/widget.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_USE_JS_CUSTOM

#include <slim/private/widget/widgetplayer/widget/loom_jscustom.h>

SII_ROM jsFObjectClass TJSProxyObject_gClass = {
    &JSObject_gClass,
	SII_VCNAM_JSID_Object, /* It has to fix */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl TJSProxyObject_gVTable = {
	{ jsFCellObject__ValueVTable, JSObject__Tidy, jsFCellObject__CountChildCells, jsFCellObject__GetNthField, sii_nil, },
	TJSProxyObject__GetOwnRef,
	TJSProxyObject__GetOwnRefK,
	jsFCellObject__DefaultValue,
	jsFCellObject__Construct,
	jsFCellObject__Call,
	jsFCellObject__ExecProgress,
	jsFCellObject__InitialPrototype,
	jsFCellObject__EnumeratePropertyName,
	jsFCellObject__HasInstance,
	jsFCellObject__GetEqValue,
	&TJSProxyObject_gClass,
};
SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TJSProxyObject_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__GetUndefined,
	jsFOwnPropertyRef__ObjectAdd,
	jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl TJSProxyObject_gPropRefVTable_Found = {
    TJSProxyObject_OwnPropertyRef__Found,
	jsFOwnPropertyRef__ObjectAdd,
	jsFOwnPropertyRef__DeleteNone,
};


void
TJSProxyObjectClass_SetClassTable(TJSProxyObjectClass *in_class) {
	in_class->fVTable = (jsFCellObject_vtbl *)&TJSProxyObject_gVTable;
	in_class->fPropRefVTableNotFound = (jsFOwnPropertyRef_vtbl *)&TJSProxyObject_gPropRefVTable_NotFound;
	in_class->fPropRefVTableFound = (jsFOwnPropertyRef_vtbl *)&TJSProxyObject_gPropRefVTable_Found;
}

#else
typedef slim_int slim_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#endif /* SLIM_CONFIG_LOOM */

SLIM_END_C_LINKAGE
