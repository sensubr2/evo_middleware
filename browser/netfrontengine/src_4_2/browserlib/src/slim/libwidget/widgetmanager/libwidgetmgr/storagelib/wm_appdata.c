/*
 * wm_appdata.c
 * Copyright (C) 2006-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_volatileappdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_wdf_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* static functions */
static slim_bool TWMAppData_IsSomethingSetCommonAppInfo(TWMAppData self);
static slim_bool TWMAppData_IsSomethingSetOtherAppInfo(TWMAppData self);
static slim_bool WMAppData_IsCorrectMadbuffer(slim_byte *in_data, slim_int in_data_len);
static  void TWMAppAttributeInfo_Delete(TSpecList *inout_app_info);
/* Macro definition */
#define WM_META_INFO_MANIFEST SLIM_T("config.xml")
#define WM_META_INFO_MANIFEST_LEN (10)
#define WM_IS_ATTR_TAG_UNJUST(tag) \
	((tag) <= WM_TAG_UNKNOWN && (tag) >= WM_TAGS)

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#define WM_MADDATA_FORMAT_VERSIONED_MASK (0x80000000)
#define WM_MADDATA_FORMAT_VERSIONED_MASK_OFFSET (31)
#define WM_MADDATA_FORMAT_VERSIONED_PEEK(val) (((val) & WM_MADDATA_FORMAT_VERSIONED_MASK) >> WM_MADDATA_FORMAT_VERSIONED_MASK_OFFSET == 1 ? slim_true : slim_false)
#define WM_MADDATA_FORMAT_VERSIONED(val) (((val) << WM_MADDATA_FORMAT_VERSIONED_MASK_OFFSET) & WM_MADDATA_FORMAT_VERSIONED_MASK)
#define WM_MADDATA_FORMAT_VERSION_MASK (0x7f000000)
#define WM_MADDATA_FORMAT_VERSION_MASK_OFFSET (24)
#define WM_MADDATA_FORMAT_VERSION_PEEK(val) (((val) & WM_MADDATA_FORMAT_VERSION_MASK) >> WM_MADDATA_FORMAT_VERSION_MASK_OFFSET)
#define WM_MADDATA_FORMAT_VERSION(val) (((val) << WM_MADDATA_FORMAT_VERSION_MASK_OFFSET) & WM_MADDATA_FORMAT_VERSION_MASK)
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

/**
 * @brief Creates an instance of TWMAppData(TWMVolatileAppData)
 *
 * @return !slim_nil: Instance of TWMAppData(TWMVolatileAppData)
 *         slim_nil : No memory
 */
WM_API TWMAppData
WMAppData_New(void)
{
	TWMAppData self;
	slim_int ret;
	
	/* create instance */
	self = (TWMAppData)wm_handle_alloc(sizeof(iTWMVolatileAppData));
	if (self == slim_nil) {
		WM_DP(("[appdata] ERR: [WMAppData_New] No memory(wm_handle_alloc)"));
		goto failure_0;
	}
	
	/* initialize instance */
	ret = TWMAppData_Initialize(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [WMAppData_New] TWMAppData_Initialize return code(%d)", ret));
		goto failure_1;
	}
	TWMVolatileAppData_Initialize((TWMVolatileAppData)self);
	
	return self;
	
failure_1:
	wm_handle_free((slim_handle)self);
failure_0:
	return slim_nil;
}

/**
 * @brief Deletes an instance of TWMAppData
 *
 * @param[inout] self  Instance of TWMAppData
 */
WM_API void 
TWMAppData_Delete(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataDeleteProc delete_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	SLIM_ASSERT(iself->fRefCount == 0);
	delete_proc = iself->fAppDataClass.fDelete;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(delete_proc != slim_nil);
	delete_proc(self);
	
	TWMAppData_Finalize(self);
	
	wm_handle_free((slim_handle)self);
}

/**
 * @brief Sets name of Package Suite
 *
 * @param[in] self         Instance of TWMAppData
 * @param[in] in_name      Name of Package Suite
 * @param[in] in_name_len  Length of Package Suite name
 *
 * @return SLIM_E_OK                    : If setting of Package Suite name succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If name of Package Suite is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If Package Suite name is already set or TWMAppData on a storage
 */
WM_API slim_int
TWMAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	TString suite_name;
	iTWMAppData *iself;
	slim_int ret;
	TWMAppDataSetNameProc set_name_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	suite_name = iself->fSuiteName;
	set_name_proc = iself->fAppDataClass.fSetName;
	TWMAppData_Unlocate(self);
	
	if (suite_name != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetName] Suite Name basics are sets "));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	SLIM_ASSERT(set_name_proc != slim_nil);
	ret = set_name_proc(self, in_name, in_name_len);
	
escape_0:
	return ret;
}

/**
 * @brief Gets name of widget
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return !slim_nil: Name of widget
 *         slim_nil : If Name of widget is not set
 */
WM_API TString
TWMAppData_Name(TWMAppData self)
{
	iTWMAppData *iself;
	TString suite_name;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	suite_name = iself->fSuiteName;
	TWMAppData_Unlocate(self);
	
	return suite_name;
}
/**
 * @brief Sets alias name of Package Suite
 *
 * @param[in] self         Instance of TWMAppData
 * @param[in] in_name    alias  Name of Package Suite
 * @param[in] in_name_len  Length of Package Suite name
 *
 * @return SLIM_E_OK                    : If setting of Package Suite name succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If name of Package Suite is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If Package Suite name is already set or TWMAppData on a storage
 */
WM_API slim_int
TWMAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	iTWMAppData *iself;
	slim_int ret;
	TWMAppDataSetAliasNameProc set_name_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	set_name_proc = iself->fAppDataClass.fSetAliasName;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(set_name_proc != slim_nil);
	ret = set_name_proc(self, in_name, in_name_len);
	
	return ret;
}

/**
 * @brief Gets alias name of widget
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return !slim_nil: Name of widget
 *         slim_nil : If Name of widget is not set
 */
WM_API TString
TWMAppData_AliasName(TWMAppData self)
{
	iTWMAppData *iself;
	TString suite_name;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	suite_name = iself->fAliasName;
	TWMAppData_Unlocate(self);
	
	return suite_name;
}

/**
 * @brief Sets ID name of Package Suite
 *
 * @param[in] self         Instance of TWMAppData
 * @param[in] in_name     ID Name of Package Suite
 * @param[in] in_name_len  Length of Package ID name
 *
 * @return SLIM_E_OK                    : If setting of Package Suite name succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If name of Package Suite is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If Package Suite name is already set or TWMAppData on a storage
 */
WM_API slim_int 
TWMAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	TString id_name;
	iTWMAppData *iself;
	slim_int ret;
	TWMAppDataSetIDNameProc set_name_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	id_name = iself->fIDName;
	set_name_proc = iself->fAppDataClass.fSetIDName;
	TWMAppData_Unlocate(self);
	if (id_name != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetIDName] ID Name basics are sets "));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	SLIM_ASSERT(set_name_proc != slim_nil);
	ret = set_name_proc(self, in_name, in_name_len);
escape_0:	
	return ret;
}

WM_PROTECTED TString 
TWMAppData_IDInternalName(TWMAppData self)
{
	iTWMAppData *iself;
	TString id_name;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	id_name = iself->fIDName;
	TWMAppData_Unlocate(self);
	
	return id_name;
}


/**
 * @brief Gets alias name of widget
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return !slim_nil: Name of widget
 *         slim_nil : If Name of widget is not set
 */
WM_API TString 
TWMAppData_IDName(TWMAppData self)
{
	TString id_name;
	slim_char *str;
	slim_bool ok;

	SLIM_ASSERT(self != slim_nil);
	
	id_name = TWMAppData_IDInternalName(self);
	if (id_name == slim_nil) {
		return slim_nil;
	}

	str = TString_Locate(id_name);
	ok = slim_ss_streq_ss(str, WIDGET_IDNAME_UNNAMED_PREFIX_LEN, WIDGET_IDNAME_UNNAMED_PREFIX, WIDGET_IDNAME_UNNAMED_PREFIX_LEN);
	TString_Unlocate(id_name);
	if (ok) {
		return slim_nil;
	}

	return id_name;
}


/**
 * @brief Sets version
 *
 * @param[in] self            Instance of TWMAppData
 * @param[in] in_version      version
 * @param[in] in_version_len  Length of version
 *
 * @return SLIM_E_OK                    : If setting of version succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If version is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If version is already set or TWMAppData on a storage
 */
WM_API slim_int
TWMAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len)
{
	TString version;
	iTWMAppData *iself;
	slim_int ret;
	TWMAppDataSetVersionProc set_version_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	version = iself->fVersion.fVersionStr;
	set_version_proc = iself->fAppDataClass.fSetVersion;
	TWMAppData_Unlocate(self);
	
	if (version != slim_nil) {
		WM_DP(("[appdata] ERR : Version basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	SLIM_ASSERT(set_version_proc != slim_nil);
	ret = set_version_proc(self, in_version, in_version_len);
	
escape_0:
	return ret;
}

/**
 * @brief Gets version
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return !slim_nil: Version string
 *         slim_nil : If version is not set
 */
WM_API TString
TWMAppData_Version(TWMAppData self)
{
	iTWMAppData *iself;
	TString version_str;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	version_str = iself->fVersion.fVersionStr;
	TWMAppData_Unlocate(self);
	
	return version_str;
}

/**
 * @brief Sets type of user
 *
 * @param[in] self            Instance of TWMAppData
 * @param[in] in_version      version
 * @param[in] in_version_len  Length of version
 *
 * @return SLIM_E_OK             : If setting of type of user succeed
 *         SLIM_E_INVAL          : If type of user is invalid
 *         SLIM_WM_E_FILEIO: File I/O error
 */
WM_API slim_int
TWMAppData_SetUserType(TWMAppData self, slim_int in_type)
{
	iTWMAppData *iself;
	TWMAppDataSetUserTypeProc set_user_type_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_type <= 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserType] in_type code(%d)", in_type));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Locate(self);
	set_user_type_proc = iself->fAppDataClass.fSetUserType;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(set_user_type_proc != slim_nil);
	ret = set_user_type_proc(self, in_type);
	
escape_0:
	return ret;
}
 
/**
 * @brief Gets type of user
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return 0<: Type of user
 *         0 : If type of user is not set
 */
WM_API slim_int
TWMAppData_UserType(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int user_type;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	user_type = iself->fUserType;
	TWMAppData_Unlocate(self);
	
	return user_type;
}

/**
 * @brief Set WDF data
 *
 * @param[in] self       Instance of TWMAppData
 * @param[in] in_wdf     WDF Data
 * @param[in] in_wdf_len WDF Data Length
 * @param[in] in_charset Character Code
 *
 * @return SLIM_E_OK                                 : If loading wdf succeed
 *         SLIM_E_NOMEM                              : No memory
 *         SLIM_E_INVAL                              : Format check error
 *         SLIM_WM_E_ILLEGAL_STATE             : State invalid 
 *         SLIM_WM_E_INVALID_DESCRIPTOR        : WDF error
 *         SLIM_WM_E_PUSH_REGISTRATION_FAILURE : Push Check Error
 */
WM_API slim_int
TWMAppData_SetWDF(TWMAppData self, slim_byte *in_wdf, slim_int in_wdf_len, slim_int in_charset)
{
	iTWMAppData *iself;
	TWMAppDataSetWDFProc set_wdf_proc;
	slim_byte *wdf_buf;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	wdf_buf = iself->fWDF.fBuffer;
	set_wdf_proc = iself->fAppDataClass.fSetWDF;
	TWMAppData_Unlocate(self);
	
	if (wdf_buf != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetWDF] WDF basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
	} else {
		SLIM_ASSERT(set_wdf_proc != slim_nil);
		ret = set_wdf_proc(self, in_wdf, in_wdf_len, in_charset);
	}
	
	return ret;
}
/**
 * @brief Load WDF data
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return SLIM_E_OK             : If loading wdf succeed
 *         SLIM_E_NOMEM          : No memory
 *         SLIM_E_NOTFOUND       : If WDF is not saved
 *         SLIM_WM_E_FILEIO: File I/O error
 */
WM_API slim_int
TWMAppData_LoadWDF(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataLoadWDFProc load_wdf_proc;
	slim_byte *wdf_buf;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	wdf_buf = iself->fWDF.fBuffer;
	load_wdf_proc = iself->fAppDataClass.fLoadWDF;
	TWMAppData_Unlocate(self);
	
	if (wdf_buf != slim_nil) {
		WM_DP(("[appdata] INFO: [TWMAppData_LoadWDF] WDF basics are sets" ));
		ret = SLIM_E_OK;
	} else {
		SLIM_ASSERT(load_wdf_proc != slim_nil);
		ret = load_wdf_proc(self);
	}
	
	return ret;
}

/**
 * @brief Gets WDF data
 *
 * @param[in] self  Instance of TWMAppData
 * @param[out] out_wdf  WDF data
 *
 * @return 0<=: Size of WDF
 *         -1 : If WDF is not loaded
 */
WM_API slim_int
TWMAppData_WDF(TWMAppData self, slim_byte **out_wdf)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	ret = iself->fWDF.fContentLen;
	if (out_wdf != slim_nil) {
		*out_wdf = iself->fWDF.fBuffer;
		if (*out_wdf == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMAppData_WDF] WDF file are not set"));
			ret = -1;
		}
	}
	TWMAppData_Unlocate(self);
	
	return ret;
}

