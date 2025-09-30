/*
	slim_widget_config_w3c_xml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_w3c_xml.h>
#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_bondi_xml.h>
#endif /* SLIM_CONFIG_USE_BONDI */
#include <slim/private/widget/widgetutil/config_xml/slim_widget_config_xml.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgel.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgelid.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgat.h>
#include <slim/private/widget/widgetutil/config_xml/wcfgatid.h>
#include <slim/private/widget/widgetutil/config_xml/wvmval.h>
#include <slim/private/widget/widgetutil/config_xml/wvmvalid.h>

#define SLIM_WIDGET_VIEWMODES_FOUND_APPLICATION	0x00000001
#define SLIM_WIDGET_VIEWMODES_FOUND_FLOATING	0x00000002
#define SLIM_WIDGET_VIEWMODES_FOUND_FULLSCREEN	0x00000004
#define SLIM_WIDGET_VIEWMODES_FOUND_MINI		0x00000008
#define SLIM_WIDGET_VIEWMODES_FOUND_ALL			0x00000010
#define SLIM_WIDGET_VIEWMODES_FOUND_DOCKED		0x00000020

void
TWidgetConfigIconXMLInfo_Clear(TWidgetConfigIconXMLInfo *self)
{
	if (self->fSrc != slim_nil) {
		TString_Delete(self->fSrc);
	}
	self->fSrc = slim_nil;
}

void
TWidgetConfigAccessXMLInfo_Clear(TWidgetConfigAccessXMLInfo *self)
{
	self->fPermissionFlag = SLIM_FLAG_NONE;
}

void
TWidgetConfigAuthorXMLInfo_Clear(TWidgetConfigAuthorXMLInfo *self)
{
	if (self->fURL != slim_nil) {
		TString_Delete(self->fURL);
	}
	self->fURL = slim_nil;

	if (self->fEmail != slim_nil) {
		TString_Delete(self->fEmail);
	}
	self->fEmail = slim_nil;

	if (self->fText != slim_nil) {
		TString_Delete(self->fText);
	}
	self->fText = slim_nil;
}

void
TWidgetConfigLicenseXMLInfo_Clear(TWidgetConfigLicenseXMLInfo *self)
{
	if (self->fHref != slim_nil) {
		TString_Delete(self->fHref);
	}
	self->fHref = slim_nil;

	if (self->fText != slim_nil) {
		TString_Delete(self->fText);
	}
	self->fText = slim_nil;
}

void
TWidgetConfigFeatureXMLInfo_Clear(TWidgetConfigFeatureXMLInfo *self)
{
	if (self->fName != slim_nil) {
		TString_Delete(self->fName);
	}
	self->fName = slim_nil;

	self->fRequired = slim_false;
}

