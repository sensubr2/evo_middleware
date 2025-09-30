/*
	loom_jscustom.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  loom_jscustom.h
 */


#ifndef LOOM_JSCUSTOM_H_PRIVATE
#define LOOM_JSCUSTOM_H_PRIVATE

jsFPropertyRef_EError TJSProxyObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);
 
jsFPropertyRef_EError TJSProxyObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref);

jsFValue TJSProxyObject_OwnPropertyRef__Found(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);

void TJSProxyObjectClass_SetClassTable(TJSProxyObjectClass *in_class);

#endif /* LOOM_JSCUSTOM_H_PRIVATE */