/**
 * @brief Tidy data about WDF
 *
 * @param[inout] self  Instance of TWMAppData
 *
 */
WM_API void
TWMAppData_TidyWDF(TWMAppData self)
{
	iTWMAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	
	/* delete wdf data */
	if (iself->fWDF.fBuffer != slim_nil) {
		wm_memory_free(iself->fWDF.fBuffer);
		TWMAppAttributeInfo_Delete(&(iself->fWDF.fAttributeList));
		iself->fWDF.fBuffer = slim_nil;
		iself->fWDF.fContentLen = 0;
	}
	
	TWMAppData_Unlock(self);
}

/**
 * @brief Sets WDF URL
 *
 * @param[inout] self    Instance of TWMAppData
 * @param[in]    in_url  WDF URL
 *
 * @return SLIM_E_OK                    : If setting WDF URL succeed
 *         SLIM_WM_E_ILLEGAL_STATE: If WDF URL is already set or TWMAppData on a storage
 *         SLIM_E_NOMEM                 : No memory
 */
WM_API slim_int
TWMAppData_SetWDFURL(TWMAppData self, TURLString in_url)
{
	iTWMAppData *iself;
	TWMAppDataSetWDFURLProc set_wdf_url_proc;
	TURLString url;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	set_wdf_url_proc = iself->fAppDataClass.fSetWDFURL;
	url = iself->fWDFURL;
	TWMAppData_Unlocate(self);
	
	if (url != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetWDFURL] URL basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto exit_0;
	}
	SLIM_ASSERT(set_wdf_url_proc != slim_nil);
	ret = set_wdf_url_proc(self, in_url);
	
exit_0:
	return ret;
}

/**
 * @brief Gets WDF URL
 *
 * @param[inout] self  Instance of TWMAppData
 *
 * @return !slim_nil: WDF URL
 *         slim_nil : If WDF URL is not set
 */
WM_API TURLString
TWMAppData_WDFURL(TWMAppData self)
{
	TURLString wdf_url;
	iTWMAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	wdf_url = iself->fWDFURL;
	TWMAppData_Unlocate(self);
	
	return wdf_url;
}

/**
 * @brief Set JAR data
 *
 * @param[in] self       Instance of TWMAppData
 * @param[in] in_package     Package Data
 * @param[in] in_package_len Package Data Length
 * @param[in] in_charset Character Code
 *
 * @return SLIM_E_OK                                 : If loading wdf succeed
 *         SLIM_E_NOMEM                              : No memory
 *         SLIM_E_INVAL                              : Format check error
 *         SLIM_WM_E_ILLEGAL_STATE             : State invalid 
 *         SLIM_WM_E_INVALID_Package               : Manifest error
 *         SLIM_WM_E_PUSH_REGISTRATION_FAILURE : Push Check Error
 */

WM_API slim_int
TWMAppData_SetPackage(TWMAppData self, slim_vhandle in_package_h, slim_int in_package_len, slim_int in_charset)
{
	iTWMAppData *iself;
	TWMAppDataSetPackageProc set_package_proc;
	slim_vhandle package_handle;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	package_handle = iself->fPackage.fHandle;
	set_package_proc = iself->fAppDataClass.fSetPackage;
	TWMAppData_Unlocate(self);
	
	if (package_handle != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetPackage] Package basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
	} else {
		SLIM_ASSERT(set_package_proc != slim_nil);
		ret = set_package_proc(self, in_package_h, in_package_len, in_charset);
	}
	
	return ret;
}

/**
 * @brief Load Package data
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return SLIM_E_OK             : If loading package succeed
 *         SLIM_E_NOMEM          : No memory
 *         SLIM_E_NOTFOUND       : If Package is not saved
 *         SLIM_WM_E_FILEIO: File I/O error
 *
 */
WM_API slim_int
TWMAppData_LoadPackage(TWMAppData self)
{
	iTWMAppData	*iself;
	TWMAppDataLoadPackageProc load_package_proc;
	slim_vhandle package_handle;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	package_handle = iself->fPackage.fHandle;
	load_package_proc = iself->fAppDataClass.fLoadPackage;
	TWMAppData_Unlocate(self);
	
	if (package_handle != slim_nil) {
		WM_DP(("[appdata] INFO: [TWMAppData_LoadPackage] Package basics are sets"));
		ret = SLIM_E_OK;
	} else {
		SLIM_ASSERT(load_package_proc != slim_nil);
		ret = load_package_proc(self);
	}
	
	return ret;
}

/**
 * @brief Gets Package data
 *
 * @param[in]  self     Instance of TWMAppData
 * @param[out] out_package  Package data
 *
 * @return 0<=: Size of Package
 *         -1 : If Package is not loaded
 */
WM_API slim_int
TWMAppData_Package(TWMAppData self, slim_vhandle *out_package)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	ret = iself->fPackage.fSize;
	if (out_package != slim_nil) {
		*out_package = iself->fPackage.fHandle;
		if (*out_package == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMAppData_Package] Package are not set"));
			ret = -1;
		}
	}
	TWMAppData_Unlocate(self);
	
	return ret;
}

/**
 * @brief Tidy data about Package
 *
 * @param[inout] self  Instance of TWMAppData
 *
 */
WM_API void
TWMAppData_TidyPackage(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataTidyPackageProc tidy_package_proc;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	tidy_package_proc = iself->fAppDataClass.fTidyPackage;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(tidy_package_proc != slim_nil);
	tidy_package_proc(self);
	
	iself = TWMAppData_Lock(self);
	if (iself->fManifest.fBuffer != slim_nil) {
		wm_memory_free(iself->fManifest.fBuffer);
		TWMAppAttributeInfo_Delete(&(iself->fManifest.fAttributeList));
		iself->fManifest.fBuffer = slim_nil;
		iself->fManifest.fContentLen = 0;
	}
	TWMAppData_Unlock(self);
}

/**
 * @brief Sets Package URL
 *
 * @param[inout] self    Instance of TWMAppData
 * @param[in]    in_url  Package URL
 *
 * @return SLIM_E_OK                    : If setting Package URL succeed
 *         SLIM_WM_E_ILLEGAL_STATE: If Package URL is already set or TWMAppData on a storage
 *         SLIM_E_NOMEM                 : No memory
 */
WM_API slim_int
TWMAppData_SetPackageURL(TWMAppData self, TURLString in_url)
{
	iTWMAppData *iself;
	TWMAppDataSetPackageURLProc set_package_url_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);

	if (in_url == slim_nil) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	
	iself = TWMAppData_Locate(self);
	set_package_url_proc = iself->fAppDataClass.fSetPackageURL;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(set_package_url_proc != slim_nil);
	ret = set_package_url_proc(self, in_url);
	
exit_0:
	return ret;
}

/**
 * @brief Gets Package URL
 *
 * @param[inout] self  Instance of TWMAppData
 *
 * @return !slim_nil: Package URL
 *         slim_nil : If Package URL is not set
 */
WM_API TURLString
TWMAppData_PackageURL(TWMAppData self)
{
	TURLString package_url;
	iTWMAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	package_url = iself->fPackageURL;
	TWMAppData_Unlocate(self);
	
	return package_url;
}

/**
 * @ Gets attribute
 *
 * @param[in]  self           Instance of TWMAppData
 * @param[in]  in_tag         Attribute tag
 * @param[out] out_attribute  Attribute string
 *
 * @return 0>=                          : Size of Attribute
 *         SLIM_E_NOTFOUND              : If attribute is not found
 *         SLIM_E_INVAL                 : If attribute tag is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 **/
WM_API slim_int
TWMAppData_AttributeString(TWMAppData self, slim_int in_tag, slim_char **out_attribute)
{
	return TWMAppData_AttributeString_M(self, in_tag, 0, out_attribute);
}

/**
 * @ Gets attribute
 *
 * @param[in]  self           Instance of TWMAppData
 * @param[in]  in_tag         Attribute tag
 * @param[in]  in_index       >= 0
 * @param[out] out_attribute  Attribute string
 *
 * @return 0>=                          : Size of Attribute
 *         SLIM_E_NOTFOUND              : If attribute is not found
 *         SLIM_E_INVAL                 : If attribute tag or index is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 **/
WM_API slim_int
TWMAppData_AttributeString_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_char **out_attribute)
{
	iTWMAppData *iself;
	slim_int ret = 0;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	
	if (WM_IS_ATTR_TAG_UNJUST(in_tag)) {
		WM_DP(("[appdata] ERR: [TWMAppData_AttributeString] in_tag basics are sets in_tag code(%d)", in_tag));
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	
	if (iself->fWDF.fBuffer == slim_nil && iself->fManifest.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_AttributeString] WDF file and Manifest are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	if (iself->fManifest.fBuffer != slim_nil) {
		ret = TWMWdf_Get(&iself->fManifest, in_tag, in_index, out_attribute);
		if (ret >= 0) {
			goto exit_0;
		}
	}
	
	if (iself->fWDF.fBuffer != slim_nil) {
		ret = TWMWdf_Get(&iself->fWDF, in_tag, in_index, out_attribute);
	}	

	if (ret < 0) {
		WM_DP(("[appdata] INFO: [TWMAppData_AttributeString] No Attribute tag code(%d)", in_tag));
	}
exit_0:
	TWMAppData_Unlock(self);
	return ret;
}

/**
 * Gets an integer value of an attribute specified by in_tag
 *
 * @param       self         TWMAppData instance
 * @param[in]   in_tag       WM_TAG_XXX
 * @param[out]  out_integer  Integer value of the attribute
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  No attribute
 * @retval  SLIM_E_INVAL     Invalid attribute value
 */
WM_API slim_int
TWMAppData_AttributeInteger(TWMAppData self, slim_int in_tag, slim_int *out_integer)
{
	return TWMAppData_AttributeInteger_M(self, in_tag, 0, out_integer);
}

/**
 * Gets an integer value of an attribute specified by in_tag and in_index
 *
 * @param       self         TWMAppData instance
 * @param[in]   in_tag       WM_TAG_XXX
 * @param[in]   in_index     >= 0
 * @param[out]  out_integer  Integer value of the attribute
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  No attribute or index
 * @retval  SLIM_E_INVAL     Invalid attribute value or index
 */
WM_API slim_int
TWMAppData_AttributeInteger_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_int *out_integer)
{
	slim_char *str;
	slim_int result, rest, integer;

	SLIM_ASSERT(out_integer != slim_nil);

	*out_integer = 0;

	result = TWMAppData_AttributeString_M(self, in_tag, in_index, &str);
	if (result < 0) {
		return result;
	}
	if (result == 0) {
		return SLIM_E_INVAL;
	}

	integer = slim_ss_atoi(str, result, slim_nil, &rest);
	if (rest != 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_AttributeInteger] not integer value (%d)", in_tag));
		return SLIM_E_INVAL;
	}

	*out_integer = integer;

	return SLIM_E_OK;
}

