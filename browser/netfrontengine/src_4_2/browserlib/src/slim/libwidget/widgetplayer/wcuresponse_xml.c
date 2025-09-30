/*
	wcuresponse_xml.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  wcuresponse_xml.c
 */

#include <slim/slim.h>
#include <slim/private/widget/widgetplayer/widget/wcresel.h>
#include <slim/private/widget/widgetplayer/widget/wcreselid.h>
#include <slim/private/widget/widgetplayer/widget/wcresat.h>
#include <slim/private/widget/widgetplayer/widget/wcresatid.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widgetcontentupdate.h>

enum {
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NONE = 0,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NFW,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_UPDATE,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_BLACKLISTED,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_FALSIFIED,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_IGNORE,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATES
};

enum {
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_NFW			= 0x00000001,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_WIDGET		= 0x00000002,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATE		= 0x00000004,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_BLACKLISTED	= 0x00000008,
	SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_FALSIFIED	= 0x00000010,
#ifndef STB_PATCHES_ST20
	,
#endif /* STB_PATCHES_ST20 */
};
#define SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_MASK (SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_NFW|SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_WIDGET)
#define SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATES_MASK (SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATE|SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_BLACKLISTED|SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_FALSIFIED)

#define TWContentResXMLParser_UpdateInput(self, str, len, eof) \
            TXMLReaderInput_Update(&(self)->fReaderInput, (str), (len), (eof))

static void
TWidgetContentResponseWidgetInfo_Initialize(TWidgetContentResponseWidgetInfo *self)
{
	slim_memset(self, 0, sizeof(TWidgetContentResponseWidgetInfo));

	self->fUpdateStatus = 9;
	self->fBlackListedStatus = 2;
	self->fFalsifiedStatus = 2;
}

static void
TWidgetContentResponseWidgetInfo_Clear(TWidgetContentResponseWidgetInfo *self)
{
	if (self->fContentId != slim_nil) {
		TString_Delete(self->fContentId);
	}
	self->fContentId = slim_nil;

	if (self->fTitle != slim_nil) {
		TString_Delete(self->fTitle);
	}
	self->fTitle = slim_nil;

	if (self->fVersion != slim_nil) {
		TString_Delete(self->fVersion);
	}
	self->fVersion = slim_nil;

	if (self->fUpdateURL != slim_nil) {
		TString_Delete(self->fUpdateURL);
	}
	self->fUpdateURL = slim_nil;
}

static void
TWidgetContentResponseInfo_Clear(TWidgetContentResponseInfo *self)
{
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int i;

	if (self->fName != slim_nil) {
		TString_Delete(self->fName);
	}
	self->fName = slim_nil;

	if (self->fWidgetInfoList != slim_nil) {
		widget_info = slim_vhandle_lock(self->fWidgetInfoList);
		for (i = 0; i < self->fWidgetInfoLen; i++) {
			TWidgetContentResponseWidgetInfo_Clear(&widget_info[i]);;
		}
		slim_vhandle_unlock(self->fWidgetInfoList);
		slim_vhandle_free(self->fWidgetInfoList);
	}
	self->fWidgetInfoList = slim_nil;
	self->fWidgetInfoLen = 0;
}

static slim_int
WContentResXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, TString *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name, value;
	TString str;

	result = SLIM_SAXHNDL_E_GENERIC;
	SLIM_SPLIT_SS_SET(name, in_name, in_len);

	/*
	 * Don't call TXMLAttributes_StartRead() before TXMLAttributes_GetIndex().
	 * TXMLAttributes_GetIndex() calls TXMLAttributes_EndRead() internally, therefore,
	 * TXMLAttributes_GetValue() fails.
	 */

	index = TXMLAttributes_GetIndex(in_attr, in_ns_uri, &name);
	if (index < 0) {
		if (in_optional) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	ok = TXMLAttributes_StartRead(in_attr);
	if (!ok) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &value.s, &value.len);
	if (!ok) {
		return SLIM_SAXHNDL_E_GENERIC;
	}

	str = String_NewSS(value.s, value.len);
	if (str == slim_nil) {
		result = SLIM_SAXHNDL_E_NOMEM;
		goto end;
	}

	*out_value = str;
	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static slim_int