void
TWidgetConfigNetAccessXMLInfo_Clear(TWidgetConfigNetAccessXMLInfo *self)
{
	if (self->fHost != slim_nil) {
		TString_Delete(self->fHost);
	}
	self->fHost = slim_nil;

	if (self->fPort != slim_nil) {
		TString_Delete(self->fPort);
	}
	self->fPort = slim_nil;
}

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
void
TWidgetConfigDisplayXMLInfo_Clear(TWidgetConfigDisplayXMLInfo *self)
{
	if (self->fType != slim_nil) {
		TString_Delete(self->fType);
	}
	self->fType = slim_nil;

	self->fWidth  = 0;
	self->fHeight = 0;
	self->fMaximizedWidth  = 0;
	self->fMaximizedHeight = 0;
}
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void
TWidgetConfigContentXMLInfo_Clear(TWidgetConfigContentXMLInfo *self)
{
	if (self->fSrc != slim_nil) {
		TString_Delete(self->fSrc);
	}
	self->fSrc = slim_nil;

	if (self->fType != slim_nil) {
		TString_Delete(self->fType);
	}
	self->fType = slim_nil;

	if (self->fEncoding != slim_nil) {
		TString_Delete(self->fEncoding);
	}
	self->fEncoding = slim_nil;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

void
TWidgetConfigXWidgetXMLInfo_Clear(TWidgetConfigXWidgetXMLInfo *self)
{
	slim_int i;
	TWidgetConfigNetAccessXMLInfo *netacs;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	TWidgetConfigDisplayXMLInfo   *disply;
#endif

	self->fMaximizedWidth = 0;
	self->fMaximizedHeight = 0;

	if (self->fProfile != slim_nil) {
		TString_Delete(self->fProfile);
	}
	self->fProfile = slim_nil;

	if (self->fDistributeURL != slim_nil) {
		TString_Delete(self->fDistributeURL);
	}
	self->fDistributeURL = slim_nil;

	if (self->fNetAccessList != slim_nil) {
		netacs = slim_vhandle_lock(self->fNetAccessList);
		for (i = 0; i < self->fNetAccesses; i++) {
			TWidgetConfigNetAccessXMLInfo_Clear(&netacs[i]);
		}
		slim_vhandle_unlock(self->fNetAccessList);
		slim_vhandle_free(self->fNetAccessList);
	}
	self->fNetAccesses = 0;
	self->fNetAccessList = slim_nil;

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	if (self->fDisplayList != slim_nil) {
		disply = slim_vhandle_lock(self->fDisplayList);
		for (i = 0; i < self->fDisplays; i++) {
			TWidgetConfigDisplayXMLInfo_Clear(&disply[i]);
		}
		slim_vhandle_unlock(self->fDisplayList);
		slim_vhandle_free(self->fDisplayList);
	}
	self->fDisplays = 0;
	self->fDisplayList = slim_nil;
#endif
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void
TWidgetConfigPreferenceXMLInfo_Clear(TWidgetConfigPreferenceXMLInfo *self)
{
	if (self->fName != slim_nil) {
		TString_Delete(self->fName);
	}
	self->fName = slim_nil;
	if (self->fValue != slim_nil) {
		TString_Delete(self->fValue);
	}
	self->fValue = slim_nil;
	self->fReadonly = slim_false;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

slim_bool
TWidgetConfigIconXMLInfo_Clone(TWidgetConfigIconXMLInfo *self, TWidgetConfigIconXMLInfo *out_info)
{
	if (self->fSrc != slim_nil) {
		out_info->fSrc = String_NewTS(self->fSrc);
		if (out_info->fSrc == slim_nil) {
			return slim_false;
		}
	}

	return slim_true;
}

slim_bool
TWidgetConfigAccessXMLInfo_Clone(TWidgetConfigAccessXMLInfo *self, TWidgetConfigAccessXMLInfo *out_info)
{
	out_info->fPermissionFlag = self->fPermissionFlag;
	return slim_true;
}

/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigXMLInfo_CloneAuthors(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigAuthorXMLInfo *src, *dst;

	if (self->fAuthorList == slim_nil || self->fAuthors <= 0) {
		return slim_true;
	}

	out_info->fAuthorList =
		slim_vhandle_zeroalloc(sizeof(TWidgetConfigAuthorXMLInfo) * self->fAuthors);
	if (out_info->fAuthorList == slim_nil) {
		return slim_false;
	}

	/*
	 * To free allocated memory when memory error occurs, set fAuthors before allocating memory.
	 */
	out_info->fAuthors = self->fAuthors;

	src = slim_vhandle_lock(self->fAuthorList);
	dst = slim_vhandle_lock(out_info->fAuthorList);
	for (i = 0; i < self->fAuthors; i++) {
		if (src[i].fURL != slim_nil) {
			dst[i].fURL = String_NewTS(src[i].fURL);
			if (dst[i].fURL == slim_nil) {
				goto error_exit;
			}
		}
		if (src[i].fEmail != slim_nil) {
			dst[i].fEmail = String_NewTS(src[i].fEmail);
			if (dst[i].fEmail == slim_nil) {
				goto error_exit;
			}
		}
		if (src[i].fText != slim_nil) {
			dst[i].fText = String_NewTS(src[i].fText);
			if (dst[i].fText == slim_nil) {
				goto error_exit;
			}
		}
	}
	slim_vhandle_unlock(out_info->fAuthorList);
	slim_vhandle_unlock(self->fAuthorList);

	return slim_true;

error_exit:
	slim_vhandle_unlock(out_info->fAuthorList);
	slim_vhandle_unlock(self->fAuthorList);
	return slim_false;
}

/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigXMLInfo_CloneLicenses(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigLicenseXMLInfo *src, *dst;

	if (self->fLicenseList == slim_nil || self->fLicenses <= 0) {
		return slim_true;
	}

	out_info->fLicenseList =
		slim_vhandle_zeroalloc(sizeof(TWidgetConfigLicenseXMLInfo) * self->fLicenses);
	if (out_info->fLicenseList == slim_nil) {
		return slim_false;
	}

	/*
	 * To free allocated memory when memory error occurs, set fLicenses before allocating memory.
	 */
	out_info->fLicenses = self->fLicenses;

	src = slim_vhandle_lock(self->fLicenseList);
	dst = slim_vhandle_lock(out_info->fLicenseList);
	for (i = 0; i < self->fLicenses; i++) {
		if (src[i].fHref != slim_nil) {
			dst[i].fHref = String_NewTS(src[i].fHref);
			if (dst[i].fHref == slim_nil) {
				goto error_exit;
			}
		}
		if (src[i].fText != slim_nil) {
			dst[i].fText = String_NewTS(src[i].fText);
			if (dst[i].fText == slim_nil) {
				goto error_exit;
			}
		}
	}
	slim_vhandle_unlock(out_info->fLicenseList);
	slim_vhandle_unlock(self->fLicenseList);

	return slim_true;

error_exit:
	slim_vhandle_unlock(out_info->fLicenseList);
	slim_vhandle_unlock(self->fLicenseList);
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigContentXMLInfo_Clone(TWidgetConfigContentXMLInfo *self, TWidgetConfigContentXMLInfo *out_info)
{
	if (self->fSrc != slim_nil) {
		out_info->fSrc = String_NewTS(self->fSrc);
		if (out_info->fSrc == slim_nil) {
			return slim_false;
		}
	}

	if (self->fType != slim_nil) {
		out_info->fType = String_NewTS(self->fType);
		if (out_info->fType == slim_nil) {
			return slim_false;
		}
	}

	if (self->fEncoding != slim_nil) {
		out_info->fEncoding = String_NewTS(self->fEncoding);
		if (out_info->fEncoding == slim_nil) {
			return slim_false;
		}
	}
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigXMLInfo_CloneFeatures(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigFeatureXMLInfo *src, *dst;

	if (self->fFeatureList == slim_nil || self->fFeatures <= 0) {
		return slim_true;
	}

	out_info->fFeatureList =
		slim_vhandle_zeroalloc(sizeof(TWidgetConfigFeatureXMLInfo) * self->fFeatures);
	if (out_info->fFeatureList == slim_nil) {
		return slim_false;
	}

	/*
	 * To free allocated memory when memory error occurs, set fFeatures before allocating memory.
	 */
	out_info->fFeatures = self->fFeatures;

	src = slim_vhandle_lock(self->fFeatureList);
	dst = slim_vhandle_lock(out_info->fFeatureList);
	for (i = 0; i < self->fFeatures; i++) {
		if (src[i].fName != slim_nil) {
			dst[i].fName = String_NewTS(src[i].fName);
			if (dst[i].fName == slim_nil) {
				goto error_exit;
			}
		}
		dst[i].fRequired = src[i].fRequired;
	}

	slim_vhandle_unlock(out_info->fFeatureList);
	slim_vhandle_unlock(self->fFeatureList);

	return slim_true;

error_exit:
	slim_vhandle_unlock(out_info->fFeatureList);
	slim_vhandle_unlock(self->fFeatureList);
	return slim_false;
}

/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigXWidgetXMLInfo_Clone(TWidgetConfigXWidgetXMLInfo *self, TWidgetConfigXWidgetXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigNetAccessXMLInfo *src_netacs, *dst_netacs;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	TWidgetConfigDisplayXMLInfo   *src_disply, *dst_disply;
#endif

	out_info->fMaximizedWidth = self->fMaximizedWidth;
	out_info->fMaximizedHeight = self->fMaximizedHeight;
	if (self->fProfile != slim_nil) {
		out_info->fProfile = String_NewTS(self->fProfile);
		if (out_info->fProfile == slim_nil) {
			return slim_false;
		}
	}
	if (self->fDistributeURL != slim_nil) {
		out_info->fDistributeURL = String_NewTS(self->fDistributeURL);
		if (out_info->fDistributeURL == slim_nil) {
			return slim_false;
		}
	}
	if (self->fNetAccesses > 0 && self->fNetAccessList != slim_nil) {
		out_info->fNetAccessList =
			slim_vhandle_zeroalloc(sizeof(TWidgetConfigNetAccessXMLInfo) * self->fNetAccesses);
		if (out_info->fNetAccessList == slim_nil) {
			return slim_false;
		}

		/*
		 * To free allocated memory when memory error occurs, set fNetAccesses before allocating
		 * memory.
		 */
		out_info->fNetAccesses = self->fNetAccesses;

		src_netacs = slim_vhandle_lock(self->fNetAccessList);
		dst_netacs = slim_vhandle_lock(out_info->fNetAccessList);
		for (i = 0; i < self->fNetAccesses; i++) {
			if (src_netacs[i].fHost != slim_nil) {
				dst_netacs[i].fHost = String_NewTS(src_netacs[i].fHost);
				if (dst_netacs[i].fHost == slim_nil) {
					slim_vhandle_unlock(out_info->fNetAccessList);
					slim_vhandle_unlock(self->fNetAccessList);
					return slim_false;
				}
			}
			if (src_netacs[i].fPort != slim_nil) {
				dst_netacs[i].fPort = String_NewTS(src_netacs[i].fPort);
				if (dst_netacs[i].fPort == slim_nil) {
					slim_vhandle_unlock(out_info->fNetAccessList);
					slim_vhandle_unlock(self->fNetAccessList);
					return slim_false;
				}
			}
		}
		slim_vhandle_unlock(out_info->fNetAccessList);
		slim_vhandle_unlock(self->fNetAccessList);
	}

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	if (self->fDisplays > 0 && self->fDisplayList != slim_nil) {
		out_info->fDisplayList =
			slim_vhandle_zeroalloc(sizeof(TWidgetConfigDisplayXMLInfo) * self->fDisplays);
		if (out_info->fDisplayList == slim_nil) {
			return slim_false;
		}

		/*
		 * To free allocated memory when memory error occurs, set fNetAccesses before allocating
		 * memory.
		 */
		out_info->fDisplays = self->fDisplays;

		src_disply = slim_vhandle_lock(self->fDisplayList);
		dst_disply = slim_vhandle_lock(out_info->fDisplayList);
		for (i = 0; i < self->fDisplays; i++) {
			if (src_disply[i].fType != slim_nil) {
				dst_disply[i].fType = String_NewTS(src_disply[i].fType);
				if (dst_disply[i].fType == slim_nil) {
					slim_vhandle_unlock(out_info->fDisplayList);
					slim_vhandle_unlock(self->fDisplayList);
					return slim_false;
				}
			}
			dst_disply[i].fWidth  = src_disply[i].fWidth;
			dst_disply[i].fHeight = src_disply[i].fHeight;
			dst_disply[i].fMaximizedWidth  = src_disply[i].fMaximizedWidth;
			dst_disply[i].fMaximizedHeight = src_disply[i].fMaximizedHeight;
		}
		slim_vhandle_unlock(out_info->fDisplayList);
		slim_vhandle_unlock(self->fDisplayList);
	}
#endif

	return slim_true;
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
/*
 * Allocated memory is freed in TWidgetConfigXMLInfo_Clone() by TWidgetConfigXMLInfo_Clear()
 * when slim_false is returned.
 */
slim_bool
TWidgetConfigXMLInfo_ClonePreferences(TWidgetConfigXMLInfo *self, TWidgetConfigXMLInfo *out_info)
{
	slim_int i;
	TWidgetConfigPreferenceXMLInfo *src, *dst;
	slim_bool ret;

	if (self->fPreferenceList == slim_nil || self->fPreferences <= 0) {
		return slim_true;
	}

	out_info->fPreferenceList =
		slim_vhandle_zeroalloc(sizeof(TWidgetConfigPreferenceXMLInfo) * self->fPreferences);
	if (out_info->fPreferenceList == slim_nil) {
		return slim_false;
	}

	/*
	 * To free allocated memory when memory error occurs, set fPreferences before allocating memory.
	 */
	out_info->fPreferences = self->fPreferences;

	ret = slim_true;
	src = slim_vhandle_lock(self->fPreferenceList);
	dst = slim_vhandle_lock(out_info->fPreferenceList);
	for (i = 0; i < self->fPreferences; i++) {
		if (src[i].fName != slim_nil) {
			dst[i].fName = String_NewTS(src[i].fName);
			if (dst[i].fName == slim_nil) {
				ret = slim_false;
				goto error_exit;
			}
		}
		if (src[i].fValue != slim_nil) {
			dst[i].fValue = String_NewTS(src[i].fValue);
			if (dst[i].fValue == slim_nil) {
				ret = slim_false;
				goto error_exit;
			}
		}
		dst[i].fReadonly = src[i].fReadonly;
	}
error_exit:
	slim_vhandle_unlock(out_info->fPreferenceList);
	slim_vhandle_unlock(self->fPreferenceList);
	return ret;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

SLIM_API slim_int
TWidgetConfigXMLInfo_GetAuthorXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigAuthorXMLInfo *out_author)
{
	TWidgetConfigAuthorXMLInfo *author;

	SLIM_ASSERT(out_author != slim_nil);

	if (in_index < 0 || in_index >= self->fAuthors) {
		return SLIM_E_INVAL;
	}

	if (self->fAuthorList == slim_nil) {
		return SLIM_E_INVAL;
	}

	author = slim_vhandle_lock(self->fAuthorList);
	slim_memcpy(out_author, &author[in_index], sizeof(TWidgetConfigAuthorXMLInfo));
	slim_vhandle_unlock(self->fAuthorList);

	return SLIM_E_OK;
}

SLIM_API slim_int
TWidgetConfigXMLInfo_GetLicenseXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigLicenseXMLInfo *out_license)
{
	TWidgetConfigLicenseXMLInfo *license;

	SLIM_ASSERT(out_license != slim_nil);

	if (in_index < 0 || in_index >= self->fLicenses) {
		return SLIM_E_INVAL;
	}

	if (self->fLicenseList == slim_nil) {
		return SLIM_E_INVAL;
	}

	license = slim_vhandle_lock(self->fLicenseList);
	slim_memcpy(out_license, &license[in_index], sizeof(TWidgetConfigLicenseXMLInfo));
	slim_vhandle_unlock(self->fLicenseList);

	return SLIM_E_OK;
}

SLIM_API slim_int
TWidgetConfigXMLInfo_GetFeatureXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigFeatureXMLInfo *out_feature)
{
	TWidgetConfigFeatureXMLInfo *feature;

	SLIM_ASSERT(out_feature != slim_nil);

	if (in_index < 0 || in_index >= self->fFeatures) {
		return SLIM_E_INVAL;
	}

	if (self->fFeatureList == slim_nil) {
		return SLIM_E_INVAL;
	}

	feature = slim_vhandle_lock(self->fFeatureList);
	slim_memcpy(out_feature, &feature[in_index], sizeof(TWidgetConfigFeatureXMLInfo));
	slim_vhandle_unlock(self->fFeatureList);

	return SLIM_E_OK;
}

SLIM_API slim_int
TWidgetConfigXMLInfo_GetNetAccessXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigNetAccessXMLInfo *out_netaccess)
{
	TWidgetConfigNetAccessXMLInfo *netaccess;

	SLIM_ASSERT(out_netaccess != slim_nil);

	if (in_index < 0 || in_index >= self->fXWidget.fNetAccesses) {
		return SLIM_E_INVAL;
	}

	if (self->fXWidget.fNetAccessList == slim_nil) {
		return SLIM_E_INVAL;
	}

	netaccess = slim_vhandle_lock(self->fXWidget.fNetAccessList);
	slim_memcpy(out_netaccess, &netaccess[in_index], sizeof(TWidgetConfigNetAccessXMLInfo));
	slim_vhandle_unlock(self->fXWidget.fNetAccessList);

	return SLIM_E_OK;
}

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
SLIM_API slim_int
TWidgetConfigXMLInfo_GetDisplayXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigDisplayXMLInfo *out_display_info)
{
	TWidgetConfigDisplayXMLInfo *display;

	SLIM_ASSERT(out_display_info != slim_nil);

	if (in_index < 0 || in_index >= self->fXWidget.fDisplays) {
		return SLIM_E_INVAL;
	}

	if (self->fXWidget.fDisplayList == slim_nil) {
		return SLIM_E_INVAL;
	}

	display = slim_vhandle_lock(self->fXWidget.fDisplayList);
	slim_memcpy(out_display_info, &display[in_index], sizeof(TWidgetConfigDisplayXMLInfo));
	slim_vhandle_unlock(self->fXWidget.fDisplayList);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
SLIM_API slim_int
TWidgetConfigXMLInfo_GetPreferenceXMLInfo(TWidgetConfigXMLInfo *self, slim_int in_index,
	TWidgetConfigPreferenceXMLInfo *out_preference)
{
	TWidgetConfigPreferenceXMLInfo *preference;

	SLIM_ASSERT(out_preference != slim_nil);

	if (in_index < 0 || in_index >= self->fPreferences) {
		return SLIM_E_INVAL;
	}

	if (self->fPreferenceList == slim_nil) {
		return SLIM_E_INVAL;
	}

	preference = slim_vhandle_lock(self->fPreferenceList);
	slim_memcpy(out_preference, &preference[in_index], sizeof(TWidgetConfigPreferenceXMLInfo));
	slim_vhandle_unlock(self->fPreferenceList);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
static slim_int
TWidgetConfigXMLParser_CheckWidgetRootNS(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr, slim_split_ss *in_ns_uri)
{
	if (in_ns_uri == slim_nil) {
		return SLIM_SAXHNDL_E_OK;
	}
	if (in_ns_uri->len <= 0) {
		return SLIM_SAXHNDL_E_OK;
	}
	if (slim_ss_streq_cs(in_ns_uri->s, in_ns_uri->len, SLIM_WIDGET_NS_W3C)) {
		return SLIM_SAXHNDL_E_OK;
	}
	return SLIM_SAXHNDL_E_PARSE;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

static slim_int
TWidgetConfigXMLInfo_SplitViewmodeTokens(TWidgetConfigXMLInfo *self, TString in_viewmodes)
{
	slim_int mode_index, str_len;
	slim_bool ok;
	slim_split_ss ss[2];
	slim_char *str;
	slim_word found_flag;
	TWidgetConfigXMLViewmodesValueInfo *info;

	str_len = TString_Length(in_viewmodes);
	if (str_len == 0) {
		return SLIM_E_OK;
	}

	str = TString_Lock(in_viewmodes);
	SLIM_ASSERT(str[0] != SLIM_C(' '));
	SLIM_ASSERT(str[str_len - 1] != SLIM_C(' '));

	SLIM_SPLIT_SS_SET(ss[0], str, str_len);

	mode_index = 0;
	found_flag = 0;
	do {
		ok = slim_splboth_delim(ss, SLIM_T(" "));
		info = WidgetConfigXMLViewmodesValueInfo_CaseFindSS(ss[1].s, ss[1].len);
		if (info == slim_nil) {
			continue;
		}
		switch (info->fBase.fID) {
		case SLIM_TKID_WVMVAL_floating:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_FLOATING) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_FLOATING;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_FLOATING;
			break;
		case SLIM_TKID_WVMVAL_all:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_ALL) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_ALL;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_ALL;
			break;
		case SLIM_TKID_WVMVAL_application:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_APPLICATION) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_APPLICATION;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_APPLICATION;
			break;
		case SLIM_TKID_WVMVAL_fullscreen:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_FULLSCREEN) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_FULLSCREEN;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_FULLSCREEN;
			break;
		case SLIM_TKID_WVMVAL_mini:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_MINI) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_MINI;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_MINI;
			break;
		case SLIM_TKID_WVMVAL_docked:
			if (found_flag & SLIM_WIDGET_VIEWMODES_FOUND_DOCKED) {
				continue;
			}
			self->fViewmode[mode_index++] = SLIM_WIDGET_VIEWMODES_VALUE_DOCKED;
			found_flag |= SLIM_WIDGET_VIEWMODES_FOUND_DOCKED;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	} while (ok && mode_index < SLIM_WIDGET_VIEWMODES_SIZE);
	self->fViewmodeTokens = mode_index;
	TString_Unlock(in_viewmodes);

	return SLIM_E_OK;
}

static slim_int
TWidgetConfigXMLParser_HandleWidgetElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	TString viewmodes;

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_id, SLIM_TKLEN_WCFGAT_id, slim_true, &self->fConfigXMLInfo->fID);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_version, SLIM_TKLEN_WCFGAT_version, slim_false, &self->fConfigXMLInfo->fVersion);
	if (result != SLIM_SAXHNDL_E_OK) {
		result = WidgetConfigXMLParser_MakeEmptyAttrString(&self->fConfigXMLInfo->fVersion);
		if (result != SLIM_SAXHNDL_E_OK) {
			return result;
		}
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_width, SLIM_TKLEN_WCFGAT_width, slim_false, &self->fConfigXMLInfo->fWidth);
	if (result != SLIM_SAXHNDL_E_OK) {
		self->fConfigXMLInfo->fWidth = SLIM_WIDGET_DEFAULT_WIDTH;
	}
	if (self->fConfigXMLInfo->fWidth <= 0) {
		self->fConfigXMLInfo->fWidth = SLIM_WIDGET_DEFAULT_WIDTH;
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_height, SLIM_TKLEN_WCFGAT_height, slim_false, &self->fConfigXMLInfo->fHeight);
	if (result != SLIM_SAXHNDL_E_OK) {
		self->fConfigXMLInfo->fHeight = SLIM_WIDGET_DEFAULT_HEIGHT;
	}
	if (self->fConfigXMLInfo->fHeight <= 0) {
		self->fConfigXMLInfo->fHeight = SLIM_WIDGET_DEFAULT_HEIGHT;
	}

	viewmodes = slim_nil;
	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_viewmodes, SLIM_TKLEN_WCFGAT_viewmodes, slim_true, &viewmodes);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	if (viewmodes != slim_nil) {
		result = TWidgetConfigXMLInfo_SplitViewmodeTokens(self->fConfigXMLInfo, viewmodes);
		TString_Delete(viewmodes);
		if (result != SLIM_E_OK) {
			return result;
		}
	}

	return WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_start, SLIM_TKLEN_WCFGAT_start, slim_true, &self->fConfigXMLInfo->fStart);
}

