/*
 * wm_wdf.c
 * Copyright (C) 2007-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_wdf_p.h>
#include <slim/widget/widgetutil/widgetutil.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define  VALUE_STRING_LENGTH 20
#define  XML_UTF8_INCLUDE_BOM_LEN 3
static slim_int wmutil_tolower(slim_int c);
static slim_bool  WMWdf_UTF8IncludeBOM(slim_char * in_wad_buf, slim_int in_buf_len);
static slim_int  TWMWdf_InsertAttributeList(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char *in_attribute, slim_int in_attri_len);
static slim_int TWMWdf_SetAttributeToList(TWMWdf *self, TWidgetConfigXMLInfo *in_info);

WM_PROTECTED slim_bool
TWMWdf_Initialize(TWMWdf *self)
{
	SLIM_ASSERT(self != slim_nil);
	
	self->fBuffer = slim_nil;
	self->fContentLen = 0;
	if (TSpecList_Initialize(&self->fAttributeList, sizeof (TWMWdfAttribute))) {
		return slim_true;
	} else {
		WM_DP((" [TWMWdf_Initialize] No memory(TSpecList_Initialize)"));
		return slim_false;
	}
}

WM_PROTECTED void
TWMWdf_Finalize(TWMWdf *self)
{
	slim_pix pix;
	TWMWdfAttribute attri_info;

	pix = TSpecList_First(&self->fAttributeList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&self->fAttributeList, pix, &attri_info);
		wm_memory_free(attri_info.fData);
		pix = TSpecList_Next(&self->fAttributeList, pix);
	}
	
	TSpecList_Finalize(&self->fAttributeList);

	if (self->fBuffer != slim_nil) {
		wm_memory_free(self->fBuffer);
		self->fBuffer = slim_nil;
	}

	self->fContentLen = 0;
}

WM_PROTECTED slim_int
TWMWdf_Get(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char **out_buf)
{
	slim_bool found;
	slim_int ret=SLIM_E_NOTFOUND;
	TSpecList *att_info_list;
	slim_pix pix;
	TWMWdfAttribute *attribute_info;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_index >= 0);

	/*get property from list*/
	att_info_list = &self->fAttributeList;
	pix = TSpecList_First(att_info_list);
	while (pix != slim_pix_nil) {
		attribute_info = (TWMWdfAttribute*)TSpecList_LocateItem(att_info_list, pix);
		found = (attribute_info->fTag == in_tag && attribute_info->fIndex == in_index);
		TSpecList_UnlocateItem(att_info_list, pix);
		if (found) {
			if (out_buf  != slim_nil) {
				*out_buf = attribute_info->fData;
			}
			ret = attribute_info->fDataLen;
			break;
		}
		pix = TSpecList_Next(att_info_list, pix);
	}

	return ret;
}

static slim_int 
TWMWdf_InsertAttributeList(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char *in_attribute, slim_int in_attri_len)
{
	TSpecList *att_info_list;
	slim_pix pix;
	TWMWdfAttribute   attribute_item;
	slim_int  ret=SLIM_E_OK;

	if (in_attribute == slim_nil) {
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}	
	/*add property into list*/
	att_info_list = &self->fAttributeList;
	attribute_item.fTag = in_tag;
	attribute_item.fIndex = in_index;
	attribute_item.fData = in_attribute;
	attribute_item.fDataLen = in_attri_len;
	pix = TSpecList_Append(att_info_list, &attribute_item);
	if (pix == slim_pix_nil) {
		WM_DP(("[appdata] ERR: [TWMWdf_Get] No memory(TSpecList_Append)"));
		ret = SLIM_E_NOMEM;
	}
bailout_0:
	return ret;	
}

