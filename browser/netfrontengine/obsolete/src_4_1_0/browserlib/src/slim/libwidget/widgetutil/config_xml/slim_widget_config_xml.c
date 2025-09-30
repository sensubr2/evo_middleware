/*
	slim_widget_config_xml.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_widget_config_xml.c
 */

#include <slim/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_w3c_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgel.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgelid.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgat.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgatid.h>
#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_bondi_xml.h>
#endif /* #ifdef SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_jil_xml.h>
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

static void
TWidgetConfigXMLInfo_Clear(TWidgetConfigXMLInfo *self)
{
	slim_int i;
	TWidgetConfigAuthorXMLInfo *author;
	TWidgetConfigLicenseXMLInfo *license;
	TWidgetConfigFeatureXMLInfo *feature;
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	TWidgetConfigPreferenceXMLInfo *preference;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

	if (self->fID != slim_nil) {
		TString_Delete(self->fID);
	}
	self->fID = slim_nil;

	if (self->fVersion != slim_nil) {
		TString_Delete(self->fVersion);
	}
	self->fVersion = slim_nil;

	self->fWidth = 0;
	self->fHeight = 0;

	if (self->fStart != slim_nil) {
		TString_Delete(self->fStart);
	}
	self->fStart = slim_nil;

	if (self->fTitle != slim_nil) {
		TString_Delete(self->fTitle);
	}
	self->fTitle = slim_nil;

	if (self->fShort != slim_nil) {
		TString_Delete(self->fShort);
	}
	self->fShort = slim_nil;

	for (i = 0; i < self->fViewmodeTokens; i++) {
		self->fViewmode[i] = SLIM_WIDGET_VIEWMODES_VALUE_NONE;
	}
	self->fViewmodeTokens = 0;

	if (self->fDescription != slim_nil) {
		TString_Delete(self->fDescription);
	}
	self->fDescription = slim_nil;

	TWidgetConfigIconXMLInfo_Clear(&self->fIcon);
	TWidgetConfigAccessXMLInfo_Clear(&self->fAccess);

	if (self->fAuthorList != slim_nil) {
		author = slim_vhandle_lock(self->fAuthorList);
		for (i = 0; i < self->fAuthors; i++) {
			TWidgetConfigAuthorXMLInfo_Clear(&author[i]);
		}
		slim_vhandle_unlock(self->fAuthorList);
		slim_vhandle_free(self->fAuthorList);
	}
	self->fAuthors = 0;
	self->fAuthorList = slim_nil;

	if (self->fLicenseList != slim_nil) {
		license = slim_vhandle_lock(self->fLicenseList);
		for (i = 0; i < self->fLicenses; i++) {
			TWidgetConfigLicenseXMLInfo_Clear(&license[i]);
		}
		slim_vhandle_unlock(self->fLicenseList);
		slim_vhandle_free(self->fLicenseList);
	}
	self->fLicenses = 0;
	self->fLicenseList = slim_nil;

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	TWidgetConfigContentXMLInfo_Clear(&self->fContent);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

	if (self->fFeatureList != slim_nil) {
		feature = slim_vhandle_lock(self->fFeatureList);
		for (i = 0; i < self->fFeatures; i++) {
			TWidgetConfigFeatureXMLInfo_Clear(&feature[i]);
		}
		slim_vhandle_unlock(self->fFeatureList);
		slim_vhandle_free(self->fFeatureList);
	}
	self->fFeatures = 0;
	self->fFeatureList = slim_nil;

#ifdef SLIM_CONFIG_USE_BONDI
	TWidgetConfigBONDIXMLInfo_Clear(&self->fBondiInfo);
#endif /* SLIM_CONFIG_USE_BONDI */

	TWidgetConfigXWidgetXMLInfo_Clear(&self->fXWidget);

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	if (self->fPreferenceList != slim_nil) {
		preference = slim_vhandle_lock(self->fPreferenceList);
		for (i = 0; i < self->fPreferences; i++) {
			TWidgetConfigPreferenceXMLInfo_Clear(&preference[i]);
		}
		slim_vhandle_unlock(self->fPreferenceList);
		slim_vhandle_free(self->fPreferenceList);
	}
	self->fPreferences = 0;
	self->fPreferenceList = slim_nil;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	TWidgetConfigJILXMLInfo_Clear(&self->fJilInfo);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
}