/**
 * Gets an boolean value of an attribute specified by in_tag
 *
 * @param       self         TWMAppData instance
 * @param[in]   in_tag       WM_TAG_XXX
 * @param[out]  out_boolean  Boolean value of the attribute
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  No attribute
 * @retval  SLIM_E_INVAL     Invalid attribute value
 */
WM_API slim_int
TWMAppData_AttributeBoolean(TWMAppData self, slim_int in_tag, slim_bool *out_boolean)
{
	return TWMAppData_AttributeBoolean_M(self, in_tag, 0, out_boolean);
}

/**
 * Gets an boolean value of an attribute specified by in_tag and in_index
 *
 * @param       self         TWMAppData instance
 * @param[in]   in_tag       WM_TAG_XXX
 * @param[in]   in_index     >= 0
 * @param[out]  out_boolean  Boolean value of the attribute
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  No attribute or index
 * @retval  SLIM_E_INVAL     Invalid attribute value or index
 */
WM_API slim_int
TWMAppData_AttributeBoolean_M(TWMAppData self, slim_int in_tag, slim_int in_index, slim_bool *out_boolean)
{
	slim_char *str;
	slim_int result;

	SLIM_ASSERT(out_boolean != slim_nil);

	result = TWMAppData_AttributeString_M(self, in_tag, in_index, &str);
	if (result < 0) {
		return result;
	}
	if (result == 0) {
		return SLIM_E_INVAL;
	}

	if (slim_strcmp(str, SLIM_T("1")) == 0) {
		*out_boolean = slim_true;
	} else if (slim_strcmp(str, SLIM_T("0")) == 0) {
		*out_boolean = slim_false;
	} else {
		WM_DP(("[appdata] ERR: [TWMAppData_AttributeBoolean] not boolean value (%d)", in_tag));
		return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

/**
 * @ Gets Package-Certificate-<n>-<m> Attribute
 *
 * @param[in]  self           Instance of TWMAppData
 * @param[in]  in_num         <n>
 * @param[in]  in_index       <m>
 * @param[out] out_attribute  Attribute string
 *
 * @return 0>=                          : Size of Attribute
 *         SLIM_E_NOTFOUND              : If attribute is not found
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 **/
WM_API slim_int
TWMAppData_AttributeStringCertificate_M(TWMAppData self, slim_int in_index, slim_char **out_attribute)
{
	iTWMAppData *iself;
	slim_int ret = 0;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMAppData_Lock(self);

	if (iself->fWDF.fBuffer == slim_nil && iself->fManifest.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_AttributeStringCertificate_M] WDF file and Manifest are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}

	if (iself->fManifest.fBuffer != slim_nil) {
		ret = TWMWdf_Get(&iself->fManifest, WM_TAG_WIDGET_SECURITY_CERTIFICATE, in_index, out_attribute);
		if (ret >= 0) {
			goto escape_0;	/* get of attribute succeeded */
		}
	}

	if (iself->fWDF.fBuffer != slim_nil) {
		ret = TWMWdf_Get(&iself->fWDF, WM_TAG_WIDGET_SECURITY_CERTIFICATE, in_index, out_attribute);
	}

	if (ret < 0) {
		WM_DP(("[appdata] INFO: [TWMAppData_AttributeStringCertificate_M] No Attribute certificate[%d]", in_index));
	}

escape_0:
	TWMAppData_Unlock(self);
	return ret;
}



/**
 * @brief Gets chain certificate
 *
 * @param[in]  self           Instance of TWMAppData
 * @param[in]  in_num         Number of Package-Cretificate
 * @param[out] out_cert_list  Chain certificate 
 *
 * @return SLIM_E_OK                    : If getting of chain certificate succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If input value is invalid
 *         SLIM_E_NOTFOUND              : If certificate in WDF is not found
 *         SLIM_WM_E_ILLEGAL_STATE: If WDF is not saved
 */
WM_API slim_int
TWMAppData_CreateCertList(TWMAppData self, TCertList *out_cert_list)
{
	iTWMAppData *iself;
	slim_int ret;
	slim_int i;
	slim_int cert_size;
	slim_int decode_cert_size;
	slim_char *cert;
	slim_char *decode_cert;
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	slim_bool use_signature;

	use_signature = slim_false;
#endif

	SLIM_ASSERT(self != slim_nil);

	if (out_cert_list == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] Argument invalid out_cert_list is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	iself = TWMAppData_Lock(self);

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
	if (iself->fWDF.fBuffer == slim_nil) {
		use_signature = slim_true;
	}
	if (iself->fManifest.fBuffer == slim_nil && use_signature) {
#else
	if (iself->fWDF.fBuffer == slim_nil) {
#endif
		WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] WDF file and Manifest are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_1;
	}

	/* create cert list */
	*out_cert_list = CertList_New(SLIM_CERTLIST_TYPE_SERVER);
	if (*out_cert_list == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] No memory (CertList_New)"));
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}

	/* loop for certificate chain */
	for (i = 0; ; i++) {
		/* get certificate */
		cert_size = TWMAppData_AttributeStringCertificate_M(self, i, &cert);
		if (cert_size < 0) {
			break;
		}
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
		if (use_signature) {
			if (TCertList_AppendSS(*out_cert_list, cert, cert_size, 0) < 0) {
				WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] No memory(TCertList_AppendSS)"));
				ret = SLIM_E_NOMEM;
				goto escape_2;
			}
		} else {
#endif
			/* get only base64-decode size */
			decode_cert_size = slim_base64_decode(cert, cert_size, slim_nil, 0, SLIM_T(""), slim_nil);
			if (decode_cert_size <= 0) {
				WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] Decode Error : cert code(%.*s) cert size(%d)", cert_size, cert, cert_size));
				ret = SLIM_E_NOTFOUND;
				goto escape_2;
			}
			decode_cert = wm_memory_alloc(decode_cert_size);
			if (decode_cert == slim_nil) {
				WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] No memory(wm_memory_alloc)"));
				ret = SLIM_E_NOMEM;
				goto escape_2;
			}
			/* base64-decode certificate */
			decode_cert_size = slim_base64_decode(cert, cert_size, decode_cert, decode_cert_size,
				SLIM_T(""), slim_nil);
			SLIM_ASSERT(decode_cert_size > 0);
			if (TCertList_AppendSS(*out_cert_list, decode_cert, decode_cert_size, 0) < 0) {
				WM_DP(("[appdata] ERR: [TWMAppData_CreateCertList] No memory(TCertList_AppendSS)"));
				wm_memory_free(decode_cert);
				ret = SLIM_E_NOMEM;
				goto escape_2;
			}
			wm_memory_free(decode_cert);
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
		}
#endif
	}
	if (i == 0) {
		ret = SLIM_E_NOTFOUND;
	} else {
		ret = SLIM_E_OK;
	}

escape_2:
	if (ret != SLIM_E_OK) {
		TCertList_Delete(*out_cert_list);
	}
escape_1:
	TWMAppData_Unlock(self);
escape_0:
	return ret;
}

/**
 * @brief Gets signature
 *
 * @param[in]  self              Instance of TWMAppData
 * @param[out] out_signature     Base64-decoded signature
 * @param[in]  in_signature_len  Length of signature
 *
 * @return 0<                           : Length of Base64-decoded signature
 *         SLIM_E_NOTFOUND              : No memory
 *         SLIM_E_INVAL                 : Length of Base64-decoded signature is bigger than length of out_sinagture
 *         SLIM_E_NOTFOUND              : If signature in WDF is not found
 *         SLIM_WM_E_ILLEGAL_STATE: If WDF is not saved
 */
WM_API slim_int
TWMAppData_Signature(TWMAppData self, slim_byte *out_signature, slim_int in_signature_len)
{
	iTWMAppData *iself;
	slim_int ret;
	slim_int signature_size;
	slim_int decode_signature_size;
	slim_char *signature;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fWDF.fBuffer == slim_nil && iself->fManifest.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_Signature] WDF file and Manifest are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	/* get from hash with "Package-Jar-RSA-SHA1" as a key */
	signature_size = TWMAppData_AttributeString(self, WM_TAG_WIDGET_SECURITY_SIGNATURE,
		&signature);
	if (signature_size < 0) {
		ret = SLIM_E_NOTFOUND;
		goto escape_0;
	}
	
	/* get only base64-decode size */
	decode_signature_size = slim_base64_decode(signature, signature_size, slim_nil, 0, SLIM_T(""),
		slim_nil);
	if (decode_signature_size <= 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_Signature] Decode Error : signature code(%.*s) signature size(%d)", signature_size, signature, signature_size));
		ret = SLIM_E_NOTFOUND;
		goto escape_0;
	}
	
	if (out_signature != slim_nil) {
		if (decode_signature_size > in_signature_len) {
			WM_DP(("[appdata] ERR: [TWMAppData_Signature] Decode Error : decode signature size(%d) in_signature_len(%d)", decode_signature_size, in_signature_len));
			ret = SLIM_E_INVAL;
			goto escape_0;
		}
		/* base64-decode signature */
		decode_signature_size = slim_base64_decode(signature, signature_size, out_signature,
			decode_signature_size, SLIM_T(""), slim_nil);
		SLIM_ASSERT(decode_signature_size > 0 && decode_signature_size <= in_signature_len);
	}
	ret = decode_signature_size;
	
escape_0:
	TWMAppData_Unlock(self);
	return ret;
}

/**
 * @brief Sets trusted info
 *
 * @param[inout]	self		Instance of TWMAppData
 * @param[in]		in_trusted	Trusted info
 * @param[in]		in_sig_type	Signature type
 *
 * @return SLIM_E_OK                    : If setting of trusted info succeed
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 */
WM_API slim_int
TWMAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type)
{
	iTWMAppData *iself;
	TWMAppDataSetTrustedProc set_trusted_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWMAppData_Locate(self);
	set_trusted_proc = iself->fAppDataClass.fSetTrusted;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(set_trusted_proc != slim_nil);
	ret = set_trusted_proc(self, in_trusted, in_sig_type);
	
	return ret;
}

/**
 * @brief Check it whether application is trasted
 *
 * @param[in] self  Instance of TWMAppData
 * @param[in] in_sig_type Signature type
 *
 * @return 0: If application is untrasted
 *         1: If application is trasted
 */
WM_API slim_int
TWMAppData_IsTrusted(TWMAppData self, slim_int in_sig_type)
{
	iTWMAppData *iself;
	slim_int trusted;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWMAppData_Locate(self);
	trusted = iself->fTrusted[in_sig_type];
	TWMAppData_Unlocate(self);
	
	return trusted;
}

