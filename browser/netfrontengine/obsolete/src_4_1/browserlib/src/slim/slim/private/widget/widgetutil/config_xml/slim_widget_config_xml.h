/*
	slim_widget_config_xml.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WIDGET_CONFIG_XML_H_PRIVATE
#define SLIM_WIDGET_CONFIG_XML_H_PRIVATE

#include <slim/slim.h>
#include <slim/basis/base.h>

SLIM_BEGIN_C_LINKAGE

slim_int WidgetConfigXMLParser_MakeEmptyAttrString(TString *out_value);
slim_int WidgetConfigXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, TString *out_value);
slim_int WidgetConfigXMLParser_GetAttrInteger(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_int *out_value);
#ifdef SLIM_CONFIG_USE_JIL_SILVER
slim_int WidgetConfigXMLParser_GetAttrIntegerWithValidation(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_int *out_value);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
slim_int WidgetConfigXMLParser_GetAttrBoolean(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_bool *out_value);
slim_pix TWidgetConfigXMLParser_CurrentElementPix(TWidgetConfigXMLParser *self);

void TWidgetConfigXMLParser_InitializeNSMethodTable(TWidgetConfigXMLParser *self);
void TWidgetConfigXMLParser_IgnoreCurrentElement(TWidgetConfigXMLParser *self);

SLIM_END_C_LINKAGE
#endif
