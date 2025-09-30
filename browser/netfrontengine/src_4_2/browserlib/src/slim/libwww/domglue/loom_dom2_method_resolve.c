/*
	loom_dom2_method_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom2bind.h>


#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_DOM2IFName[] =
{
	SLIM_T("CSS2Properties"),
	SLIM_T("CurrentStyle"),
	SLIM_T("ComputedStyle"),
	SLIM_T("StyleSheetList"),
	SLIM_T("StyleSheet"),
	SLIM_T("MediaList"),
	SLIM_T("CSSStyleDeclaration"),
};

SLIM_PRIVATE SLIM_ROM TDOMMethodProcInfo cSlim_DOM2Method_Proc[SLIM_TOKEN_DOM2M_TOKENS] =
{
	{SLIM_TKNAM_DOM2M_append, DOM2_Method_append, 1, DOM2_MethodPreCheck, DOM2__method__append__ProcArray, sii_nil},	/* append */
	{SLIM_TKNAM_DOM2M_delete, DOM2_Method_delete, 1, DOM2_MethodPreCheck, DOM2__method__delete__ProcArray, sii_nil},	/* delete */
	{SLIM_TKNAM_DOM2M_getPropertyValue, DOM2_Method_getPropertyValue, 1, DOM2_MethodPreCheck, DOM2__method__getPropertyValue__ProcArray, sii_nil},	/* getPropertyValue */
	{SLIM_TKNAM_DOM2M_item, DOM2_Method_item, 1, DOM2_MethodPreCheck, DOM2__method__item__ProcArray, sii_nil},	/* item */
	{SLIM_TKNAM_DOM2M_setProperty, DOM2_Method_setProperty, 3, DOM2_MethodPreCheck, DOM2__method__setProperty__ProcArray, sii_nil},	/* setProperty */
	{SLIM_TKNAM_DOM2M_toString, DOM2_Method_toString, 0, DOM2_MethodPreCheck, DOM2__method__toString__ProcArray, sii_nil},	/* toString */
	{SLIM_TKNAM_DOM2M_valueOf, DOM2_Method_valueOf, 0, DOM2_MethodPreCheck, DOM2__method__valueOf__ProcArray, sii_nil},	/* valueOf */
};

void
TDOMModuleEntry_SetDOM2IFNameTable(TDOMModuleEntry *self)
{
	self->fIFNameTable = (slim_char **)cSlim_DOM2IFName;
}

void
TDOMModuleEntry_SetDOM2MethodProcTable(TDOMModuleEntry *self)
{
	self->fMethodProcTable = (TDOMMethodProcInfo *)cSlim_DOM2Method_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