slim_bool
TWidgetConfigXMLInfo_Clone(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info)
{
	slim_int i;
	if (self->fID != slim_nil) {
		out_info->fID = String_NewTS(self->fID);
		if (out_info->fID == slim_nil) {
			goto error_exit;
		}
	}
	if (self->fVersion != slim_nil) {
		out_info->fVersion = String_NewTS(self->fVersion);
		if (out_info->fVersion == slim_nil) {
			goto error_exit;
		}
	}
	out_info->fWidth = self->fWidth;
	out_info->fHeight = self->fHeight;
	if (self->fStart != slim_nil) {
		out_info->fStart = String_NewTS(self->fStart);
		if (out_info->fStart == slim_nil) {
			goto error_exit;
		}
	}
	if (self->fTitle != slim_nil) {
		out_info->fTitle = String_NewTS(self->fTitle);
		if (out_info->fTitle == slim_nil) {
			goto error_exit;
		}
	}
	if (self->fShort != slim_nil) {
		out_info->fShort = String_NewTS(self->fShort);
		if (out_info->fShort == slim_nil) {
			goto error_exit;
		}
	}
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	out_info->fNocursorFound = self->fNocursorFound;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	if (self->fViewmodeTokens > 0) {
		for (i = 0; i < self->fViewmodeTokens; i++) {
			out_info->fViewmode[i] = self->fViewmode[i];
		}
		out_info->fViewmodeTokens = self->fViewmodeTokens;
	}
	if (self->fDescription != slim_nil) {
		out_info->fDescription = String_NewTS(self->fDescription);
		if (out_info->fDescription == slim_nil) {
			goto error_exit;
		}
	}
	if (!TWidgetConfigIconXMLInfo_Clone(&self->fIcon, &out_info->fIcon)) {
		goto error_exit;
	}
	if (!TWidgetConfigAccessXMLInfo_Clone(&self->fAccess, &out_info->fAccess)) {
		goto error_exit;
	}
	if (!TWidgetConfigXMLInfo_CloneAuthors(self, out_info)) {
		goto error_exit;
	}
	if (!TWidgetConfigXMLInfo_CloneLicenses(self, out_info)) {
		goto error_exit;
	}
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	if (!TWidgetConfigContentXMLInfo_Clone(&self->fContent, &out_info->fContent)) {
		goto error_exit;
	}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	if (!TWidgetConfigXMLInfo_CloneFeatures(self, out_info)) {
		goto error_exit;
	}
#ifdef SLIM_CONFIG_USE_BONDI
	if (!TWidgetConfigBONDIXMLInfo_Clone(&self->fBondiInfo, &out_info->fBondiInfo)) {
		goto error_exit;
	}
#endif /* SLIM_CONFIG_USE_BONDI */
	if (!TWidgetConfigXWidgetXMLInfo_Clone(&self->fXWidget, &out_info->fXWidget)) {
		goto error_exit;
	}
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	if (!TWidgetConfigJILXMLInfo_Clone(&self->fJilInfo, &out_info->fJilInfo)) {
		goto error_exit;
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	return slim_true;

error_exit:
	TWidgetConfigXMLInfo_Clear(out_info);
	return slim_false;
}

SLIM_API void
TWidgetConfigXMLInfo_Initialize(TWidgetConfigXMLInfo *self)
{
	slim_memset(self, 0, sizeof(TWidgetConfigXMLInfo));
}

SLIM_API void
TWidgetConfigXMLInfo_Finalize(TWidgetConfigXMLInfo *self)
{
	TWidgetConfigXMLInfo_Clear(self);
}

slim_int
WidgetConfigXMLParser_MakeEmptyAttrString(TString *out_value)
{
	*out_value = String_NewSS(SLIM_T(""), 0);
	if (*out_value == slim_nil) {
		return SLIM_SAXHNDL_E_NOMEM;
	}
	return SLIM_SAXHNDL_E_OK;
}

slim_int
WidgetConfigXMLParser_MakeAttrString(TXMLAttributes *in_attr, TFixedString in_ns_uri,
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
		return SLIM_SAXHNDL_E_NOMEM;
	}

	ok = TXMLAttributes_GetValue(in_attr, index, &value.s, &value.len);
	if (!ok) {
		result = SLIM_SAXHNDL_E_GENERIC;
		goto end;
	}

	slim_ss_zapwhite(&value.s, &value.len);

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

slim_int
WidgetConfigXMLParser_GetAttrInteger(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_int *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index;
	slim_split_ss name, value;
	slim_char *s;
	slim_int i;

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

	slim_ss_zapwhite(&value.s, &value.len);

	s = value.s;
	i = 0;

	while (i < value.len) {
		ok = slim_isdigit(*s);
		if (!ok) {
#ifdef EBL_PATCHES_BUG1437
			value.len = i;
#else /* !EBL_PATCHES_BUG1437 */
 			result = SLIM_SAXHNDL_E_PARSE;
 			goto end;
#endif /* EBL_PATCHES_BUG1437 */
		}
		s++;
		i++;
	}

	*out_value = slim_ss_atoi(value.s, value.len, slim_nil, slim_nil);

	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

slim_int
WidgetConfigXMLParser_GetAttrIntegerWithValidation(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_int *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_int index, i;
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
		return SLIM_SAXHNDL_E_NOTFOUND;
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

	slim_ss_zapwhite(&value.s, &value.len);

	if (value.len == 0) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

	ok = slim_true;
	for (i = 0; i < value.len; i++) {
		if (*(value.s + i) == SLIM_C('\0')) {
			/* for safety */
			SLIM_ASSERT(slim_false);
			break;
		}
		if (!slim_isdigit(*(value.s + i))) {
			ok = slim_false;
			break;
		}
	}
	if (!ok) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

	*out_value = slim_ss_atoi(value.s, value.len, slim_nil, slim_nil);
	result = SLIM_SAXHNDL_E_OK;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

slim_int
WidgetConfigXMLParser_GetAttrBoolean(TXMLAttributes *in_attr, TFixedString in_ns_uri,
	slim_char *in_name, slim_int in_len, slim_bool in_optional, slim_bool *out_value)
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

	slim_ss_zapwhite(&value.s, &value.len);

	if (slim_ss_streq_ss(value.s, value.len, SLIM_T("true"), 4)) {
		*out_value = slim_true;
		result = SLIM_SAXHNDL_E_OK;
		goto end;
	}
	if (slim_ss_streq_ss(value.s, value.len, SLIM_T("false"), 5)) {
		*out_value = slim_false;
		result = SLIM_SAXHNDL_E_OK;
		goto end;
	}

	result = SLIM_SAXHNDL_E_PARSE;

end:
	TXMLAttributes_EndRead(in_attr);

	return result;
}

static slim_int
WidgetConfigXMLParser_MakeEmptyString(TString *out_value)
{
	*out_value = String_NewSS(SLIM_T(""), 0);
	if (*out_value == slim_nil) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

void
TWidgetConfigXMLParser_IgnoreCurrentElement(TWidgetConfigXMLParser *self)
{
	SLIM_SPLIT_SS_SET(self->fCurrentNSURI, slim_nil, 0);
	SLIM_ASSERT(self->fUnknownSubRootPix == slim_pix_nil);
	self->fPrevState = self->fState;
	self->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_IGNORE_ELEMENTS;
	self->fUnknownSubRootPix = TWidgetConfigXMLParser_CurrentElementPix(self);
}

slim_pix
TWidgetConfigXMLParser_CurrentElementPix(TWidgetConfigXMLParser *self)
{
	return TTree_FirstChild(&self->fReader.fBase.fTree, self->fReader.fBase.fElementStackRoot);
}

static slim_int
TWidgetConfigXMLParser_HandleStartElement(TWidgetConfigXMLParser *self, TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_int i;
	slim_bool equal;

	for (i = 0; i < self->fNSMethodTableSize; i++) {
		SLIM_ASSERT(self->fNSMethodTable[i].fNameSpaceUri != slim_nil);
		equal = slim_ss_streq_cs(in_namespace_uri->s, in_namespace_uri->len, self->fNSMethodTable[i].fNameSpaceUri);
		if (equal) {
			SLIM_ASSERT(self->fNSMethodTable[i].fStartElementProc != slim_nil);
			SLIM_SPLIT_SS_SET(self->fCurrentNSURI, self->fNSMethodTable[i].fNameSpaceUri, slim_strlen(self->fNSMethodTable[i].fNameSpaceUri));
			return (*self->fNSMethodTable[i].fStartElementProc)(in_handler, in_namespace_uri, in_local_name, in_qname, in_attr);
		}
	}

	/* Unknown Element */
	TWidgetConfigXMLParser_IgnoreCurrentElement(self);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
WidgetConfigXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname,
	TXMLAttributes *in_attr)
{
	slim_split_ss namespace_ss;
	TWidgetConfigXMLParser *parser;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_WIDGET_CONFIG_XML_PARSER_STATE_IGNORE_ELEMENTS) {
		return SLIM_SAXHNDL_E_OK;
	}

	SLIM_SPLIT_SS_SET(parser->fCurrentNSURI, slim_nil, 0);
	if (in_namespace_uri == slim_nil || in_namespace_uri->len == 0) {
		/*
		 * No namespace URI is specified.
		 * In this case, we treat it as an element belonging to the W3C Widgets NS.
		 */
		SLIM_SPLIT_SS_SET(namespace_ss, SLIM_WIDGET_NS_W3C, slim_strlen(SLIM_WIDGET_NS_W3C));
		return TWidgetConfigXMLParser_HandleStartElement(parser, in_handler, &namespace_ss, in_local_name, in_qname, in_attr);
	}

	return TWidgetConfigXMLParser_HandleStartElement(parser, in_handler, in_namespace_uri, in_local_name, in_qname, in_attr);

	/* This should never happen. */
	SLIM_ASSERT(slim_false);
	return SLIM_SAXHNDL_E_GENERIC;
}

static slim_int
TWidgetConfigXMLParser_HandleEndElement(TWidgetConfigXMLParser *self, TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)
{
	slim_int i;
	slim_bool equal;

	for (i = 0; i < self->fNSMethodTableSize; i++) {
		SLIM_ASSERT(self->fNSMethodTable[i].fNameSpaceUri != slim_nil);
		equal = slim_ss_streq_cs(in_namespace_uri->s, in_namespace_uri->len, self->fNSMethodTable[i].fNameSpaceUri);
		if (equal) {
			SLIM_ASSERT(self->fNSMethodTable[i].fEndElementProc != slim_nil);
			return (*self->fNSMethodTable[i].fEndElementProc)(in_handler, in_namespace_uri, in_local_name, in_qname);
		}
	}

	/* This should never happen. */
	SLIM_ASSERT(slim_false);
	return SLIM_SAXHNDL_E_GENERIC;
}

static slim_int
WidgetConfigXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_split_ss *in_local_name, slim_split_ss *in_qname)
{
	slim_split_ss namespace_ss;
	TWidgetConfigXMLParser *parser;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fState == SLIM_WIDGET_CONFIG_XML_PARSER_STATE_IGNORE_ELEMENTS) {
		if (TWidgetConfigXMLParser_CurrentElementPix(parser) == parser->fUnknownSubRootPix) {
			parser->fState = parser->fPrevState;
			parser->fUnknownSubRootPix = slim_pix_nil;
		}
		return SLIM_SAXHNDL_E_OK;
	}

	if (in_namespace_uri->s == slim_nil || in_namespace_uri->len == 0) {
		/*
		 * No namespace URI is specified.
		 * In this case, we treat it as an element belonging to the W3C Widgets NS.
		 */
		SLIM_SPLIT_SS_SET(namespace_ss, SLIM_WIDGET_NS_W3C, slim_strlen(SLIM_WIDGET_NS_W3C));
		return TWidgetConfigXMLParser_HandleEndElement(parser, in_handler, &namespace_ss, in_local_name, in_qname);
	}

	return TWidgetConfigXMLParser_HandleEndElement(parser, in_handler, in_namespace_uri, in_local_name, in_qname);

	/* This should never happen. */
	SLIM_ASSERT(slim_false);
	return SLIM_SAXHNDL_E_GENERIC;
}

