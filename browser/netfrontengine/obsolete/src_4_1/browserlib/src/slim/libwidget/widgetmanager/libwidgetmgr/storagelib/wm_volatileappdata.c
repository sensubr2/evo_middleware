/*
 * wm_volatileappdata.c
 * Copyright (C) 2006-2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_volatileappdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_wdf_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>
#include <slim/private/widget/widgetutil/reserved_name/slim_widget_reserved_name.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* static functions */
static void TWMVolatileAppData_Delete(TWMAppData self);
static slim_int TWMVolatileAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMVolatileAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMVolatileAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMVolatileAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len);
static slim_int TWMVolatileAppData_SetUserType(TWMAppData self, slim_int in_type);
static slim_int TWMVolatileAppData_SetWDF(TWMAppData self, slim_byte *in_wdf, slim_int in_wdf_len, slim_int in_charset);
static slim_int TWMVolatileAppData_LoadWDF(TWMAppData self);
static slim_int TWMVolatileAppData_SetWDFURL(TWMAppData self, TURLString in_url);
static slim_int TWMVolatileAppData_SetPackage(TWMAppData self, slim_vhandle in_package_h, slim_int in_package_len, slim_int in_charset);
static slim_int TWMVolatileAppData_LoadPackage(TWMAppData self);
static void TWMVolatileAppData_TidyPackage(TWMAppData self);
static slim_int TWMVolatileAppData_SetPackageURL(TWMAppData self, TURLString in_url);
static slim_int WMVolatileAppData_CreateURLString(TURLString *out_url, TURLString in_url);
static slim_int TWMVolatileAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type);
static slim_int TWMVolatileAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id);
static slim_int TWMVolatileAppData_DefaultCheckPackage(TWMAppData self);
static slim_char *TWMVolatileAppData_DefaultCheckPackageResult(TWMAppData self);
static slim_int TWMVolatileAppData_DefaultCheckWDF(TWMAppData self);
static slim_char *TWMVolatileAppData_DefaultCheckWDFResult(TWMAppData self);
static slim_int TWMVolatileAppData_SetUserData(TWMAppData self, slim_opaque in_user_data);
static slim_int TWMVolatileAppData_LoadUserData(TWMAppData self);
static slim_int TWMVolatileAppData_NodeID(TWMAppData self);
static slim_int TWMVolatileAppData_CreatePref(TWMAppData self, TWMPref *out_pref);
static slim_bool WMVolatileAppData_CheckAbsoluteURL(slim_char *in_url, slim_int in_url_len);
static slim_int TWMVolatileAppData_SetPackageURLAttribute(TWMVolatileAppData self);
static slim_int TWMVolatileAppData_SetMemberName(TWMAppData self);
static slim_int TWMVolatileAppData_ComparisonOfAttribute(TWMAppData self, slim_int in_tag, slim_int in_index);
static slim_int TWMVolatileAppData_CheckStartFileExist(TWMAppData self);
/* Macro definition */
#define WM_HTTP SLIM_T("http:")
#define WM_HTTPS SLIM_T("https:")
#define WM_HTTP_LEN (5)
#define WM_HTTPS_LEN (6)
#define WM_DEFAULT_CHECK_OK SLIM_T("Success")
#define WM_MAX_MANIFEST_TAG 70
#define  WM_PROFILE_VERSION   SLIM_T("1.0")
#define  WM_PROFILE_VERSION_LEN  3
#define  WM_MAX_NAME_LENGTH  256

const slim_char *const cWMDefaultCheckPackagePackagesizeMismatch = SLIM_T("Set pacakge size and package size of Attribute are mismatch");
const slim_char *const cWMDefaultCheckPackageNotfoundStartFileInPackage = SLIM_T("Not start file in Package");
const slim_char *const cWMDefaultCheckPackageNotfoundNameInPackage = SLIM_T("Not widget-Name in Package");

const slim_char *const cWMDefaultCheckWidgetIDNameTooLong = SLIM_T("widget-ID-Name too long");

const slim_char *const cWMDefaultCheckPackageWidgetName = SLIM_T(" widget name Comparison Error");
const slim_char *const cWMDefaultCheckPackageNotfoundProfileInPackage = SLIM_T("Not Profile in config");
const slim_char *const cWMDefaultCheckPackageProfileNotNormalInPackage = SLIM_T("Profile is not 1.0 in config");
const slim_char *const cWMDefaultCheckPackageProfile = SLIM_T("Profile Comparison Error");
const slim_char *const cWMDefaultCheckPackageNotfoundIDNameInPackage = SLIM_T("Not ID Name in config");
const slim_char *const cWMDefaultCheckPackageIDName = SLIM_T("ID-Name Comparison Error");
const slim_char *const cWMDefaultCheckPackageNotfoundVersionInPackage = SLIM_T("Not ID-Version in config");
const slim_char *const cWMDefaultCheckPackageVersion = SLIM_T("ID-Version Comparsion Error");
const slim_char *const cWMDefaultCheckPackageAttribute = SLIM_T("default attribute Comparsion Error");
const slim_char *const cWMDefaultCheckPackagePackageRsaSha1 = SLIM_T("Package-Package-RSA-SHA1 Comparsion Error");
const slim_char *const cWMDefaultCheckPackageCertificateN = SLIM_T("Package-Certificate-<N> Comparsion Error");
const slim_char *const cWMDefaultCheckPackageCharset = SLIM_T("Invalid charset in package");
const slim_char *const cWMDefaultCheckPackageWidthHeight = SLIM_T("Invalid Width/Height in package");

const slim_char *const cWMDefaultCheckWDFSizeExceed = SLIM_T("wdf file size exceed 2000 bytes");
const slim_char *const cWMDefaultCheckWDFName = SLIM_T("Not widget-name in wdf");
const slim_char *const cWMDefaultCheckWDFProfile = SLIM_T("Not Profile in wdf");
const slim_char *const cWMDefaultCheckWDFProfileNotNormal = SLIM_T("Profile is not 1.0 in wdf");
const slim_char *const cWMDefaultCheckWDFIDName = SLIM_T("Not ID-Name in wdf");
const slim_char *const cWMDefaultCheckWDFVersion = SLIM_T("Not ID-Version in wdf");
const slim_char *const cWMDefaultCheckWDFPackageUrl =  SLIM_T("Not Package-URL in wdf");
const slim_char *const cWMDefaultCheckWDFPackageUrlLengthExceed =  SLIM_T(" Package-URL length exceed 256 bytes");
const slim_char *const cWMDefaultCheckWDFPackageSize =  SLIM_T("Not Package-size in wdf");
const slim_char *const cWMDefaultCheckWDFPackageSizeExceed =  SLIM_T("Package-size exceed 100,000 bytes");
const slim_char *const cWMDefaultCheckWDFCharset = SLIM_T("Invalid charset in wdf");
const slim_char *const cWMDefaultCheckWDFWidthHeight = SLIM_T("Invalid Width/Height in wdf");