/**
 * @brief Sets subscriber ID
 *
 * @param[inout] self   Instance of TWMAppData
 * @param[in]    in_id  subscriber ID
 *
 * @return SLIM_E_OK                    : If setting of subscriber ID succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_INVAL                 : If input value is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If subscriber ID is already set
 */
WM_API slim_int
TWMAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id)
{
	iTWMAppData *iself;
	TWMAppDataSetSubscriberIDProc set_subscriber_id_proc;
	TFixedString subscriber_id;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	subscriber_id = iself->fSubScriberID;
	set_subscriber_id_proc = iself->fAppDataClass.fSetSubscriberID;
	TWMAppData_Unlocate(self);
	
	if (subscriber_id != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetSubscriberID] subscriber_id basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	SLIM_ASSERT(set_subscriber_id_proc != slim_nil);
	ret = set_subscriber_id_proc(self, in_id);
	
escape_0:
	return ret;
}

/**
 * @brief Gets subscriber ID
 *
 * @param[inout] self    Instance of TWMAppData
 * @param[in]    out_id  subscriber ID
 *
 * @return 0<: Length of subscriber ID
 *         0 : If subscriber ID is not set
 */
WM_API slim_int
TWMAppData_SubscriberID(TWMAppData self, TFixedString *out_id)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (out_id == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SubscriberID] Argument invalid out_id is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fSubScriberID == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SubscriberID] Argument invalid iself->fSubScriberID is NULL"));
		*out_id = slim_nil;
		ret = 0;
		goto escape_1;
	}
	*out_id = iself->fSubScriberID;
	ret = TFixedString_Length(iself->fSubScriberID);
	
escape_1:
	TWMAppData_Unlock(self);
escape_0:
	return ret;
}

/**
 * @brief Check Package Suite
 *
 * @param[inout] self    Instance of TWMAppData
 *
 * @return SLIM_E_OK                                 : Check OK
 *         SLIM_E_NOMEM                              : No memory
 *         SLIM_WM_E_ILLEGAL_STATE             : Not Package
 *         SLIM_WM_E_Package_SIZE_MISMATCH         : Not Package size
 *         SLIM_WM_E_ATTRIBUTE_MISMATCH        : Contents of Manifest are different from WDF
 *         SLIM_WM_E_INVALID_Package               : Not Attribute which is necessary for Manifest
 *         SLIM_WM_E_PUSH_REGISTRATION_FAILURE : Push Check Error
 */
WM_API slim_int
TWMAppData_DefaultCheckPackage(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataDefaultCheckPackageProc default_check_midlet_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	default_check_midlet_proc = iself->fAppDataClass.fDefaultCheckPackage;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(default_check_midlet_proc != slim_nil);
	ret = default_check_midlet_proc(self);
	
	return ret;
}

/**
 * @brief Package check details contents
 *
 * @param[inout] self    Instance of TWMAppData
 *
 * @return !slim_nil    : Package check details contents
 *         slim_nil     : TWMAppData_DefaultCheckPackage non-enforcement
 */
WM_API slim_char *
TWMAppData_DefaultCheckPackageResult(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataDefaultCheckPackageResultProc default_check_midlet_result_proc;
	slim_char *ret;

	SLIM_ASSERT(self != slim_nil);
	iself = TWMAppData_Locate(self);
	default_check_midlet_result_proc = iself->fAppDataClass.fDefaultCheckPackageResult;
	TWMAppData_Unlocate(self);

	SLIM_ASSERT(default_check_midlet_result_proc != slim_nil);

	ret = default_check_midlet_result_proc(self);

	return ret;
}

/**
 * @brief Check WDF Suite
 *
 * @param[inout] self    Instance of TWMAppData
 *
 * @return SLIM_E_OK                                 : Check OK
 *         SLIM_E_NOMEM                              : No memory
 *         SLIM_WM_E_ILLEGAL_STATE             : Not Package
 *         SLIM_WM_E_INVALID_DESCRIPTOR        : Not Attribute which is necessary for WDF
 *         SLIM_WM_E_PUSH_REGISTRATION_FAILURE : Push Check Error
 */
WM_API slim_int
TWMAppData_DefaultCheckWDF(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataDefaultCheckWDFProc default_check_wdf_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	default_check_wdf_proc = iself->fAppDataClass.fDefaultCheckWDF;
	TWMAppData_Unlocate(self);

	SLIM_ASSERT(default_check_wdf_proc != slim_nil);
	ret = default_check_wdf_proc(self);
	
	return ret;
}

/**
 * @brief WDF check details contents
 *
 * @param[inout] self    Instance of TWMAppData
 *
 * @return !slim_nil    : WDF check details contents
 *         slim_nil     : TWMAppData_DefaultCheckPackage non-enforcement
 */
WM_API slim_char *
TWMAppData_DefaultCheckWDFResult(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataDefaultCheckWDFResultProc default_check_wdf_result_proc;
	slim_char *ret;

	SLIM_ASSERT(self != slim_nil);
	iself = TWMAppData_Locate(self);
	default_check_wdf_result_proc = iself->fAppDataClass.fDefaultCheckWDFResult;
	TWMAppData_Unlocate(self);

	SLIM_ASSERT(default_check_wdf_result_proc != slim_nil);

	ret = default_check_wdf_result_proc(self);

	return ret;
}

/**
 * @brief Compare MIDP application version
 *
 * @param[in] self            Instance of TWMAppData
 * @param[in] in_org_version  Version of Package Suite before update
 *
 * @return WM_VERSION_NEW         : If self version is newer
 *         WM_VERSION_SAME        : If version is same
 *         WM_VERSION_OLD         : If self version is older
 *         SLIM_E_NOTFOUND              : If attribute is not found
 *         SLIM_E_INVAL                 : If input value is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 */
WM_API slim_int
TWMAppData_CompareVersion(TWMAppData self, slim_char *in_org_version)
{
	iTWMAppData *iself;
	TWMVersion org_ver;
	TWMVersion cmp_ver;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_org_version == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CompareVersion] Argument invalid in_org_version is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	ret = TWMVersion_SetVersion(&org_ver, in_org_version, slim_strlen(in_org_version));
	if (ret != SLIM_E_OK) {
		ret = WM_VERSION_NEW; /* Force to upgrade when it's invalid version format */
		goto escape_0;
	}
	
	iself = TWMAppData_Locate(self);
	cmp_ver = iself->fVersion.fVersionNum;
	TWMAppData_Unlocate(self);
	
	if (cmp_ver.fMajor == -1 && cmp_ver.fMinor == -1 && cmp_ver.fMicro == -1) {
		ret = WM_VERSION_NEW; /* Force to upgrade when it's invalid version format */
	} else if (org_ver.fMajor > cmp_ver.fMajor) {
		ret = WM_VERSION_OLD;
	} else if (org_ver.fMajor < cmp_ver.fMajor) {
		ret = WM_VERSION_NEW;
	} else if (org_ver.fMinor > cmp_ver.fMinor) {
		ret = WM_VERSION_OLD;
	} else if (org_ver.fMinor < cmp_ver.fMinor) {
		ret = WM_VERSION_NEW;
	} else if (org_ver.fMicro > cmp_ver.fMicro) {
		ret = WM_VERSION_OLD;
	} else if (org_ver.fMicro < cmp_ver.fMicro) {
		ret = WM_VERSION_NEW;
	} else {
		ret = WM_VERSION_SAME;
	}
	
escape_0:
	return ret;
}

/**
 * @brief Gets domain ID
 *
 * @param[in] self  Instance of TWMAppData
 * @param[in] in_sig_type Signature type
 *
 * @return 0<: Domain ID
 *         0 : If domain ID is not set
 */
WM_API slim_int
TWMAppData_DomainID(TWMAppData self, slim_int in_sig_type)
{
	iTWMAppData *iself;
	slim_int domain_id;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWMAppData_Locate(self);

	domain_id = iself->fDomainID[in_sig_type];
	
	TWMAppData_Unlocate(self);
	
	return domain_id;
}

/**
 * @brief Sets domain ID
 *
 * @param[in] self			Instance of TWMAppData
 * @param[in] in_domain_id	Domain ID
 * @param[in] in_sig_type	Signature type
 *
 * @return SLIM_E_OK                    : If setting of subscriber ID succeed
 *         SLIM_E_GENERIC               : No memory
 */
WM_API slim_int
TWMAppData_SetDomainID(TWMAppData self, slim_int in_domain_id, slim_int in_sig_type)
{
	iTWMAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	iself = TWMAppData_Locate(self);

	iself->fDomainID[in_sig_type] = in_domain_id;
	
	TWMAppData_Unlocate(self);
	
	return SLIM_E_OK;
}

/**
 * @brief Gets serial ID
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return 0<: Serial ID
 *         0 : If serial ID is not set
 */
WM_API slim_int
TWMAppData_SerialID(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int serial_id;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	serial_id = iself->fSerialID;
	TWMAppData_Unlocate(self);
	
	return serial_id;
}

/**
 * @brief Sets user data proc
 *
 * @param[inout] self                Instance of TWMAppData
 * @param[in]    in_user_data_class  The function that processes user expansion data
 * @param[in]    in_context          context
 *
 * @return SLIM_E_OK                    : If setting of user data proc succeed
 *         SLIM_E_INVAL                 : If function to set is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If state is already set
 */
WM_API slim_int
TWMAppData_SetUserDataProc(TWMAppData self, TWMUserDataProc *in_user_data_class, slim_opaque in_context)
{
	TWMUserDataClass *user_data_cls;
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);

	if (in_user_data_class == slim_nil) {
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	if (in_user_data_class->fSerializeProc == slim_nil ||
		in_user_data_class->fDeserializeProc == slim_nil ||
		in_user_data_class->fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserDataProc] UserDataProc are not set"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Lock(self);
	
	user_data_cls = &iself->fUserDataClass;
	if (user_data_cls->fUserDataProc.fSerializeProc != slim_nil ||
		user_data_cls->fUserDataProc.fDeserializeProc != slim_nil ||
		user_data_cls->fUserDataProc.fDeleteProc != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserDataProc] UserDataProc basics are sets"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_1;
	}
	slim_memcpy(&user_data_cls->fUserDataProc, in_user_data_class, sizeof(TWMUserDataProc));
	user_data_cls->fContext = in_context;
	
	ret = SLIM_E_OK;
	
escape_1:
	TWMAppData_Unlock(self);
escape_0:
	return ret;
}

/**
 * @brief Sets user data
 *
 * @param[inout] self          Instance of TWMAppData
 * @param[in]    in_user_data  user expansion data
 *
 * @return SLIM_E_OK                    : If setting of user data proc succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_WM_E_FILEIO       : File I/O error
 *         SLIM_WM_E_ILLEGAL_STATE: If state is already set
 */
WM_API slim_int
TWMAppData_SetUserData(TWMAppData self, slim_opaque in_user_data)
{
	iTWMAppData *iself;
	TWMAppDataSetUserDataProc set_user_data_proc;
	TWMUserDataClass *user_data_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	user_data_cls = &iself->fUserDataClass;
	set_user_data_proc = iself->fAppDataClass.fSetUserData;
	TWMAppData_Unlocate(self);

	if (user_data_cls->fUserDataProc.fSerializeProc == slim_nil ||
		user_data_cls->fUserDataProc.fDeserializeProc == slim_nil ||
		user_data_cls->fUserDataProc.fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserData] UserDataProc are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	SLIM_ASSERT(set_user_data_proc != slim_nil);
	ret = set_user_data_proc(self, in_user_data);
	
escape_0:
	return ret;
}