static slim_bool
TWMWdf_SetAttributeStr(TWMWdf *self, slim_int in_tag, slim_int in_index, TString in_str)
{
	slim_char *buf, *str;
	slim_int len, result;

	len = TString_Length(in_str);
	buf = wm_memory_alloc((len + 1) * sizeof(slim_char));
	if (buf == slim_nil) {
		return slim_false;
	}

	str = TString_Lock(in_str);
	slim_memcpy(buf, str, len);
	buf[len] = SLIM_C('\0');
	TString_Unlock(in_str);

	result = TWMWdf_InsertAttributeList(self, in_tag, in_index, buf, len);
	if (result != SLIM_E_OK) {
		wm_memory_free(buf);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TWMWdf_SetAttributeInt(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_int in_int)
{
	slim_char *buf;
	slim_int len, result;

	len = slim_format_int(slim_nil, in_int);
	buf = wm_memory_alloc((len + 1) * sizeof(slim_char));
	if (buf == slim_nil) {
		return slim_false;
	}

	len = slim_format_int(buf, in_int);
	buf[len] = SLIM_C('\0');

	result = TWMWdf_InsertAttributeList(self, in_tag, in_index, buf, len);
	if (result != SLIM_E_OK) {
		wm_memory_free(buf);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TWMWdf_SetAttributeBool(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_bool in_bool)
{
	slim_char *buf, *str;
	slim_int len, result;

	if (in_bool) {
		str = SLIM_T("1");
	} else {
		str = SLIM_T("0");
	}

	len = slim_strlen(str);

	buf = wm_memory_alloc((len + 1) * sizeof(slim_char));
	if (buf == slim_nil) {
		return slim_false;
	}

	slim_memcpy(buf, str, len);
	buf[len] = SLIM_C('\0');

	result = TWMWdf_InsertAttributeList(self, in_tag, in_index, buf, len);
	if (result != SLIM_E_OK) {
		wm_memory_free(buf);
		return slim_false;
	}

	return slim_true;
}

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
WM_PROTECTED slim_bool
TWMWdf_SetAttributeSS(TWMWdf *self, slim_int in_tag, slim_int in_index, slim_char *in_attribute, slim_int in_attri_len)
{
	slim_int result, len;
	slim_char *buf;

	len = in_attri_len;
	buf = wm_memory_alloc((len + 1) * sizeof(slim_char));
	if (buf == slim_nil) {
		return slim_false;
	}
	slim_memcpy(buf, in_attribute, len);
	buf[len] = SLIM_C('\0');

	result = TWMWdf_InsertAttributeList(self, in_tag, in_index, buf, len);
	if (result != SLIM_E_OK) {
		wm_memory_free(buf);
		return slim_false;
	}

	return slim_true;
}
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

static slim_int 
TWMWdf_SetAttributeToList(TWMWdf *self, TWidgetConfigXMLInfo *in_info)
{
	slim_int i;
	TWidgetConfigAuthorXMLInfo *author;
	TWidgetConfigLicenseXMLInfo *license;
	TWidgetConfigFeatureXMLInfo *feature;
	TWidgetConfigNetAccessXMLInfo *netaccess;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	TWidgetConfigDisplayXMLInfo *display;
#endif
#ifdef SLIM_CONFIG_USE_BONDI
	TWidgetConfigBONDINetworkAccessXMLInfo *networkaccess;
#endif
	TWidgetConfigPreferenceXMLInfo *preference;

	if (in_info->fID != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_ID, 0, in_info->fID)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fVersion != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_VERSION, 0, in_info->fVersion)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fWidth > 0) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_WIDTH, 0, in_info->fWidth)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fHeight > 0) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_HEIGHT, 0, in_info->fHeight)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fStart != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_START, 0, in_info->fStart)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fTitle != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_TITLE, 0, in_info->fTitle)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fShort != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_SHORT, 0, in_info->fShort)) {
			return SLIM_E_NOMEM;
		}
	}
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	if (!TWMWdf_SetAttributeBool(self, WM_TAG_WIDGET_NOCURSOR, 0, in_info->fNocursorFound)) {
		return SLIM_E_NOMEM;
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	if (in_info->fViewmodeTokens > 0) {
		for (i = 0; i < in_info->fViewmodeTokens; i++) {
			if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_VIEWMODES, i, in_info->fViewmode[i])) {
				return SLIM_E_NOMEM;
			}
		}
	}
	if (in_info->fPreferences > 0 && in_info->fPreferenceList != slim_nil) {
		preference = slim_vhandle_lock(in_info->fPreferenceList);
		for (i = 0; i < in_info->fPreferences; i++) {
			if (preference[i].fName != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_PREFERENCE_NAME, i, preference[i].fName)) {
					break;
				}
			}
			if (preference[i].fValue != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_PREFERENCE_VALUE, i, preference[i].fValue)) {
					break;
				}
			}
			if (!TWMWdf_SetAttributeBool(self, WM_TAG_WIDGET_PREFERENCE_READONLY, i, preference[i].fReadonly)) {
				break;
			}
		}
		slim_vhandle_unlock(in_info->fPreferenceList);
		if (i < in_info->fPreferences) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fIcon.fSrc != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_ICON_SRC, 0, in_info->fIcon.fSrc)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fDescription != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_DESCRIPTION, 0, in_info->fDescription)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fAccess.fPermissionFlag != 0) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_ACCESS_NETWORK, 0, 
			(in_info->fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK) != 0)) {
			return SLIM_E_NOMEM;
		}
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_ACCESS_PLUGIN, 0, 
			(in_info->fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN) != 0)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fAuthors > 0 && in_info->fAuthorList != slim_nil) {
		author = slim_vhandle_lock(in_info->fAuthorList);
		for (i = 0; i < in_info->fAuthors; i++) {
			if (author[i].fText != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_AUTHOR, i, author[i].fText)) {
					break;
				}
			}
			if (author[i].fURL != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_AUTHOR_URL, i, author[i].fURL)) {
					break;
				}
			}
			if (author[i].fEmail != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_AUTHOR_EMAIL, i, author[i].fEmail)) {
					break;
				}
			}
		}
		slim_vhandle_unlock(in_info->fAuthorList);
		if (i < in_info->fAuthors) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fLicenses > 0 && in_info->fLicenseList != slim_nil) {
		license = slim_vhandle_lock(in_info->fLicenseList);
		for (i = 0; i < in_info->fLicenses; i++) {
			if (license[i].fText != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_LICENSE, i, license[i].fText)) {
					break;
				}
			}
			if (license[i].fHref != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_LICENSE_HREF, i, license[i].fHref)) {
					break;
				}
			}
		}
		slim_vhandle_unlock(in_info->fLicenseList);
		if (i < in_info->fLicenses) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fContent.fSrc != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_CONTENT_SRC, 0, in_info->fContent.fSrc)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fContent.fType != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_CONTENT_TYPE, 0, in_info->fContent.fType)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fContent.fEncoding != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_CONTENT_ENCODING, 0, in_info->fContent.fEncoding)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fFeatures > 0 && in_info->fFeatureList != slim_nil) {
		feature = slim_vhandle_lock(in_info->fFeatureList);
		for (i = 0; i < in_info->fFeatures; i++) {
			if (feature[i].fName != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_FEATURE_NAME, i, feature[i].fName)) {
					break;
				}
			}
			if (!TWMWdf_SetAttributeBool(self, WM_TAG_WIDGET_FEATURE_REQUIRED, i, feature[i].fRequired)) {
					break;
			}
		}
		slim_vhandle_unlock(in_info->fFeatureList);
		if (i < in_info->fFeatures) {
			return SLIM_E_NOMEM;
		}
	}