#define WM_DEFAULT_CHECK_PACKAGE_SIZE_MISMATCH ((slim_char *)cWMDefaultCheckPackagePackagesizeMismatch)
#define WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_START_FILE_IN_PACKAGE ((slim_char *)cWMDefaultCheckPackageNotfoundStartFileInPackage)
#define WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_NAME_IN_PACKAGE ((slim_char *)cWMDefaultCheckPackageNotfoundNameInPackage)
#define WM_DEFAULT_CHECK_WIDGET_ID_NAME_TOO_LONG ((slim_char *)cWMDefaultCheckWidgetIDNameTooLong)
#define WM_DEFAULT_CHECK_PACKAGE_NAME ((slim_char *)cWMDefaultCheckPackageWidgetName)
#define WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_PROFILE_IN_PACKAGE ((slim_char *)cWMDefaultCheckPackageNotfoundProfileInPackage)
#define WM_DEFAULT_CHECK_PACKAGE_PROFILE ((slim_char *)cWMDefaultCheckPackageProfile)
#define WM_DEFAULT_CHECK_PACKAGE_PROFILE_NOT_NORMAL ((slim_char *)cWMDefaultCheckPackageProfileNotNormalInPackage)
#define WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_IDNAME_IN_PACKAGE ((slim_char *)cWMDefaultCheckPackageNotfoundIDNameInPackage)
#define WM_DEFAULT_CHECK_PACKAGE_IDNAME ((slim_char *)cWMDefaultCheckPackageIDName)
#define WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_VERSION_IN_PACKAGE ((slim_char *)cWMDefaultCheckPackageNotfoundVersionInPackage)
#define WM_DEFAULT_CHECK_PACKAGE_VERSION ((slim_char *)cWMDefaultCheckPackageVersion)
#define WM_DEFAULT_CHECK_PACKAGE_DEFAULT_ATTRIBUTE ((slim_char *)cWMDefaultCheckPackageAttribute)
#define WM_DEFAULT_CHECK_PACKAGE_PACKAGE_RSA_SHA1 ((slim_char *)cWMDefaultCheckPackagePackageRsaSha1)
#define WM_DEFAULT_CHECK_PACKAGE_CERTIFICATE_N ((slim_char *)cWMDefaultCheckPackageCertificateN)
#define WM_DEFAULT_CHECK_PACKAGE_CHARSET_INVALID ((slim_char *)cWMDefaultCheckPackageCharset)
#define WM_DEFAULT_CHECK_PACKAGE_WIDTH_HEIGHT_INVALID ((slim_char *)cWMDefaultCheckPackageWidthHeight)

#define WM_DEFAULT_CHECK_WDF_SIZE_EXCEED ((slim_char *)cWMDefaultCheckWDFSizeExceed)
#define WM_DEFAULT_CHECK_WDF_NAME ((slim_char *)cWMDefaultCheckWDFName)
#define WM_DEFAULT_CHECK_WDF_PROFILE ((slim_char *)cWMDefaultCheckWDFProfile)
#define WM_DEFAULT_CHECK_WDF_PROFILE_NOTNORMAL ((slim_char *)cWMDefaultCheckWDFProfileNotNormal)
#define WM_DEFAULT_CHECK_WDF_IDNAME ((slim_char *)cWMDefaultCheckWDFIDName)
#define WM_DEFAULT_CHECK_WDF_VERSION ((slim_char *)cWMDefaultCheckWDFVersion)
#define WM_DEFAULT_CHECK_WDF_PACKAGE_URL ((slim_char *)cWMDefaultCheckWDFPackageUrl)
#define WM_DEFAULT_CHECK_WDF_PACKAGE_URLLENGTH_EXCEED ((slim_char *)cWMDefaultCheckWDFPackageUrlLengthExceed)
#define WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE ((slim_char *)cWMDefaultCheckWDFPackageSize)
#define WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE_EXCEED ((slim_char *)cWMDefaultCheckWDFPackageSizeExceed)
#define WM_DEFAULT_CHECK_WDF_CHARSET_INVALID ((slim_char *)cWMDefaultCheckWDFCharset)
#define WM_DEFAULT_CHECK_WDF_WIDTH_HEIGHT_INVALID ((slim_char *)cWMDefaultCheckWDFWidthHeight)


enum {
	WM_COMPARISON_INVALID_PACKAGE = 0,
	WM_COMPARISON_INVALID_DESCRIPTOR,
	WM_COMPARISON_ATTRIBUTE_MISMATCH,
	WM_COMPARISON_AM_SAME
};

enum {
	WM_PUSH_CLASS_NAME = 2,
	WM_PACKAGE_N_CLASS_NAME = 3
};

WM_PROTECTED void
TWMVolatileAppData_Initialize(TWMVolatileAppData self)
{
	iTWMVolatileAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Locate(self);
	/* Set TWMVolatileAppData functions */
	iself->fBase.fAppDataClass.fSetName = TWMVolatileAppData_SetName;
	iself->fBase.fAppDataClass.fSetAliasName = TWMVolatileAppData_SetAliasName;
	iself->fBase.fAppDataClass.fSetIDName = TWMVolatileAppData_SetIDName;
	iself->fBase.fAppDataClass.fSetVersion = TWMVolatileAppData_SetVersion;
	iself->fBase.fAppDataClass.fSetUserType = TWMVolatileAppData_SetUserType;
	iself->fBase.fAppDataClass.fDelete = TWMVolatileAppData_Delete;
	iself->fBase.fAppDataClass.fSetWDF = TWMVolatileAppData_SetWDF;
	iself->fBase.fAppDataClass.fLoadWDF = TWMVolatileAppData_LoadWDF;
	iself->fBase.fAppDataClass.fSetWDFURL = TWMVolatileAppData_SetWDFURL;
	iself->fBase.fAppDataClass.fSetPackage = TWMVolatileAppData_SetPackage;
	iself->fBase.fAppDataClass.fLoadPackage = TWMVolatileAppData_LoadPackage;
	iself->fBase.fAppDataClass.fTidyPackage = TWMVolatileAppData_TidyPackage;
	iself->fBase.fAppDataClass.fSetPackageURL = TWMVolatileAppData_SetPackageURL;
	iself->fBase.fAppDataClass.fSetTrusted = TWMVolatileAppData_SetTrusted;
	iself->fBase.fAppDataClass.fSetSubscriberID = TWMVolatileAppData_SetSubscriberID;
	iself->fBase.fAppDataClass.fDefaultCheckPackage = TWMVolatileAppData_DefaultCheckPackage;
	iself->fBase.fAppDataClass.fDefaultCheckPackageResult = TWMVolatileAppData_DefaultCheckPackageResult;
	iself->fBase.fAppDataClass.fDefaultCheckWDF = TWMVolatileAppData_DefaultCheckWDF;
	iself->fBase.fAppDataClass.fDefaultCheckWDFResult = TWMVolatileAppData_DefaultCheckWDFResult;
	iself->fBase.fAppDataClass.fSetUserData = TWMVolatileAppData_SetUserData;
	iself->fBase.fAppDataClass.fLoadUserData = TWMVolatileAppData_LoadUserData;
	iself->fBase.fAppDataClass.fNodeID = TWMVolatileAppData_NodeID;
	iself->fBase.fAppDataClass.fCreatePref = TWMVolatileAppData_CreatePref;
	iself->fPackageChkResult = slim_nil;
	iself->fWDFChkResult = slim_nil;
	TWMVolatileAppData_Unlocate(self);
}