static slim_int
TWidgetConfigXMLParser_HandleNameElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	return WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_short, SLIM_TKLEN_WCFGAT_short, slim_true, &self->fConfigXMLInfo->fShort);
}

static slim_int
TWidgetConfigXMLParser_HandleIconElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	return WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_src, SLIM_TKLEN_WCFGAT_src, slim_true, &self->fConfigXMLInfo->fIcon.fSrc);
}

static slim_int
TWidgetConfigXMLParser_HandleAccessElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;

	/** @todo  we should lookup function group list in security manager */

	ok = slim_false;
	result = WidgetConfigXMLParser_GetAttrBoolean(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_network, SLIM_TKLEN_WCFGAT_network, slim_true, &ok);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	self->fConfigXMLInfo->fAccess.fPermissionFlag = SLIM_FLAG_NONE;
	if (ok) {
		self->fConfigXMLInfo->fAccess.fPermissionFlag = SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK;
	}

	ok = slim_false;
	result = WidgetConfigXMLParser_GetAttrBoolean(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_plugins, SLIM_TKLEN_WCFGAT_plugins, slim_true, &ok);

	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	if (ok) {
		self->fConfigXMLInfo->fAccess.fPermissionFlag |= SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN;
	}
	return result;
}

static slim_int
TWidgetConfigXMLParser_HandleAuthorElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigAuthorXMLInfo *author;

	if (self->fConfigXMLInfo->fAuthorList == slim_nil) {
		self->fConfigXMLInfo->fAuthorList = slim_vhandle_alloc(sizeof(TWidgetConfigAuthorXMLInfo));
		if (self->fConfigXMLInfo->fAuthorList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fAuthors = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fAuthorList,
			sizeof(TWidgetConfigAuthorXMLInfo) * (self->fConfigXMLInfo->fAuthors + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fAuthors++;
	}

	author = slim_vhandle_lock(self->fConfigXMLInfo->fAuthorList);
	author += (self->fConfigXMLInfo->fAuthors - 1);
	slim_memset(author, 0, sizeof(TWidgetConfigAuthorXMLInfo));

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_href, SLIM_TKLEN_WCFGAT_href, slim_true, &author->fURL);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	if (author->fURL == slim_nil) {
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
		result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
			SLIM_TKNAM_WCFGAT_url, SLIM_TKLEN_WCFGAT_url, slim_true, &author->fURL);
		if (result != SLIM_SAXHNDL_E_OK) {
			goto end;
		}
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_email, SLIM_TKLEN_WCFGAT_email, slim_true, &author->fEmail);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fAuthorList);

	return result;
}