static slim_int
TWidgetConfigXMLParser_HandleCharacters(TWidgetConfigXMLParser *self, TXMLContentHandler *in_handler,
	slim_split_ss *in_namespace_uri, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	slim_int i;
	slim_bool equal;

	for (i = 0; i < self->fNSMethodTableSize; i++) {
		SLIM_ASSERT(self->fNSMethodTable[i].fNameSpaceUri != slim_nil);
		equal = slim_ss_streq_cs(in_namespace_uri->s, in_namespace_uri->len, self->fNSMethodTable[i].fNameSpaceUri);
		if (equal) {
			SLIM_ASSERT(self->fNSMethodTable[i].fCharactersProc!= slim_nil);
			return (*self->fNSMethodTable[i].fCharactersProc)(in_handler, in_str, in_off, in_len);
		}
	}

	/* This should never happen. */
	SLIM_ASSERT(slim_false);
	return SLIM_SAXHNDL_E_GENERIC;
}

/*
 * In following XML, there are multiple text node under the title element.
 *
 *   <title>title1<foobar />title2</title>
 *
 * We only use the first text.
 */
static slim_int
WidgetConfigXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	slim_split_ss namespace_ss;
	TWidgetConfigXMLParser *parser;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	if (parser->fCurrentNSURI.len == 0) {
		/*
		 * No namespace URI is specified.
		 * In this case, we treat it as an element belonging to the W3C Widgets NS.
		 */
		SLIM_SPLIT_SS_SET(namespace_ss, SLIM_WIDGET_NS_W3C, slim_strlen(SLIM_WIDGET_NS_W3C));
		return TWidgetConfigXMLParser_HandleCharacters(parser, in_handler, &namespace_ss, in_str, in_off, in_len);
	}

	return TWidgetConfigXMLParser_HandleCharacters(parser, in_handler, &parser->fCurrentNSURI, in_str, in_off, in_len);

	/* This should never happen. */
	SLIM_ASSERT(slim_false);
	return SLIM_SAXHNDL_E_GENERIC;
}