static void
TWMVolatileAppData_Delete(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	TWMUserDataClass *userdata_class = slim_nil;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Lock(self);
	
	if (iself->fBase.fSuiteName != slim_nil) {
		TString_Delete(iself->fBase.fSuiteName);
	}
	if (iself->fBase.fAliasName != slim_nil) {
		TString_Delete(iself->fBase.fAliasName);
	}
	if (iself->fBase.fIDName != slim_nil) {
		TString_Delete(iself->fBase.fIDName);
	}
	if (iself->fBase.fVersion.fVersionStr != slim_nil) {
		TString_Delete(iself->fBase.fVersion.fVersionStr);
	}

	userdata_class = &iself->fBase.fUserDataClass;
	if (userdata_class->fUserData != slim_nil) {
		if (userdata_class->fUserDataProc.fDeleteProc != slim_nil) {
			userdata_class->fUserDataProc.fDeleteProc(userdata_class->fContext, userdata_class->fUserData);
		}
	}

	TWMVolatileAppData_Unlock(self);
}

static slim_int
TWMVolatileAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_name == slim_nil || in_name_len < 0) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetName] in_name code(%.*s) in_name_len(%d)", in_name_len, in_name, in_name_len));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fSuiteName = String_NewSS(in_name, in_name_len);
	if (iself->fBase.fSuiteName == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetName] No memory(String_NewSS)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	ret = SLIM_E_OK;
	
escape_1:
	TWMVolatileAppData_Unlock(self);
escape_0:
	return ret;
}

static slim_int
TWMVolatileAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_name == slim_nil || in_name_len < 0) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetAliasName] in_name code(%.*s) in_name_len(%d)", in_name_len, in_name, in_name_len));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fAliasName = String_NewSS(in_name, in_name_len);
	if (iself->fBase.fAliasName == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetName] No memory(String_NewSS)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	ret = SLIM_E_OK;
	
escape_1:
	TWMVolatileAppData_Unlock(self);
escape_0:
	return ret;
}
static slim_int
TWMVolatileAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_name == slim_nil || in_name[0] == SLIM_C('\0') || in_name_len <= 0) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetName] in_name code(%.*s) in_name_len(%d)", in_name_len, in_name, in_name_len));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fIDName = String_NewSS(in_name, in_name_len);
	if (iself->fBase.fIDName == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetIDName] No memory(String_NewSS)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	ret = SLIM_E_OK;
	
escape_1:
	TWMVolatileAppData_Unlock(self);
escape_0:
	return ret;
}

static slim_int
TWMVolatileAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len)
{
	TWMVersion wm_version;
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_version == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetVersion] in_version is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	ret = TWMVersion_SetVersion(&wm_version, in_version, in_version_len);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetVersion] TWMVersion_SetVersion return code(%d)", ret));
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fVersion.fVersionNum = wm_version;
	iself->fBase.fVersion.fVersionStr = String_NewSS(in_version, in_version_len);
	if (iself->fBase.fVersion.fVersionStr == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetVersion] No memory(String_NewSS)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	ret = SLIM_E_OK;
	
escape_1:
	TWMVolatileAppData_Unlock(self);
escape_0:
	return ret;
}

static slim_int
TWMVolatileAppData_SetUserType(TWMAppData self, slim_int in_type)
{
	iTWMVolatileAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Locate(self);
	iself->fBase.fUserType = in_type;
	TWMVolatileAppData_Unlocate(self);
	
	return SLIM_E_OK;
}

static slim_int
TWMVolatileAppData_SetWDF(TWMAppData self, slim_byte *in_wdf, slim_int in_wdf_len, slim_int in_charset)
{
	iTWMVolatileAppData *iself;
	slim_int   ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if ((in_wdf == slim_nil) || 
	    (in_wdf_len <= 0)){
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDF] in_wdf is NULL or in_wdf_len(%d)", in_wdf_len));
	    ret =  SLIM_E_INVAL;
	    goto exit_0;
	}

	iself = TWMVolatileAppData_Lock(self);
	if (!TWMWdf_Initialize(&iself->fBase.fWDF)) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	
	iself->fBase.fWDF.fBuffer = wm_memory_alloc(in_wdf_len);
	if (iself->fBase.fWDF.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDF] No memory(jam_memory_alloc)"));
		ret = SLIM_E_NOMEM;
		TWMWdf_Finalize(&iself->fBase.fWDF);
		goto exit_1;
	}
	slim_memcpy(iself->fBase.fWDF.fBuffer, in_wdf, in_wdf_len);
	
	iself->fBase.fWDF.fContentLen = in_wdf_len;

	ret = WMWdf_ParseWDF(&iself->fBase.fWDF);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDF] WMWdfMIDP_ParseWDF return code(%d)", ret));
		/* Hash which created does not delete  */
		TWMWdf_Finalize(&iself->fBase.fWDF);
		goto exit_1;
	}
	
	
	ret = TWMVolatileAppData_SetPackageURLAttribute((TWMVolatileAppData)self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDF] TWMVolatileAppData_SetJarURLAttribute return code(%d)", ret));
		TWMWdf_Finalize(&iself->fBase.fWDF);
		goto exit_1;
	}
	
	ret = TWMVolatileAppData_SetMemberName(self);
	
	if (ret != SLIM_E_OK) {
		if (ret == SLIM_E_INVAL) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		}
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDF] TWMVolatileAppData_SetMemberName return code(%d)", ret));
		TWMWdf_Finalize(&iself->fBase.fWDF);
		goto exit_1;
	}
	
exit_1:
	TWMVolatileAppData_Unlock(self);
exit_0:	

	return ret;
}

static slim_int
TWMVolatileAppData_LoadWDF(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	/* If WDF is not set */
	return SLIM_E_NOTFOUND;
}