static slim_int
TWidgetConfigXMLParser_HandleLicenseElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigLicenseXMLInfo *license;

	if (self->fConfigXMLInfo->fLicenseList == slim_nil) {
		self->fConfigXMLInfo->fLicenseList = slim_vhandle_alloc(sizeof(TWidgetConfigLicenseXMLInfo));
		if (self->fConfigXMLInfo->fLicenseList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fLicenses = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fLicenseList,
			sizeof(TWidgetConfigLicenseXMLInfo) * (self->fConfigXMLInfo->fLicenses + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fLicenses++;
	}

	license = slim_vhandle_lock(self->fConfigXMLInfo->fLicenseList);
	license += (self->fConfigXMLInfo->fLicenses - 1);
	slim_memset(license, 0, sizeof(TWidgetConfigLicenseXMLInfo));

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_href, SLIM_TKLEN_WCFGAT_href, slim_true, &license->fHref);

	slim_vhandle_unlock(self->fConfigXMLInfo->fLicenseList);

	return result;
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
static slim_int
TWidgetConfigXMLParser_HandleContentElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;

	SLIM_ASSERT(self->fConfigXMLInfo->fContent.fEncoding == slim_nil);

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_src, SLIM_TKLEN_WCFGAT_src, slim_false,
		&self->fConfigXMLInfo->fContent.fSrc);
	if (result != SLIM_SAXHNDL_E_OK) {
		if (result == SLIM_SAXHNDL_E_NOMEM) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		/* set default value (index.html) */
		self->fConfigXMLInfo->fContent.fSrc = String_NewCS(SLIM_WIDGET_CONTENT_DEFAULT_SRC);
		if (self->fConfigXMLInfo->fContent.fSrc == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_type, SLIM_TKLEN_WCFGAT_type, slim_true,
		&self->fConfigXMLInfo->fContent.fType);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_encoding, SLIM_TKLEN_WCFGAT_encoding, slim_true,
		&self->fConfigXMLInfo->fContent.fEncoding);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	if (self->fConfigXMLInfo->fContent.fEncoding == slim_nil) {
		return WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
			SLIM_TKNAM_WCFGAT_charset, SLIM_TKLEN_WCFGAT_charset, slim_true,
			&self->fConfigXMLInfo->fContent.fEncoding);
	}
	return result;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

static slim_bool
TWidgetConfigXMLParser_HandleFeatureElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigFeatureXMLInfo *feature;

	if (self->fConfigXMLInfo->fFeatureList == slim_nil) {
		self->fConfigXMLInfo->fFeatureList = slim_vhandle_alloc(sizeof(TWidgetConfigFeatureXMLInfo));
		if (self->fConfigXMLInfo->fFeatureList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fFeatures = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fFeatureList,
			sizeof(TWidgetConfigFeatureXMLInfo) * (self->fConfigXMLInfo->fFeatures + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fFeatures++;
	}

	feature = slim_vhandle_lock(self->fConfigXMLInfo->fFeatureList);
	feature += (self->fConfigXMLInfo->fFeatures - 1);
	slim_memset(feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_name, SLIM_TKLEN_WCFGAT_name, slim_false, &feature->fName);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	feature->fRequired = slim_true;	/* set default value */
	result = WidgetConfigXMLParser_GetAttrBoolean(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_required, SLIM_TKLEN_WCFGAT_required, slim_true, &feature->fRequired);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fFeatureList);

	return result;
}

static slim_int
TWidgetConfigXMLParser_HandleXWidgetElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_maximizedwidth, SLIM_TKLEN_WCFGAT_maximizedwidth, slim_true,
		&self->fConfigXMLInfo->fXWidget.fMaximizedWidth);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	if (self->fConfigXMLInfo->fXWidget.fMaximizedWidth < 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_maximizedheight, SLIM_TKLEN_WCFGAT_maximizedheight, slim_true,
		&self->fConfigXMLInfo->fXWidget.fMaximizedHeight);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	if (self->fConfigXMLInfo->fXWidget.fMaximizedHeight < 0) {
		return SLIM_SAXHNDL_E_PARSE;
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_profile, SLIM_TKLEN_WCFGAT_profile, slim_true,
		&self->fConfigXMLInfo->fXWidget.fProfile);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}

	return WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_distributeurl, SLIM_TKLEN_WCFGAT_distributeurl, slim_true,
		&self->fConfigXMLInfo->fXWidget.fDistributeURL);
}

static slim_int
TWidgetConfigXMLParser_HandleNetAccessElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigNetAccessXMLInfo *netaccess;

	if (self->fConfigXMLInfo->fXWidget.fNetAccessList == slim_nil) {
		self->fConfigXMLInfo->fXWidget.fNetAccessList = slim_vhandle_alloc(sizeof(TWidgetConfigNetAccessXMLInfo));
		if (self->fConfigXMLInfo->fXWidget.fNetAccessList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fXWidget.fNetAccesses = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fXWidget.fNetAccessList,
			sizeof(TWidgetConfigNetAccessXMLInfo) * (self->fConfigXMLInfo->fXWidget.fNetAccesses + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fXWidget.fNetAccesses++;
	}

	netaccess = slim_vhandle_lock(self->fConfigXMLInfo->fXWidget.fNetAccessList);
	netaccess += (self->fConfigXMLInfo->fXWidget.fNetAccesses - 1);
	slim_memset(netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_host, SLIM_TKLEN_WCFGAT_host, slim_false, &netaccess->fHost);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_port, SLIM_TKLEN_WCFGAT_port, slim_false, &netaccess->fPort);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fXWidget.fNetAccessList);

	return result;
}

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
static slim_bool
TWidgetConfigXMLParser_CheckDisplayTypeExists(TWidgetConfigXMLParser *self, TString in_type)
{
	TWidgetConfigDisplayXMLInfo *display;
	int i;

	SLIM_ASSERT(in_type != slim_nil);
	if (self->fConfigXMLInfo->fXWidget.fDisplayList == slim_nil) {
		return slim_false;
	}
	display = slim_vhandle_lock(self->fConfigXMLInfo->fXWidget.fDisplayList);

	for (i = 0; i < self->fConfigXMLInfo->fXWidget.fDisplays; i++) {
		if (TString_EqualTS(display->fType, in_type)) {
			slim_vhandle_unlock(self->fConfigXMLInfo->fXWidget.fDisplayList);
			return slim_true;
		}
		display++;
	}

	slim_vhandle_unlock(self->fConfigXMLInfo->fXWidget.fDisplayList);
	return slim_false;
}

static slim_int
TWidgetConfigXMLParser_HandleDisplayElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_bool ok;
	slim_int result;
	TWidgetConfigDisplayXMLInfo *disply;
	TString type;

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_type, SLIM_TKLEN_WCFGAT_type, slim_false, &type);
	if (result != SLIM_SAXHNDL_E_OK) {
		return result;
	}
	ok = TWidgetConfigXMLParser_CheckDisplayTypeExists(self, type);
	if (ok) {
		goto end2;
	}

	if (self->fConfigXMLInfo->fXWidget.fDisplayList == slim_nil) {
		self->fConfigXMLInfo->fXWidget.fDisplayList = slim_vhandle_alloc(sizeof(TWidgetConfigDisplayXMLInfo));
		if (self->fConfigXMLInfo->fXWidget.fDisplayList == slim_nil) {
			result = SLIM_SAXHNDL_E_NOMEM;
			goto end2;
		}
		self->fConfigXMLInfo->fXWidget.fDisplays = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fXWidget.fDisplayList,
			sizeof(TWidgetConfigDisplayXMLInfo) * (self->fConfigXMLInfo->fXWidget.fDisplays + 1));
		if (!ok) {
			result = SLIM_SAXHNDL_E_NOMEM;
			goto end2;
		}
		self->fConfigXMLInfo->fXWidget.fDisplays++;
	}

	disply = slim_vhandle_lock(self->fConfigXMLInfo->fXWidget.fDisplayList);
	disply += (self->fConfigXMLInfo->fXWidget.fDisplays - 1);
	slim_memset(disply, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	disply->fType = String_NewTS(type);

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_width, SLIM_TKLEN_WCFGAT_width, slim_false, &disply->fWidth);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}
	if (disply->fWidth < 0) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_height, SLIM_TKLEN_WCFGAT_height, slim_false, &disply->fHeight);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}
	if (disply->fHeight < 0) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_maximizedwidth, SLIM_TKLEN_WCFGAT_maximizedwidth, slim_true, &disply->fMaximizedWidth);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}
	if (disply->fMaximizedWidth < 0) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

	result = WidgetConfigXMLParser_GetAttrInteger(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_maximizedheight, SLIM_TKLEN_WCFGAT_maximizedheight, slim_true, &disply->fMaximizedHeight);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}
	if (disply->fMaximizedHeight < 0) {
		result = SLIM_SAXHNDL_E_PARSE;
		goto end;
	}

end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fXWidget.fDisplayList);
end2:
	TString_Delete(type);

	return result;
}
#endif /* SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
static slim_int
TWidgetConfigXMLParser_HandlePreferenceElement(TWidgetConfigXMLParser *self, TXMLAttributes *in_attr)
{
	slim_int result;
	slim_bool ok;
	TWidgetConfigPreferenceXMLInfo *preference;

	if (self->fConfigXMLInfo->fPreferenceList == slim_nil) {
		self->fConfigXMLInfo->fPreferenceList = slim_vhandle_alloc(sizeof(TWidgetConfigPreferenceXMLInfo));
		if (self->fConfigXMLInfo->fPreferenceList == slim_nil) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fPreferences = 1;
	} else {
		ok = slim_vhandle_realloc(self->fConfigXMLInfo->fPreferenceList,
			sizeof(TWidgetConfigPreferenceXMLInfo) * (self->fConfigXMLInfo->fPreferences + 1));
		if (!ok) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		self->fConfigXMLInfo->fPreferences++;
	}

	preference = slim_vhandle_lock(self->fConfigXMLInfo->fPreferenceList);
	preference += (self->fConfigXMLInfo->fPreferences - 1);
	slim_memset(preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_name, SLIM_TKLEN_WCFGAT_name, slim_false, &preference->fName);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	result = WidgetConfigXMLParser_MakeAttrString(in_attr, self->fEmptyNSURI,
		SLIM_TKNAM_WCFGAT_value, SLIM_TKLEN_WCFGAT_value, slim_true, &preference->fValue);
	if (result != SLIM_SAXHNDL_E_OK) {
		goto end;
	}

	/* SBM JIL Bronze spec */
	preference->fReadonly = slim_false;
end:
	slim_vhandle_unlock(self->fConfigXMLInfo->fPreferenceList);

	return result;
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

slim_int
WidgetConfigW3CXMLContentHandler_StartElement(TXMLContentHandler *in_handler,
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
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCFGEL_widget:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_WIDGET) {
				goto unknown_element;
			}
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
			result = TWidgetConfigXMLParser_CheckWidgetRootNS(parser, in_attr, in_namespace_uri);
			if (result != SLIM_SAXHNDL_E_OK) {
				break;
			}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
			result = TWidgetConfigXMLParser_HandleWidgetElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
			}
			break;
		default:
			result = SLIM_SAXHNDL_E_PARSE;
			break;
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCFGEL_title:
		case SLIM_TKID_WCFGEL_name:
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
		case SLIM_TKID_WCFGEL_widgetname:	/* for Opera Widgets */
