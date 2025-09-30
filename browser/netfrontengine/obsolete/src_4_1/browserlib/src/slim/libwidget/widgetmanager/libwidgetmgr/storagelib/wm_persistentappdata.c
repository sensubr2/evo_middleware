/*
 * wm_persistentappdata.c
 * Copyright (C) 2006-2009 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_persistentappdata_p.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_globaldata.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_wdf_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* static functions */
static void TWMPersistentAppData_Initialize(TWMPersistentAppData self, TWMStorage in_storage);
static void TWMPersistentAppData_Delete(TWMAppData self);
static slim_int TWMPersistentAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMPersistentAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMPersistentAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len);
static slim_int TWMPersistentAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len);
static slim_int TWMPersistentAppData_SetUserType(TWMAppData self, slim_int in_type);
static slim_int TWMPersistentAppData_SetWDF(TWMAppData self, slim_byte *in_adf, slim_int in_adf_len, slim_int in_charset);
static slim_int TWMPersistentAppData_LoadWDF(TWMAppData slef);
static slim_int TWMPersistentAppData_SetWDFURL(TWMAppData self, TURLString in_url);
static slim_int TWMPersistentAppData_SetPackage(TWMAppData self, slim_vhandle in_jar_h, slim_int in_jar_len, slim_int in_charset);
static slim_int TWMPersistentAppData_LoadPackage(TWMAppData slef);
static void TWMPersistentAppData_TidyPackage(TWMAppData self);
static slim_int TWMPersistentAppData_SetPackageURL(TWMAppData self, TURLString in_url);
static slim_int TWMPersistentAppData_DefaultCheckPackage(TWMAppData self);
static slim_char *TWMPersistentAppData_DefaultCheckPackageResult(TWMAppData self);
static slim_int TWMPersistentAppData_DefaultCheckWDF(TWMAppData self);
static slim_char *TWMPersistentAppData_DefaultCheckWDFResult(TWMAppData self);
static slim_int TWMPersistentAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type);
static slim_int TWMPersistentAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id);
static slim_int TWMPersistentAppData_SetUserData(TWMAppData self, slim_opaque in_user_data);
static slim_int TWMPersistentAppData_LoadUserData(TWMAppData self);
static slim_int TWMPersistentAppData_NodeID(TWMAppData self);
static slim_int TWMPersistentAppData_CreatePref(TWMAppData self, TWMPref *out_pref);

WM_PROTECTED TWMAppData
WMPersistentAppData_New(TWMStorage in_storage, TWMStorageNode in_node)
{
	TWMAppData self;
	iTWMPersistentAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(in_storage != slim_nil);
	SLIM_ASSERT(in_node != slim_nil);
	
	/* create instance */
	self = (TWMAppData)wm_handle_alloc(sizeof(iTWMPersistentAppData));
	if (self == slim_nil) {
		WM_DP(("[appdata] ERR: [WMPersistentAppData_New] Nor memory (wm_handle_alloc)"));
		goto failure_0;
	}
	
	/* initialize instance */
	ret = TWMAppData_Initialize(self);
	if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [WMPersistentAppData_New] TWMAppData_Initialize:[%d]", ret));
		goto failure_1;
	}
	
	TWMPersistentAppData_Initialize((TWMPersistentAppData)self, in_storage);
	
	iself = TWMPersistentAppData_Locate(self);
	iself->fBase.fNodeID = 0;
	iself->fNode = in_node;
	TWMPersistentAppData_Unlocate(self);
	
	return self;
	
failure_1:
	wm_handle_free((slim_handle)self);
failure_0:
	return slim_nil;
}

WM_PROTECTED TWMAppData
WMPersistentAppData_NewByNodeID(TWMStorage in_storage, slim_int  in_node_id)
{
	TWMAppData self;
	iTWMPersistentAppData *iself;
	slim_int ret;
	
	SLIM_ASSERT(in_storage != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	
	/* create instance */
	self = (TWMAppData)wm_handle_alloc(sizeof(iTWMPersistentAppData));
	if (self == slim_nil) {
		WM_DP(("[appdata] ERR: [WMPersistentAppData_New] Nor memory (wm_handle_alloc)"));
		goto failure_0;
	}

	/* initialize instance */
	ret = TWMAppData_Initialize(self);
	if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [WMPersistentAppData_New] TWMAppData_Initialize:[%d]", ret));
		goto failure_1;
	}
	
	TWMPersistentAppData_Initialize((TWMPersistentAppData)self, in_storage);
	
	iself = TWMPersistentAppData_Locate(self);
	iself->fBase.fNodeID = in_node_id;
	iself->fNode = slim_nil;
	TWMPersistentAppData_Unlocate(self);
	
	return self;
	
failure_1:
	wm_handle_free((slim_handle)self);
failure_0:
	return slim_nil;
}