static slim_int
TWMVolatileAppData_SetWDFURL(TWMAppData self, TURLString in_url)
{
	iTWMVolatileAppData *iself;
	slim_bool ret_bool;
	slim_int ret;
	slim_char *url;
	slim_int url_len;
	
	SLIM_ASSERT(self != slim_nil);

	if (in_url == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDFURL] in_url is NULL"));
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	iself = TWMVolatileAppData_Lock(self);
	/* check whether url is already set */
	if (iself->fBase.fWDFURL != slim_nil) {
		TURLString_Delete(iself->fBase.fWDFURL);
		iself->fBase.fWDFURL = slim_nil;
	}
	
	url_len = TURLString_Length(in_url);
	url = TURLString_Lock(in_url);
	ret_bool = WMVolatileAppData_CheckAbsoluteURL(url, url_len);
	if (ret_bool == slim_false) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetWDFURL] Argument injustice url code (%s)", url));
		ret = SLIM_E_INVAL;
		goto exit_1;
	}
	
	ret = WMVolatileAppData_CreateURLString(&iself->fBase.fWDFURL, in_url);
	
exit_1:
	TURLString_Unlock(in_url);
	TWMVolatileAppData_Unlock(self);
exit_0:
	return ret;
}

static slim_int
TWMVolatileAppData_SetPackage(TWMAppData self, slim_vhandle in_package_h, slim_int in_package_len, slim_int in_charset)
{ 
	iTWMVolatileAppData *iself;
	slim_int                  ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if ((in_package_h == slim_nil) || (in_package_len <= 0)) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackage] in_package_h is NULL or in_ja_len size(%d)", in_package_len));
	    ret =  SLIM_E_INVAL;
	    goto exit_0;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fPackage.fHandle = in_package_h;
	iself->fBase.fPackage.fSize = in_package_len;
	
	iself->fBase.fCharSet = in_charset;
	ret = TWMAppData_CreateManifest(self);
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	
	ret = WMWdf_ParseManifest(&iself->fBase.fManifest);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackage] WMWdf_ParseManifest return code(%d)", ret));
		goto exit_1;
	}
	
	
	ret = TWMVolatileAppData_SetMemberName(self);
	if (ret == SLIM_E_INVAL) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
	}
exit_1:
	TWMVolatileAppData_Unlock(self);
exit_0:
	return ret;
}

static slim_int
TWMVolatileAppData_LoadPackage(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	/* If Package is not set */
	return SLIM_E_NOTFOUND;
}

static void
TWMVolatileAppData_TidyPackage(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Lock(self);
	/* delete package data */
	if (iself->fBase.fPackage.fHandle != slim_nil) {
		iself->fBase.fPackage.fHandle = slim_nil;
		iself->fBase.fPackage.fSize = 0;
	}
	TWMVolatileAppData_Unlock(self);
}

static slim_int
TWMVolatileAppData_SetPackageURL(TWMAppData self, TURLString in_url)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	slim_bool ret_bool;
	slim_char *url;
	slim_int url_len;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_url == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURL] in_url is NULL"));
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
		
	iself = TWMVolatileAppData_Lock(self);
	/* check whether url is already set */
	if (iself->fBase.fPackageURL != slim_nil) {
		TURLString_Delete(iself->fBase.fPackageURL);
		iself->fBase.fPackageURL = slim_nil;
	}
	
	url_len = TURLString_Length(in_url);
	url = TURLString_Lock(in_url);
	ret_bool = WMVolatileAppData_CheckAbsoluteURL(url, url_len);
	if (ret_bool == slim_false) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURL] Argument injustice url code (%s)", url));
		ret = SLIM_E_INVAL;
		goto exit_1;
	}
	ret = WMVolatileAppData_CreateURLString(&iself->fBase.fPackageURL, in_url);
exit_1:
	TURLString_Unlock(in_url);
	TWMVolatileAppData_Unlock(self);
exit_0:
	return ret;
}

static slim_int
WMVolatileAppData_CreateURLString(TURLString *out_url, TURLString in_url)
{
	slim_int ret;
	
	SLIM_ASSERT(out_url != slim_nil);
	
	/* create and set of url */
	*out_url = URLString_NewUS(in_url);
	if (*out_url == slim_nil) {
		WM_DP(("[appdata] ERR: [WMVolatileAppData_CreateURLString] No memory(URLString_NewUS)"));
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}


static slim_int
TWMVolatileAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type)
{
	iTWMVolatileAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWMVolatileAppData_Locate(self);
	if (in_trusted != slim_false) {
		iself->fBase.fTrusted[in_sig_type] = WM_TRUSTED;
	} else {
		iself->fBase.fTrusted[in_sig_type] = WM_UNTRUSTED;
	}
	TWMVolatileAppData_Unlocate(self);
	
	return SLIM_E_OK;
}

static slim_int
TWMVolatileAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_id == slim_nil || in_id[0] == SLIM_C('\0')) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetSubscriberID] in_id is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	iself->fBase.fSubScriberID = FixedString_NewCS((slim_char *)in_id);
	if (iself->fBase.fSubScriberID == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetSubscriberID] No memory(FixedString_NewCS)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	ret = SLIM_E_OK;
	
escape_1:
	TWMVolatileAppData_Unlock(self);
escape_0:
	return ret;
}

static slim_int
TWMVolatileAppData_CheckStartFileExist(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	TWMPackage package;
	slim_handle stream_h;
	slim_int ret, status, filename_len, i;
	slim_char *filename, canonical_path[1024];
	TWidgetReservedName reserved_name;

	iself = TWMVolatileAppData_Lock(self);

	stream_h = wmpackage_open(iself->fBase.fPackage.fHandle, iself->fBase.fPackage.fSize, &status);
	if (stream_h == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_CheckStartFileExist] error code %d (wmpackage_open)", status));
		ret = status;
		goto exit_0;
	}

	filename_len = TWMWdf_Get(&iself->fBase.fManifest, WM_TAG_WIDGET_CONTENT_SRC, 0, &filename);
	if (filename_len == 0) {
		ret = SLIM_WM_E_INVALID_PACKAGE;
		goto exit_1;
	} else if (filename_len > 0) {
		if (filename[0] == SLIM_C('/')) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			goto exit_1;
		}
		ret = wmutil_get_canonical_path(filename, filename_len, canonical_path, 1024);
		if (ret > 0) {
			filename = canonical_path;
			filename_len = ret;
		}
		ret = wmpackage_extract(stream_h, filename, filename_len, &package);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_CheckStartFileExist] error code %d (wmpackage_extract)", ret));
		} else if (package.data_h) {
			wm_handle_free(package.data_h);
		}
		goto exit_1;
	}

	ret = TWidgetReservedName_Initialize(&reserved_name);
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	for (i = 0; i < reserved_name.fDefaultStartFileNames; i++) {
		filename = reserved_name.fDefaultStartFileNameTable[i];
		ret = wmpackage_extract(stream_h, filename, slim_strlen(filename), &package);
		if (ret == SLIM_E_NOMEM) {
			goto exit_2;
		}
		if (ret == SLIM_E_OK) {
			if (package.data_h) {
				wm_handle_free(package.data_h);
			}
			goto exit_2;
		}
	}