#ifdef SLIM_CONFIG_USE_BONDI
	if (in_info->fBondiInfo.fNetworkAccesses > 0 && in_info->fBondiInfo.fNetworkAccessList != slim_nil) {
		networkaccess = slim_vhandle_lock(in_info->fBondiInfo.fNetworkAccessList);
		for (i = 0; i < in_info->fBondiInfo.fNetworkAccesses; i++) {
			if (networkaccess[i].fURI != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_BONDI_NETWORKACCESS_URI, i, networkaccess[i].fURI)) {
					break;
				}
			}
			if (!TWMWdf_SetAttributeBool(self, WM_TAG_WIDGET_BONDI_NETWORKACCESS_SUBDOMAINS, i, networkaccess[i].fSubdomains)) {
				break;
			}
		}
		slim_vhandle_unlock(in_info->fBondiInfo.fNetworkAccessList);
		if (i < in_info->fBondiInfo.fNetworkAccesses) {
			return SLIM_E_NOMEM;
		}
	}
#endif /* SLIM_CONFIG_USE_BONDI */
	if (in_info->fXWidget.fMaximizedWidth > 0) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH, 0, in_info->fXWidget.fMaximizedWidth)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fXWidget.fMaximizedHeight > 0) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT, 0, in_info->fXWidget.fMaximizedHeight)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fXWidget.fProfile != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_XWIDGET_PROFILE, 0, in_info->fXWidget.fProfile)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fXWidget.fDistributeURL != slim_nil) {
		if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL, 0, in_info->fXWidget.fDistributeURL)) {
			return SLIM_E_NOMEM;
		}
	}
	if (in_info->fXWidget.fNetAccesses > 0 && in_info->fXWidget.fNetAccessList != slim_nil) {
		netaccess = slim_vhandle_lock(in_info->fXWidget.fNetAccessList);
		for (i = 0; i < in_info->fXWidget.fNetAccesses; i++) {
			if (netaccess[i].fHost != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST, i, netaccess[i].fHost)) {
					break;
				}
			}
			if (netaccess[i].fPort != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT, i, netaccess[i].fPort)) {
					break;
				}
			}
		}
		slim_vhandle_unlock(in_info->fXWidget.fNetAccessList);
		if (i < in_info->fXWidget.fNetAccesses) {
			return SLIM_E_NOMEM;
		}
	}
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	if (in_info->fXWidget.fDisplays > 0 && in_info->fXWidget.fDisplayList != slim_nil) {
		display = slim_vhandle_lock(in_info->fXWidget.fDisplayList);
		for (i = 0; i < in_info->fXWidget.fDisplays; i++) {
			if (display[i].fType != slim_nil) {
				if (!TWMWdf_SetAttributeStr(self, WM_TAG_WIDGET_XWIDGET_DISPLAY_TYPE, i, display[i].fType)) {
					break;
				}
			}
			if (display[i].fWidth > 0) {
				if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_DISPLAY_WIDTH, i, display[i].fWidth)) {
					break;
				}
			}
			if (display[i].fHeight > 0) {
				if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_DISPLAY_HEIGHT, i, display[i].fHeight)) {
					break;
				}
			}
			if (display[i].fMaximizedWidth > 0) {
				if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDWIDTH, i, display[i].fMaximizedWidth)) {
					break;
				}
			}
			if (display[i].fMaximizedHeight > 0) {
				if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDHEIGHT, i, display[i].fMaximizedHeight)) {
					break;
				}
			}
		}
		slim_vhandle_unlock(in_info->fXWidget.fDisplayList);
		if (i < in_info->fXWidget.fDisplays) {
			return SLIM_E_NOMEM;
		}
	}
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */
	if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_ENGINE_VERSION, 0, in_info->fEngineVersion)) {
		return SLIM_E_NOMEM;
	}
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	if (0 < in_info->fJilInfo.fJILMaximum.fWidth) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_JIL_MAXIMUM_WIDTH, 0, in_info->fJilInfo.fJILMaximum.fWidth)) {
			return SLIM_E_NOMEM;
		}
	}
	if (0 < in_info->fJilInfo.fJILMaximum.fHeight) {
		if (!TWMWdf_SetAttributeInt(self, WM_TAG_WIDGET_JIL_MAXIMUM_HEIGHT, 0, in_info->fJilInfo.fJILMaximum.fHeight)) {
			return SLIM_E_NOMEM;
		}
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	return SLIM_E_OK;
}