static void
TWMPersistentAppData_Initialize(TWMPersistentAppData self, TWMStorage in_storage)
{
	iTWMPersistentAppData *iself;
	
	SLIM_ASSERT(in_storage != slim_nil);
	
	iself = TWMPersistentAppData_Locate(self);
	/* Set TWMPersistentAppData functions */
	iself->fBase.fAppDataClass.fSetName = TWMPersistentAppData_SetName;
	iself->fBase.fAppDataClass.fSetAliasName = TWMPersistentAppData_SetAliasName;
	iself->fBase.fAppDataClass.fSetIDName = TWMPersistentAppData_SetIDName;
	iself->fBase.fAppDataClass.fSetVersion = TWMPersistentAppData_SetVersion;
	iself->fBase.fAppDataClass.fSetUserType = TWMPersistentAppData_SetUserType;
	iself->fBase.fAppDataClass.fDelete = TWMPersistentAppData_Delete;
	iself->fBase.fAppDataClass.fSetWDF = TWMPersistentAppData_SetWDF;
	iself->fBase.fAppDataClass.fLoadWDF = TWMPersistentAppData_LoadWDF;
	iself->fBase.fAppDataClass.fSetWDFURL = TWMPersistentAppData_SetWDFURL;
	iself->fBase.fAppDataClass.fSetPackage = TWMPersistentAppData_SetPackage;
	iself->fBase.fAppDataClass.fLoadPackage = TWMPersistentAppData_LoadPackage;
	iself->fBase.fAppDataClass.fTidyPackage = TWMPersistentAppData_TidyPackage;
	iself->fBase.fAppDataClass.fSetPackageURL = TWMPersistentAppData_SetPackageURL;
	iself->fBase.fAppDataClass.fSetTrusted = TWMPersistentAppData_SetTrusted;
	iself->fBase.fAppDataClass.fSetSubscriberID = TWMPersistentAppData_SetSubscriberID;
	iself->fBase.fAppDataClass.fDefaultCheckPackage = TWMPersistentAppData_DefaultCheckPackage;
	iself->fBase.fAppDataClass.fDefaultCheckPackageResult = TWMPersistentAppData_DefaultCheckPackageResult;
	iself->fBase.fAppDataClass.fDefaultCheckWDF = TWMPersistentAppData_DefaultCheckWDF;
	iself->fBase.fAppDataClass.fDefaultCheckWDFResult = TWMPersistentAppData_DefaultCheckWDFResult;
	iself->fBase.fAppDataClass.fSetUserData = TWMPersistentAppData_SetUserData;
	iself->fBase.fAppDataClass.fLoadUserData = TWMPersistentAppData_LoadUserData;
	iself->fBase.fAppDataClass.fNodeID = TWMPersistentAppData_NodeID;
	iself->fBase.fAppDataClass.fCreatePref = TWMPersistentAppData_CreatePref;
	/* Set Storage param */
	iself->fStorage = in_storage;
	TWMPersistentAppData_Unlocate(self);
}

static void
TWMPersistentAppData_Delete(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	
	if (iself->fBase.fPackage.fHandle != slim_nil) {
		wm_vhandle_free((slim_vhandle)iself->fBase.fPackage.fHandle);
	}
	
	if (iself->fBase.fUserDataClass.fState == WM_USER_DATA_STATE_SET) {
		iself->fBase.fUserDataClass.fUserDataProc.fDeleteProc(iself->fBase.fUserDataClass.fContext,
			(slim_opaque)iself->fBase.fUserDataClass.fUserData);
	}
	
	TWMPersistentAppData_Unlock(self);
}