exit_2:
	TWidgetReservedName_Finalize(&reserved_name);

exit_1:
	wmpackage_close (stream_h);

exit_0:
	TWMVolatileAppData_Unlock(self);
	return ret;
}

static slim_int
WMVolatileAppData_XML_Decl_Encoding(slim_char *in_s, slim_int in_len)
{
	slim_split_ss encoding;
	TCharSetInfo *chset_info;

	encoding.len = 0;
	/* Set the 4th argument to slim_true for strict mode. */
	if (!XMLTokenizer_ParseXMLDecl(in_s, in_len, SLIM_CHARSET_UTF_8,
			slim_true, slim_nil, &encoding, slim_nil))
		return SLIM_CHARSET_UNKNOWN;
	if (encoding.len == 0) {
		return SLIM_CHARSET_UNCERTAIN;
	}
	chset_info = CharSetInfo_Find(encoding.s, encoding.len);
	if(!chset_info || chset_info->fBase.fID == SLIM_CHARSET_UNKNOWN)
		return SLIM_CHARSET_UNKNOWN;

	return chset_info->fBase.fID;
}


SLIM_API slim_int
WMVolatileAppData_GuessCharset(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if (!slim_splafter_str(ss, SLIM_T("<?xml")))
		return SLIM_CHARSET_UNCERTAIN;
	if (!slim_splbefore_str(ss, SLIM_T("?>")))
		return SLIM_CHARSET_UNCERTAIN;
	ss[0] = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	return WMVolatileAppData_XML_Decl_Encoding(ss[0].s, ss[0].len);
}
static slim_int
WMVolatileAppData_CheckCharset(slim_char *in_content, slim_int in_len)
{
	slim_int guess;
	
 	guess = WMVolatileAppData_GuessCharset(in_content, in_len);
	if (guess == SLIM_CHARSET_UTF_8 || guess == SLIM_CHARSET_UNCERTAIN) {
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

static slim_bool
TWMVolatileAppData_CheckNeedXWidget(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_bool ret_bool;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMVolatileAppData_Lock(self);

	ret_bool = 0 < TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH, 0, slim_nil);
	if (!ret_bool) {
		ret_bool = 0 < TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT, 0, slim_nil);
	}
	if (!ret_bool) {
		ret_bool = 0 < TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_XWIDGET_ACCESSCONTROL_NETACCESS_HOST, 0, slim_nil);
	}

	TWMVolatileAppData_Unlock(self);
	return ret_bool;
}

static slim_bool
WMVolatileAppData_CheckWidthHeight(TWMWdf *in_dst)
{
	slim_char *attribute;
	slim_int ret, value;
	
	SLIM_ASSERT(in_dst != slim_nil);

	ret = TWMWdf_Get(in_dst, WM_TAG_WIDGET_WIDTH, 0, &attribute);
	if (ret <= 0) {
		return slim_false;
	}
	value = slim_ss_atoi(attribute, ret, slim_nil, slim_nil);
	if (ret <= 0 || value <= 0) {
		return slim_false;
	}

	ret = TWMWdf_Get(in_dst, WM_TAG_WIDGET_HEIGHT, 0, &attribute);
	if (ret <= 0) {
		return slim_false;
	}
	value = slim_ss_atoi(attribute, ret, slim_nil, slim_nil);
	if (ret <= 0 || value <= 0) {
		return slim_false;
	}
	ret = TWMWdf_Get(in_dst, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDWIDTH, 0, &attribute);
	if (ret > 0) {
		value = slim_ss_atoi(attribute, ret, slim_nil, slim_nil);
		if (ret >  0 && value <= 0) {
			return slim_false;
		}
	}
	ret = TWMWdf_Get(in_dst, WM_TAG_WIDGET_XWIDGET_MAXIMIZEDHEIGHT, 0, &attribute);
	if (ret > 0) {
		value = slim_ss_atoi(attribute, ret, slim_nil, slim_nil);
		if (ret >  0 && value <= 0) {
			return slim_false;
		}
	}
	return slim_true;	
}

