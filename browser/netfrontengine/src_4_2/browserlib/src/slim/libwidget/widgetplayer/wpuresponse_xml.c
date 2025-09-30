/*
	wpuresponse_xml.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  wcuresponse_xml.c
 */

#include <slim/slim.h>
#include <slim/private/widget/widgetplayer/widget/wpresel.h>
#include <slim/private/widget/widgetplayer/widget/wpreselid.h>
#include <slim/private/widget/widgetplayer/widget/wpresat.h>
#include <slim/private/widget/widgetplayer/widget/wpresatid.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widgetplayerupdate.h>

enum {
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NONE = 0,
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NFW,
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_PLAYER,
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_IGNORE,
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATES
};

enum {
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_NFW			= 0x00000001,
	SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_PLAYER		= 0x00000002,
#ifndef STB_PATCHES_ST20
	,
#endif /* STB_PATCHES_ST20 */
};
#define SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_MASK (SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_NFW|SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_PLAYER)

#define TWPlayerResXMLParser_UpdateInput(self, str, len, eof) \
            TXMLReaderInput_Update(&(self)->fReaderInput, (str), (len), (eof))

static void
TWidgetPlayerResponseInfo_Clear(TWidgetPlayerResponseInfo *self)
{
	if (self->fName) {
		TString_Delete(self->fName);
		self->fName = slim_nil;
	}

	if (self->fVersion) {
		TString_Delete(self->fVersion);
		self->fVersion = slim_nil;
	}

	if (self->fUpdateURL) {
		TString_Delete(self->fUpdateURL);
		self->fUpdateURL = slim_nil;
	}

	if (self->fHashHex) {
		TString_Delete(self->fHashHex);
		self->fHashHex = slim_nil;
	}
}

static slim_int
WPlayerResXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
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
WPlayerResXMLParser_GetAttrInteger(TXMLAttributes *in_attr, TFixedString in_ns_uri,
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
TWPlayerResXMLParser_HandleNfwElement(TWPlayerResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetPlayerResponseInfo *info;
	slim_int result;

	info = &self->fResponseInfo;
	/* name */
	result = WPlayerResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WPRESAT_name, SLIM_TKLEN_WPRESAT_name, slim_true, &info->fName);

	return result;
}

static slim_int
TWPlayerResXMLParser_HandlePlayerElement(TWPlayerResXMLParser *self, TXMLAttributes *in_attr)
{
	TWidgetPlayerResponseInfo *res_info;
	slim_int result;

	res_info = &self->fResponseInfo;

	/* status */
	result = WPlayerResXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WPRESAT_status, SLIM_TKLEN_WPRESAT_status, slim_false, &res_info->fUpdateStatus);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	/* version */
	result = WPlayerResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WPRESAT_version, SLIM_TKLEN_WPRESAT_version, slim_true, &res_info->fVersion);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	/* updateurl */
	result = WPlayerResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WPRESAT_updateurl, SLIM_TKLEN_WPRESAT_updateurl, slim_true, &res_info->fUpdateURL);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	/* hash */
	result = WPlayerResXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WPRESAT_hash, SLIM_TKLEN_WPRESAT_hash, slim_true, &res_info->fHashHex);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	return result;
}

static slim_pix
TWPlayerResXMLParser_CurrentElementPix(TWPlayerResXMLParser *self)
{
	return TTree_FirstChild(&self->fReader.fBase.fTree, self->fReader.fBase.fElementStackRoot);
}

static slim_int
WPlayerResXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TWPlayerResXMLParser *parser;
	TWPlayerResXMLElementInfo *info;

	parser = (TWPlayerResXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_IGNORE) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = WPlayerResXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		if (parser->fState == SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NONE) {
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
	case SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NONE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WPRESEL_nfw:
			if (parser->fFlag & SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_NFW) {
				goto unknown_element;
			}
			result = TWPlayerResXMLParser_HandleNfwElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NFW;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
	case SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NFW:
		switch (info->fBase.fID) {
		case SLIM_TKID_WPRESEL_player:
			if (parser->fFlag & SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_PLAYER) {
				goto unknown_element;
			}
			result = TWPlayerResXMLParser_HandlePlayerElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_PLAYER;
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
	parser->fState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_IGNORE;
	parser->fUnknownSubRootPix = TWPlayerResXMLParser_CurrentElementPix(parser);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
WPlayerResXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)

{
	TWPlayerResXMLParser *parser;
	TWPlayerResXMLElementInfo *info;

	parser = (TWPlayerResXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_IGNORE) {
		if (TWPlayerResXMLParser_CurrentElementPix(parser) == parser->fUnknownSubRootPix) {
			parser->fState = parser->fPrevState;
			parser->fUnknownSubRootPix = slim_pix_nil;
		}
		return SLIM_SAXHNDL_E_OK;
	}

	info = WPlayerResXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (parser->fState) {
	case SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NFW:
		parser->fFlag |= SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_NFW;
		parser->fState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NONE;
		break;
	case SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_PLAYER:
		parser->fFlag |= SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_PLAYER;
		parser->fState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NFW;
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
WPlayerResXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	slim_int ret;

	ret = SLIM_SAXHNDL_E_OK;

	return ret;
}

static slim_int
WPlayerResXMLParser_Check(TWPlayerResXMLParser *self)
{
	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil) {
		return SLIM_E_INVAL;
	}

	if ((self->fFlag & SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_MASK) !=
		SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_FOUND_MASK) {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

void
WPlayerResXMLParser_Initialize(TWPlayerResXMLParserClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fReaderClass, &in_class->fTokenizerClass);
	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);

	/* override methods */
	in_class->fContentHandlerClass.fStartElement = WPlayerResXMLContentHandler_StartElement;
	in_class->fContentHandlerClass.fEndElement = WPlayerResXMLContentHandler_EndElement;
	in_class->fContentHandlerClass.fCharacters = WPlayerResXMLContentHandler_Characters;
}

void
WPlayerResXMLParser_Finalize(TWPlayerResXMLParserClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fContentHandlerClass);
	TextXMLReader_Finalize(&in_class->fReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);
}