/**
 * @brief Loads user data
 *
 * @param[inout] self  Instance of TWMAppData
 *
 * @return SLIM_E_OK                    : If setting of user data proc succeed
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_WM_E_FILEIO       : File I/O error
 *         SLIM_E_INVAL                 : read data is incorrect
 *         SLIM_WM_E_ILLEGAL_STATE: If state is already set
 */
WM_API slim_int
TWMAppData_LoadUserData(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataLoadUserDataProc load_user_data_proc;
	TWMUserDataClass *user_data_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	load_user_data_proc = iself->fAppDataClass.fLoadUserData;
	user_data_cls = &iself->fUserDataClass;
	
	TWMAppData_Unlocate(self);
	
	if (user_data_cls->fUserDataProc.fSerializeProc == slim_nil ||
		user_data_cls->fUserDataProc.fDeserializeProc == slim_nil ||
		user_data_cls->fUserDataProc.fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserData] UserDataProc are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	SLIM_ASSERT(load_user_data_proc != slim_nil);
	ret = load_user_data_proc(self);
escape_0:	
	return ret;
}

/**
 * @brief Gets user data
 *
 * @param[in]  self           Instance of TWMAppData
 * @param[out] out_user_data  user expansion data
 *
 * @return SLIM_E_OK      : If getting of user data proc succeed
 *         SLIM_E_INVAL   : If user data is not set or not loaded
 *         SLIM_E_NOTFOUND: If user data is not found
 */
WM_API slim_int
TWMAppData_UserData(TWMAppData self, slim_opaque *out_user_data)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (out_user_data == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_UserData] Argument invalid out_user_data is NULL"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fUserDataClass.fState == WM_USER_DATA_STATE_UNSET) {
		WM_DP(("[appdata] ERR: [TWMAppData_UserData] states error code(%d)", iself->fUserDataClass.fState));
		ret = SLIM_E_INVAL;
		goto escape_1;
	}
	
	if (iself->fUserDataClass.fUserData == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_UserData] UserDataProc are not set"));
		ret = SLIM_E_NOTFOUND;
		goto escape_1;
	}
	*out_user_data = iself->fUserDataClass.fUserData;
	
	ret = SLIM_E_OK;
	
escape_1:
	TWMAppData_Unlock(self);
escape_0:
	return ret;
}




/**
 * @brief Gets icon data
 *
 * @param[in]  self      Instance of TWMAppData
 * @param[out] out_icon  Handle of icon data
 *
 * @return 0<                           : Size of Icon
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_NOTFOUND              : If icon is not found 
 *         SLIM_E_INVAL                 : If input value is invalid
 *         SLIM_WM_E_ILLEGAL_STATE: If state is illegal
 *         SLIM_WM_E_FILEIO       : File I/O error
 */
WM_API slim_int
TWMAppData_Icon(TWMAppData self, slim_handle *out_icon)
{
	TWMPackage icon;
	iTWMAppData *iself;
	slim_handle unzip_h = slim_nil;
	slim_int ret;
	slim_int icon_name_len;
	slim_char *icon_name;
	slim_split_ss ss[2];
	slim_int spl_count = 1;
	slim_int i, status;
	
	SLIM_ASSERT(self != slim_nil);
	
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fPackage.fHandle == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_Icon] Package are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_1;
	}
	
	
	ret = TWMAppData_AttributeString(self, WM_TAG_WIDGET_ICON, &icon_name);
		
	if (ret < 0) {
		goto escape_1;
	}
	icon_name_len = ret;
	
	/* extract icon path */
	SLIM_SPLIT_SS_SET(ss[0], icon_name, icon_name_len);
	for (i = 0; i < spl_count; i++) {
		slim_splboth_char(&ss[0], SLIM_C(','));
	}
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);	/* delete space */
	icon_name = ss[1].s;
	icon_name_len = ss[1].len;
	
	if (icon_name[0] == SLIM_C('\0') || icon_name_len <= 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_Icon] icon_name code(%.*s) icon_name_len(%d)", icon_name_len, icon_name, icon_name_len));
		ret = SLIM_E_NOTFOUND;
		goto escape_1;
	}
	
	/* extract icon from package */
	unzip_h = wmpackage_open(iself->fPackage.fHandle, iself->fPackage.fSize, &status);
	if (unzip_h == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_Icon] error code %d (wmpackage_open)", status));
		ret = status;
		goto escape_1;
	}
	ret = wmpackage_extract(unzip_h, icon_name, icon_name_len, &icon);
	wmpackage_close(unzip_h);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	
	/* create icon data */
	if (out_icon != slim_nil && icon.data_len > 0) {
		*out_icon = wm_handle_alloc(icon.data_len);
		if (*out_icon == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMAppData_Icon] No memory(wm_handle_alloc)"));
			ret = SLIM_E_NOMEM;
			goto escape_1;
		}
		slim_memcpy(wm_handle_lock(*out_icon), wm_handle_lock(icon.data_h), icon.data_len);
		wm_handle_unlock(icon.data_h);
		wm_handle_unlock(*out_icon);
		wm_handle_free(icon.data_h);
	}
	ret = icon.data_len;
	
escape_1:
	TWMAppData_Unlock(self);

	return ret;
}


/**
 * @brief Check file exists
 *
 * @param[in]  self        Instance of TWMAppData
 * @param[in]  in_filename 
 * @param[in]  in_filename_len
 *
 * @return SLIM_E_OK                    : If file is found
 *         SLIM_E_NOMEM                 : No memory
 *         SLIM_E_NOTFOUND              : If file is NOT found 
 *         SLIM_E_INVAL                 : If input value is invalid
 *         SLIM_WM_E_ILLEGAL_STATE      : If state is illegal
 *         SLIM_WM_E_FILEIO             : File I/O error
 */
WM_API slim_int
TWMAppData_CheckFileExists(TWMAppData self, slim_char *in_filename, slim_int in_filename_len)
{
	iTWMAppData *iself;
	slim_handle unzip_h = slim_nil;
	slim_int ret;
	slim_int status;
	
	SLIM_ASSERT(self != slim_nil);
	
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fPackage.fHandle == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_Icon] Package are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_1;
	}

	unzip_h = wmpackage_open(iself->fPackage.fHandle, iself->fPackage.fSize, &status);
	if (unzip_h == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CheckFileExists] error code %d (wmpackage_open)", status));
		ret = status;
		goto escape_1;
	}
	ret = wmpackage_check_file_exists(unzip_h, in_filename, in_filename_len);
	wmpackage_close(unzip_h);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	
escape_1:
	TWMAppData_Unlock(self);

	return ret;
}

/**
 * @brief Gets node ID
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return !SLIM_WM_E_ILLEGAL_STATE: node ID
 *         SLIM_WM_E_ILLEGAL_STATE : If node ID is not set on storage
 */
WM_API slim_int
TWMAppData_NodeID(TWMAppData self)
{
	iTWMAppData *iself;
	TWMAppDataNodeIDProc node_id_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	node_id_proc = iself->fAppDataClass.fNodeID;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(node_id_proc != slim_nil);
	ret = node_id_proc(self);
	
	return ret;
}

WM_API slim_int
TWMAppData_CreatePref(TWMAppData self, TWMPref *out_pref)
{
	iTWMAppData *iself;
	TWMAppDataCreatePrefProc create_Pref_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Locate(self);
	create_Pref_proc = iself->fAppDataClass.fCreatePref;
	TWMAppData_Unlocate(self);
	
	SLIM_ASSERT(create_Pref_proc != slim_nil);
	ret = create_Pref_proc(self, out_pref);
	
	return ret;
}

WM_PROTECTED slim_int
TWMVersion_SetVersion(TWMVersion *out_version, slim_char *in_version, slim_int in_version_len)
{
	slim_split_ss ss[2];
	slim_char *strVer;
	slim_int strVer_len;
	slim_int ret = SLIM_E_INVAL;
	slim_int version[3] = {0,};
	slim_int versionTemp = 0;
	slim_int index = 0;
	slim_int i;
	slim_char *version_no_space;
	slim_int version_len_no_space;
	slim_int last_len;
	
	SLIM_ASSERT(out_version != slim_nil);
	SLIM_ASSERT(in_version != slim_nil);
	SLIM_ASSERT(in_version_len >= 0);
	
	out_version->fMajor = 0;
	out_version->fMinor = 0;
	out_version->fMicro = 0;

	version_no_space = in_version;
	version_len_no_space = in_version_len;
	slim_ss_zapwhite(&version_no_space, &version_len_no_space);
	SLIM_SPLIT_SS_SET(ss[0], version_no_space, version_len_no_space);
	
	for (index = 0; index < 3; index++) {
		last_len = ss[0].len;
		slim_splboth_char(ss, SLIM_C('.'));
		strVer = ss[1].s;
		strVer_len = ss[1].len;
		if (strVer_len == 0) {
			WM_DP(("[appdata] INFO: [TWMVersion_SetVersion] strVer_len size(%d)", strVer_len));
			goto error_exit;
		}
		for (i = 0; i < strVer_len ; i++) {
			if (!slim_isdigit(strVer[i])) {
				WM_DP(("[appdata] INFO: [TWMVersion_SetVersion] strVer[%d] code:(%d)", i, strVer[i]));
				goto error_exit;
			}
		}
		
		versionTemp = slim_ss_atoi(strVer, strVer_len, slim_nil, slim_nil);
		if (versionTemp >= 100 || versionTemp < 0) {
			WM_DP(("[appdata] INFO: [TWMVersion_SetVersion] versionTemp size(%d)", versionTemp));
			goto error_exit;
		} else {
			version[index] = versionTemp;
		}
		
		if (ss[0].len == 0) {
			if (index < 1) {
				WM_DP(("[appdata] ERR: [TWMVersion_SetVersion] index size(%d)", index));
				goto error_exit;
			} else {
				/*don't support version "1.0.", but support "1.0"*/
				if (last_len != strVer_len) {
					WM_DP(("[appdata] INFO: [TWMVersion_SetVersion] last len(%d),strlen(%d)", last_len, strVer_len));
					goto error_exit;
				} else {
					goto bailout;
				}
			}
		}
	}
	if (ss[0].len != 0 || index < 3) {
		WM_DP(("[appdata] INFO: [TWMVersion_SetVersion] ss[0].len size(%d) index size(%d)", ss[0].len, index));
		goto error_exit;
	}
bailout:
	ret = SLIM_E_OK;
	out_version->fMajor = version[0];
	out_version->fMinor = version[1];
	out_version->fMicro = version[2];
	return ret;
error_exit:
	out_version->fMajor = -1;
	out_version->fMinor = -1;
	out_version->fMicro = -1;
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_Initialize(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int ret, type;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);

	iself->fSuiteName = slim_nil;
	iself->fAliasName = slim_nil;
	iself->fIDName = slim_nil;
	iself->fVersion.fVersionStr = slim_nil;
	iself->fUserType = 0;
	iself->fWDF.fBuffer = slim_nil;
	iself->fWDF.fContentLen = 0;
	iself->fWDFURL = slim_nil;
	iself->fPackage.fHandle = slim_nil;
	iself->fPackage.fSize = 0;
	iself->fPackageURL = slim_nil;
	iself->fManifest.fBuffer = slim_nil;
	iself->fManifest.fContentLen = 0;
	iself->fCharSet = SLIM_CHARSET_UNKNOWN;
	for (type = 0; type < WM_SIGNATURE_TYPES; type++) {
		iself->fTrusted[type] = WM_UNCERTAIN;
	}
	iself->fSubScriberID = slim_nil;
	for (type = 0; type < WM_SIGNATURE_TYPES; type++) {
		iself->fDomainID[type] = WM_UNTRUSTED_DOMAIN_ID;
	}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	iself->fDistributorFileID = 0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	iself->fSerialID = 0;
	iself->fNodeID = 0;
	iself->fUserDataClass.fUserDataProc.fSerializeProc = slim_nil;
	iself->fUserDataClass.fUserDataProc.fDeserializeProc = slim_nil;
	iself->fUserDataClass.fUserDataProc.fDeleteProc = slim_nil;
	iself->fUserDataClass.fState = WM_USER_DATA_STATE_UNSET;
	iself->fUserDataClass.fUserData = slim_nil;
	iself->fRefCount = 0;
	
	ret = SLIM_E_OK;
	TWMAppData_Unlock(self);
	return ret;
}
static  void
TWMAppAttributeInfo_Delete(TSpecList *inout_app_info)
{
	TWMWdfAttribute attri_info;
	slim_pix pix, pix_next;
	pix = TSpecList_First(inout_app_info);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(inout_app_info, pix, &attri_info);
		wm_memory_free(attri_info.fData);
		pix_next = TSpecList_Next(inout_app_info, pix);
		TSpecList_Remove(inout_app_info, pix);
		pix = pix_next;
	}
	
	TSpecList_Finalize(inout_app_info);
}
WM_PROTECTED void
TWMAppData_Finalize(TWMAppData self)
{
	iTWMAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	
	if (iself->fWDFURL != slim_nil) {
		TURLString_Delete(iself->fWDFURL);
	}
	
	if (iself->fPackageURL != slim_nil) {
		TURLString_Delete(iself->fPackageURL);
	}
	
	if (iself->fWDF.fBuffer != slim_nil) {
		TWMAppAttributeInfo_Delete(&(iself->fWDF.fAttributeList));
		wm_memory_free(iself->fWDF.fBuffer);
		iself->fWDF.fBuffer = slim_nil;
	}
	
	if (iself->fSubScriberID != slim_nil) {
		TFixedString_Delete(iself->fSubScriberID);
	}
	
	if (iself->fManifest.fBuffer != slim_nil) {
		TWMAppAttributeInfo_Delete(&(iself->fManifest.fAttributeList));
		wm_memory_free(iself->fManifest.fBuffer);
		iself->fManifest.fBuffer = slim_nil;
	}
	
	TWMAppData_Unlock(self);
}



