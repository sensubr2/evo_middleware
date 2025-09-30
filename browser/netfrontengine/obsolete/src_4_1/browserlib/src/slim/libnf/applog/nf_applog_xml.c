 /*
	nf_applog_xml.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG

#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/nf_applog_xml.h>
#include <slim/nf/applog/pref0.h>

static slim_int
AppLogXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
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

#define TAppLogXMLParser_TreeTidyRemove(self,pix) TTree_TidyRemove((self)->fAppLogXMLTree,(pix),AppLogXMLParser_TidyAppLogXMLTree,slim_nil)

static void
AppLogXMLParser_TidyAppLogXMLTree(TTree *self, slim_pix in_pix, slim_opaque in_arg)
{
	TAppLogXMLTreeItem *xmlinfo;

	xmlinfo = TAppLogXMLTree_ItemLock(self, in_pix);

	switch (xmlinfo->uBase.fType) {
	case SLIM_APPLOG_XML_TREE_ROOT:
		break;
	case SLIM_APPLOG_XML_TREE_ENTRY:
		if (xmlinfo->uEntry.fId != slim_nil) {
			TString_Delete(xmlinfo->uEntry.fId);
		}
		if (xmlinfo->uEntry.fURL != slim_nil) {
			TURLString_Delete(xmlinfo->uEntry.fURL);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	TAppLogXMLTree_ItemUnlock(self, in_pix);
}

slim_int
TAppLogXMLParser_Parse(TAppLogXMLParser *self, slim_char *in_str, slim_int in_len, slim_int in_charset)
{
	slim_char *buf;
	slim_int result, len, num, type;
	TXMLReaderInput input;
	TAppLogXMLParserClass *cls;
	TAppLogXMLTree *tree;

	buf = in_str;
	len = in_len;
	/* Check BOM */
	num = SLIM_ABS(slim_i18n_checkch_ucs_utf8(buf, len, &type));
	if (type == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM) {
		/* skip BOM */
		buf = buf + num;
		len = len - num;
	}

	TXMLReaderInput_Initialize(&input, buf, len, in_charset, slim_true);

	if (self->fState != SLIM_APPLOG_XML_PARSER_STATE_NONE) {
		cls = self->fClass;
		tree = self->fAppLogXMLTree;
		TAppLogXMLParser_Finalize(self);
		TAppLogXMLParser_Initialize(self, cls, tree);
	}

	result = TXMLReader_Parse(&self->fReader.fBase, &input, -1);
	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = SLIM_E_OK;
		break;
	case SLIM_XMLREADER_E_NOMEM:
		result = SLIM_E_NOMEM;
		break;
	case SLIM_XMLREADER_E_PARSE:
		result = SLIM_E_INVAL;
		break;
	default:
		result = SLIM_E_GENERIC;
		break;
	}

	TXMLReaderInput_Finalize(&input);

	return result;
}

static slim_int
TAppLogXMLParser_HandleLogElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TAppLogXMLParser_HandleEntryElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	slim_pix pix;
	TAppLogXMLTreeItem *xmlinfo;

	pix = TAppLogXMLParser_TreeNewItem(self, sizeof(TAppLogEntryTreeItem));
	if (pix == slim_pix_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}

	xmlinfo = TAppLogXMLParser_TreeItemLock(self, pix);
	xmlinfo->uBase.fType = SLIM_APPLOG_XML_TREE_ENTRY;
	xmlinfo->uEntry.fMaxSize = SLIM_INT_MAX;
	xmlinfo->uEntry.fAlertSize = SLIM_INT_MAX;
	xmlinfo->uEntry.fMinThreshold = -1;

	result = AppLogXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_APPLOGAT_id, SLIM_TKLEN_APPLOGAT_id, slim_false, &xmlinfo->uEntry.fId);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto err;
	}

	TAppLogXMLParser_TreeChainChildLast(self, self->fEntryRootPix, pix);
	self->fBranchPix = pix;

	TAppLogXMLParser_TreeItemUnlock(self, pix);
	return result;

err:
	TAppLogXMLParser_TreeItemUnlock(self, pix);
	TAppLogXMLParser_TreeTidyRemove(self, pix);
	return result;
}

static slim_int
TAppLogXMLParser_HandleURLElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TAppLogXMLParser_HandleMaximizeElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TAppLogXMLParser_HandleAlertElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TAppLogXMLParser_HandleMinThresholdElement(TAppLogXMLParser *self, TXMLAttributes *in_attr)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
AppLogXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int result;
	TAppLogXMLParser *parser;
	TAppLogXMLElementInfo *info;

	parser = (TAppLogXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	info = AppLogXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	result = SLIM_SAXHNDL_E_OK;

	switch (parser->fState) {
	case SLIM_APPLOG_XML_PARSER_STATE_NONE: /* XPath:/ */
		switch (info->fBase.fID) {
		case SLIM_TKID_APPLOGEL_log:
			result = TAppLogXMLParser_HandleLogElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG;
			}
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		};
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG: /* XPath:/log */
		switch (info->fBase.fID) {
		case SLIM_TKID_APPLOGEL_entry:
			result = TAppLogXMLParser_HandleEntryElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY;
			}
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY: /* XPath:/security/functionGroup */
		switch (info->fBase.fID) {
		case SLIM_TKID_APPLOGEL_url:
			result = TAppLogXMLParser_HandleURLElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_URL;
			}
			break;
		case SLIM_TKID_APPLOGEL_maxsize:
			result = TAppLogXMLParser_HandleMaximizeElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MAXIMIZE;
			}
			break;
		case SLIM_TKID_APPLOGEL_alert:
			result = TAppLogXMLParser_HandleAlertElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_ALERT;
			}
			break;
		case SLIM_TKID_APPLOGEL_minthreshold:
			result = TAppLogXMLParser_HandleMinThresholdElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MINTHRESHOLD;
			}
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	default:
		result = SLIM_SAXHNDL_E_PARSE;
		break;
	}

	return result;
}

static slim_int
AppLogXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)
{
	TAppLogXMLParser *parser;
	TAppLogXMLElementInfo *info;
	TAppLogXMLTreeItem *xmlinfo;

	parser = (TAppLogXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	info = AppLogXMLElementInfo_CaseFindSS(in_local_name->s, in_local_name->len);
	if (info == slim_nil) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	switch (parser->fState) {
	case SLIM_APPLOG_XML_PARSER_STATE_LOG:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_FINISHED;
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG;
		xmlinfo = TAppLogXMLParser_TreeItemLock(parser, parser->fBranchPix);
		if (xmlinfo->uEntry.fURL == slim_nil) {
			TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
			return SLIM_SAXHNDL_E_PARSE;
		}
		TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
		parser->fBranchPix = slim_pix_nil;
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_URL:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY;
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MAXIMIZE:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY;
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_ALERT:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY;
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MINTHRESHOLD:
		parser->fState = SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY;
		break;
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
AppLogXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	TAppLogXMLParser *parser;
	TAppLogXMLTreeItem *xmlinfo;
	slim_int ret;

	parser = (TAppLogXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	in_str += in_off;
	slim_ss_zapwhite(&in_str, &in_len);

	ret = SLIM_SAXHNDL_E_OK;

	switch (parser->fState) {
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_URL:
		xmlinfo = TAppLogXMLParser_TreeItemLock(parser, parser->fBranchPix);
		xmlinfo->uEntry.fURL = URLString_NewSS(in_str, in_len);
		if (xmlinfo->uEntry.fURL == slim_nil) {
			ret = SLIM_SAXHNDL_E_NOMEM;
		} else if (!TURLString_IsHTTP(xmlinfo->uEntry.fURL) && !TURLString_IsHTTPS(xmlinfo->uEntry.fURL)) {
			ret = SLIM_SAXHNDL_E_PARSE;
		}
		TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MAXIMIZE:
		xmlinfo = TAppLogXMLParser_TreeItemLock(parser, parser->fBranchPix);
		xmlinfo->uEntry.fMaxSize = slim_ss_atoi(in_str, in_len, slim_nil, slim_nil);
		TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_ALERT:
		xmlinfo = TAppLogXMLParser_TreeItemLock(parser, parser->fBranchPix);
		xmlinfo->uEntry.fAlertSize = slim_ss_atoi(in_str, in_len, slim_nil, slim_nil);
		TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
		break;
	case SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MINTHRESHOLD:
		xmlinfo = TAppLogXMLParser_TreeItemLock(parser, parser->fBranchPix);
		xmlinfo->uEntry.fMinThreshold = slim_ss_atoi(in_str, in_len, slim_nil, slim_nil);
		TAppLogXMLParser_TreeItemUnlock(parser, parser->fBranchPix);
		break;
	default:
		/* ignore */
		break;
	}

	return ret;
}

slim_bool
TAppLogXMLParser_Initialize(TAppLogXMLParser *self, TAppLogXMLParserClass *in_class, TAppLogXMLTree *in_tree)
{
	slim_bool ok;
	slim_pix pix;

	SLIM_ASSERT(in_class != slim_nil);

	self->fClass = in_class;
	self->fState = SLIM_APPLOG_XML_PARSER_STATE_NONE;
	self->fAppLogXMLTree = in_tree;
	self->fEmptyNSURI = FixedString_NewCS(SLIM_T(""));
	if (self->fEmptyNSURI == slim_nil) {
		return slim_false;
	}

	self->fBranchPix = slim_pix_nil;
	pix = TAppLogXMLParser_TreeNewItem(self, sizeof(slim_opaque));
	if (pix == slim_nil) {
		goto err;
	}
	self->fEntryRootPix = pix;

	ok = TTextXMLReader_Init(&self->fReader, &in_class->fReaderClass, (slim_opaque)self);
	if (!ok) {
		goto err1;
	}

	TXMLContentHandler_Init(&self->fContentHandler, &in_class->fContentHandlerClass, (slim_opaque)self);
	TXMLReader_SetContentHandler(&self->fReader.fBase, &self->fContentHandler);

	return slim_true;

err1:
	TAppLogXMLParser_TreeTidyRemove(self, self->fEntryRootPix);
err:
	TFixedString_Delete(self->fEmptyNSURI);
	return slim_false;
}

void
TAppLogXMLParser_Finalize(TAppLogXMLParser *self)
{
	TFixedString_Delete(self->fEmptyNSURI);
	TAppLogXMLParser_TreeTidyRemove(self, self->fEntryRootPix);

	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
}

void
AppLogXMLParser_Initialize(TAppLogXMLParserClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fReaderClass, &in_class->fTokenizerClass);
	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);

	/* override methods */
	in_class->fContentHandlerClass.fStartElement = AppLogXMLContentHandler_StartElement;
	in_class->fContentHandlerClass.fEndElement = AppLogXMLContentHandler_EndElement;
	in_class->fContentHandlerClass.fCharacters = AppLogXMLContentHandler_Characters;
}

void
AppLogXMLParser_Finalize(TAppLogXMLParserClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fContentHandlerClass);
	TextXMLReader_Finalize(&in_class->fReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_APPLOG */

#ifdef SLIM_APPLOG_USE_UNITTEST
#define NF_APPLOG_XML_TEST
#include <libnf/applog/test/nf_applog_xml_test.c>
#undef NF_APPLOG_XML_TEST
#endif