static slim_int
TWMVolatileAppData_DefaultCheckPackage(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_char *attribute;
	slim_int ret;
	slim_int attr_size;
	slim_int package_size;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self != slim_nil);
	iself = TWMVolatileAppData_Lock(self);
	if (iself->fBase.fPackage.fHandle == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_DefaultCheckPackage] Package are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	if (iself->fBase.fManifest.fBuffer != slim_nil) {
		ret = WMVolatileAppData_CheckCharset((slim_char *)iself->fBase.fManifest.fBuffer, iself->fBase.fManifest.fContentLen);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_DefaultCheckPackage] charset is invalid"));
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_CHARSET_INVALID;
			goto escape_0;
		}
	}
	if (iself->fBase.fPackage.fSize > WM_MAX_PACKAGESIZE ) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_DefaultCheckPackage] Package are not set"));
		ret = SLIM_WM_E_PACKAGESIZE_LARGE;
		iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE_EXCEED;
		goto escape_0;
	}
	/*check whether start file exist*/
	ret = TWMVolatileAppData_CheckStartFileExist(self);
	if (ret != SLIM_E_OK) {
		ret = SLIM_WM_E_INVALID_PACKAGE;
		iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_START_FILE_IN_PACKAGE;
		goto escape_0;
	}

	if (iself->fBase.fWDF.fBuffer != slim_nil) {
		ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_PACKAGESIZE, 0, &attribute);
		if (ret < 0) {
			iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE;
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			goto escape_0;
		}
		attr_size = ret;

		slim_ss_zapwhite(&attribute, &attr_size);
		package_size = slim_ss_atoi(attribute, attr_size, slim_nil, slim_nil);
		if (package_size != iself->fBase.fPackage.fSize) {
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_SIZE_MISMATCH;
			ret = SLIM_WM_E_PACKAGE_SIZE_MISMATCH;
			goto escape_0;
		}
		/* widget name */
		ret = TWMVolatileAppData_ComparisonOfAttribute(self, WM_TAG_WIDGET_WIDGETNAME, 0);
		if (ret == WM_COMPARISON_INVALID_PACKAGE) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_NAME_IN_PACKAGE;
			goto escape_0;
		} else if (ret == WM_COMPARISON_INVALID_DESCRIPTOR) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_NAME;
			goto escape_0;
		} else if (ret == WM_COMPARISON_ATTRIBUTE_MISMATCH){
			ret = SLIM_WM_E_ATTRIBUTE_MISMATCH;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NAME;
			goto escape_0;
		}
		SLIM_ASSERT(ret == WM_COMPARISON_AM_SAME);

		/* widget id Name */
		ret = TWMVolatileAppData_ComparisonOfAttribute(self, WM_TAG_WIDGET_ID_NAME, 0);
		if (ret == WM_COMPARISON_INVALID_PACKAGE) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_IDNAME_IN_PACKAGE;
			goto escape_0;
		} else if (ret == WM_COMPARISON_INVALID_DESCRIPTOR) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_IDNAME;
			goto escape_0;
		} else if (ret == WM_COMPARISON_ATTRIBUTE_MISMATCH){
			ret = SLIM_WM_E_ATTRIBUTE_MISMATCH;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_IDNAME;
			goto escape_0;
		}
		SLIM_ASSERT(ret == WM_COMPARISON_AM_SAME);

		/* VERSION */
		ret = TWMVolatileAppData_ComparisonOfAttribute(self, WM_TAG_WIDGET_ID_VERSION, 0);
		if (ret == WM_COMPARISON_INVALID_PACKAGE) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_VERSION_IN_PACKAGE;
			goto escape_0;
		} else if (ret == WM_COMPARISON_INVALID_DESCRIPTOR) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_VERSION;
			goto escape_0;
		} else if (ret == WM_COMPARISON_ATTRIBUTE_MISMATCH){
			ret = SLIM_WM_E_ATTRIBUTE_MISMATCH;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_VERSION;
			goto escape_0;
		}
		SLIM_ASSERT(ret == WM_COMPARISON_AM_SAME);

		/* profile  */
		ret = TWMVolatileAppData_ComparisonOfAttribute(self, WM_TAG_WIDGET_PROFILE, 0);
		if (ret == WM_COMPARISON_INVALID_PACKAGE) {
			ret_bool = TWMVolatileAppData_CheckNeedXWidget(self);
			if (ret_bool) {
				ret = SLIM_WM_E_INVALID_PACKAGE;
				iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_PROFILE_IN_PACKAGE;
				goto escape_0;
			} else {
				goto escape_1;
			}
		} else if (ret == WM_COMPARISON_INVALID_DESCRIPTOR) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_WDF_PROFILE;
			goto escape_0;
		} else if (ret == WM_COMPARISON_ATTRIBUTE_MISMATCH){
			ret = SLIM_WM_E_ATTRIBUTE_MISMATCH;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_PROFILE;
			goto escape_0;
		}
		SLIM_ASSERT(ret == WM_COMPARISON_AM_SAME);
		

	} else {
		ret = TWMWdf_Get(&iself->fBase.fManifest, WM_TAG_WIDGET_WIDGETNAME, 0, slim_nil);
		if (ret < 0) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_NAME_IN_PACKAGE;
			goto escape_0;
		}

		ret = TWMWdf_Get(&iself->fBase.fManifest, WM_TAG_WIDGET_ID_NAME, 0, slim_nil);
		if (ret > 0) {
			if (ret > WM_MAX_NAME_LENGTH) {
				ret = SLIM_WM_E_INVALID_PACKAGE;
				iself->fWDFChkResult = WM_DEFAULT_CHECK_WIDGET_ID_NAME_TOO_LONG;
				goto escape_0;
			}
		}
		
		ret = TWMWdf_Get(&iself->fBase.fManifest, WM_TAG_WIDGET_ID_VERSION, 0, slim_nil);
		if (ret < 0) {
			ret = SLIM_WM_E_INVALID_PACKAGE;
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_VERSION_IN_PACKAGE;
			goto escape_0;
		}
	}

	/*check profile version */
	ret = TWMWdf_Get(&iself->fBase.fManifest, WM_TAG_WIDGET_PROFILE, 0, &attribute);
	if (ret == SLIM_E_NOTFOUND) {
		goto escape_1;
	} else if (ret < 0) {
		ret = SLIM_WM_E_INVALID_PACKAGE;
		iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_NOTFOUND_PROFILE_IN_PACKAGE;
		goto escape_0;
	} else {
		if (slim_ss_streq_ss(attribute, ret, WM_PROFILE_VERSION, WM_PROFILE_VERSION_LEN) == slim_false) {
			iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_PROFILE_NOT_NORMAL;
			ret = SLIM_WM_E_PROFILE_UNSUPPORT;
			goto escape_0;	

		}  
	}

	/* check content width/height */
	ret_bool = WMVolatileAppData_CheckWidthHeight(&iself->fBase.fManifest);
	if (!ret_bool) {
		ret = SLIM_WM_E_INVALID_PACKAGE;
		iself->fPackageChkResult = WM_DEFAULT_CHECK_PACKAGE_WIDTH_HEIGHT_INVALID;
		goto escape_0;
	}
	
escape_1:
	iself->fPackageChkResult = WM_DEFAULT_CHECK_OK;
	ret = SLIM_E_OK;
escape_0:
	TWMVolatileAppData_Unlock(self);
	return ret;
}

static slim_char *
TWMVolatileAppData_DefaultCheckPackageResult(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_char *ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMVolatileAppData_Locate(self);
	ret = iself->fPackageChkResult;
	TWMVolatileAppData_Unlocate(self);

	return ret;
}