static slim_bool 
WMWdf_UTF8IncludeBOM(slim_char * in_wad_buf, slim_int in_buf_len)
{

	SLIM_ASSERT(in_wad_buf != slim_nil);
		
	if (in_buf_len < XML_UTF8_INCLUDE_BOM_LEN) {
		return slim_false;
	}
	if(*in_wad_buf == 0xEF 
		&&*(in_wad_buf+1) == 0xBB 
		&&*(in_wad_buf+2) == 0xBF) {
		return slim_true;
	} else {
		return slim_false;
	}
}
WM_PROTECTED slim_int
WMWdf_ParseWDF(TWMWdf *in_adf)
{
	TWidgetConfigXMLParserClass parser_cls;
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo desc_info;
	slim_char  *wad_buf;
	slim_int  wad_len;
	slim_bool err_b;
	slim_int err;
	/* Initialize TWidgetConfigXMLInfo */
	TWidgetConfigXMLInfo_Initialize(&desc_info);

	/* Initialize parser */
	WidgetConfigXMLParser_Initialize(&parser_cls);
	err_b = TWidgetConfigXMLParser_Initialize(&parser, &parser_cls);
	if (!err_b) {
		err = SLIM_E_NOMEM;
		goto bailout_0;
	}
	wad_buf = in_adf->fBuffer;
	wad_len = in_adf->fContentLen;
	if (WMWdf_UTF8IncludeBOM(wad_buf, in_adf->fContentLen)) {
		wad_buf = wad_buf +XML_UTF8_INCLUDE_BOM_LEN;
		wad_len = in_adf->fContentLen-XML_UTF8_INCLUDE_BOM_LEN;
	}
 	err = TWidgetConfigXMLParser_Parse(&parser, wad_buf, wad_len, SLIM_CHARSET_UTF_8, &desc_info);
	if (err != SLIM_E_OK) {
		if (err ==SLIM_E_INVAL) {
			err = SLIM_WM_E_INVALID_DESCRIPTOR;
		}
		goto bailout_1;
	}
	/*set attribute in wdf attribute list*/
	err = TWMWdf_SetAttributeToList(in_adf, &desc_info);
bailout_1:
	
	TWidgetConfigXMLParser_Finalize(&parser);
bailout_0:
	WidgetConfigXMLParser_Finalize(&parser_cls);
	TWidgetConfigXMLInfo_Finalize(&desc_info);

	return err; 
}