#endif
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_TITLE) {
				goto unknown_element;
			}
#ifdef SLIM_CONFIG_USE_JIL_SILVER
			if (info->fBase.fID == SLIM_TKID_WCFGEL_name) {
				result = TWidgetConfigXMLParser_HandleNameElement(parser, in_attr);
				if (result != SLIM_SAXHNDL_E_OK) {
					break;
				}
			}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_TITLE;
			break;
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
		case SLIM_TKID_WCFGEL_width:	/* for Opera Widgets */
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_WIDTH;
			break;
		case SLIM_TKID_WCFGEL_height:	/* for Opera Widgets */
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_HEIGHT;
			break;
#endif
		case SLIM_TKID_WCFGEL_description:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_DESCRIPTION) {
				goto unknown_element;
			}
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_DESCRIPTION;
			break;
		case SLIM_TKID_WCFGEL_icon:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ICON) {
				goto unknown_element;
			}
			result = TWidgetConfigXMLParser_HandleIconElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ICON;
			}
			break;
		case SLIM_TKID_WCFGEL_access:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ACCESS) {
				goto unknown_element;
			}
			result = TWidgetConfigXMLParser_HandleAccessElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ACCESS;
			}
			break;
		case SLIM_TKID_WCFGEL_author:
			result = TWidgetConfigXMLParser_HandleAuthorElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_AUTHOR;
			}
			break;
		case SLIM_TKID_WCFGEL_license:
			result = TWidgetConfigXMLParser_HandleLicenseElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_LICENSE;
			}
			break;
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
		case SLIM_TKID_WCFGEL_content:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_CONTENT) {
				goto unknown_element;
			}
			result = TWidgetConfigXMLParser_HandleContentElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_CONTENT;
			}
			break;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
		case SLIM_TKID_WCFGEL_nocursor:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_NOCURSOR) {
				goto unknown_element;
			}
			parser->fConfigXMLInfo->fNocursorFound = slim_true;
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_NOCURSOR;
			break;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
		case SLIM_TKID_WCFGEL_feature:
			result = TWidgetConfigXMLParser_HandleFeatureElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_FEATURE;
			}
			break;
#ifdef SLIM_CONFIG_USE_BONDI
		case SLIM_TKID_WCFGEL_network_access:
			result = TWidgetConfigXMLParser_HandleNetworkAccessElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_BONDI_NETWORK_ACCESS;
			}
			break;
#endif /* SLIM_CONFIG_USE_BONDI */
		case SLIM_TKID_WCFGEL_xwidget:
			if (parser->fFlag & SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_XWIDGET) {
				goto unknown_element;
			}
			result = TWidgetConfigXMLParser_HandleXWidgetElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET;
			}
			break;
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
		case SLIM_TKID_WCFGEL_id:	/* for Opera Widgets */
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID;
			break;
#endif
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
		case SLIM_TKID_WCFGEL_preference:
			result = TWidgetConfigXMLParser_HandlePreferenceElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_PREFERENCE;
			}
			break;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCFGEL_accessControl:
		case SLIM_TKID_WCFGEL_accesscontrol:
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL;
			break;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
		case SLIM_TKID_WCFGEL_display:
			result = TWidgetConfigXMLParser_HandleDisplayElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_DISPLAY;
			}
			break;
#endif
		default:
			goto unknown_element;
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL:
		switch (info->fBase.fID) {
		case SLIM_TKID_WCFGEL_netaccess:
			result = TWidgetConfigXMLParser_HandleNetAccessElement(parser, in_attr);
			if (result == SLIM_SAXHNDL_E_OK) {
				parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS;
			}
			break;
		default:
			goto unknown_element;
		}
		break;
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID:	/* for Opera Widgets */
		switch (info->fBase.fID) {
		case SLIM_TKID_WCFGEL_name:
			parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID_NAME;
			break;
		default:
			goto unknown_element;
		}
		break;
#endif
	default:
		goto unknown_element;
	}

	return result;

unknown_element:
	TWidgetConfigXMLParser_IgnoreCurrentElement(parser);
	return SLIM_SAXHNDL_E_OK;
}

