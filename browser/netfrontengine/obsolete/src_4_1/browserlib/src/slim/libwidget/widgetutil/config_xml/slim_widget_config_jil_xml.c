/*
	slim_widget_config_jil_xml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_BRONZE

#include <slim/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_jil_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgel.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgelid.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgat.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgatid.h>

#ifdef SLIM_CONFIG_USE_JIL_SILVER
static void
TWidgetConfigJILMaximumXMLInfo_Clear(TWidgetConfigJILMaximumXMLInfo * self)
{
	self->fHeight = 0;
	self->fWidth = 0;
}

static slim_bool
TWidgetConfigJILMaximumXMLInfo_Clone(TWidgetConfigJILMaximumXMLInfo *self, TWidgetConfigJILMaximumXMLInfo *out_info)
{
	out_info->fHeight = self->fHeight;
	out_info->fWidth = self->fWidth;

	return slim_true;
}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

void
TWidgetConfigJILXMLInfo_Clear(TWidgetConfigJILXMLInfo * self)
{
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	TWidgetConfigJILMaximumXMLInfo_Clear(&self->fJILMaximum);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
}

slim_bool
TWidgetConfigJILXMLInfo_Clone(TWidgetConfigJILXMLInfo *self, TWidgetConfigJILXMLInfo *out_info)
{
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	if (!TWidgetConfigJILMaximumXMLInfo_Clone(&self->fJILMaximum, &out_info->fJILMaximum)) {
		goto error_exit;
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	return slim_true;

#ifdef SLIM_CONFIG_USE_JIL_SILVER
error_exit:
	return slim_false;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
}

#ifdef SLIM_CONFIG_USE_JIL_SILVER
static slim_int
TWidgetConfigXMLParser_HandleMaximumElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;

	result = WidgetConfigXMLParser_GetAttrIntegerWithValidation(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_width, SLIM_TKLEN_WCFGAT_width, &self->fConfigXMLInfo->fJilInfo.fJILMaximum.fWidth);
	if (result != SLIM_SAXHNDL_E_OK) {
		if (result != SLIM_SAXHNDL_E_NOTFOUND) {
			return result;
		}
	} else if (self->fConfigXMLInfo->fJilInfo.fJILMaximum.fWidth <= 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	result = WidgetConfigXMLParser_GetAttrIntegerWithValidation(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_height, SLIM_TKLEN_WCFGAT_height, &self->fConfigXMLInfo->fJilInfo.fJILMaximum.fHeight);
	if (result != SLIM_SAXHNDL_E_OK) {
		if (result == SLIM_SAXHNDL_E_NOTFOUND) {
			return SLIM_SAXHNDL_E_OK;
		} else {
			return result;
		}
	} else if (self->fConfigXMLInfo->fJilInfo.fJILMaximum.fHeight <= 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	return result;
}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

slim_int
WidgetConfigJILXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TWidgetConfigXMLParser *parser;
	TWidgetConfigXMLElementInfo *info;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	info = WidgetConfigXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		if (parser->fState == SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE) {
			/*
			 * Invalid root element.
			 * No worth to continue parsing.
			 */
			return SLIM_SAXHNDL_E_PARSE;
		}
		goto unknown_element;
	}

	result = SLIM_SAXHNDL_E_OK;

	switch (parser->fState) {
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET:
		switch (info->fBase.fID) {
#ifdef SLIM_CONFIG_USE_JIL_SILVER
		case SLIM_TKID_WCFGEL_maximum_display_mode:
			if (!WidgetConfigXMLParser_IsJIL12NS(in_namespace_uri)) {
				goto unknown_element;
			}
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_MAXIMUM) {
				goto unknown_element;
			}
			result = TWidgetConfigXMLParser_HandleMaximumElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_MAXIMUM;
			}
			break;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
		default:
			goto unknown_element;
		}
		break;
	default:
		goto unknown_element;
	}

	return result;

unknown_element:
	TWidgetConfigXMLParser_IgnoreCurrentElement(parser);
	return SLIM_SAXHNDL_E_OK;
}

slim_int
WidgetConfigJILXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)
{
	TWidgetConfigXMLParser *parser;
	TWidgetConfigXMLElementInfo *info;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	info = WidgetConfigXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (parser->fState) {
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_MAXIMUM:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_MAXIMUM;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

slim_int
WidgetConfigJILXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	return SLIM_SAXHNDL_E_OK;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST

#ifdef SLIM_CONFIG_USE_JIL_SILVER
void
WidgetConfigXMLParser_TEST_maximum_display_mode(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info, copy;
	slim_int len, result;
	slim_bool success;
	slim_char *xml = SLIM_T(
		"<widget xmlns:jil='http://www.jil.org/ns/widgets1.2'>\n"
		" <jil:maximum_display_mode height='100' width='150'>\n"
		" </jil:maximum_display_mode>\n"
		" <jil:maximum_display_mode height='200' width='10' />\n"
		"</widget>");
	slim_char *xml_float = SLIM_T(
		"<widget xmlns:jil='http://www.jil.org/ns/widgets1.2'>\n"
		" <jil:maximum_display_mode width='1.1'>\n"
		" </jil:maximum_display_mode>\n"
		"</widget>");
	slim_char *xml_minus = SLIM_T(
		"<widget xmlns:jil='http://www.jil.org/ns/widgets1.2'>\n"
		" <jil:maximum_display_mode height='-1' />\n"
		"</widget>");
	slim_char *xml_zero = SLIM_T(
		"<widget xmlns:jil='http://www.jil.org/ns/widgets1.2'>\n"
		" <jil:maximum_display_mode width='0'>\n"
		" </jil:maximum_display_mode>\n"
		"</widget>");
	slim_char *xml_str = SLIM_T(
		"<widget xmlns:jil='http://www.jil.org/ns/widgets1.2'>\n"
		" <jil:maximum_display_mode height='ab' />\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&copy, 0, sizeof(TWidgetConfigXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	success = TWidgetConfigJILXMLInfo_Clone(&info.fJilInfo, &copy.fJilInfo);
	SLIM_ASSERT(success);
	SLIM_ASSERT(copy.fJilInfo.fJILMaximum.fHeight == 100);
	SLIM_ASSERT(copy.fJilInfo.fJILMaximum.fWidth == 150);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLInfo_Finalize(&copy);
	TWidgetConfigXMLParser_Finalize(&parser);

	len = slim_strlen(xml_float);
	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml_float, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	len = slim_strlen(xml_minus);
	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml_minus, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	len = slim_strlen(xml_zero);
	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml_zero, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	len = slim_strlen(xml_str);
	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml_str, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */

#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