WContentResXMLParser_GetAttrInteger(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_int *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name, value;

	result = SLIM_SAXHNDL_E_GENERIC;
	SLIM_SPLIT_SS_SET(name, in_name, in_len);

	/*
	 * Don't call TXMLAttributes_StartRead() before TXMLAttributes_GetIndex().
	 * TXMLAttributes_GetIndex() calls TXMLAttributes_EndRead() internally, therefore,
	 * TXMLAttributes_GetValue() fails.
	 */

	index = TXMLAttributes_GetIndex(in_attr, in_ns_uri, &name);
	if (index < 0) {
		if (in_optional) {
			return SLIM_SAXHNDL_E_OK;
		}
		return SLIM_SAXHNDL_E_PARSE;
	}

	ok = TXMLAttributes_StartRead(in_attr);
	if (!ok) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &value.s, &value.len);
	if (!ok) {
		result = SLIM_SAXHNDL_E_GENERIC;
		goto end;
	}

	*out_value = slim_ss_atoi(value.s, value.len, slim_nil, slim_nil);
	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static slim_int
TWContentResXMLParser_HandleNfwElement(TWContentResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetContentResponseInfo *info;
	slim_int result;

	info = &self->fResponseInfo;
	/* name */
	result = WContentResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_name, SLIM_TKLEN_WCRESAT_name, slim_true, &info->fName);

	return result;
}

static slim_int
TWContentResXMLParser_HandleWidgetElement(TWContentResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetContentResponseInfo *res_info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int result;
	slim_bool ok;

	res_info = &self->fResponseInfo;
	if (res_info->fWidgetInfoList == slim_nil) {
		res_info->fWidgetInfoList = slim_vhandle_alloc(sizeof(TWidgetContentResponseWidgetInfo));
		if (res_info->fWidgetInfoList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		res_info->fWidgetInfoLen = 1;
	} else {
		ok = slim_vhandle_realloc(res_info->fWidgetInfoList, sizeof(TWidgetContentResponseWidgetInfo) * (res_info->fWidgetInfoLen + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		res_info->fWidgetInfoLen++;
	}

	widget_info = slim_vhandle_lock(res_info->fWidgetInfoList);
	widget_info += (res_info->fWidgetInfoLen - 1);
	TWidgetContentResponseWidgetInfo_Initialize(widget_info);
	/* title */
	result = WContentResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_title, SLIM_TKLEN_WCRESAT_title, slim_false, &widget_info->fTitle);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
	/* id */
	result = WContentResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_id, SLIM_TKLEN_WCRESAT_id, slim_false, &widget_info->fContentId);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
	/* version */
	result = WContentResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_version, SLIM_TKLEN_WCRESAT_version, slim_false, &widget_info->fVersion);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
exit:
	slim_vhandle_unlock(self->fResponseInfo.fWidgetInfoList);
	return result;
}

static slim_int
TWContentResXMLParser_HandleUpdateElement(TWContentResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetContentResponseInfo *res_info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int result;

	res_info = &self->fResponseInfo;
	SLIM_ASSERT(res_info->fWidgetInfoList);
	widget_info = slim_vhandle_lock(res_info->fWidgetInfoList);
	widget_info += (res_info->fWidgetInfoLen - 1);

	/* status */
	result = WContentResXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_status, SLIM_TKLEN_WCRESAT_status, slim_false, &widget_info->fUpdateStatus);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
	/* updateurl */
	result = WContentResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_updateurl, SLIM_TKLEN_WCRESAT_updateurl, slim_true, &widget_info->fUpdateURL);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
exit:
	slim_vhandle_unlock(self->fResponseInfo.fWidgetInfoList);
	return result;
}

static slim_int
TWContentResXMLParser_HandleBlacklistedElement(TWContentResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetContentResponseInfo *res_info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int result;

	res_info = &self->fResponseInfo;
	SLIM_ASSERT(res_info->fWidgetInfoList);
	widget_info = slim_vhandle_lock(res_info->fWidgetInfoList);
	widget_info += (res_info->fWidgetInfoLen - 1);

	/* status */
	result = WContentResXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_status, SLIM_TKLEN_WCRESAT_status, slim_false, &widget_info->fBlackListedStatus);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