WM_PROTECTED slim_int
WMWdf_ParseManifest(TWMWdf *in_adf)
{
	TWidgetConfigXMLParserClass parser_cls;
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo desc_info;
	slim_char  *wad_buf;
	slim_int  wad_len;
	slim_bool err_b;
	slim_int err;
	/* Initialize TWidgetConfigXMLInfo */
	TWidgetConfigXMLInfo_Initialize(&desc_info);

	/* Initialize parser */
	WidgetConfigXMLParser_Initialize(&parser_cls);
	err_b = TWidgetConfigXMLParser_Initialize(&parser, &parser_cls);
	if (!err_b) {
		err = SLIM_E_NOMEM;
		goto bailout_0;
	}
	wad_buf = in_adf->fBuffer;
	wad_len = in_adf->fContentLen;
	if (WMWdf_UTF8IncludeBOM(wad_buf, in_adf->fContentLen)) {
		wad_buf = wad_buf +XML_UTF8_INCLUDE_BOM_LEN;
		wad_len = in_adf->fContentLen-XML_UTF8_INCLUDE_BOM_LEN;
	}
 	err = TWidgetConfigXMLParser_Parse(&parser, wad_buf, wad_len, SLIM_CHARSET_UTF_8, &desc_info);
	if (err != SLIM_E_OK) {
		if (err ==SLIM_E_INVAL) {
			err = SLIM_WM_E_INVALID_PACKAGE;
		}
		goto bailout_1;
	}
	/*set attribute in wdf attribute list*/
	err = TWMWdf_SetAttributeToList(in_adf, &desc_info);
bailout_1:
	
	TWidgetConfigXMLParser_Finalize(&parser);
bailout_0:
	WidgetConfigXMLParser_Finalize(&parser_cls);
	TWidgetConfigXMLInfo_Finalize(&desc_info);
	
	return err; 
}

WM_PROTECTED slim_bool wmutil_ss_iprefix_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	SLIM_ASSERT(in_s != slim_nil);
	SLIM_ASSERT(in_t != slim_nil);

	if (in_slen < in_tlen) {
		return slim_false;
	}
	while (in_tlen-- > 0){
		if (wmutil_tolower(*in_s++) != wmutil_tolower(*in_t++)) {
			return slim_false;
		}
	}
	return slim_true;
}