static slim_int
TWMPersistentAppData_SetName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}
static slim_int
TWMPersistentAppData_SetAliasName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}
static slim_int
TWMPersistentAppData_SetIDName(TWMAppData self, slim_char *in_name, slim_int in_name_len)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_SetVersion(TWMAppData self, slim_char *in_version, slim_int in_version_len)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_SetUserType(TWMAppData self, slim_int in_type)
{
	iTWMPersistentAppData *iself;
	slim_int tmp_type;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	
	tmp_type = iself->fBase.fUserType;
	iself->fBase.fUserType = in_type;
	
	do {
		ret = TWMStorage_SaveAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_APPMAD);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	/* data rollback when saving failed */
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_SetUserType] TWMStorage_SaveAppData:[%d]", ret));
		iself->fBase.fUserType = tmp_type;
	}
	
	TWMPersistentAppData_Unlock(self);
	
	SLIM_ASSERT(ret != SLIM_E_WOULDBLOCK);
	return ret;
}

static slim_int
TWMPersistentAppData_SetWDF(TWMAppData self, slim_byte *in_adf, slim_int in_adf_len, slim_int in_charset)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_LoadWDF(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	slim_int                    ret;
	slim_byte                  *jar;

	iself = TWMPersistentAppData_Lock(self);
	
	if (!TWMWdf_Initialize(&iself->fBase.fWDF)) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	/* WDF loading */
	ret = TWMStorage_AppDataSize(iself->fStorage, self, WM_STORAGE_FILE_TYPE_WDF);
	if (ret < 0) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] TWMStorage_AppDataSize:[%d]", ret));
		TWMWdf_Finalize(&iself->fBase.fWDF);
		goto exit_0;
	}
	iself->fBase.fWDF.fContentLen = ret;
	
	if (iself->fBase.fWDF.fContentLen > 0) {
		iself->fBase.fWDF.fBuffer = wm_memory_alloc(iself->fBase.fWDF.fContentLen);
		if (iself->fBase.fWDF.fBuffer == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] Nor memory (wm_memory_alloc)"));
			ret = SLIM_E_NOMEM;
			TWMWdf_Finalize(&iself->fBase.fWDF);
			goto exit_0;
		}
		
		do {
			ret = TWMStorage_LoadAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_WDF,
				iself->fBase.fWDF.fBuffer, iself->fBase.fWDF.fContentLen);
		} while (ret == SLIM_E_WOULDBLOCK);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] TWMStorage_LoadAppData:[%d]", ret));
			TWMWdf_Finalize(&iself->fBase.fWDF);
			goto exit_0;
		}
		
		ret = WMWdf_ParseWDF(&iself->fBase.fWDF);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] JamAdfMIDP_ParseWDF:[%d]", ret));
			TWMWdf_Finalize(&iself->fBase.fWDF);
			goto exit_0;
		}
	}

	if (iself->fBase.fPackage.fHandle != slim_nil) {
		goto exit_0;
	}
	ret = TWMStorage_AppDataSize(iself->fStorage, self, WM_STORAGE_FILE_TYPE_PACKAGE);
	if (ret < 0) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] TWMStorage_AppDataSize:[%d]", ret));
		goto exit_0;
	}
	iself->fBase.fPackage.fSize = ret;
	
	if (iself->fBase.fPackage.fSize > 0) {
		iself->fBase.fPackage.fHandle = wm_vhandle_alloc(iself->fBase.fPackage.fSize);
		if (iself->fBase.fPackage.fHandle == slim_nil) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] Nor memory (wm_vhandle_alloc)"));
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
		
		jar = (slim_byte *)wm_vhandle_lock(iself->fBase.fPackage.fHandle);
		do {
			ret = TWMStorage_LoadAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_PACKAGE, jar,
				iself->fBase.fPackage.fSize);
		} while (ret == SLIM_E_WOULDBLOCK);
		wm_vhandle_unlock(iself->fBase.fPackage.fHandle);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] TWMStorage_LoadAppData:[%d]", ret));
			goto exit_1;
		}
		
		ret = TWMAppData_CreateManifest(self);
		if (ret != SLIM_E_OK) {
			WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadWDF] TWMAppData_CreateManifest:[%d]", ret));
			goto exit_1;
		}
		ret = WMWdf_ParseManifest(&iself->fBase.fManifest);
	}
	goto exit_0;
	