exit:
	slim_vhandle_unlock(self->fResponseInfo.fWidgetInfoList);
	return result;
}

static slim_int
TWContentResXMLParser_HandleFalsifiedElement(TWContentResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetContentResponseInfo *res_info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int result;

	res_info = &self->fResponseInfo;
	SLIM_ASSERT(res_info->fWidgetInfoList);
	widget_info = slim_vhandle_lock(res_info->fWidgetInfoList);
	widget_info += (res_info->fWidgetInfoLen - 1);

	/* status */
	result = WContentResXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCRESAT_status, SLIM_TKLEN_WCRESAT_status, slim_false, &widget_info->fFalsifiedStatus);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto exit;
	}
exit:
	slim_vhandle_unlock(self->fResponseInfo.fWidgetInfoList);
	return result;
}

static slim_pix
TWContentResXMLParser_CurrentElementPix(TWContentResXMLParser *self)
{
	return TTree_FirstChild(&self->fReader.fBase.fTree, self->fReader.fBase.fElementStackRoot);
}

static slim_int
WContentResXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TWContentResXMLParser *parser;
	TWContentResXMLElementInfo *info;

	parser = (TWContentResXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_IGNORE) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = WContentResXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		if (parser->fState == SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NONE) {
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
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NONE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCRESEL_nfw:
			if (parser->fFlag & SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_NFW) {
				goto unknown_element;
			}
			result = TWContentResXMLParser_HandleNfwElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NFW;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NFW:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCRESEL_widget:
			result = TWContentResXMLParser_HandleWidgetElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCRESEL_update:
			if (parser->fFlag & SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATE) {
				goto unknown_element;
			}
			result = TWContentResXMLParser_HandleUpdateElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_UPDATE;
			}
			break;
		case SLIM_TKID_WCRESEL_blacklisted:
			if (parser->fFlag & SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_BLACKLISTED) {
				goto unknown_element;
			}
			result = TWContentResXMLParser_HandleBlacklistedElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_BLACKLISTED;
			}
			break;
		case SLIM_TKID_WCRESEL_falsified:
			if (parser->fFlag & SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_FALSIFIED) {
				goto unknown_element;
			}
			result = TWContentResXMLParser_HandleFalsifiedElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_FALSIFIED;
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
	SLIM_ASSERT(parser->fUnknownSubRootPix == slim_pix_nil);
	parser->fPrevState = parser->fState;
	parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_IGNORE;
	parser->fUnknownSubRootPix = TWContentResXMLParser_CurrentElementPix(parser);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
WContentResXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)

{
	TWContentResXMLParser *parser;
	TWContentResXMLElementInfo *info;

	parser = (TWContentResXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_IGNORE) {
		if (TWContentResXMLParser_CurrentElementPix(parser) == parser->fUnknownSubRootPix) {
			parser->fState = parser->fPrevState;
			parser->fUnknownSubRootPix = slim_pix_nil;
		}
		return SLIM_SAXHNDL_E_OK;
	}

	info = WContentResXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (parser->fState) {
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NFW:
		parser->fFlag |= SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_NFW;
		parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NONE;
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET:
		parser->fFlag &= ~SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATES_MASK;
		parser->fFlag |= SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_WIDGET;
		parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NFW;
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_UPDATE:
		parser->fFlag |= SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_UPDATE;
		parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_BLACKLISTED:
		parser->fFlag |= SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_BLACKLISTED;
		parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_FALSIFIED:
		parser->fFlag |= SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_FALSIFIED;
		parser->fState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_WIDGET;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

/*
 * In following XML, there are multiple text node under the title element.
 *
 *   <title>title1<foobar />title2</title>
 *
 * We only use the first text.
 */

static slim_int
WContentResXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	slim_int ret;

	ret = SLIM_SAXHNDL_E_OK;

	return ret;
}

static slim_int
WContentResXMLParser_Check(TWContentResXMLParser *self)
{
	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}

	if ((self->fFlag & SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_MASK) !=
		SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_FOUND_MASK) {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

void
WContentResXMLParser_Initialize(TWContentResXMLParserClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fReaderClass, &in_class->fTokenizerClass);
	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);

	/* override methods */
	in_class->fContentHandlerClass.fStartElement = WContentResXMLContentHandler_StartElement;
	in_class->fContentHandlerClass.fEndElement = WContentResXMLContentHandler_EndElement;
	in_class->fContentHandlerClass.fCharacters = WContentResXMLContentHandler_Characters;
}