slim_int
WidgetConfigW3CXMLContentHandler_EndElement(TXMLContentHandler *in_handler,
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
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_WIDGET;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_NONE;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_TITLE:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_TITLE;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_DESCRIPTION:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_DESCRIPTION;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ICON:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ICON;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ACCESS:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_ACCESS;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_CONTENT:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_CONTENT;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_NOCURSOR:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_NOCURSOR;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET:
		parser->fFlag |= SLIM_WIDGET_CONFIG_XML_PARSER_FOUND_XWIDGET;
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_AUTHOR:
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_LICENSE:
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_FEATURE:
#ifdef SLIM_CONFIG_USE_BONDI
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_BONDI_NETWORK_ACCESS:
#endif
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_WIDTH:	/* for Opera Widgets */
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_HEIGHT:	/* for Opera Widgets */
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID:		/* for Opera Widgets */
#endif
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_PREFERENCE:
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET;
		break;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_DISPLAY:
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET;
		break;
#endif
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL:
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET;
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS:
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_XWIDGET_ACCESSCONTROL;
		break;
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID_NAME:	/* for Opera Widgets */
		parser->fState = SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID;
		break;
#endif
	default:
		return SLIM_SAXHNDL_E_PARSE;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_bool
TWidgetConfigXMLParser_HandleAuthorText(TWidgetConfigXMLParser *self, slim_char *in_str, slim_int in_len)
{
	slim_bool skip;
	TString text;
	TWidgetConfigAuthorXMLInfo *info;

	info = slim_vhandle_locate(self->fConfigXMLInfo->fAuthorList);
	skip = (info[self->fConfigXMLInfo->fAuthors - 1].fText != slim_nil);
	slim_vhandle_unlocate(self->fConfigXMLInfo->fAuthorList);

	if (skip) {
		return slim_true;
	}

	text = String_NewSS(in_str, in_len);
	if (text == slim_nil) {
		return slim_false;
	}

	info = slim_vhandle_locate(self->fConfigXMLInfo->fAuthorList);
	info[self->fConfigXMLInfo->fAuthors - 1].fText = text;
	slim_vhandle_unlocate(self->fConfigXMLInfo->fAuthorList);

	return slim_true;
}

static slim_bool
TWidgetConfigXMLParser_HandleLicenseText(TWidgetConfigXMLParser *self, slim_char *in_str, slim_int in_len)
{
	slim_bool skip;
	TString text;
	TWidgetConfigLicenseXMLInfo *info;

	info = slim_vhandle_locate(self->fConfigXMLInfo->fLicenseList);
	skip = (info[self->fConfigXMLInfo->fLicenses - 1].fText != slim_nil);
	slim_vhandle_unlocate(self->fConfigXMLInfo->fLicenseList);

	if (skip) {
		return slim_true;
	}

	text = String_NewSS(in_str, in_len);
	if (text == slim_nil) {
		return slim_false;
	}

	info = slim_vhandle_locate(self->fConfigXMLInfo->fLicenseList);
	info[self->fConfigXMLInfo->fLicenses - 1].fText = text;
	slim_vhandle_unlocate(self->fConfigXMLInfo->fLicenseList);

	return slim_true;
}

/*
 * In following XML, there are multiple text node under the title element.
 *
 *   <title>title1<foobar />title2</title>
 *
 * We only use the first text.
 */
slim_int
WidgetConfigW3CXMLContentHandler_Characters(TXMLContentHandler *in_handler, slim_char *in_str,
	slim_int in_off, slim_int in_len)
{
	TWidgetConfigXMLParser *parser;

	parser = (TWidgetConfigXMLParser *)TXMLContentHandler_GetUserData(in_handler);
	SLIM_ASSERT(parser != slim_nil);

	in_str += in_off;
	slim_ss_zapwhite(&in_str, &in_len);

	switch (parser->fState) {
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_TITLE:
		if (parser->fConfigXMLInfo->fTitle == slim_nil) {
			parser->fConfigXMLInfo->fTitle = String_NewSS(in_str, in_len);
			if (parser->fConfigXMLInfo->fTitle == slim_nil) {
				return SLIM_SAXHNDL_E_NOMEM;
			}
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_DESCRIPTION:
		if (parser->fConfigXMLInfo->fDescription == slim_nil) {
			parser->fConfigXMLInfo->fDescription = String_NewSS(in_str, in_len);
			if (parser->fConfigXMLInfo->fDescription == slim_nil) {
				return SLIM_SAXHNDL_E_NOMEM;
			}
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_AUTHOR:
		if (!TWidgetConfigXMLParser_HandleAuthorText(parser, in_str, in_len)) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_LICENSE:
		if (!TWidgetConfigXMLParser_HandleLicenseText(parser, in_str, in_len)) {
			return SLIM_SAXHNDL_E_NOMEM;
		}
		break;
#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_WIDTH:	/* for Opera Widgets */
		parser->fConfigXMLInfo->fWidth = slim_ss_atoi(in_str, in_len, slim_nil, slim_nil);
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_HEIGHT:	/* for Opera Widgets */
		parser->fConfigXMLInfo->fHeight = slim_ss_atoi(in_str, in_len, slim_nil, slim_nil);
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ID_NAME:	/* for Opera Widgets */
		if (parser->fConfigXMLInfo->fID == slim_nil) {
			parser->fConfigXMLInfo->fID = String_NewSS(in_str, in_len);
			if (parser->fConfigXMLInfo->fID == slim_nil) {
				return SLIM_SAXHNDL_E_NOMEM;
			}
		}
		if (parser->fConfigXMLInfo->fVersion == slim_nil) {
			parser->fConfigXMLInfo->fVersion = String_NewCS(SLIM_T("1.0"));
			if (parser->fConfigXMLInfo->fVersion == slim_nil) {
				return SLIM_SAXHNDL_E_NOMEM;
			}
		}
		break;
	case SLIM_WIDGET_CONFIG_XML_PARSER_STATE_WIDGET_ICON:	/* for Opera Widgets */
		if (parser->fConfigXMLInfo->fIcon.fSrc == slim_nil) {
			parser->fConfigXMLInfo->fIcon.fSrc = String_NewSS(in_str, in_len);
			if (parser->fConfigXMLInfo->fIcon.fSrc == slim_nil) {
				return SLIM_SAXHNDL_E_NOMEM;
			}
		}
		break;
#endif
	default:
		/* ignore */
		break;
	}

	return SLIM_SAXHNDL_E_OK;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST
void
WidgetConfigXMLParser_TEST_W3C_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget xmlns='http://www.w3.org/ns/widgets' "
		"id='http://www.example.org/widget' version='1' height='200' width='200'>\n"
		" <title>Hello World!</title>\n"
		" <description>\n"
		"  A sample widget to demonstrate some of the possibilities.\n"
		" </description>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fID, SLIM_T("http://www.example.org/widget")));
	SLIM_ASSERT(TString_EqualCS(info.fVersion, SLIM_T("1")));
	SLIM_ASSERT(info.fWidth == 200);
	SLIM_ASSERT(info.fHeight == 200);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("Hello World!")));
	SLIM_ASSERT(TString_EqualCS(info.fDescription, SLIM_T("A sample widget to demonstrate some of the possibilities.")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_W3C_no_ns(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='http://www.example.org/widget' version='1' height='200' width='200'>\n"
		" <title>Hello World!</title>\n"
		" <description>\n"
		"  A sample widget to demonstrate some of the possibilities.\n"
		" </description>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fID, SLIM_T("http://www.example.org/widget")));
	SLIM_ASSERT(TString_EqualCS(info.fVersion, SLIM_T("1")));
	SLIM_ASSERT(info.fWidth == 200);
	SLIM_ASSERT(info.fHeight == 200);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("Hello World!")));
	SLIM_ASSERT(TString_EqualCS(info.fDescription, SLIM_T("A sample widget to demonstrate some of the possibilities.")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_nested_unknown_elements(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <foo>\n"
		"  <bar>baz</bar>\n"
		" </foo>\n "
		" <title>foobar</title>\n"
		" <foo>\n"
		"  <description>baz</description>\n"
		" </foo>\n "
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("foobar")));
	SLIM_ASSERT(info.fDescription == slim_nil);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_title_text_element_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <title>\n"
		"    foo1\n"
		"    <bar>baz</bar>\n"
		"    foo2\n"
		"  </title>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("foo1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_title2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <title>title1</title>\n"
		"  <title>title2</title>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("title1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_name_text_element_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <name>\n"
		"    foo1\n"
		"    <bar>baz</bar>\n"
		"    foo2\n"
		"  </name>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("foo1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_name2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <name>title1</name>\n"
		"  <name>title2</name>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("title1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_name3(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <title>title1</title>\n"
		"  <name>title2</name>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("title1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_name4(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <name>title1</name>\n"
		"  <title>title2</title>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("title1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_name5(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <title>title1</name>\n"
		"  <name>title2</title>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_short(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info, clone;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <name short='shortname'>name element's content is not short</name>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetConfigXMLInfo_Initialize(&clone);
	ok = TWidgetConfigXMLInfo_Clone(&info, &clone);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(TString_EqualCS(clone.fShort, SLIM_T("shortname")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLInfo_Finalize(&clone);
	TWidgetConfigXMLParser_Finalize(&parser);
}

#ifdef SLIM_CONFIG_USE_JIL_SILVER
void
WidgetConfigXMLParser_TEST_nocursor(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info, clone;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <nocursor/>\n"
		"</widget>");

	len = slim_strlen(xml);
	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetConfigXMLInfo_Initialize(&clone);
	ok = TWidgetConfigXMLInfo_Clone(&info, &clone);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(clone.fNocursorFound);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLInfo_Finalize(&clone);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_viewmodes(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info, clone;
	slim_int len, result;
	slim_bool ok;
	slim_char *xml = SLIM_T(
		"<widget viewmodes='floating'>\n"
		"</widget>");
	slim_char *xml2 = SLIM_T(
		"<widget viewmodes=' xxx floating  yyy application   all fullscreen mini all docked'>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fViewmodeTokens == 1);
	TWidgetConfigXMLInfo_Initialize(&clone);
	ok = TWidgetConfigXMLInfo_Clone(&info, &clone);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(clone.fViewmodeTokens == 1);
	SLIM_ASSERT(clone.fViewmode[0] == SLIM_WIDGET_VIEWMODES_VALUE_FLOATING);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLInfo_Finalize(&clone);
	TWidgetConfigXMLParser_Finalize(&parser);

	len = slim_strlen(xml2);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml2, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fViewmodeTokens == 6);
	TWidgetConfigXMLInfo_Initialize(&clone);
	ok = TWidgetConfigXMLInfo_Clone(&info, &clone);
	SLIM_ASSERT(ok);
	SLIM_ASSERT(clone.fViewmodeTokens == 6);
	SLIM_ASSERT(clone.fViewmode[0] == SLIM_WIDGET_VIEWMODES_VALUE_FLOATING);
	SLIM_ASSERT(clone.fViewmode[1] == SLIM_WIDGET_VIEWMODES_VALUE_APPLICATION);
	SLIM_ASSERT(clone.fViewmode[2] == SLIM_WIDGET_VIEWMODES_VALUE_ALL);
	SLIM_ASSERT(clone.fViewmode[3] == SLIM_WIDGET_VIEWMODES_VALUE_FULLSCREEN);
	SLIM_ASSERT(clone.fViewmode[4] == SLIM_WIDGET_VIEWMODES_VALUE_MINI);
	SLIM_ASSERT(clone.fViewmode[5] == SLIM_WIDGET_VIEWMODES_VALUE_DOCKED);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLInfo_Finalize(&clone);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

void
WidgetConfigXMLParser_TEST_description_text_element_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <description>\n"
		"    foo1\n"
		"    <bar>baz</bar>\n"
		"    foo2\n"
		"  </description>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fDescription, SLIM_T("foo1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_description2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <description>description1</description>\n"
		"  <description>description2</description>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fDescription, SLIM_T("description1")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon.png' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_no_src(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_with_close_tag(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon.png'></icon>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_with_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon.png'>icon</icon>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_with_unknown_attr(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon.png' foo='bar' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon_with_child(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon.png'>\n"
		"    <foobar />"
		"  </icon>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_icon2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		"  <icon src='icon1.png' />\n"
		"  <icon src='icon2.png' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("icon1.png")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access network='true' plugins='false' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	SLIM_ASSERT(!(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_no_attr(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_network_only(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access network='true' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	SLIM_ASSERT(!(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_plugins_only(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access plugins='true' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN);
	SLIM_ASSERT(!(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_unknown_attr(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access foobar='true' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_with_close_tag(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access></access>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_with_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access>\n"
		"  foobar\n"
		" </access>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_with_child(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access>\n"
		"  <foobar />\n"
		" </access>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access_with_child2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access>\n"
		"  <widget />\n"
		" </access>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag == SLIM_FLAG_NONE);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_access2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <access network='true' />\n"
		" <access plugins='true' />\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	SLIM_ASSERT(!(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_author_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigAuthorXMLInfo author;
	slim_int len, result;
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <author href='http://sample.com/' url='http://example.com/' email='foobar@example.com'>\n"
		"  Foobar\n"
		" </author>\n"
		" <author href='http://sample.com/'>only href</author>\n"
		" <author url='http://example.com/'>only url</author>\n"
		"</widget>");
#else /* SLIM_CONFIG_USE_JIL_BRONZE */
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <author url='http://example.com/' email='foobar@example.com'>\n"
		"  Foobar\n"
		" </author>\n"
		"</widget>");
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

	len = slim_strlen(xml);
	slim_memset(&author, 0, sizeof(TWidgetConfigAuthorXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_ASSERT(info.fAuthors == 3);
#else /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_ASSERT(info.fAuthors == 1);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, -1, &author) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 0, &author) == SLIM_E_OK);
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://sample.com/")));
#else /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://example.com/")));
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_ASSERT(TString_EqualCS(author.fEmail, SLIM_T("foobar@example.com")));
	SLIM_ASSERT(TString_EqualCS(author.fText, SLIM_T("Foobar")));
#ifdef SLIM_CONFIG_USE_JIL_BRONZE
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 1, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://sample.com/")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 2, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://example.com/")));
#else /* SLIM_CONFIG_USE_JIL_BRONZE */
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 1, &author) == SLIM_E_INVAL);
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_author_text_element_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigAuthorXMLInfo author;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <author>\n"
		"  author1\n"
		"  <foobar />\n"
		"  author2\n"
		" </author>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&author, 0, sizeof(TWidgetConfigAuthorXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAuthors == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, -1, &author) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 0, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fText, SLIM_T("author1")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 1, &author) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_author_valid2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigAuthorXMLInfo author;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <author url='http://example.com/' email='foobar@example.com'>\n"
		"  Foobar\n"
		" </author>\n"
		" <author url='http://example.com/2' email='foobar2@example.com'>\n"
		"  Foobar2\n"
		" </author>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&author, 0, sizeof(TWidgetConfigAuthorXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fAuthors == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, -1, &author) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 0, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://example.com/")));
	SLIM_ASSERT(TString_EqualCS(author.fEmail, SLIM_T("foobar@example.com")));
	SLIM_ASSERT(TString_EqualCS(author.fText, SLIM_T("Foobar")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 1, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://example.com/2")));
	SLIM_ASSERT(TString_EqualCS(author.fEmail, SLIM_T("foobar2@example.com")));
	SLIM_ASSERT(TString_EqualCS(author.fText, SLIM_T("Foobar2")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 2, &author) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_license_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigLicenseXMLInfo license;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <license href='http://example.com/'>\n"
		"  Foobar\n"
		" </license>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&license, 0, sizeof(TWidgetConfigLicenseXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fLicenses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, -1, &license) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 0, &license) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(license.fHref, SLIM_T("http://example.com/")));
	SLIM_ASSERT(TString_EqualCS(license.fText, SLIM_T("Foobar")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 1, &license) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_license_text_element_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigLicenseXMLInfo license;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <license>\n"
		"  license1\n"
		"  <foobar />\n"
		"  license2\n"
		" </license>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&license, 0, sizeof(TWidgetConfigLicenseXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fLicenses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, -1, &license) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 0, &license) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(license.fText, SLIM_T("license1")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 1, &license) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_license_valid2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigLicenseXMLInfo license;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <license href='http://example.com/'>\n"
		"  Foobar\n"
		" </license>\n"
		" <license href='http://example.com/2'>\n"
		"  Foobar2\n"
		" </license>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&license, 0, sizeof(TWidgetConfigLicenseXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fLicenses == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, -1, &license) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 0, &license) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(license.fHref, SLIM_T("http://example.com/")));
	SLIM_ASSERT(TString_EqualCS(license.fText, SLIM_T("Foobar")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 1, &license) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(license.fHref, SLIM_T("http://example.com/2")));
	SLIM_ASSERT(TString_EqualCS(license.fText, SLIM_T("Foobar2")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 2, &license) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void
WidgetConfigXMLParser_TEST_content_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <content src='test.html' type='text/html' encoding='EUC-JP' />\n"
		"</widget>");
	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);

	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fContent.fSrc, SLIM_T("test.html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fType, SLIM_T("text/html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fEncoding, SLIM_T("EUC-JP")));

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	xml = SLIM_T(
		"<widget>\n"
		" <content type='text/html' charset='EUC-JP' />\n"
		"</widget>");
	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);

	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fContent.fSrc, SLIM_T("index.html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fType, SLIM_T("text/html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fEncoding, SLIM_T("EUC-JP")));

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	xml = SLIM_T(
		"<widget>\n"
		" <content src='test.html' type='text/html' charset='EUC-JP' />\n"
		"</widget>");
	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);

	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fContent.fSrc, SLIM_T("test.html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fType, SLIM_T("text/html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fEncoding, SLIM_T("EUC-JP")));

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);

	xml = SLIM_T(
		"<widget>\n"
		" <content src='test.html' type='text/html' charset='EUC-JP' encoding='UTF-8' />\n"
		"</widget>");
	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);

	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fContent.fSrc, SLIM_T("test.html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fType, SLIM_T("text/html")));
	SLIM_ASSERT(TString_EqualCS(info.fContent.fEncoding, SLIM_T("UTF-8")));

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

void
WidgetConfigXMLParser_TEST_xwidget_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	TWidgetConfigDisplayXMLInfo display;
#endif
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget maximizedwidth='600' maximizedheight='600' profile='1.0' distributeurl='http://example.com/'>\n"
		"  <accessControl>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"  </accessControl>\n"
		"  <display type='VGA' width='200' height='100' maximizedwidth='600' maximizedheight='600' />\n"
		"  <display type='QVGA' width='100' height='50' maximizedwidth='300' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");

#ifdef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget maximizedwidth='600' maximizedheight='600' profile='1.0' distributeurl='http://example.com/'>\n"
		"  <accessControl>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"  </accessControl>\n"
		" </xwidget>\n"
		"</widget>");
#endif

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fMaximizedWidth == 600);
	SLIM_ASSERT(info.fXWidget.fMaximizedHeight == 600);
	SLIM_ASSERT(TString_EqualCS(info.fXWidget.fProfile, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info.fXWidget.fDistributeURL, SLIM_T("http://example.com/")));
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
	SLIM_ASSERT(info.fXWidget.fDisplays == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 0, &display) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(display.fType, SLIM_T("VGA")));
	SLIM_ASSERT(display.fWidth == 200);
	SLIM_ASSERT(display.fHeight == 100);
	SLIM_ASSERT(display.fMaximizedWidth == 600);
	SLIM_ASSERT(display.fMaximizedHeight == 600);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 1, &display) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(display.fType, SLIM_T("QVGA")));
	SLIM_ASSERT(display.fWidth == 100);
	SLIM_ASSERT(display.fHeight == 50);
	SLIM_ASSERT(display.fMaximizedWidth == 300);
	SLIM_ASSERT(display.fMaximizedHeight == 300);