exit_1:
	wm_vhandle_free((slim_vhandle)iself->fBase.fPackage.fHandle);
	iself->fBase.fPackage.fHandle = slim_nil;
exit_0:
	TWMPersistentAppData_Unlock(self);
	return ret;
}

static slim_int
TWMPersistentAppData_SetWDFURL(TWMAppData self, TURLString in_url)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_SetPackage(TWMAppData self, slim_vhandle in_jar_h, slim_int in_jar_len, slim_int in_charset)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_LoadPackage(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	slim_int                    ret;
	slim_byte                  *jar;

	iself = TWMPersistentAppData_Lock(self);

	ret = TWMStorage_AppDataSize(iself->fStorage, self, WM_STORAGE_FILE_TYPE_PACKAGE);
	if (ret < 0) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadPackage] TWMStorage_AppDataSize:[%d]", ret));
		goto exit_0;
	}
	iself->fBase.fPackage.fSize = ret;
	
	iself->fBase.fPackage.fHandle = wm_vhandle_alloc(iself->fBase.fPackage.fSize);
	if (iself->fBase.fPackage.fHandle == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadPackage] Nor memory (wm_vhandle_alloc)"));
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	jar = (slim_byte *)wm_vhandle_lock(iself->fBase.fPackage.fHandle);
	do {
		ret = TWMStorage_LoadAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_PACKAGE, jar,
			iself->fBase.fPackage.fSize);
	} while (ret == SLIM_E_WOULDBLOCK);
	wm_vhandle_unlock(iself->fBase.fPackage.fHandle);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadPackage] TWMStorage_LoadAppData:[%d]", ret));
		goto exit_1;
	}
	
	ret = TWMAppData_CreateManifest(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadPackage] TWMAppData_CreateManifest:[%d]", ret));
		goto exit_1;
	}
	
	ret = WMWdf_ParseManifest(&iself->fBase.fManifest);
	goto exit_0;
	
exit_1:
	wm_vhandle_free((slim_vhandle)iself->fBase.fPackage.fHandle);
	iself->fBase.fPackage.fHandle = slim_nil;
exit_0:
	TWMPersistentAppData_Unlock(self);
	return ret;
}

static void
TWMPersistentAppData_TidyPackage(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	/* delete jar data */
	if (iself->fBase.fPackage.fHandle != slim_nil) {
		wm_vhandle_free((slim_vhandle)iself->fBase.fPackage.fHandle);
		iself->fBase.fPackage.fHandle = slim_nil;
		iself->fBase.fPackage.fSize = 0;
	}
	TWMPersistentAppData_Unlock(self);
}