static slim_int
TWMVolatileAppData_DefaultCheckWDF(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	slim_int  attributeLen;
	slim_bool ret_bool;
	slim_char *fBuf=slim_nil;
	slim_split_ss ss;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Lock(self);
	if (iself->fBase.fWDF.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_DefaultCheckWDF] ADF are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	ret = WMVolatileAppData_CheckCharset((slim_char *)iself->fBase.fWDF.fBuffer, iself->fBase.fWDF.fContentLen);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_DefaultCheckWDF] charset is invalid"));
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_CHARSET_INVALID;
		goto exit_0;
	}
	
	if (iself->fBase.fWDF.fContentLen > WM_MAX_WDFSIZE) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_SIZE_EXCEED;
		goto exit_0;
	}
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_WIDGETNAME, 0, slim_nil);
	if (ret <= 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_NAME;
		goto exit_0;
	} 
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_PROFILE, 0, &fBuf);
	if (ret <= 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PROFILE;
		goto exit_0;
	}
	else {
		if (slim_ss_streq_ss(fBuf, ret, WM_PROFILE_VERSION, WM_PROFILE_VERSION_LEN)==slim_false) {
			ret = SLIM_WM_E_PROFILE_UNSUPPORT;
			iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PROFILE_NOTNORMAL;
			goto exit_0;
		}
	}
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_ID_NAME, 0, slim_nil);
	if (ret <= 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_IDNAME;
		goto exit_0;
	}else {
		if (ret > WM_MAX_NAME_LENGTH) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fWDFChkResult = WM_DEFAULT_CHECK_WIDGET_ID_NAME_TOO_LONG;
			goto exit_0;
		}
	}
	
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_ID_VERSION, 0, slim_nil);
	if (ret < 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_VERSION;
		goto exit_0;
	}

	fBuf = slim_nil;
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_PACKAGEURL, 0, &fBuf);
	if (ret <= 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_URL;
		goto exit_0;
	}
	else{
		attributeLen = ret;
		if (attributeLen > WM_MAX_PACKAGEURL_LENGTH) {
			ret = SLIM_WM_E_INVALID_DESCRIPTOR;
			iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_URLLENGTH_EXCEED;
			goto exit_0;
		}
		slim_ss_zapwhite(&fBuf, &attributeLen);
		if (slim_url_ss_scheme(fBuf, attributeLen, &ss) == SLIM_E_OK) {
			ret_bool = (slim_ss_iprefix_ss(fBuf, attributeLen, SLIM_T("http://"), 7) || slim_ss_iprefix_ss(fBuf, attributeLen, SLIM_T("https://"), 8));
			if(!ret_bool){
				ret = SLIM_WM_E_INVALID_DESCRIPTOR;
				iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_URL;
				goto exit_0;
			}
		}
	}
	fBuf = slim_nil;
	ret = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_PACKAGESIZE, 0, &fBuf);
	if (ret <= 0) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE;
		goto exit_0;
	} else {
		attributeLen = ret;
		slim_ss_zapwhite(&fBuf, &attributeLen);
		attributeLen = slim_ss_atoi(fBuf, attributeLen, slim_nil, slim_nil);
		if (attributeLen > WM_MAX_PACKAGESIZE) {
			ret = SLIM_WM_E_PACKAGESIZE_LARGE;
			iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_PACKAGE_SIZE_EXCEED;
			goto exit_0;
		}
	}

	ret_bool = WMVolatileAppData_CheckWidthHeight(&iself->fBase.fWDF);
	if (!ret_bool) {
		ret = SLIM_WM_E_INVALID_DESCRIPTOR;
		iself->fWDFChkResult = WM_DEFAULT_CHECK_WDF_WIDTH_HEIGHT_INVALID;
		goto exit_0;
	}

	iself->fWDFChkResult = WM_DEFAULT_CHECK_OK;
	ret = SLIM_E_OK;
exit_0:

	TWMVolatileAppData_Unlock(self);
	return ret;
}

static slim_char *
TWMVolatileAppData_DefaultCheckWDFResult(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_char *ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMVolatileAppData_Locate(self);
	ret = iself->fWDFChkResult;
	TWMVolatileAppData_Unlocate(self);

	return ret;
}

static slim_int
TWMVolatileAppData_SetUserData(TWMAppData self, slim_opaque in_user_data)
{
	iTWMVolatileAppData *iself;
	slim_int   fUserDataState;
	TWMUserDataClass *user_data_cls;
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Lock(self);
	fUserDataState = iself->fBase.fUserDataClass.fState;
	user_data_cls = &iself->fBase.fUserDataClass;
	
	if ( fUserDataState == WM_USER_DATA_STATE_SET) {		
		if (user_data_cls->fUserDataProc.fDeleteProc != slim_nil) {
			user_data_cls->fUserDataProc.fDeleteProc(user_data_cls->fContext,
			user_data_cls->fUserData);
		}
	}
	iself->fBase.fUserDataClass.fUserData = in_user_data;
	iself->fBase.fUserDataClass.fState = WM_USER_DATA_STATE_SET;
	TWMVolatileAppData_Unlock(self);
	
	return SLIM_E_OK;
}

static slim_int
TWMVolatileAppData_LoadUserData(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMVolatileAppData_Locate(self);
	if (iself->fBase.fUserDataClass.fUserData != slim_nil) {
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_NOTFOUND;
	}
	TWMVolatileAppData_Unlocate(self);
	
	return ret;
}

static slim_int
TWMVolatileAppData_NodeID(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMVolatileAppData_CreatePref(TWMAppData self, TWMPref *out_pref)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}



static slim_bool
WMVolatileAppData_CheckAbsoluteURL(slim_char *in_url, slim_int in_url_len)
{

	slim_bool ret_bool;

	ret_bool = wmutil_ss_iprefix_ss(in_url, in_url_len, WM_HTTP, WM_HTTP_LEN);
	if (ret_bool == slim_false) {
		ret_bool = wmutil_ss_iprefix_ss(in_url, in_url_len, WM_HTTPS, WM_HTTPS_LEN);
	}

	return ret_bool;
}

static slim_int TWMVolatileAppData_SetPackageURLAttribute(TWMVolatileAppData self)
{
	iTWMVolatileAppData *iself;
	slim_char                *attribute;
	slim_bool                 ret_bool;
	slim_int                  ret;
	slim_int                  attr_len;
	TURLString         package_url;
	TURLString         wdf_url;
	TURLSchemeInfoClass scheme_class;
	TDataArena           data_arena;
	
	SLIM_ASSERT(self != slim_nil);

	ret = TDataArena_Initialize(&data_arena);
	if (ret == slim_false) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURLAttribute] TDataArena_Initialize Error"));
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	ret = URLSchemeInfo_Initialize(&scheme_class, &data_arena);
	if (ret == slim_false) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURLAttribute] URLSchemeInfo_Initialize Error"));
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	
	iself = TWMVolatileAppData_Lock(self);
	
	attr_len = TWMWdf_Get(&iself->fBase.fWDF, WM_TAG_WIDGET_PACKAGEURL, 0, &attribute);
	if (attr_len <= 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetPackageURLAttribute] non attribute(%d)", WM_TAG_WIDGET_PACKAGEURL));
		ret = SLIM_E_OK;
		goto exit_2;
	}
		
	ret_bool = WMVolatileAppData_CheckAbsoluteURL(attribute, attr_len);
	if (ret_bool == slim_false && iself->fBase.fWDFURL != slim_nil && TURLString_Length(iself->fBase.fWDFURL) > 0) {
		wdf_url =  iself->fBase.fWDFURL;
	} else {
		wdf_url = slim_nil;
	}
	ret = URLString_MakeEscapedAbsURL(wdf_url, attribute, attr_len, SLIM_CHARSET_UTF_8,SLIM_CHARSET_UTF_8, &scheme_class, &package_url, slim_nil) ;
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURLAttribute] URLString_MakeEscapedAbsURL Error"));
		goto exit_2;
	}
	if (iself->fBase.fPackageURL != slim_nil) {
		TURLString_Delete(iself->fBase.fPackageURL);
	}
	iself->fBase.fPackageURL = package_url; 
	if (iself->fBase.fPackageURL == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetPackageURLAttribute] No memory(URLString_NewSS)"));
		ret = SLIM_E_NOMEM;
		goto exit_2;
	}	
	ret = SLIM_E_OK;