void
WContentResXMLParser_Finalize(TWContentResXMLParserClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fContentHandlerClass);
	TextXMLReader_Finalize(&in_class->fReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);
}

slim_bool
TWContentResXMLParser_Initialize(TWContentResXMLParser *self, TWContentResXMLParserClass *in_class)
{
	slim_bool ok;

	SLIM_ASSERT(in_class != slim_nil);

	self->fClass = in_class;
	self->fState = self->fPrevState = SLIM_WIDGET_UPDATERESPONSE_XML_PARSER_STATE_NONE;
	self->fFlag = SLIM_FLAG_NONE;
	self->fUnknownSubRootPix = slim_pix_nil;
	self->fEmptyNSURI = FixedString_NewCS(SLIM_T(""));
	if (self->fEmptyNSURI == slim_nil) {
		return slim_false;
	}

	/* initialize xml reader */
	ok = TTextXMLReader_Init(&self->fReader, &in_class->fReaderClass, (slim_opaque)self);
	if (!ok) {
		TFixedString_Delete(self->fEmptyNSURI);
		return slim_false;
	}

	TXMLReaderInput_Initialize(&self->fReaderInput, slim_nil, 0, SLIM_CHARSET_UTF_8, slim_false);

	TXMLContentHandler_Init(&self->fContentHandler, &in_class->fContentHandlerClass, (slim_opaque)self);
	TXMLReader_SetContentHandler(&self->fReader.fBase, &self->fContentHandler);
	slim_memset(&self->fResponseInfo, 0, sizeof(TWidgetContentResponseInfo));

	return slim_true;
}

void
TWContentResXMLParser_Finalize(TWContentResXMLParser *self)
{
	TFixedString_Delete(self->fEmptyNSURI);
	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
	TXMLReaderInput_Finalize(&self->fReaderInput);
	TWidgetContentResponseInfo_Clear(&self->fResponseInfo);
}

slim_int
TWContentResXMLParser_Parse(TWContentResXMLParser *self, slim_char *in_str, slim_int in_len, slim_bool in_eof)
{
	slim_int result;

	TWContentResXMLParser_UpdateInput(self, in_str, in_len, in_eof);

	result = TXMLReader_Parse(&self->fReader.fBase, &self->fReaderInput, -1);
	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = SLIM_E_OK;
		if (in_eof) {
			result = WContentResXMLParser_Check(self);
		}
		break;
	case SLIM_XMLREADER_E_NOMEM:
		result = SLIM_E_NOMEM;
		break;
	case SLIM_XMLREADER_E_WOULDBLOCK:
		result = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_XMLREADER_E_PARSE:
	default:
		result = SLIM_E_GENERIC;
		break;
	}

	return result;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGETUPDATE_WIDGET_RESPONSE_XML_PARSER_TEST