WM_PROTECTED slim_int
WMAppData_ConvertCharset(slim_int in_dst_charset, slim_byte *out_dst, slim_int in_dst_len,  slim_int in_src_charset, slim_byte *in_src, slim_int in_src_len)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, in_src, in_src_len);
	return CharSet_Convert(out_dst, &ss, in_dst_charset, in_src_charset);
}


WM_PROTECTED slim_int
TWMAppData_CreateManifest(TWMAppData self)
{
	iTWMAppData *iself;
	TWMPackage           package;
	slim_byte        *p;
	slim_handle       stream_h;
	slim_int          ret, status;
	
	iself = TWMAppData_Lock(self);
	
	if (!TWMWdf_Initialize(&iself->fManifest)) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	};
	
	stream_h = wmpackage_open(iself->fPackage.fHandle, iself->fPackage.fSize, &status);
	if (stream_h == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CreateManifest] error code %d (wmpackage_open)", status));
		ret = status;
		TWMWdf_Finalize(&iself->fManifest);
		goto exit_0;
	}
	ret = wmpackage_extract(stream_h, WM_META_INFO_MANIFEST, WM_META_INFO_MANIFEST_LEN, &package);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMAppData_CreateManifest] error code %d (wmpackage_extract)", ret));
		TWMWdf_Finalize(&iself->fManifest);
		goto exit_1;
	} else if (package.data_len == 0) {
		/* Behave as if the file has not been found. */
		WM_DP(("[appdata] ERR: [TWMAppData_CreateManifest] 0 byte Manifest"));
		TWMWdf_Finalize(&iself->fManifest);
		ret = SLIM_E_NOTFOUND;
		goto exit_1;
	}
	SLIM_ASSERT(package.data_len > 0 && package.data_h != slim_nil);

	p = wm_handle_lock(package.data_h);
	iself->fManifest.fBuffer = wm_memory_alloc(package.data_len);
	if (iself->fManifest.fBuffer == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_CreateManifest] No memory(wm_memory_alloc Manifest Buffer)"));
		ret = SLIM_E_NOMEM;
		TWMWdf_Finalize(&iself->fManifest);
		goto exit_2;
	}
	slim_memcpy(iself->fManifest.fBuffer, p, package.data_len);

	iself->fManifest.fContentLen = package.data_len;
	ret = SLIM_E_OK;

exit_2:
	wm_handle_unlock(package.data_h);
	wm_handle_free(package.data_h);
exit_1:
	wmpackage_close (stream_h);

exit_0:
	TWMAppData_Unlock(self);
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_Serialize(TWMAppData self, slim_int in_file_type, slim_byte *out_buff, slim_int in_buff_size)
{
	iTWMAppData *iself;
	TWMUserDataClass *user_data;
	slim_int offset;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	if ((in_file_type != WM_STORAGE_FILE_TYPE_APPMAD && in_file_type != WM_STORAGE_FILE_TYPE_APPUSR) ||
	    in_buff_size < 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_Serialize] in_file_type code(%d) in_buff_size(%d)", in_file_type, in_buff_size));
		ret = SLIM_E_INVAL;
		goto exit_0;
	}

	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_APPMAD:
		offset = 0;
		if (out_buff == slim_nil) {
			ret = TWMAppData_SerializedMadDataSize(self);
		} else {
			ret = TWMAppData_SerializedMadData(self, out_buff, in_buff_size, &offset);
			if (ret != SLIM_E_OK) {
				goto exit_0;
			}
			ret = offset;
		}
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		iself = TWMAppData_Locate(self);
		user_data = &iself->fUserDataClass;
		TWMAppData_Unlocate(self);
		if (user_data->fUserDataProc.fSerializeProc == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMAppData_Serialize] UserDataProc are not set"));
			ret = SLIM_WM_E_ILLEGAL_STATE;
			goto exit_0;
		}
		ret = user_data->fUserDataProc.fSerializeProc(user_data->fContext,
		        user_data->fUserData, out_buff, in_buff_size);
		if (ret < 0) {
			WM_DP(("[appdata] ERR: [TWMAppData_Serialize] WMUserDataSerializeProc retrun code(%d)", ret));
			goto exit_0;
		}
		break;
	default:
		SLIM_ASSERT(1);
		ret = SLIM_E_GENERIC;
		break;
	}