exit_2:
	TWMVolatileAppData_Unlock(self);	
	URLSchemeInfo_Finalize(&scheme_class);
exit_1:	
	
	TDataArena_Finalize(&data_arena);
exit_0:
	 
	
	return ret;
}
static slim_int TWMVolatileAppData_SetMemberName(TWMAppData self)
{
	iTWMVolatileAppData *iself;
	slim_char                *attribute;
	slim_int                  ret_code;
	TWMWdf                  *work_wdf;
	
	iself = TWMVolatileAppData_Lock(self);
	
	/* get wdf data */
	if (iself->fBase.fWDF.fBuffer == slim_nil) {
		work_wdf = &iself->fBase.fManifest;
	} else {
		work_wdf = &iself->fBase.fWDF;
	}
	/*widget name*/
	ret_code = TWMWdf_Get(work_wdf, WM_TAG_WIDGET_WIDGETNAME, 0, &attribute);
	if (ret_code < 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] Non Attribute(%d)", WM_TAG_WIDGET_WIDGETNAME));
	} else {
		if (iself->fBase.fSuiteName != slim_nil) {
			TString_Delete(iself->fBase.fSuiteName);
			iself->fBase.fSuiteName = slim_nil;
		}
		ret_code = TWMAppData_SetName(self, attribute, ret_code);
		if (ret_code == SLIM_E_INVAL) {
			WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] TWMAppData_SetName return code(%d)", ret_code));
		} else if (ret_code != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetMemberName] TWMAppData_SetName return code(%d)", ret_code));
			SLIM_ASSERT(ret_code == SLIM_E_NOMEM);
			goto exit_0;
		}
	}
	/*alias name*/
	ret_code = TWMWdf_Get(work_wdf, WM_TAG_WIDGET_WIDGETNAME, 0, &attribute);
	if (ret_code < 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] Non Attribute(%d)", WM_TAG_WIDGET_WIDGETNAME));
	} else {
		if (iself->fBase.fAliasName != slim_nil) {
			TString_Delete(iself->fBase.fAliasName);
			iself->fBase.fAliasName = slim_nil;
		}
		ret_code = TWMAppData_SetAliasName(self, attribute, ret_code);
		if (ret_code == SLIM_E_INVAL) {
			WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] TWMAppData_SetAliasName return code(%d)", ret_code));
		} else if (ret_code != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetMemberName] TWMAppData_SetAliasName return code(%d)", ret_code));
			SLIM_ASSERT(ret_code == SLIM_E_NOMEM);
			goto exit_0;
		}
	}
	/*widget id name*/
	ret_code = TWMWdf_Get(work_wdf, WM_TAG_WIDGET_ID_NAME, 0, &attribute);
	if (ret_code <= 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] Non Attribute(%d)", WM_TAG_WIDGET_ID_NAME));
	} else {
		if (iself->fBase.fIDName != slim_nil) {
			TString_Delete(iself->fBase.fIDName);
			iself->fBase.fIDName = slim_nil;
		}
		ret_code = TWMAppData_SetIDName(self, attribute, ret_code);
		if (ret_code == SLIM_E_INVAL) {
			WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] TWMAppData_SetIDName return code(%d)", ret_code));
		} else if (ret_code != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetMemberName] TWMAppData_SetIDName return code(%d)", ret_code));
			ret_code = SLIM_E_NOMEM;
			goto exit_0;
		}
	}
	/*widget id version*/
	ret_code = TWMWdf_Get(work_wdf, WM_TAG_WIDGET_ID_VERSION, 0, &attribute);
	if (ret_code < 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_SetMemberName] Non Attribute(%d)", WM_TAG_WIDGET_ID_VERSION));
		ret_code = SLIM_E_OK;
	} else {
		if (iself->fBase.fVersion.fVersionStr != slim_nil) {
			TString_Delete(iself->fBase.fVersion.fVersionStr);
			iself->fBase.fVersion.fVersionStr = slim_nil;
		}
		ret_code = TWMAppData_SetVersion(self, attribute, ret_code);
		if (ret_code == SLIM_E_INVAL) {
			ret_code = SLIM_E_OK; /* Force to upgrade when it's invalid version format */
		} else if (ret_code != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMVolatileAppData_SetMemberName] TWMAppData_SetVersion return code(%d)", ret_code));
			ret_code = SLIM_E_NOMEM;
		}
	}
	
exit_0:
	TWMVolatileAppData_Unlock(self);
	return ret_code;
}

static slim_int TWMVolatileAppData_ComparisonOfAttribute(TWMAppData self, slim_int in_tag, slim_int in_index)
{
	iTWMVolatileAppData *iself;
	slim_byte *wdf_attr;
	slim_byte *mani_attr;
	slim_int wdf_attr_len;
	slim_int mani_attr_len;
	slim_int ret;
	slim_bool ret_bool;
	
	SLIM_ASSERT(self != slim_nil);

	iself = TWMVolatileAppData_Lock(self);
	
	ret = TWMWdf_Get(&iself->fBase.fManifest, in_tag, in_index, &wdf_attr);
	if (ret < 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_ComparisonOfAttribute] Non Attribute(%d, %d) in manifest", in_tag, in_index));
		ret = WM_COMPARISON_INVALID_PACKAGE;
		goto exit_0;
	}
	wdf_attr_len = ret;
	slim_ss_zapwhite(&wdf_attr, &wdf_attr_len);
	
	ret = TWMWdf_Get(&iself->fBase.fWDF, in_tag, in_index, &mani_attr);
	if (ret < 0) {
		WM_DP(("[appdata] INFO: [TWMVolatileAppData_ComparisonOfAttribute] Non Attribute(%d, %d) in ADF", in_tag, in_index));
		ret = WM_COMPARISON_INVALID_DESCRIPTOR;
		goto exit_0;
	}
	mani_attr_len = ret;
	slim_ss_zapwhite(&mani_attr, &mani_attr_len);
	
	ret_bool = slim_ss_streq_ss(wdf_attr, wdf_attr_len, mani_attr, mani_attr_len);
	if (ret_bool == slim_false) {
		WM_DP(("[appdata] ERR: [TWMVolatileAppData_ComparisonOfAttribute] wdf_attr code(%.*s) wdf_attr_len size(%d) mani_attr code(%.*s) mani_attr_len size(%d)", wdf_attr_len, wdf_attr, wdf_attr_len, mani_attr_len, mani_attr, mani_attr_len));
		ret = WM_COMPARISON_ATTRIBUTE_MISMATCH;
		goto exit_0;
	}
	
	ret = WM_COMPARISON_AM_SAME;
	
exit_0:
	TWMVolatileAppData_Unlock(self);
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef WM_TEST
#include <unittest/libwidgetmgrtest/wm_volatileappdata_test.c>
#endif /* WM_TEST */