static slim_int
TWidgetConfigXMLParser_CheckEngineVersion(TWidgetConfigXMLParser *self, slim_int *out_result)
{
	*out_result = SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30; /* default */

	if (self->fConfigXMLInfo->fXWidget.fProfile == slim_nil) {
		*out_result = SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30;
	} else if (TString_EqualCS(self->fConfigXMLInfo->fXWidget.fProfile, SLIM_T("1.0"))) {
		*out_result = SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X;
	}

	return SLIM_E_OK;
}

static slim_int
TWidgetConfigXMLParser_CheckXML(TWidgetConfigXMLParser *self)
{
	slim_int ret, version;
	if (self->fConfigXMLInfo->fTitle == slim_nil) {
		ret = WidgetConfigXMLParser_MakeEmptyString(&self->fConfigXMLInfo->fTitle);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}

	ret = TWidgetConfigXMLParser_CheckEngineVersion(self, &version);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	self->fConfigXMLInfo->fEngineVersion = version;

	return SLIM_E_OK;
}

void
WidgetConfigXMLParser_Initialize(TWidgetConfigXMLParserClass *in_class)
{
	XMLTokenizer_Initialize(&in_class->fTokenizerClass);
	TextXMLReader_Initialize(&in_class->fReaderClass, &in_class->fTokenizerClass);
	XMLContentHandler_Initialize(&in_class->fContentHandlerClass);

	/* override methods */
	in_class->fContentHandlerClass.fStartElement = WidgetConfigXMLContentHandler_StartElement;
	in_class->fContentHandlerClass.fEndElement = WidgetConfigXMLContentHandler_EndElement;
	in_class->fContentHandlerClass.fCharacters = WidgetConfigXMLContentHandler_Characters;
}