static slim_int
wmutil_tolower(slim_int c)
{
	if (SLIM_C('A') <= c && c <= SLIM_C('Z')) {
		return c + SLIM_C('a') - SLIM_C('A');
	}
	return c;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef SLIM_CONFIG_DEBUG_WM_WDF_TEST
WM_API void
WMWdf_TEST(void)
{
	TWMWdf wdf;
	slim_int result;
	slim_char *val;
	slim_char *xml = SLIM_T(
		"<widget id='id' version='version' width='100' height='200' start='start'>\n"
		" <title>title</title>\n"
		" <description>description</description>\n"
		" <access network='true' plugins='true' />\n"
		" <author url='http://author1' email='author1@example'>author1</author>\n"
		" <author url='http://author2' email='author2@example'>author2</author>\n"
		" <license href='http://license1'>license1</license>\n"
		" <license href='http://license2'>license2</license>\n"
		" <feature name='http://feature1' required='true' />\n"
		" <feature name='http://feature2' required='false' />\n"
		" <icon src='icon.png' />\n"
		" <xwidget maximizedwidth='300' maximizedheight='400' profile='profile' distributeurl='distributeurl'>\n"
		"  <accessControl>\n"
		"   <netaccess host='host1' port='81' />\n"
		"   <netaccess host='host2' port='82' />\n"
		"  </accessControl>\n"
		"  <display type='VGA' width='200' height='100' maximizedwidth='600' maximizedheight='600' />\n"
		"  <display type='QVGA' width='100' height='50' maximizedwidth='300' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");

	TWMWdf_Initialize(&wdf);

	wdf.fBuffer = xml;
	wdf.fContentLen = slim_strlen(xml);
	result = WMWdf_ParseWDF(&wdf);
	SLIM_ASSERT(result == SLIM_E_OK);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ID, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("id")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("id")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ID, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_VERSION, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("version")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("version")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_VERSION, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_WIDTH, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("100")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("100")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_WIDTH, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_HEIGHT, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("200")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("200")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_HEIGHT, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_START, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("start")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("start")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_START, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_TITLE, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("title")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("title")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_TITLE, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_DESCRIPTION, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("description")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("description")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_DESCRIPTION, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ACCESS_NETWORK, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ACCESS_NETWORK, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ACCESS_PLUGIN, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ACCESS_PLUGIN, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("author1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("author1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("author2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("author2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_URL, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://author1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://author1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_URL, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://author2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://author2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_URL, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_EMAIL, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("author1@example")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("author1@example")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_EMAIL, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("author2@example")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("author2@example")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_AUTHOR_EMAIL, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("license1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("license1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("license2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("license2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE_HREF, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://license1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://license1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE_HREF, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://license2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://license2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_LICENSE_HREF, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_NAME, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://feature1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://feature1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_NAME, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("http://feature2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("http://feature2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_NAME, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_REQUIRED, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("true")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("true")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_REQUIRED, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("false")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("false")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_FEATURE_REQUIRED, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ICON_SRC, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("icon.png")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("icon.png")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_ICON_SRC, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("300")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("300")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("400")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("400")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_PROFILE, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("profile")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("profile")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_PROFILE, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("distributeurl")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("distributeurl")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISTRIBUTEURL, 1, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("host1")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("host1")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("host2")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("host2")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("81")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("81")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("82")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("82")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_PORT, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);
	
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_TYPE, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("VGA")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("VGA")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_TYPE, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("QVGA")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("QVGA")));
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_TYPE, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_WIDTH, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("200")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("200")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_WIDTH, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("100")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("100")));
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_WIDTH, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_HEIGHT, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("100")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("100")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_HEIGHT, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("50")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("50")));
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_HEIGHT, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDWIDTH, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("600")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("600")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDWIDTH, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("300")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("300")));
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDWIDTH, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDHEIGHT, 0, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("600")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("600")));

	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDHEIGHT, 1, &val);
	SLIM_ASSERT(result == slim_strlen(SLIM_T("300")));
	SLIM_ASSERT(slim_ss_streq_cs(val, result, SLIM_T("300")));
	
	result = TWMWdf_Get(&wdf, WM_TAG_WIDGET_XWIDGET_DISPLAY_MAXIMIZEDHEIGHT, 2, &val);
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */

	TWMWdf_Finalize(&wdf);
}
#endif /* SLIM_CONFIG_DEBUG_WM_WDF_TEST */