#endif
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_xwidget2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget maximizedwidth='600' />\n"
		" <xwidget maximizedwidth='300' />\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fMaximizedWidth == 600);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_netaccess_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <accessControl>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"  </accessControl>\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, -1, &netaccess) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 1, &netaccess) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_netaccess_valid2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <accessControl>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"   <netaccess host='example2.com' port='8080' />\n"
		"  </accessControl>\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, -1, &netaccess) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 1, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example2.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("8080")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 2, &netaccess) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}


void
WidgetConfigXMLParser_TEST_netaccess_nocamel(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <accesscontrol>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"  </accesscontrol>\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, -1, &netaccess) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 1, &netaccess) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

#ifndef SLIM_CONFIG_WIDGET_NOUSE_DISPLAY_ELEMENT
void
WidgetConfigXMLParser_TEST_display_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='100' maximizedwidth='600' maximizedheight='600' />\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fDisplays == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, -1, &display) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 0, &display) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(display.fType, SLIM_T("VGA")));
	SLIM_ASSERT(display.fWidth == 200);
	SLIM_ASSERT(display.fHeight == 100);
	SLIM_ASSERT(display.fMaximizedWidth == 600);
	SLIM_ASSERT(display.fMaximizedHeight == 600);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 1, &display) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_display_valid2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='100' maximizedwidth='600' maximizedheight='600' />\n"
		" </xwidget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='300' height='200' maximizedwidth='700' maximizedheight='800' />\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fDisplays == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, -1, &display) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 0, &display) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(display.fType, SLIM_T("VGA")));
	SLIM_ASSERT(display.fWidth == 200);
	SLIM_ASSERT(display.fHeight == 100);
	SLIM_ASSERT(display.fMaximizedWidth == 600);
	SLIM_ASSERT(display.fMaximizedHeight == 600);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 1, &display) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_display2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='100' maximizedwidth='600' maximizedheight='600' />\n"
		"  <display type='VGA' width='100' height='50' maximizedwidth='300' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fDisplays == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, -1, &display) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 0, &display) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(display.fType, SLIM_T("VGA")));
	SLIM_ASSERT(display.fWidth == 200);
	SLIM_ASSERT(display.fHeight == 100);
	SLIM_ASSERT(display.fMaximizedWidth == 600);
	SLIM_ASSERT(display.fMaximizedHeight == 600);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 1, &display) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}


void
WidgetConfigXMLParser_TEST_display_one(TWidgetConfigXMLParserClass *in_class, slim_char *in_xml,
									   slim_char *in_type, int in_width, int in_height, int in_maximizedwidth, int in_maximizedheight)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;

	len = slim_strlen(in_xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, in_xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fDisplays == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, -1, &display) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 0, &display) == SLIM_E_OK);
	SLIM_ASSERT_MSG(TString_EqualCS(display.fType, in_type), (char*)in_type);
	SLIM_ASSERT(display.fWidth == in_width);
	SLIM_ASSERT(display.fHeight == in_height);
	SLIM_ASSERT(display.fMaximizedWidth == in_maximizedwidth);
	SLIM_ASSERT(display.fMaximizedHeight == in_maximizedheight);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetDisplayXMLInfo(&info, 1, &display) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_display_error(TWidgetConfigXMLParserClass *in_class, slim_char *in_xml)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;

	len = slim_strlen(in_xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, in_xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result != SLIM_E_OK);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_display_all(TWidgetConfigXMLParserClass *in_class)
{
	slim_char *xml;

	/* VGA single */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 0, 0);

	 xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedwidth='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 0, 200);


	/* QVGA single */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 0, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedwidth='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 0, 200);


	/* VGA multiple */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 0, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedwidth='200'/>\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedwidth='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 200, 200);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 0, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedwidth='200'/>\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' height='200' maximizedwidth='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("VGA"), 200, 200, 200, 200);


	/* QVGA multiple */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 0, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedwidth='200'/>\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedwidth='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 200, 200);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 0, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedwidth='200'/>\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 200, 0);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' height='200' maximizedwidth='200' maximizedheight='200' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_one(in_class, xml, SLIM_T("QVGA"), 200, 200, 200, 200);

	/* VGA double */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' width='200' width='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' height='200' height='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' maximizedwidth='200' maximizedwidth='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='VGA' maximizedheight='200' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);


	/* QVGA double */
	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' width='200' width='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' height='200' height='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' maximizedwidth='200' maximizedwidth='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display type='QVGA' maximizedheight='200' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");
	WidgetConfigXMLParser_TEST_display_error(in_class, xml);

}

