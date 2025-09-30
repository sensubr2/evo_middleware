/*
	slim_widget_config_bondi_xml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI

#include <slim/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_bondi_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgel.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgelid.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgat.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgatid.h>

static void
TWidgetConfigBONDINetworkAccessXMLInfo_Clear(TWidgetConfigBONDINetworkAccessXMLInfo *self)
{
	if (self->fURI != slim_nil) {
		TString_Delete(self->fURI);
	}
	self->fURI = slim_nil;

	self->fSubdomains = slim_false;
}

void
TWidgetConfigBONDIXMLInfo_Clear(TWidgetConfigBONDIXMLInfo *self)
{
	slim_int i;
	TWidgetConfigBONDINetworkAccessXMLInfo *networkaccess;

	if (self->fNetworkAccessList != slim_nil) {
		networkaccess = slim_vhandle_lock(self->fNetworkAccessList);
		for (i = 0; i < self->fNetworkAccesses; i++) {
			TWidgetConfigBONDINetworkAccessXMLInfo_Clear(&networkaccess[i]);
		}
		slim_vhandle_unlock(self->fNetworkAccessList);
		slim_vhandle_free(self->fNetworkAccessList);
	}
	self->fNetworkAccesses = 0;
	self->fNetworkAccessList = slim_nil;
}

static slim_bool
TWidgetConfigBONDINetworkAccessXMLInfo_Clone(TWidgetConfigBONDINetworkAccessXMLInfo *self, TWidgetConfigBONDINetworkAccessXMLInfo *out_info)
{
	if (self->fURI != slim_nil) {
		out_info->fURI = String_NewTS(self->fURI);
		if (out_info->fURI == slim_nil) {
			return slim_false;
		}
	}
	out_info->fSubdomains = self->fSubdomains;

	return slim_true;
}

/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigBONDIXMLInfo_Clone(TWidgetConfigBONDIXMLInfo *self, TWidgetConfigBONDIXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigBONDINetworkAccessXMLInfo *src, *dst;

	if (self->fNetworkAccessList == slim_nil || self->fNetworkAccesses <= 0) {
		return slim_true;
	}

	out_info->fNetworkAccessList =
		slim_vhandle_zeroalloc(sizeof(TWidgetConfigBONDINetworkAccessXMLInfo) * self->fNetworkAccesses);
	if (out_info->fNetworkAccessList == slim_nil) {
		return slim_false;
	}

	/*
	 * To free allocated memory when memory error occurs, set fNetworkAccesses before allocating memory.
	 */
	out_info->fNetworkAccesses = self->fNetworkAccesses;

	src = slim_vhandle_lock(self->fNetworkAccessList);
	dst = slim_vhandle_lock(out_info->fNetworkAccessList);
	for (i = 0; i < self->fNetworkAccesses; i++) {
		if (!TWidgetConfigBONDINetworkAccessXMLInfo_Clone(&src[i], &dst[i])) {
			goto error_exit;
		}
	}
	slim_vhandle_unlock(out_info->fNetworkAccessList);
	slim_vhandle_unlock(self->fNetworkAccessList);

	return slim_true;

error_exit:
	slim_vhandle_unlock(out_info->fNetworkAccessList);
	slim_vhandle_unlock(self->fNetworkAccessList);
	return slim_false;
}

SLIM_API slim_int
TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(TWidgetConfigBONDIXMLInfo *self, slim_int in_index,
	TWidgetConfigBONDINetworkAccessXMLInfo *out_networkaccess)
{
	TWidgetConfigBONDINetworkAccessXMLInfo *networkaccess;

	SLIM_ASSERT(out_networkaccess != slim_nil);

	if (in_index < 0 || in_index >= self->fNetworkAccesses) {
		return SLIM_E_INVAL;
	}

	if (self->fNetworkAccessList == slim_nil) {
		return SLIM_E_INVAL;
	}

	networkaccess= slim_vhandle_lock(self->fNetworkAccessList);
	slim_memcpy(out_networkaccess, &networkaccess[in_index], sizeof(TWidgetConfigBONDINetworkAccessXMLInfo));
	slim_vhandle_unlock(self->fNetworkAccessList);

	return SLIM_E_OK;
}

slim_bool
TWidgetConfigXMLParser_HandleNetworkAccessElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigBONDINetworkAccessXMLInfo *networkaccess;

	if (self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList == slim_nil) {
		self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList = slim_vhandle_alloc(sizeof(TWidgetConfigBONDINetworkAccessXMLInfo));
		if (self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fBondiInfo.fNetworkAccesses = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList,
			sizeof(TWidgetConfigBONDINetworkAccessXMLInfo) * (self->fConfigXMLInfo->fBondiInfo.fNetworkAccesses + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fBondiInfo.fNetworkAccesses++;
	}

	networkaccess = slim_vhandle_lock(self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList);
	networkaccess += (self->fConfigXMLInfo->fBondiInfo.fNetworkAccesses - 1);
	slim_memset(networkaccess, 0, sizeof(TWidgetConfigBONDINetworkAccessXMLInfo));

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_uri, SLIM_TKLEN_WCFGAT_uri, slim_false, &networkaccess->fURI);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	networkaccess->fSubdomains = slim_false;/* set default value */
	result = WidgetConfigXMLParser_GetAttrBoolean(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_subdomains, SLIM_TKLEN_WCFGAT_subdomains, slim_true, &networkaccess->fSubdomains);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fBondiInfo.fNetworkAccessList);

	return result;
}

slim_int
WidgetConfigBONDIXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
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
		case SLIM_TKID_WCFGEL_network_access:
			result = TWidgetConfigXMLParser_HandleNetworkAccessElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_BONDI_NETWORK_ACCESS;
			}
			break;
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
WidgetConfigBONDIXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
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
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_BONDI_NETWORK_ACCESS:
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

slim_int
WidgetConfigBONDIXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	return SLIM_SAXHNDL_E_OK;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
void
WidgetConfigXMLParser_TEST_networkaccess(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigBONDINetworkAccessXMLInfo networkaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget xmlns:bondi='http://bondi.omtp.org/ns/widgets'>\n"
		" <bondi:network-access uri='http://hoge1' subdomains='true' />\n"
		" <network-access uri='http://hoge2' subdomains='true' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&networkaccess, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fBondiInfo.fNetworkAccesses == 2);
	SLIM_ASSERT(TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(&info.fBondiInfo, -1, &networkaccess) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(&info.fBondiInfo, 0, &networkaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(networkaccess.fURI, SLIM_T("http://hoge1")));
	SLIM_ASSERT(networkaccess.fSubdomains);
	SLIM_ASSERT(TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(&info.fBondiInfo, 1, &networkaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(networkaccess.fURI, SLIM_T("http://hoge2")));
	SLIM_ASSERT(networkaccess.fSubdomains);
	SLIM_ASSERT(TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(&info.fBondiInfo, 2, &networkaccess) == SLIM_E_INVAL);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */

#endif /* SLIM_CONFIG_USE_BONDI */