exit_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedCommonData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset)
{
	iTWMAppData *iself;
	slim_int len;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_buff != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	if (in_buff_len < TWMAppData_SerializedCommonDataSize(self)) {
		WM_DP(("[appdata] ERR: [TWMAppData_SerializedCommonData] in_buff_len(%d) CommonDataSize(%d)", in_buff_len, TWMAppData_SerializedCommonDataSize(self)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Lock(self);
	
	/* Serialize of serial ID */
	wmutil_serialized_data(out_buff, inout_offset, iself->fSerialID);
	
	/* Serialize of widget name */
	if (iself->fSuiteName != slim_nil) {
		len = TString_Length(iself->fSuiteName);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TString_Lock(iself->fSuiteName), len);
		TString_Unlock(iself->fSuiteName);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}

	/* Serialize of alias name */
	if (iself->fAliasName != slim_nil) {
		len = TString_Length(iself->fAliasName);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TString_Lock(iself->fAliasName), len);
		TString_Unlock(iself->fAliasName);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	/* serialize of ID name*/
	if (iself->fIDName != slim_nil) {
		len = TString_Length(iself->fIDName);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TString_Lock(iself->fIDName), len);
		TString_Unlock(iself->fIDName);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	
	/* Serialize of Version */
	if (iself->fVersion.fVersionStr != slim_nil) {
		len = TString_Length(iself->fVersion.fVersionStr);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TString_Lock(iself->fVersion.fVersionStr), len);
		TString_Unlock(iself->fVersion.fVersionStr);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	
	TWMAppData_Unlock(self);
	
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedMadData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset)
{
	iTWMAppData *iself;
	slim_int len;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_buff != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	if (in_buff_len < TWMAppData_SerializedMadDataSize(self)) {
		WM_DP(("[appdata] ERR: [TWMAppData_SerializedMadData] in_buff_len(%d) MadDataSize(%d)", in_buff_len, TWMAppData_SerializedMadDataSize(self)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMAppData_Lock(self);
	
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	wmutil_serialized_data(out_buff, inout_offset, WM_MADDATA_FORMAT_VERSIONED(1) | WM_MADDATA_FORMAT_VERSION(0));
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Serialize of domain ID */
	wmutil_serialized_data(out_buff, inout_offset, iself->fDomainID[WM_SIGNATURE_TYPE_SIGNATURE]);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	wmutil_serialized_data(out_buff, inout_offset, iself->fDomainID[WM_SIGNATURE_TYPE_AUTHORSIGNATURE]);
	wmutil_serialized_data(out_buff, inout_offset, 1); /* nums of Distributor Signature (only support 1) */
	wmutil_serialized_data(out_buff, inout_offset, iself->fDomainID[WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE]);
	wmutil_serialized_data(out_buff, inout_offset, iself->fDistributorFileID);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Serialize of user type */
	wmutil_serialized_data(out_buff, inout_offset, iself->fUserType);
	
	/* Serialize of WDF URL */
	if (iself->fWDFURL != slim_nil) {
		len = TURLString_Length(iself->fWDFURL);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TURLString_Lock(iself->fWDFURL), len);
		TURLString_Unlock(iself->fWDFURL);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	
	/* Serialize of Package URL */
	if (iself->fPackageURL != slim_nil) {
		len = TURLString_Length(iself->fPackageURL);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TURLString_Lock(iself->fPackageURL), len);
		TURLString_Unlock(iself->fPackageURL);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	
	/* Serialize of Tusted */
	wmutil_serialized_data(out_buff, inout_offset, iself->fTrusted[WM_SIGNATURE_TYPE_SIGNATURE]);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	wmutil_serialized_data(out_buff, inout_offset, iself->fTrusted[WM_SIGNATURE_TYPE_AUTHORSIGNATURE]);
	wmutil_serialized_data(out_buff, inout_offset, iself->fTrusted[WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE]);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	
	/* Serialize of SubScriberID */
	if (iself->fSubScriberID != slim_nil) {
		len = TFixedString_Length(iself->fSubScriberID);
		wmutil_serialized_data(out_buff, inout_offset, len);
		wmutil_serialized_buffer(out_buff, inout_offset,
			(slim_byte *)TFixedString_Lock(iself->fSubScriberID), len);
		TFixedString_Unlock(iself->fSubScriberID);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, -1);
	}
	
	/* Serialize of chracter code */
	wmutil_serialized_data(out_buff, inout_offset, iself->fCharSet);
	
	TWMAppData_Unlock(self);
	
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedWDFData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset, slim_bool in_size_disp)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_buff != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	if (in_buff_len < TWMAppData_SerializedWDFDataSize(self, in_size_disp)) {
		WM_DP(("[appdata] ERR: [TWMAppData_SerializedWDFData] in_buff_len(%d) WDFDataSize(%d)", in_buff_len, TWMAppData_SerializedWDFDataSize(self, in_size_disp)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	/* Serialize of WDF data */
	iself = TWMAppData_Lock(self);
	
	if (iself->fWDF.fBuffer != slim_nil) {
		if (in_size_disp != slim_false) {
			wmutil_serialized_data(out_buff, inout_offset, iself->fWDF.fContentLen);
		}
		wmutil_serialized_buffer(out_buff, inout_offset, iself->fWDF.fBuffer, iself->fWDF.fContentLen);
	} else {
		if (in_size_disp != slim_false) {
			wmutil_serialized_data(out_buff, inout_offset, 0);
		}
	}
	
	TWMAppData_Unlock(self);
	
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedPackageData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset, slim_bool in_size_disp)
{
	iTWMAppData *iself;
	slim_byte *package_buf;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_buff != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	if (in_buff_len < TWMAppData_SerializedPackageDataSize(self, in_size_disp)) {
		WM_DP(("[appdata] ERR: [TWMAppData_SerializedPackageData] in_buff_len(%d) PackageDataSize(%d)", in_buff_len, TWMAppData_SerializedPackageDataSize(self, in_size_disp)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	/* Serialize of Package data */
	iself = TWMAppData_Lock(self);
	package_buf = wm_vhandle_lock(iself->fPackage.fHandle);
	
	if (package_buf != slim_nil) {
		if (in_size_disp != slim_false) {
			wmutil_serialized_data(out_buff, inout_offset, iself->fPackage.fSize);
		}
		wmutil_serialized_buffer(out_buff, inout_offset, package_buf, iself->fPackage.fSize);
	} else {
		if (in_size_disp != slim_false) {
			wmutil_serialized_data(out_buff, inout_offset, 0);
		}
	}
	
	wm_vhandle_unlock(iself->fPackage.fHandle);
	TWMAppData_Unlock(self);
	
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedManifestData(TWMAppData self, slim_byte *out_buff, slim_int in_buff_len, slim_int *inout_offset)
{
	iTWMAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_buff != slim_nil);
	SLIM_ASSERT(inout_offset != slim_nil);
	
	if (in_buff_len < TWMAppData_SerializedManifestDataSize(self)) {
		WM_DP(("[appdata] ERR: [TWMAppData_SerializedManifestData] in_buff_len:[%d] ManifestDataSize:[%d]", in_buff_len, TWMAppData_SerializedManifestDataSize(self)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	/* Serialize of WDF data */
	iself = TWMAppData_Lock(self);
	
	if (iself->fManifest.fBuffer != slim_nil) {
		wmutil_serialized_data(out_buff, inout_offset, iself->fManifest.fContentLen);
		wmutil_serialized_buffer(out_buff, inout_offset, iself->fManifest.fBuffer,
			iself->fManifest.fContentLen);
	} else {
		wmutil_serialized_data(out_buff, inout_offset, 0);
	}
	
	TWMAppData_Unlock(self);
	
	ret = SLIM_E_OK;
	
escape_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SerializedCommonDataSize(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int total_data_size;
	
	SLIM_ASSERT(self != slim_nil);
	
	total_data_size = 0;
	
	iself = TWMAppData_Lock(self);
	
	/* Size of serial ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	
	/* Size of widget name */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fSuiteName != slim_nil) {
		total_data_size += TString_Length(iself->fSuiteName);
	}
	/* size of alias name*/
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fAliasName != slim_nil) {
		total_data_size += TString_Length(iself->fAliasName);
	}
	/* size of id name*/
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fIDName != slim_nil) {
		total_data_size += TString_Length(iself->fIDName);
	}
	
	/* Size of Version */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fVersion.fVersionStr != slim_nil) {
		total_data_size += TString_Length(iself->fVersion.fVersionStr);
	}
	
	TWMAppData_Unlock(self);
	
	return total_data_size;
}

WM_PROTECTED slim_int
TWMAppData_SerializedMadDataSize(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int total_data_size;

	
	SLIM_ASSERT(self != slim_nil);
	
	total_data_size = 0;
	
	iself = TWMAppData_Lock(self);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	/* Size of format version */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of domain ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	/* Size of author domain ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

	/* Size of nums of distributor domain ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

	/* Size of distributor domain ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

	/* Size of distributor file ID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of user type */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	
	/* Size of WDF URL */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fWDFURL != slim_nil) {
		total_data_size += TURLString_Length(iself->fWDFURL);
	}
	
	/* Size of Package URL */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fPackageURL != slim_nil) {
		total_data_size += TURLString_Length(iself->fPackageURL);
	}
	
	
	/* Size of Tusted */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	/* Size of Tusted for author signature */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;

	/* Size of Tusted for distributor signature */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of SubScriberID */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	if (iself->fSubScriberID != slim_nil) {
		total_data_size += TFixedString_Length(iself->fSubScriberID);
	}
	
	/* Size of chracter code */
	total_data_size += WM_UTIL_32BIT_DATA_SIZE;
	
	TWMAppData_Unlock(self);
	
	return total_data_size;
}

WM_PROTECTED slim_int
TWMAppData_SerializedWDFDataSize(TWMAppData self, slim_bool in_size_disp)
{
	iTWMAppData *iself;
	slim_int data_size;
	
	SLIM_ASSERT(self != slim_nil);
	
	/* Size of WDF data */
	iself = TWMAppData_Locate(self);
	data_size = iself->fWDF.fContentLen;
	TWMAppData_Unlocate(self);
	
	if (in_size_disp != slim_false) {
		data_size += WM_UTIL_32BIT_DATA_SIZE;
	}
	
	return data_size;
}

WM_PROTECTED slim_int
TWMAppData_SerializedPackageDataSize(TWMAppData self, slim_bool in_size_disp)
{
	iTWMAppData *iself;
	slim_int data_size;
	
	SLIM_ASSERT(self != slim_nil);
	
	/* Size of Package data */
	iself = TWMAppData_Locate(self);
	data_size = iself->fPackage.fSize;
	TWMAppData_Unlocate(self);
	
	if (in_size_disp != slim_false) {
		data_size += WM_UTIL_32BIT_DATA_SIZE;
	}
	
	return data_size;
}

WM_PROTECTED slim_int
TWMAppData_SerializedManifestDataSize(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int data_size;
	
	SLIM_ASSERT(self != slim_nil);
	
	/* Size of Manifest data */
	iself = TWMAppData_Locate(self);
	data_size = WM_UTIL_32BIT_DATA_SIZE + iself->fManifest.fContentLen;
	TWMAppData_Unlocate(self);
	
	return data_size;
}

WM_PROTECTED slim_int
TWMAppData_Deserialize(TWMAppData self, slim_int in_file_type, slim_byte *in_data, slim_int in_data_len)
{
	TWMUserDataClass *user_data_cls;
	iTWMAppData *iself;
	slim_int offset;
	slim_int len;
	slim_int ret;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_word val;
	slim_bool versioned;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(self != slim_nil);
	
	if ((in_file_type != WM_STORAGE_FILE_TYPE_APPMAD &&
		in_file_type != WM_STORAGE_FILE_TYPE_APPUSR) ||
		(in_data == slim_nil || in_data_len < -1) ||
		(WMAppData_IsCorrectMadbuffer(in_data, in_data_len) == slim_false)) {
		WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] in_file_type code(%d) in_data(%.*s) in_data_len size(%d)", in_file_type, in_data_len, in_data, in_data_len));
		ret = SLIM_E_INVAL;
		goto failure_0;
	}
	
	if (TWMAppData_IsSomethingSetOtherAppInfo(self) != slim_false) {
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto failure_0;
	}
	
	iself = TWMAppData_Lock(self);
	
	if (in_file_type == WM_STORAGE_FILE_TYPE_APPMAD) {
		offset = 0;
		
		/* Deserialize of domain ID */
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		val = WM_UTIL_READ_INT32(in_data, offset);
		versioned = WM_MADDATA_FORMAT_VERSIONED_PEEK(val);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		if (versioned) {
			iself->fDomainID[WM_SIGNATURE_TYPE_SIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
			iself->fDomainID[WM_SIGNATURE_TYPE_AUTHORSIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
			val = WM_UTIL_READ_INT32(in_data, offset);
			SLIM_ASSERT(val == 1); /* only support 1 distributor signature */
			offset += WM_UTIL_32BIT_DATA_SIZE;
			iself->fDomainID[WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
			iself->fDistributorFileID = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
		} else {
			iself->fDomainID[WM_SIGNATURE_TYPE_SIGNATURE] = val;
		}
#else /* SLIM_CONFIG_USE_BONDI_SECURITY */
		iself->fDomainID[WM_SIGNATURE_TYPE_SIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

		/* Desrialize of user type */
		iself->fUserType = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		
		/* Deserialize of WDF URL */
		len = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		
		if (len != -1) {
			iself->fWDFURL = URLString_NewSS(in_data + offset, len);
			if (iself->fWDFURL == slim_nil) {
				WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] No memory(URLString_NewSS) WDFURL"));
				ret = SLIM_E_NOMEM;
				goto failure_1;
			}
		} else {
			iself->fWDFURL = slim_nil;
			len = 0;
		}
		offset += len;
		
		/* Deserialize of Package URL */
		len = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		
		if (len != -1) {
			iself->fPackageURL = URLString_NewSS(in_data + offset, len);
			if (iself->fPackageURL == slim_nil) {
				WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] No memory(URLString_NewSS) PackageURL"));
				ret = SLIM_E_NOMEM;
				goto failure_2;
			}
		} else {
			iself->fPackageURL = slim_nil;
			len = 0;
		}
		offset += len;
		
		/* Deserialize of Tusted */
		iself->fTrusted[WM_SIGNATURE_TYPE_SIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (versioned) {
			iself->fTrusted[WM_SIGNATURE_TYPE_AUTHORSIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
			iself->fTrusted[WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE] = WM_UTIL_READ_INT32(in_data, offset);
			offset += WM_UTIL_32BIT_DATA_SIZE;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		
		/* Deserialize of SubScriberID */
		len = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		
		if (len != -1) {
			SLIM_ASSERT(len >= 0);
			iself->fSubScriberID = FixedString_NewSS(in_data + offset, len);
			if (iself->fSubScriberID == slim_nil) {
				WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] No memory(FixedString_NewSS)"));
				ret = SLIM_E_NOMEM;
				goto failure_0;
			}
		} else {
			iself->fSubScriberID = slim_nil;
			len = 0;
		}
		offset += len;
		
		/* Deserialize of CharSet  */
		iself->fCharSet = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
	} else {
		SLIM_ASSERT(in_file_type == WM_STORAGE_FILE_TYPE_APPUSR);
		user_data_cls = &iself->fUserDataClass;
		if (user_data_cls->fUserDataProc.fSerializeProc == slim_nil ||
			user_data_cls->fUserDataProc.fDeserializeProc == slim_nil ||
			user_data_cls->fUserDataProc.fDeleteProc == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] UserDataProc are not set"));
			ret = SLIM_WM_E_ILLEGAL_STATE;
			goto failure_1;
		}
		ret = user_data_cls->fUserDataProc.fDeserializeProc(user_data_cls->fContext,
			&user_data_cls->fUserData, in_data, in_data_len);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMAppData_Deserialize] WMUserDataDeserializeProc return code(%d)", ret));
			goto failure_1;
		}
	}
	
	TWMAppData_Unlock(self);
	
	return SLIM_E_OK;
	
failure_2:
	TURLString_Delete(iself->fWDFURL);
failure_1:
	TWMAppData_Unlock(self);
failure_0:
	return ret;
}

WM_PROTECTED slim_int
TWMAppData_SetAppComInfo(TWMAppData self, slim_int in_serial_id, TString in_alias_name,  TString in_id_name, TString in_version)
{
	iTWMAppData *iself;
	slim_int ret;
	TWMVersion wm_version;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_alias_name != slim_nil);
	SLIM_ASSERT(in_id_name != slim_nil);
	SLIM_ASSERT(in_version != slim_nil);
	
	if (in_serial_id <= 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetAppComInfo] in_serial_id code(%d) in_app_name Length(%d)", in_serial_id, TString_Length(in_alias_name)));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	
	if (TWMAppData_IsSomethingSetCommonAppInfo(self) != slim_false) {
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	ret = TWMVersion_SetVersion(&wm_version, TString_Lock(in_version), TString_Length(in_version));
	TString_Unlock(in_version);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] INFO: [TWMAppData_SetAppComInfo] TWMVersion_SetDVersion return code(%d)", ret));
	}

	iself = TWMAppData_Lock(self);
	
	/* Set common information for application */
	iself->fSerialID = in_serial_id;
	iself->fAliasName = in_alias_name;
	iself->fIDName = in_id_name;
	iself->fVersion.fVersionStr = in_version;
	iself->fVersion.fVersionNum = wm_version;
	
	ret = SLIM_E_OK;
	
	TWMAppData_Unlock(self);
escape_0:
	return ret;
}

static slim_bool
TWMAppData_IsSomethingSetCommonAppInfo(TWMAppData self)
{
	iTWMAppData *iself;
	slim_bool result;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	if (iself->fAliasName != slim_nil ||
		iself->fVersion.fVersionStr != slim_nil ||
		iself->fSerialID > 0) {
		WM_DP(("[appdata] ERR: [TWMAppData_IsSomethingSetCommonAppInfo] CommonAppInfo are not set "));
		result = slim_true;
		goto escape_0;
	}
	
	result = slim_false;
	
escape_0:
	TWMAppData_Unlock(self);
	return result;
}

static slim_bool
TWMAppData_IsSomethingSetOtherAppInfo(TWMAppData self)
{
	iTWMAppData *iself;
	slim_bool result;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMAppData_Lock(self);
	if (iself->fUserType > 0 ||
		iself->fWDF.fBuffer != slim_nil ||
		iself->fWDF.fContentLen > 0 ||
		iself->fWDFURL != slim_nil ||
		iself->fPackage.fHandle != slim_nil ||
		iself->fPackage.fSize > 0 ||
		iself->fPackageURL != slim_nil ||
		iself->fManifest.fBuffer != slim_nil ||
		iself->fManifest.fContentLen > 0 ||
		iself->fCharSet != SLIM_CHARSET_UNKNOWN ||
		iself->fTrusted[WM_SIGNATURE_TYPE_SIGNATURE] != WM_UNCERTAIN ||
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		iself->fTrusted[WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE] != WM_UNCERTAIN ||
		iself->fTrusted[WM_SIGNATURE_TYPE_AUTHORSIGNATURE] != WM_UNCERTAIN ||
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		iself->fSubScriberID != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_IsSomethingSetOtherAppInfo] OtherAppInfo are not set "));
		result = slim_true;
		goto escape_0;
	}
	
	result = slim_false;
	
escape_0:
	TWMAppData_Unlock(self);
	return result;
}

static slim_bool
WMAppData_IsCorrectMadbuffer(slim_byte *in_data, slim_int in_data_len)
{
	slim_bool result;
	slim_int read_size;
	slim_int len;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_word val;
	slim_bool versioned;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(in_data != slim_nil);
	SLIM_ASSERT(in_data_len >= 0);
	
	read_size = 0;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	val = WM_UTIL_READ_INT32(in_data, 0);
	versioned = WM_MADDATA_FORMAT_VERSIONED_PEEK(val);
	if (versioned) {
		/* Size of format version */
		read_size += WM_UTIL_32BIT_DATA_SIZE;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of domain ID */
	read_size += WM_UTIL_32BIT_DATA_SIZE;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (versioned) {
		/* Size of author domain ID */
		read_size += WM_UTIL_32BIT_DATA_SIZE;

		/* Size of nums of distributor domain ID */
		read_size += WM_UTIL_32BIT_DATA_SIZE;

		/* Size of distributor domain ID */
		read_size += WM_UTIL_32BIT_DATA_SIZE;

		/* Size of distributor file ID */
		read_size += WM_UTIL_32BIT_DATA_SIZE;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of user type */
	read_size += WM_UTIL_32BIT_DATA_SIZE;
	
	/* Size of WDF URL */
	len = WM_UTIL_READ_INT32(in_data, read_size);
	if (len != -1) {
		SLIM_ASSERT(len >= 0);
	} else {
		len = 0;
	}
	read_size += WM_UTIL_32BIT_DATA_SIZE + len;
	
	/* Size of Package URL */
	len = WM_UTIL_READ_INT32(in_data, read_size);
	if (len != -1) {
		SLIM_ASSERT(len >= 0);
	} else {
		len = 0;
	}
	read_size += WM_UTIL_32BIT_DATA_SIZE + len;
	
	
	/* Size of Tusted */
	read_size += WM_UTIL_32BIT_DATA_SIZE;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (versioned) {
		/* Size of Tusted for author signature */
		read_size += WM_UTIL_32BIT_DATA_SIZE;

		/* Size of Tusted for distributor signature */
		read_size += WM_UTIL_32BIT_DATA_SIZE;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* Size of SubScriberID */
	len = WM_UTIL_READ_INT32(in_data, read_size);
	if (len != -1) {
		SLIM_ASSERT(len >= 0);
	} else {
		len = 0;
	}
	read_size += WM_UTIL_32BIT_DATA_SIZE + len;
	
	/* Size of CharSet */
	read_size += WM_UTIL_32BIT_DATA_SIZE;
	
	if (read_size == in_data_len) {
		result = slim_true;
	} else {
		result = slim_false;
	}
	
	return result;
}

WM_PROTECTED slim_int
TWMAppData_UseX(TWMAppData self, slim_int in_count)
{
	iTWMAppData *iself;
	slim_int ref_count;

	iself = TWMAppData_Lock(self);
	iself->fRefCount += in_count;
	ref_count = iself->fRefCount;
	TWMAppData_Unlock(self);

	if (ref_count <= 0) {
		TWMAppData_Delete(self);
	}

	return ref_count;
}

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static slim_int
iTWMAppData_MakeDistributorSigXMLFilename(iTWMAppData *iself, TString *out_str)
{
	TStringFormatCookie cookie;
	slim_int ret;
	slim_bool ok;

	SLIM_ASSERT(iself);
	SLIM_ASSERT(out_str);

	TString_StartFormat(*out_str, &cookie);
	if (0 < iself->fDistributorFileID) {
		ok = TString_FormatCS(*out_str, &cookie, SLIM_T("signature"));
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ok = TString_FormatInt(*out_str, &cookie, iself->fDistributorFileID);
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ok = TString_FormatCS(*out_str, &cookie, SLIM_T(".xml"));
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_NOTFOUND;
	}

exit:
	TString_EndFormat(*out_str, &cookie);
	return ret;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

WM_PROTECTED slim_int
TWMAppData_SignatureXML(TWMAppData self, TWidgetSignatureXMLInfo *out_info, slim_int in_sig_type)
{
	iTWMAppData *iself;
	slim_handle unzip_h = slim_nil;
	slim_int result;
	slim_bool ok;
	TWMPackage sigxml;
	TWidgetSignatureXMLParserClass parser_class;
	TWidgetSignatureXMLParser parser;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_char *distributor_signature_filename;
	TString distributor_str;
	slim_int len;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(self != slim_nil && out_info != slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < WM_SIGNATURE_TYPES);

	/* Extract 'signature.xml' from ZIP archive. */
	iself = TWMAppData_Lock(self);
	unzip_h = wmpackage_open(iself->fPackage.fHandle, iself->fPackage.fSize, &result);
	if (unzip_h == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SignatureXML] error code %d (wmpackage_open)", result));
		TWMAppData_Unlock(self);
		return result;
	}

	slim_memset(&sigxml, 0, sizeof(TWMPackage));
	switch (in_sig_type) {
	case WM_SIGNATURE_TYPE_SIGNATURE:
		result = wmpackage_extract_nocase(unzip_h, SLIM_T("signature.xml"), 13, &sigxml);
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
		distributor_str = String_NewCS(SLIM_T(""));
		result = iTWMAppData_MakeDistributorSigXMLFilename(iself, &distributor_str);
		if (result == SLIM_E_OK) {
			distributor_signature_filename = TString_Lock(distributor_str);
			len = slim_strlen(distributor_signature_filename);
			result = wmpackage_extract(unzip_h, distributor_signature_filename, len, &sigxml);
			TString_Unlock(distributor_str);
		}
		TString_Delete(distributor_str);
		break;
	case WM_SIGNATURE_TYPE_AUTHORSIGNATURE:
		result = wmpackage_extract(unzip_h, SLIM_T("author-signature.xml"), 20, &sigxml);
		break;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}
	wmpackage_close(unzip_h);
	TWMAppData_Unlock(self);
	if (result != SLIM_E_OK) {
		return result;
	}

	if (sigxml.data_len == 0) {
		/* Parsing 'signature.xml' of 0 byte size will never give us
		   useful data. */
		return SLIM_E_INVAL;
	}
	SLIM_ASSERT(sigxml.data_len > 0 && sigxml.data_h != slim_nil);

	/* Parse 'signature.xml'. */
	WidgetSignatureXMLParser_Initialize(&parser_class);
	ok = TWidgetSignatureXMLParser_Initialize(&parser, &parser_class);
	if (!ok) {
		WidgetSignatureXMLParser_Finalize(&parser_class);
		return SLIM_E_NOMEM;
	}
	
	result = TWidgetSignatureXMLParser_Parse(&parser,
							wm_handle_lock(sigxml.data_h), sigxml.data_len,
							SLIM_CHARSET_UTF_8, out_info);
	wm_handle_unlock(sigxml.data_h);
	wm_handle_free(sigxml.data_h);

	if (result == SLIM_E_OK) {
		result = TWidgetSignatureXMLInfo_CheckSignatureInfo(out_info);
	}
	TWidgetSignatureXMLParser_Finalize(&parser);
	WidgetSignatureXMLParser_Finalize(&parser_class);

	return result;
}
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/**
 * @brief Gets distributor file ID
 *
 * @param[in] self  Instance of TWMAppData
 *
 * @return 0<: file ID
 *         0 : If file ID is not set
 */
WM_API slim_int
TWMAppData_DistributorFileID(TWMAppData self)
{
	iTWMAppData *iself;
	slim_int file_id;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMAppData_Locate(self);
	file_id = iself->fDistributorFileID;
	TWMAppData_Unlocate(self);

	return file_id;
}

WM_API slim_int
TWMAppData_SetDistributorFileID(TWMAppData self, slim_int in_file_id)
{
	iTWMAppData *iself;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMAppData_Locate(self);
	iself->fDistributorFileID = in_file_id;
	TWMAppData_Unlocate(self);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
WM_PROTECTED slim_int
TWMAppData_SetAttributeStringCertificate_M(TWMAppData self, slim_int in_index, slim_char *in_attribute, slim_int in_attribute_len)
{
	iTWMAppData *iself;
	slim_int ret;

	ret = SLIM_E_OK;

	iself = TWMAppData_Lock(self);
	SLIM_ASSERT(iself->fManifest.fBuffer != slim_nil);
	/* config.xml including certificate occurs parse-error, so WM_TAG_WIDGET_SECURITY_CERTIFICATE does not exist */
	SLIM_ASSERT(TWMWdf_Get(&iself->fManifest, WM_TAG_WIDGET_SECURITY_CERTIFICATE, in_index, slim_nil) == SLIM_E_NOTFOUND);
	if (!TWMWdf_SetAttributeSS(&iself->fManifest, WM_TAG_WIDGET_SECURITY_CERTIFICATE, in_index, in_attribute,
		in_attribute_len)) {
		ret = SLIM_E_NOMEM;
	}
	TWMAppData_Unlock(self);

	return ret;
}
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef WM_TEST
#include <unittest/libwidgetmgrtest/wm_appdata_test.c>
#endif /* WM_TEST */