void
WidgetConfigXMLParser_TEST_display_type(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigDisplayXMLInfo display;
	slim_int len, result;
	slim_char *xml;

	xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <display />\n"
		" </xwidget>\n"
		"</widget>");
	len = slim_strlen(xml);
	slim_memset(&display, 0, sizeof(TWidgetConfigDisplayXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result != SLIM_E_OK);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif

void
WidgetConfigXMLParser_TEST_security2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget>\n"
		" <xwidget>\n"
		"  <accessControl>\n"
		"   <netaccess host='example.com' port='80' />\n"
		"  </accessControl>\n"
		"  <accessControl>\n"
		"   <netaccess host='example2.com' port='8080' />\n"
		"  </accessControl>\n"
		" </xwidget>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, -1, &netaccess) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 1, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("example2.com")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("8080")));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 2, &netaccess) == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_no_root(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<foobar>\n"
		" <baz />\n"
		"</foobar>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_two_roots(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <title>foobar</title>\n"
		"</widget>\n"
		"<widget id='foobar2'>\n"
		" <title>foobar2</title>\n"
		"</widget>");

	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(info.fID, SLIM_T("foobar")));
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("foobar")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_spaces_around_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigAuthorXMLInfo author;
	TWidgetConfigLicenseXMLInfo license;
	TWidgetConfigNetAccessXMLInfo netaccess;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget width=' 100 ' height=' 200 ' id=' id ' version=' 1.0 '>\n"
		" <title> title </title>\n"
		" <description> description </description>\n"
		" <access network=' true ' plugins=' false ' />\n"
		" <author url=' http://author/url ' email=' author@email '> author </author>\n"
		" <license href=' http://license/href '> license </license>\n"
		" <icon src=' http://icon/src ' />\n"
		" <xwidget profile=' 1.0 ' maximizedwidth=' 300 ' maximizedheight=' 400 '>\n"
		"  <accesscontrol>\n"
		"   <netaccess host=' host ' port=' 80 ' />\n"
		"  </accesscontrol>\n"
		" </xwidget>\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&author, 0, sizeof(TWidgetConfigAuthorXMLInfo));
	slim_memset(&license, 0, sizeof(TWidgetConfigLicenseXMLInfo));
	slim_memset(&netaccess, 0, sizeof(TWidgetConfigNetAccessXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fWidth == 100);
	SLIM_ASSERT(info.fHeight == 200);
	SLIM_ASSERT(TString_EqualCS(info.fID, SLIM_T("id")));
	SLIM_ASSERT(TString_EqualCS(info.fVersion, SLIM_T("1.0")));
	SLIM_ASSERT(TString_EqualCS(info.fTitle, SLIM_T("title")));
	SLIM_ASSERT(TString_EqualCS(info.fDescription, SLIM_T("description")));
	SLIM_ASSERT(info.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	SLIM_ASSERT(TString_EqualCS(info.fIcon.fSrc, SLIM_T("http://icon/src")));
	SLIM_ASSERT(info.fAuthors == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetAuthorXMLInfo(&info, 0, &author) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(author.fURL, SLIM_T("http://author/url")));
	SLIM_ASSERT(TString_EqualCS(author.fEmail, SLIM_T("author@email")));
	SLIM_ASSERT(TString_EqualCS(author.fText, SLIM_T("author")));
	SLIM_ASSERT(info.fLicenses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetLicenseXMLInfo(&info, 0, &license) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(license.fHref, SLIM_T("http://license/href")));
	SLIM_ASSERT(TString_EqualCS(license.fText, SLIM_T("license")));
	SLIM_ASSERT(info.fXWidget.fMaximizedWidth == 300);
	SLIM_ASSERT(info.fXWidget.fMaximizedHeight == 400);
	SLIM_ASSERT(TString_EqualCS(info.fXWidget.fProfile, SLIM_T("1.0")));
	SLIM_ASSERT(info.fXWidget.fNetAccesses == 1);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetNetAccessXMLInfo(&info, 0, &netaccess) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(netaccess.fHost, SLIM_T("host")));
	SLIM_ASSERT(TString_EqualCS(netaccess.fPort, SLIM_T("80")));
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_valid(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' required='true' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_no_attr(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_INVAL);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_name_only(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_required_only(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature required='true' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_INVAL);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_with_close_tag(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' required='true'></feature>\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_with_text(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' required='true'>hoge</feature>\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_with_unknown_attr(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' required='true' foobar='true' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature_with_child(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge' required='true'>\n"
		"  <foobar />\n"
		" </feature>\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge")));
	SLIM_ASSERT(feature.fRequired);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_feature2(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigFeatureXMLInfo feature;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <feature name='http://hoge1' required='true' />\n"
		" <feature name='http://hoge2' required='false' />\n"
		"</widget>\n");

	len = slim_strlen(xml);
	slim_memset(&feature, 0, sizeof(TWidgetConfigFeatureXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);

	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fFeatures == 2);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, -1, &feature) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 0, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge1")));
	SLIM_ASSERT(feature.fRequired);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 1, &feature) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(feature.fName, SLIM_T("http://hoge2")));
	SLIM_ASSERT(!feature.fRequired);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetFeatureXMLInfo(&info, 2, &feature) == SLIM_E_INVAL);

	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
void
WidgetConfigXMLParser_TEST_preference(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigPreferenceXMLInfo preference;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <preference name='preference1' value='value1'/>\n"
		" <preference name='preference2' value='value2' readonly='true'/>\n"
		" <preference name='preference3' value='value3' readonly='false'/>\n"
		" <preference name='preference4'/>\n"
		" <preference name='   ' value='   ' readonly='  '/>\n"
		" <preference name='  preference6  ' value='  value6  ' readonly=' false '/>\n"
		" <preference name='' value=''/>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(info.fPreferences == 7);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, -1, &preference) == SLIM_E_INVAL);
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 0, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("preference1")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("value1")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 1, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("preference2")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("value2")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 2, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("preference3")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("value3")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 3, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("preference4")));
	SLIM_ASSERT(preference.fValue == slim_nil);
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 4, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 5, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("preference6")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("value6")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));
	SLIM_ASSERT(TWidgetConfigXMLInfo_GetPreferenceXMLInfo(&info, 6, &preference) == SLIM_E_OK);
	SLIM_ASSERT(TString_EqualCS(preference.fName, SLIM_T("")));
	SLIM_ASSERT(TString_EqualCS(preference.fValue, SLIM_T("")));
	SLIM_ASSERT(preference.fReadonly == slim_false);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}

void
WidgetConfigXMLParser_TEST_preference_noname(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo info;
	TWidgetConfigPreferenceXMLInfo preference;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='foobar'>\n"
		" <preference value='value1'/>\n"
		"</widget>");

	len = slim_strlen(xml);
	slim_memset(&preference, 0, sizeof(TWidgetConfigPreferenceXMLInfo));

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&info);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &info);
	SLIM_ASSERT(result == SLIM_E_INVAL);
	TWidgetConfigXMLInfo_Finalize(&info);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

void
WidgetConfigXMLParser_TEST_Clone(TWidgetConfigXMLParserClass *in_class)
{
	TWidgetConfigXMLParser parser;
	TWidgetConfigXMLInfo src, dst;
	slim_int len, result;
	slim_char *xml = SLIM_T(
		"<widget id='id' version='version' width='100' height='200' start='start'>\n"
		" <title>title</title>\n"
		" <description>description</description>\n"
		" <access network='true' plugins='true' />\n"
		" <author url='http://author1' email='author1@example'>author1</author>\n"
		" <license href='http://license1'>license1</license>\n"
		" <networkaccess name='http://feature1' required='true' />\n"
		" <icon src='icon.png' />\n"
		" <xwidget maximizedwidth='300' maximizedheight='400' profile='profile' distributeurl='distributeurl'>\n"
		"  <accessControl>\n"
		"   <netaccess host='host1' port='81' />\n"
		"  </accessControl>\n"
		"  <display type='QVGA' width='100' height='50' maximizedwidth='300' maximizedheight='300' />\n"
		" </xwidget>\n"
		"</widget>");
	len = slim_strlen(xml);

	TWidgetConfigXMLParser_Initialize(&parser, in_class);
	TWidgetConfigXMLInfo_Initialize(&src);
	result = TWidgetConfigXMLParser_Parse(&parser, xml, len, SLIM_CHARSET_UTF_8, &src);
	TWidgetConfigXMLInfo_Initialize(&dst);
	result = TWidgetConfigXMLInfo_Clone(&src, &dst);

	SLIM_ASSERT(result);
	SLIM_ASSERT(TString_EqualCS(dst.fID, SLIM_T("id")));
	SLIM_ASSERT(TString_EqualCS(dst.fVersion, SLIM_T("version")));
	SLIM_ASSERT(dst.fWidth == 100);
	SLIM_ASSERT(dst.fHeight == 200);
	SLIM_ASSERT(TString_EqualCS(dst.fTitle, SLIM_T("title")));
	SLIM_ASSERT(TString_EqualCS(dst.fDescription, SLIM_T("description")));
	SLIM_ASSERT(dst.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	SLIM_ASSERT(dst.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_PLUGIN);
	SLIM_ASSERT(dst.fAuthors == 1);
	SLIM_ASSERT(dst.fLicenses == 1);
	SLIM_ASSERT(dst.fFeatures == 0);
	SLIM_ASSERT(TString_EqualCS(dst.fIcon.fSrc, SLIM_T("icon.png")));
	SLIM_ASSERT(dst.fXWidget.fMaximizedWidth == 300);
	SLIM_ASSERT(dst.fXWidget.fMaximizedHeight == 400);
	SLIM_ASSERT(TString_EqualCS(dst.fXWidget.fProfile, SLIM_T("profile")));
	SLIM_ASSERT(TString_EqualCS(dst.fXWidget.fDistributeURL, SLIM_T("distributeurl")));
	SLIM_ASSERT(dst.fXWidget.fNetAccesses == 1);
	SLIM_ASSERT(dst.fXWidget.fDisplays == 1);

	TWidgetConfigXMLInfo_Finalize(&src);
	TWidgetConfigXMLInfo_Finalize(&dst);
	TWidgetConfigXMLParser_Finalize(&parser);
}
#endif /* SLIM_CONFIG_DEBUG_WIDGET_CONFIG_XML_PARSER_TEST */
