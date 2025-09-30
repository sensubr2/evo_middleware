/*
	slim_widget_config_bondi_xml.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WIDGET_CONFIG_BONDI_XML_H
#define SLIM_WIDGET_CONFIG_BONDI_XML_H

#include <slim/slim.h>
#include <slim/basis/base.h>

SLIM_BEGIN_C_LINKAGE

void TWidgetConfigBONDIXMLInfo_Clear(TWidgetConfigBONDIXMLInfo *self);
slim_bool TWidgetConfigBONDIXMLInfo_Clone(TWidgetConfigBONDIXMLInfo *self, TWidgetConfigBONDIXMLInfo *out_info);
slim_bool TWidgetConfigXMLParser_HandleNetworkAccessElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr);

slim_int WidgetConfigBONDIXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname, TXMLAttributes *in_attr);
slim_int WidgetConfigBONDIXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname);
slim_int WidgetConfigBONDIXMLContentHandler_Characters(TXMLContentHandler *in_handler,
	slim_char *in_str, slim_int in_off, slim_int in_len);

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
void WidgetConfigXMLParser_TEST_networkaccess(TWidgetConfigXMLParserClass *in_class);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */

SLIM_END_C_LINKAGE
#endif