static void
WContentResXMLParser_TEST_valid(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_list, widget_info;
	slim_int len, result, i, widget_num;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	widget_list = slim_vhandle_lock(info.fWidgetInfoList);
	widget_num = info.fWidgetInfoLen;
	SLIM_ASSERT(widget_num == 3);
	for (i = 0; i < widget_num; i++) {
		widget_info = widget_list[i];
		SLIM_ASSERT(TString_EqualCS(widget_info.fVersion, SLIM_T("1.0")));
		SLIM_ASSERT(widget_info.fUpdateStatus == 1);
		SLIM_ASSERT(TString_EqualCS(widget_info.fUpdateURL, SLIM_T("http://www.access-company.com/")));
		SLIM_ASSERT(widget_info.fBlackListedStatus  == 1);
		SLIM_ASSERT(widget_info.fFalsifiedStatus  == 1);

		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_1")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_1")));
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_2")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_2")));
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_3")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_3")));
			break;
		}
	}
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_valid_partiality_1(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_list, widget_info;
	slim_int len, result, i, widget_num;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);

	result = TWContentResXMLParser_Parse(&parser, xml, len / 3, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	result = TWContentResXMLParser_Parse(&parser, xml, len * 2 / 3, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	widget_list = slim_vhandle_lock(info.fWidgetInfoList);
	widget_num = info.fWidgetInfoLen;
	SLIM_ASSERT(widget_num == 3);
	for (i = 0; i < widget_num; i++) {
		widget_info = widget_list[i];
		SLIM_ASSERT(TString_EqualCS(widget_info.fVersion, SLIM_T("1.0")));
		SLIM_ASSERT(widget_info.fUpdateStatus == 1);
		SLIM_ASSERT(TString_EqualCS(widget_info.fUpdateURL, SLIM_T("http://www.access-company.com/")));
		SLIM_ASSERT(widget_info.fBlackListedStatus  == 1);
		SLIM_ASSERT(widget_info.fFalsifiedStatus  == 1);

		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_1")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_1")));
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_2")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_2")));
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_3")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_3")));
			break;
		}
	}
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_valid_partiality_2(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_list, widget_info;
	slim_int len, result, i, widget_num;
	slim_bool ok;
	slim_char *xml_1, *xml_2, *xml_3;

	xml_1 = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>");

	xml_2 = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />");

	xml_3 = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);

	len = slim_strlen(xml_1);
	result = TWContentResXMLParser_Parse(&parser, xml_1, len, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	len = slim_strlen(xml_2);
	result = TWContentResXMLParser_Parse(&parser, xml_2, len, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	len = slim_strlen(xml_3);
	result = TWContentResXMLParser_Parse(&parser, xml_3, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	widget_list = slim_vhandle_lock(info.fWidgetInfoList);
	widget_num = info.fWidgetInfoLen;
	SLIM_ASSERT(widget_num == 3);
	for (i = 0; i < widget_num; i++) {
		widget_info = widget_list[i];
		SLIM_ASSERT(TString_EqualCS(widget_info.fVersion, SLIM_T("1.0")));
		SLIM_ASSERT(widget_info.fUpdateStatus == 1);
		SLIM_ASSERT(TString_EqualCS(widget_info.fUpdateURL, SLIM_T("http://www.access-company.com/")));
		SLIM_ASSERT(widget_info.fBlackListedStatus  == 1);
		SLIM_ASSERT(widget_info.fFalsifiedStatus  == 1);

		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_1")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_1")));
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_2")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_2")));
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_3")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_3")));
			break;
		}
	}
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_double_nfw(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_list, widget_info;
	slim_int len, result, i, widget_num;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>"
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_2' id='id_2' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
			"<widget title='title_3' id='id_3' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	widget_list = slim_vhandle_lock(info.fWidgetInfoList);
	widget_num = info.fWidgetInfoLen;
	SLIM_ASSERT(widget_num == 3);
	for (i = 0; i < widget_num; i++) {
		widget_info = widget_list[i];
		SLIM_ASSERT(TString_EqualCS(widget_info.fVersion, SLIM_T("1.0")));
		SLIM_ASSERT(widget_info.fUpdateStatus == 1);
		SLIM_ASSERT(TString_EqualCS(widget_info.fUpdateURL, SLIM_T("http://www.access-company.com/")));
		SLIM_ASSERT(widget_info.fBlackListedStatus  == 1);
		SLIM_ASSERT(widget_info.fFalsifiedStatus  == 1);

		switch (i) {
		case 0:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_1")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_1")));
			break;
		case 1:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_2")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_2")));
			break;
		case 2:
			SLIM_ASSERT(TString_EqualCS(widget_info.fTitle, SLIM_T("title_3")));
			SLIM_ASSERT(TString_EqualCS(widget_info.fContentId, SLIM_T("id_3")));
			break;
		}
	}
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_no_widget(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoList == slim_nil);
	SLIM_ASSERT(info.fWidgetInfoLen == 0);
	
	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_widget_no_title(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_widget_no_id(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_widget_no_version(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	TWContentResXMLParser_Finalize(&parser);
}


static void
WContentResXMLParser_TEST_widget_no_subelement(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 9);
	SLIM_ASSERT(!widget_info->fUpdateURL);
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 2);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 2);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void WContentResXMLParser_TEST_no_update(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 9);
	SLIM_ASSERT(!widget_info->fUpdateURL);
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void WContentResXMLParser_TEST_no_blacklisted(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(widget_info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 2);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_no_falsified(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(widget_info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 2);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_double_update(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<update status='2' updateurl='http://www.access.co.jp/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(widget_info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_double_blacklisted(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<blacklisted status='0' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(widget_info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_double_falsified(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
				"<falsified status='0' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(widget_info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_update_no_status(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);
	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_update_no_updateurl(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	TWidgetContentResponseInfo info;
	TWidgetContentResponseWidgetInfo *widget_info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' />"
				"<blacklisted status='1' />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = parser.fResponseInfo;

	SLIM_ASSERT(info.fWidgetInfoLen == 1);
	widget_info = slim_vhandle_lock(info.fWidgetInfoList);
	SLIM_ASSERT(TString_EqualCS(widget_info->fTitle, SLIM_T("title_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fContentId, SLIM_T("id_1")));
	SLIM_ASSERT(TString_EqualCS(widget_info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(widget_info->fUpdateStatus == 1);
	SLIM_ASSERT(!widget_info->fUpdateURL);
	SLIM_ASSERT(widget_info->fBlackListedStatus  == 1);
	SLIM_ASSERT(widget_info->fFalsifiedStatus  == 1);
	slim_vhandle_unlock(info.fWidgetInfoList);

	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_blacklisted_no_status(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted />"
				"<falsified status='1' />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);
	TWContentResXMLParser_Finalize(&parser);
}

static void
WContentResXMLParser_TEST_falsified_no_status(TWContentResXMLParserClass *in_class)
{
	TWContentResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<widget title='title_1' id='id_1' version='1.0'>"
				"<update status='1' updateurl='http://www.access-company.com/' />"
				"<blacklisted status='1' />"
				"<falsified />"
			"</widget>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWContentResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWContentResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);
	TWContentResXMLParser_Finalize(&parser);
}

SLIM_API void
TWContentResXMLParser_TEST(void)
{
	TWContentResXMLParserClass parser_class;

	WContentResXMLParser_Initialize(&parser_class);

	WContentResXMLParser_TEST_valid(&parser_class);
	WContentResXMLParser_TEST_valid_partiality_1(&parser_class);
	WContentResXMLParser_TEST_valid_partiality_2(&parser_class);

	WContentResXMLParser_TEST_double_nfw(&parser_class);

	WContentResXMLParser_TEST_no_widget(&parser_class);
	WContentResXMLParser_TEST_widget_no_title(&parser_class);
	WContentResXMLParser_TEST_widget_no_id(&parser_class);
	WContentResXMLParser_TEST_widget_no_version(&parser_class);

	WContentResXMLParser_TEST_widget_no_subelement(&parser_class);
	WContentResXMLParser_TEST_no_update(&parser_class);
	WContentResXMLParser_TEST_no_blacklisted(&parser_class);
	WContentResXMLParser_TEST_no_falsified(&parser_class);

	WContentResXMLParser_TEST_double_update(&parser_class);
	WContentResXMLParser_TEST_double_blacklisted(&parser_class);
	WContentResXMLParser_TEST_double_falsified(&parser_class);

	WContentResXMLParser_TEST_update_no_status(&parser_class);
	WContentResXMLParser_TEST_update_no_updateurl(&parser_class);

	WContentResXMLParser_TEST_blacklisted_no_status(&parser_class);
	WContentResXMLParser_TEST_falsified_no_status(&parser_class);

	WContentResXMLParser_Finalize(&parser_class);
}

#endif /* SLIM_CONFIG_DEBUG_WIDGETUPDATE_WIDGET_RESPONSE_XML_PARSER_TEST */

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