void
WidgetConfigXMLParser_Finalize(TWidgetConfigXMLParserClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fContentHandlerClass);
	TextXMLReader_Finalize(&in_class->fReaderClass);
	XMLTokenizer_Finalize(&in_class->fTokenizerClass);
}

/* TWidgetConfigXMLParser */
slim_bool
TWidgetConfigXMLParser_Initialize(TWidgetConfigXMLParser *self, TWidgetConfigXMLParserClass *in_class)
{
	slim_bool ok;

	SLIM_ASSERT(in_class != slim_nil);

	self->fClass = in_class;
	self->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE;
	self->fFlag = SLIM_FLAG_NONE;
	self->fUnknownSubRootPix = slim_pix_nil;
	self->fPrevState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE;
	SLIM_SPLIT_SS_SET(self->fCurrentNSURI, slim_nil, 0);

	self->fEmptyNSURI = FixedString_NewCS(SLIM_T(""));
	if (self->fEmptyNSURI == slim_nil) {
		return slim_false;
	}

	ok = TTextXMLReader_Init(&self->fReader, &in_class->fReaderClass, (slim_opaque)self);
	if (!ok) {
		TFixedString_Delete(self->fEmptyNSURI);
		return slim_false;
	}

	TXMLContentHandler_Init(&self->fContentHandler, &in_class->fContentHandlerClass, (slim_opaque)self);
	TXMLReader_SetContentHandler(&self->fReader.fBase, &self->fContentHandler);
	TWidgetConfigXMLParser_InitializeNSMethodTable(self);

	return slim_true;
}