static slim_int
TWMPersistentAppData_SetPackageURL(TWMAppData self, TURLString in_url)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_DefaultCheckPackage(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_char *
TWMPersistentAppData_DefaultCheckPackageResult(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	return slim_nil;
}

static slim_int
TWMPersistentAppData_DefaultCheckWDF(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_char *
TWMPersistentAppData_DefaultCheckWDFResult(TWMAppData self)
{
	SLIM_ASSERT(self != slim_nil);
	
	return slim_nil;
}

static slim_int
TWMPersistentAppData_SetTrusted(TWMAppData self, slim_bool in_trusted, slim_int in_sig_type)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_SetSubscriberID(TWMAppData self, const slim_char *in_id)
{
	SLIM_ASSERT(self != slim_nil);
	
	return SLIM_WM_E_ILLEGAL_STATE;
}

static slim_int
TWMPersistentAppData_SetUserData(TWMAppData self, slim_opaque in_user_data)
{
	iTWMPersistentAppData *iself;
	slim_opaque tmp_user_data;
	slim_int tmp_state;
	slim_int ret;
	TWMUserDataClass *user_data_cls;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	
	tmp_user_data = iself->fBase.fUserDataClass.fUserData;
	tmp_state = iself->fBase.fUserDataClass.fState;
	user_data_cls = &iself->fBase.fUserDataClass;
	
	iself->fBase.fUserDataClass.fUserData = in_user_data;
	iself->fBase.fUserDataClass.fState = WM_USER_DATA_STATE_SET;
	
	do {
		ret = TWMStorage_SaveAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_APPUSR);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	/* data rollback when saving failed */
	if (ret != SLIM_E_OK) {
		iself->fBase.fUserDataClass.fUserData = tmp_user_data;
		iself->fBase.fUserDataClass.fState = tmp_state;
	} else {
		if (tmp_state == WM_USER_DATA_STATE_SET) {
			if (user_data_cls->fUserDataProc.fDeleteProc != slim_nil) {
				user_data_cls->fUserDataProc.fDeleteProc(user_data_cls->fContext, tmp_user_data);
			}
		}
	
	}
	
	TWMPersistentAppData_Unlock(self);
	
	return ret;
}

static slim_int
TWMPersistentAppData_LoadUserData(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	slim_int user_data_size;
	slim_int ret;
	slim_byte *user_data_buf;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	
	if (iself->fBase.fUserDataClass.fUserData != slim_nil ||
		iself->fBase.fUserDataClass.fState == WM_USER_DATA_STATE_SET) {
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	/* get size of user data file */
	ret = TWMStorage_AppDataSize(iself->fStorage, self, WM_STORAGE_FILE_TYPE_APPUSR);
	if (ret < 0) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadUserData] TWMStorage_AppDataSize:[%d]", ret));
		goto escape_0;
	}
	user_data_size = ret;
	
	user_data_buf = (slim_byte *)wm_memory_alloc(user_data_size);
	if (user_data_buf == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadUserData] Nor memory (wm_memory_alloc)"));
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}
	
	/* load to user data from user data file */
	do {
		ret = TWMStorage_LoadAppData(iself->fStorage, self, WM_STORAGE_FILE_TYPE_APPUSR,
			user_data_buf, user_data_size);
	} while (ret == SLIM_E_WOULDBLOCK);
	if (ret < 0) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadUserData] TWMStorage_LoadAppData:[%d]", ret));
		goto escape_1;
	}
	
	/* set user data */
	ret = iself->fBase.fUserDataClass.fUserDataProc.fDeserializeProc(
		iself->fBase.fUserDataClass.fContext, &iself->fBase.fUserDataClass.fUserData,
			user_data_buf, user_data_size);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_LoadUserData] WMUserDataDeserializeProc:[%d]", ret));
		goto escape_1;
	}
	
	iself->fBase.fUserDataClass.fState = WM_USER_DATA_STATE_SET;
	
	ret = SLIM_E_OK;
	
escape_1:
	wm_memory_free(user_data_buf);
escape_0:
	TWMPersistentAppData_Unlock(self);
	return ret;
}

static slim_int
TWMPersistentAppData_NodeID(TWMAppData self)
{
	iTWMPersistentAppData *iself;
	slim_int node_id;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMPersistentAppData_Lock(self);
	if (iself->fNode != slim_nil) {
	  	node_id = TWMStorage_NodeID(iself->fStorage, iself->fNode);
	 } else {
	  	node_id = iself->fBase.fNodeID;
	 }
	TWMPersistentAppData_Unlock(self);
	
	return node_id;
}

static slim_int
TWMPersistentAppData_CreatePref(TWMAppData self, TWMPref *out_pref)
{
	TWMGlobalData global_data;
	iTWMPersistentAppData *iself;
	slim_int ret;
	slim_int node_id;
	
	SLIM_ASSERT(self != slim_nil);

	node_id = TWMAppData_NodeID(self);
	if(node_id <= 0){
		ret = SLIM_E_INVAL;
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_CreatePref] Illegal node_id:[%d]", node_id));
		goto escape_0;
	}
	
	iself = TWMPersistentAppData_Lock(self);
	
	/* get global data */
	ret = TWMStorage_GlobalData(iself->fStorage, &global_data);
	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_CreatePref] TWMStorage_GlobalData:[%d]", ret));
		goto escape_1;
	}
	
	/* open pref */
	ret = TWMGlobalData_CreatePreference(global_data, node_id, out_pref);

	if (ret != SLIM_E_OK) {
		WM_DP(("[appdata] ERR: [TWMPersistentAppData_CreatePref] TWMGlobalData_CreatePreference:[%d]", ret));
	}
	
escape_1:
	TWMPersistentAppData_Unlock(self);
escape_0:
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