slim_bool
TWPlayerResXMLParser_Initialize(TWPlayerResXMLParser *self, TWPlayerResXMLParserClass *in_class)
{
	slim_bool ok;

	SLIM_ASSERT(in_class != slim_nil);

	self->fClass = in_class;
	self->fState = self->fPrevState = SLIM_PLAYER_UPDATERESPONSE_XML_PARSER_STATE_NONE;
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
	slim_memset(&self->fResponseInfo, 0, sizeof(TWidgetPlayerResponseInfo));

	return slim_true;
}

void
TWPlayerResXMLParser_Finalize(TWPlayerResXMLParser *self)
{
	TFixedString_Delete(self->fEmptyNSURI);
	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
	TXMLReaderInput_Finalize(&self->fReaderInput);
	TWidgetPlayerResponseInfo_Clear(&self->fResponseInfo);
}

slim_int
TWPlayerResXMLParser_Parse(TWPlayerResXMLParser *self, slim_char *in_str, slim_int in_len, slim_bool in_eof)
{
	slim_int result;

	TWPlayerResXMLParser_UpdateInput(self, in_str, in_len, in_eof);

	result = TXMLReader_Parse(&self->fReader.fBase, &self->fReaderInput, -1);
	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = SLIM_E_OK;
		if (in_eof) {
			result = WPlayerResXMLParser_Check(self);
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

#ifdef SLIM_CONFIG_DEBUG_WIDGETUPDATE_PLAYER_RESPONSE_XML_PARSER_TEST

static void
WPlayerResXMLParser_TEST_valid(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_valid_partiality(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);

	result = TWPlayerResXMLParser_Parse(&parser, xml, len / 3, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	result = TWPlayerResXMLParser_Parse(&parser, xml, len * 2 / 3, slim_false);
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);

	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_double_nfw(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>"
		"<nfw name='access community'>"
			"<player status='2' version='2.0' updateurl='http://www.access.co.jp/' hash='b71d5c640f5a84b041e1f5c73e6bae5052e79ff6'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_no_player(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_double_player(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
			"<player status='2' version='2.0' updateurl='http://www.access.co.jp/' hash='b71d5c640f5a84b041e1f5c73e6bae5052e79ff6'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_player_no_status(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player version='1.0' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_GENERIC);

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_player_no_version(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' updateurl='http://www.access-company.com/' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(!info->fVersion);
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_player_no_updateurl(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' hash='39fa60a6d7f6b955a6df948fe9d60785df6aa25b'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(!info->fUpdateURL);
	SLIM_ASSERT(TString_EqualCS(info->fHashHex, SLIM_T("39fa60a6d7f6b955a6df948fe9d60785df6aa25b")));

	TWPlayerResXMLParser_Finalize(&parser);
}

static void
WPlayerResXMLParser_TEST_player_no_hash(TWPlayerResXMLParserClass *in_class)
{
	TWPlayerResXMLParser parser;
	TWidgetPlayerResponseInfo* info;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml;

	xml = SLIM_T(
		"<nfw name='access community'>"
			"<player status='1' version='1.0' updateurl='http://www.access-company.com/'/>"
		"</nfw>");

	len = slim_strlen(xml);

	ok = TWPlayerResXMLParser_Initialize(&parser, in_class);
	SLIM_ASSERT(ok);
	result = TWPlayerResXMLParser_Parse(&parser, xml, len, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);

	info = &parser.fResponseInfo;

	SLIM_ASSERT(info->fUpdateStatus == 1);
	SLIM_ASSERT(TString_EqualCS(info->fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info->fUpdateURL, SLIM_T("http://www.access-company.com/")));
	SLIM_ASSERT(!info->fHashHex);

	TWPlayerResXMLParser_Finalize(&parser);
}

SLIM_API void
TWPlayerResXMLParser_TEST(void)
{
	TWPlayerResXMLParserClass parser_class;

	WPlayerResXMLParser_Initialize(&parser_class);

	WPlayerResXMLParser_TEST_valid(&parser_class);
	WPlayerResXMLParser_TEST_valid_partiality(&parser_class);

	WPlayerResXMLParser_TEST_double_nfw(&parser_class);

	WPlayerResXMLParser_TEST_no_player(&parser_class);
	WPlayerResXMLParser_TEST_double_player(&parser_class);

	WPlayerResXMLParser_TEST_player_no_status(&parser_class);
	WPlayerResXMLParser_TEST_player_no_version(&parser_class);
	WPlayerResXMLParser_TEST_player_no_updateurl(&parser_class);
	WPlayerResXMLParser_TEST_player_no_hash(&parser_class);

	WPlayerResXMLParser_Finalize(&parser_class);
}

#endif /* SLIM_CONFIG_DEBUG_WIDGETUPDATE_WIDGET_RESPONSE_XML_PARSER_TEST */

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