void
TWidgetConfigXMLParser_Finalize(TWidgetConfigXMLParser *self)
{
	TXMLReader_Tidy(&self->fReader.fBase);
	TXMLContentHandler_Tidy(&self->fContentHandler);
	TFixedString_Delete(self->fEmptyNSURI);
}

slim_int
TWidgetConfigXMLParser_Parse(TWidgetConfigXMLParser *self, slim_char *in_str, slim_int in_len,
	slim_int in_charset, TWidgetConfigXMLInfo *out_info)
{
	slim_char *buf;
	slim_int result, len, type, num;
	TXMLReaderInput input;

	SLIM_ASSERT(out_info != slim_nil);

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
	self->fConfigXMLInfo = out_info;

	result = TXMLReader_Parse(&self->fReader.fBase, &input, -1);
	switch (result) {
	case SLIM_XMLREADER_E_OK:
	case SLIM_XMLREADER_E_EOF:
		result = TWidgetConfigXMLParser_CheckXML(self);
		if (result != SLIM_E_OK) {
			TWidgetConfigXMLInfo_Clear(out_info);
		}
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

	self->fConfigXMLInfo = slim_nil;
	TXMLReaderInput_Finalize(&input);

	return result;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
SLIM_API void
WidgetConfigXMLParser_TEST(void)
{
	TWidgetConfigXMLParserClass parser_class;

	WidgetConfigXMLParser_Initialize(&parser_class);
	WidgetConfigXMLParser_TEST_W3C_valid(&parser_class);
	WidgetConfigXMLParser_TEST_W3C_no_ns(&parser_class);
	WidgetConfigXMLParser_TEST_nested_unknown_elements(&parser_class);
	WidgetConfigXMLParser_TEST_title_text_element_text(&parser_class);
	WidgetConfigXMLParser_TEST_title2(&parser_class);
	WidgetConfigXMLParser_TEST_name_text_element_text(&parser_class);
	WidgetConfigXMLParser_TEST_name2(&parser_class);
	WidgetConfigXMLParser_TEST_name3(&parser_class);
	WidgetConfigXMLParser_TEST_name4(&parser_class);
	WidgetConfigXMLParser_TEST_name5(&parser_class);
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WidgetConfigXMLParser_TEST_short(&parser_class);
	WidgetConfigXMLParser_TEST_nocursor(&parser_class);
	WidgetConfigXMLParser_TEST_viewmodes(&parser_class);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	WidgetConfigXMLParser_TEST_description_text_element_text(&parser_class);
	WidgetConfigXMLParser_TEST_description2(&parser_class);
	WidgetConfigXMLParser_TEST_icon_valid(&parser_class);
	WidgetConfigXMLParser_TEST_icon_no_src(&parser_class);
	WidgetConfigXMLParser_TEST_icon_with_close_tag(&parser_class);
	WidgetConfigXMLParser_TEST_icon_with_text(&parser_class);
	WidgetConfigXMLParser_TEST_icon_with_unknown_attr(&parser_class);
	WidgetConfigXMLParser_TEST_icon_with_child(&parser_class);
	WidgetConfigXMLParser_TEST_icon2(&parser_class);
	WidgetConfigXMLParser_TEST_access_valid(&parser_class);
	WidgetConfigXMLParser_TEST_access_no_attr(&parser_class);
	WidgetConfigXMLParser_TEST_access_network_only(&parser_class);
	WidgetConfigXMLParser_TEST_access_plugins_only(&parser_class);
	WidgetConfigXMLParser_TEST_access_unknown_attr(&parser_class);
	WidgetConfigXMLParser_TEST_access_with_close_tag(&parser_class);
	WidgetConfigXMLParser_TEST_access_with_text(&parser_class);
	WidgetConfigXMLParser_TEST_access_with_child(&parser_class);
	WidgetConfigXMLParser_TEST_access_with_child2(&parser_class);
	WidgetConfigXMLParser_TEST_access2(&parser_class);
	WidgetConfigXMLParser_TEST_author_valid(&parser_class);
	WidgetConfigXMLParser_TEST_author_text_element_text(&parser_class);
	WidgetConfigXMLParser_TEST_author_valid2(&parser_class);
	WidgetConfigXMLParser_TEST_license_valid(&parser_class);
	WidgetConfigXMLParser_TEST_license_text_element_text(&parser_class);
	WidgetConfigXMLParser_TEST_license_valid2(&parser_class);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	WidgetConfigXMLParser_TEST_content_valid(&parser_class);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	WidgetConfigXMLParser_TEST_xwidget_valid(&parser_class);
	WidgetConfigXMLParser_TEST_xwidget2(&parser_class);
	WidgetConfigXMLParser_TEST_netaccess_valid(&parser_class);
	WidgetConfigXMLParser_TEST_netaccess_valid2(&parser_class);
	WidgetConfigXMLParser_TEST_netaccess_nocamel(&parser_class);
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	WidgetConfigXMLParser_TEST_display_valid(&parser_class);
	WidgetConfigXMLParser_TEST_display_valid2(&parser_class);
	WidgetConfigXMLParser_TEST_display2(&parser_class);
	WidgetConfigXMLParser_TEST_display_all(&parser_class);
	WidgetConfigXMLParser_TEST_display_type(&parser_class);
#endif
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WidgetConfigXMLParser_TEST_maximum_display_mode(&parser_class);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	WidgetConfigXMLParser_TEST_security2(&parser_class);
	WidgetConfigXMLParser_TEST_no_root(&parser_class);
	WidgetConfigXMLParser_TEST_two_roots(&parser_class);
	WidgetConfigXMLParser_TEST_spaces_around_text(&parser_class);
	WidgetConfigXMLParser_TEST_feature_valid(&parser_class);
	WidgetConfigXMLParser_TEST_feature_no_attr(&parser_class);
	WidgetConfigXMLParser_TEST_feature_name_only(&parser_class);
	WidgetConfigXMLParser_TEST_feature_required_only(&parser_class);
	WidgetConfigXMLParser_TEST_feature_with_close_tag(&parser_class);
	WidgetConfigXMLParser_TEST_feature_with_text(&parser_class);
	WidgetConfigXMLParser_TEST_feature_with_unknown_attr(&parser_class);
	WidgetConfigXMLParser_TEST_feature_with_child(&parser_class);
	WidgetConfigXMLParser_TEST_feature2(&parser_class);
#ifdef SLIM_CONFIG_USE_BONDI
	WidgetConfigXMLParser_TEST_networkaccess(&parser_class);
#endif
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	WidgetConfigXMLParser_TEST_preference(&parser_class);
	WidgetConfigXMLParser_TEST_preference_noname(&parser_class);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	WidgetConfigXMLParser_TEST_Clone(&parser_class);
	WidgetConfigXMLParser_Finalize(&parser_class);
}
#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */
