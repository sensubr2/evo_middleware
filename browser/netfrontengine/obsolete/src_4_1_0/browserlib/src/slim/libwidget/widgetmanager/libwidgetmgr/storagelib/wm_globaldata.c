/*
 * wm_globaldata.c
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_globaldata_p.h> 

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static slim_bool TWMGlobalData_Initialize(TWMGlobalData self, TWMStorage in_storage);
static void TWMGlobalData_UserDataClassFinalize(TWMGlobalData self);
static void TWMGlobalData_DateInfoListFinalize(TWMGlobalData self);
static void TWMGlobalData_PrefListFinalize(TWMGlobalData self);
static void TWMGlobalData_PrefInfoListDelete(TWMGlobalData self);
static slim_int TWMGlobalData_SerializeUserData (TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len);
static slim_int TWMGlobalData_SerializeCustomSize(TWMGlobalData self);
static slim_int TWMGlobalData_SerializeCustom(TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len);
static slim_int TWMGlobalData_SerializePrefInfoSize(TWMGlobalData self);
static slim_int TWMGlobalData_SerializePrefInfo(TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len);
static slim_int TWMGlobalData_DeserializeUserData(TWMGlobalData self, slim_byte *in_data, slim_int in_buf_len);
static slim_bool WMGlobalData_CheckCustomDataSize(slim_int in_data_len);
static slim_int TWMGlobalData_DeserializeCustom(TWMGlobalData self, slim_byte *in_data, slim_int in_data_len);
static slim_bool WMGlobalData_CheckPrefDataSize(slim_int in_data_len);
static slim_int TWMGlobalData_DeserializePrefInfo(TWMGlobalData self, slim_byte *in_data, slim_int in_data_len);
static TWMPrefInfo * TWMGlobalData_PrefInfo(TWMGlobalData self, slim_int in_node_id);
static slim_bool TWMGlobalData_IsCreatedPref(TWMGlobalData self, slim_int in_node_id);
static slim_int TWMGlobalData_OpenPref(TWMGlobalData self, slim_int in_node_id, TWMPref in_rms);
static void TWMGlobalData_ClosePref(TWMGlobalData self, slim_int in_node_id);

#define WM_GLOBAL_DATA_COUSTOM_DATA_SIZE (28)
#define WM_GLOBAL_DATA_PREF_DATA_SIZE (8)

static const slim_int cGlobalDataType[] = {

	WM_STORAGE_FILE_TYPE_PREF_INFO,
	WM_STORAGE_FILE_TYPE_CUSTOM
};

WM_PROTECTED TWMGlobalData
WMGlobalData_New(TWMStorage in_storage)
{
	TWMGlobalData self;
	slim_int ret;

	SLIM_ASSERT(in_storage != slim_nil);

	self = (TWMGlobalData)wm_handle_alloc(sizeof(iTWMGlobalData));
	if (self == slim_nil) {
		WM_DP(("[globaldata] ERR: [WMGlobalData_New] No memory(wm_handle_alloc)"));
		goto escape_0;
	}

	ret = TWMGlobalData_Initialize(self, in_storage);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [WMGlobalData_New] No memory(TWMGlobalData_Initialize)"));
		wm_handle_free((slim_handle)self);
		self = slim_nil;
	}

escape_0:
	return self;
}

static slim_bool
TWMGlobalData_Initialize(TWMGlobalData self, TWMStorage in_storage)
{
	iTWMGlobalData *iself;
	slim_bool ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	iself->fStorage = in_storage;
	iself->fUserDataClass = (TWMGlobalUserDataClass *)wm_memory_alloc(sizeof(TWMGlobalUserDataClass));
	if (iself->fUserDataClass == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Initialize] No memory(wm_memory_alloc:UserDataClass) "));
		goto err_escape0;
	}
	iself->fUserDataClass->fContext = slim_nil;
	iself->fUserDataClass->fProc.fSerializeProc = slim_nil;
	iself->fUserDataClass->fProc.fDeserializeProc = slim_nil;
	iself->fUserDataClass->fProc.fDeleteProc = slim_nil;
	iself->fUserData = slim_nil;
	iself->fUserDataState = WM_GLOUSR_DATA_STATE_UNSET;

	ret = TOpaqueList_Initialize(&iself->fDateInfoList);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Initialize] No memory(TOpaqueList_Initialize:fDateInfoList) "));
		goto err_escape1;
	}
	
	ret = TOpaqueList_Initialize(&iself->fPrefList);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Initialize] No memory(TOpaqueList_Initialize:fPrefList)"));
		goto err_escape2;
	}

	ret = TOpaqueList_Initialize(&iself->fPrefInfoList);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Initialize] No memory(TOpaqueList_Initialize:fPrefInfoList)"));
		goto err_escape3;
	}

	TWMGlobalData_Unlock(self);
	return slim_true;
	
err_escape3:
	TWMGlobalData_PrefListFinalize(self);
err_escape2:
	TWMGlobalData_DateInfoListFinalize(self);
err_escape1:
	TWMGlobalData_UserDataClassFinalize(self);
err_escape0:
	TWMGlobalData_Unlock(self);
	return slim_false;
}

WM_API  void
TWMGlobalData_Delete(TWMGlobalData self)
{
	SLIM_ASSERT(self != slim_nil);

	/* fUserDataClass Delete */
	TWMGlobalData_UserDataClassFinalize(self);

	/* fDateInfoList Delete */
	TWMGlobalData_DateInfoListFinalize(self);

	/* fPrefList Delete */
	TWMGlobalData_PrefListFinalize(self);

	/* fPrefInfoList Delete */
	TWMGlobalData_PrefInfoListDelete(self);

	/* TWMGlobalData Instance free */
	wm_handle_free((slim_handle)self);

	return;
}

static void
TWMGlobalData_UserDataClassFinalize(TWMGlobalData self)
{
	iTWMGlobalData *iself;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	if (iself->fUserDataClass != slim_nil) {
		if (iself->fUserDataClass->fProc.fDeleteProc != slim_nil) {
			iself->fUserDataClass->fProc.fDeleteProc(iself->fUserDataClass->fContext, iself->fUserData);
		}
		wm_memory_free(iself->fUserDataClass);
		iself->fUserDataClass = slim_nil;
	}
	TWMGlobalData_Unlock(self);

	return;
}

static void
TWMGlobalData_DateInfoListFinalize(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	TWMDateInfo *date_info;
	slim_pix prev_pix;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);

	pix = TOpaqueList_First(&iself->fDateInfoList);
	while (pix != slim_pix_nil) {
		date_info = (TWMDateInfo *)TOpaqueList_GetItem(&iself->fDateInfoList, pix);
		wm_memory_free(date_info);
		prev_pix = pix;
		pix = TOpaqueList_Next(&iself->fDateInfoList, pix);
		TOpaqueList_Remove(&iself->fDateInfoList, prev_pix);
	}
	TOpaqueList_Finalize(&iself->fDateInfoList);
	TWMGlobalData_Unlock(self);

	return;
}

static void
TWMGlobalData_PrefListFinalize(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	TWMPrefOpen *rms_open;
	iTWMPref *irms;
	slim_pix prev_pix;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefList);
	while (pix != slim_pix_nil) {
		rms_open = (TWMPrefOpen *)TOpaqueList_GetItem(&iself->fPrefList, pix);
		irms = TWMPref_Lock(rms_open->fPref);
		TWMStorage_DeletePreference(irms->fStorage, irms->fCookie);
		TWMPref_Unlock(rms_open->fPref);
		wm_handle_free((slim_handle)rms_open->fPref);
		wm_memory_free(rms_open);
		prev_pix = pix;
		pix = TOpaqueList_Next(&iself->fPrefList, pix);
		TOpaqueList_Remove(&iself->fPrefList, prev_pix);
	}
	TOpaqueList_Finalize(&iself->fPrefList);
	TWMGlobalData_Unlock(self);

	return;
}

static void
TWMGlobalData_PrefInfoListDelete(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix prev_pix;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		rms_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iself->fPrefInfoList, pix);
		wm_memory_free(rms_info);
		prev_pix = pix;
		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
		TOpaqueList_Remove(&iself->fPrefInfoList, prev_pix);
	}
	TOpaqueList_Finalize(&iself->fPrefInfoList);
	TWMGlobalData_Unlock(self);

	return;
}

WM_API slim_int
TWMGlobalData_CreatePreference(TWMGlobalData self, slim_int in_node_id, TWMPref *out_rms)
{
	iTWMGlobalData *iself;
	iTWMPref *irms;
	TWMStoragePrefCookie *cookie;
	TWMPrefInfo *rms_info;
	slim_bool ret_bool;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);

	rms_info = TWMGlobalData_PrefInfo(self, in_node_id);
	if (rms_info == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_CreatePreference] Pref Not Found(Not PrefInfoList )"));
		ret = SLIM_E_NOTFOUND;
		goto escape_0;
	}

	ret_bool = TWMGlobalData_IsCreatedPref(self, in_node_id);
	if (ret_bool != slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_CreatePreference] Pref is already created"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}

	ret = TWMStorage_CreatePreference(iself->fStorage, in_node_id, &cookie);
	if (ret != SLIM_E_OK) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_CreatePreference] TWMStorage_CreatePreference error code(%d)", ret));
		goto escape_0;
	}

	*out_rms =  (TWMPref)wm_handle_alloc(sizeof(iTWMPref));
	if (*out_rms == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_CreatePreference] No memory(wm_handle_alloc:TWMPref create error)"));
		TWMStorage_DeletePreference(iself->fStorage, cookie);
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

	irms = TWMPref_Locate(*out_rms);
	irms->fStorage = iself->fStorage;
	irms->fGlobalData = self;
	irms->fCookie = cookie;
	irms->fPrefInfo = rms_info;
	irms->fPrefData = slim_nil;
	irms->fPrefDataSize = 0;
	irms->fOpenType = -1;
	TWMPref_Unlocate(*out_rms);

	ret = TWMGlobalData_OpenPref(self, in_node_id, *out_rms);
	if (ret != SLIM_E_OK) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_CreatePreference] No memory(TOpaqueList_Append:TWMPrefOpen append error)"));
		TWMStorage_DeletePreference(iself->fStorage, cookie);
		wm_handle_free((slim_handle)*out_rms);
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

escape_0:
	TWMGlobalData_Unlock(self);
	return ret;
}

WM_API slim_int
TWMPref_Size(TWMPref self)
{
	iTWMPref *iself;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMPref_Lock(self);
	ret = iself->fPrefInfo->fSize;	
	TWMPref_Unlock(self);

	return ret;
}

WM_API slim_int 
TWMPref_Open(TWMPref self, slim_int in_type)
{
	iTWMPref *iself;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	
	if (in_type != WM_PREF_MODE_READ && in_type != WM_PREF_MODE_WRITE) {
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	
	iself = TWMPref_Lock(self);
	iself->fOpenType = in_type;
	
	if (in_type == WM_PREF_MODE_READ) {
		ret = TWMStorage_RopenPref(iself->fStorage, iself->fCookie);
	} else if (in_type == WM_PREF_MODE_WRITE) {
		iself->fPrefOldDataSize = iself->fPrefInfo->fSize;
		iself->fPrefInfo->fSize = 0;
		ret = TWMStorage_WopenPref(iself->fStorage, iself->fCookie);
	} else {
		SLIM_ASSERT(0);
		ret = SLIM_E_GENERIC;
	}
	TWMPref_Unlock(self);
	return ret;
}

WM_API slim_int
TWMPref_Read(TWMPref self, slim_byte *out_buff, slim_int in_buff_size)
{
	iTWMPref *iself;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMPref_Lock(self);

	do {
		ret = TWMStorage_ReadPref(iself->fStorage, out_buff, in_buff_size, iself->fCookie);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	if (ret == SLIM_E_OK) {
		ret = in_buff_size;
	}

	TWMPref_Unlock(self);
	return ret;
}

WM_API slim_int
TWMPref_Write(TWMPref self, slim_byte *in_data, slim_int in_data_size)
{
	iTWMPref *iself;
	slim_int  ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMPref_Lock(self);
	iself->fPrefInfo->fSize += in_data_size;

	do {
		ret = TWMStorage_WritePref(iself->fStorage, in_data, in_data_size, iself->fCookie);
	} while (ret == SLIM_E_WOULDBLOCK);

	TWMPref_Unlock(self);
	return ret;
}

WM_API slim_int 
TWMPref_Close(TWMPref self)
{
	iTWMPref *iself;
	slim_int  ret;

	SLIM_ASSERT(self != slim_nil);
	iself = TWMPref_Lock(self);
	ret = TWMStorage_ClosePref(iself->fStorage, iself->fCookie);
	if (ret != SLIM_E_OK) {
		iself->fPrefInfo->fSize = iself->fPrefOldDataSize;
	}
	iself->fOpenType = -1;
	TWMPref_Unlock(self);
	
	return ret;
}

WM_API slim_int
TWMPref_Rollback(TWMPref self)
{
	iTWMPref *iself;
	slim_int  ret = SLIM_E_OK;

	SLIM_ASSERT(self != slim_nil);
	iself = TWMPref_Lock(self);
	
	if (iself->fOpenType == -1) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}

	if (iself->fOpenType == WM_PREF_MODE_READ) {
		TWMStorage_ClosePref(iself->fStorage, iself->fCookie);
		ret = SLIM_E_OK;
		goto bailout_0;
	} else if (iself->fOpenType == WM_PREF_MODE_WRITE) {
		ret = TWMStorage_RollbackPref(iself->fStorage, iself->fCookie);
		if (ret == SLIM_E_OK) {
			iself->fPrefInfo->fSize = iself->fPrefOldDataSize;
		}
	} else {
		SLIM_ASSERT(0);
	}

bailout_0:
	iself->fOpenType = -1;
	TWMPref_Unlock(self);
	return ret;
}

WM_API void
TWMPref_Delete(TWMPref self)
{
	iTWMPref *iself;
	SLIM_ASSERT(self != slim_nil);

	iself = TWMPref_Lock(self);
	TWMStorage_DeletePreference(iself->fStorage, iself->fCookie);
	TWMGlobalData_ClosePref(iself->fGlobalData, iself->fPrefInfo->fNodeID);
	TWMPref_Unlock(self);
	wm_handle_free((slim_handle)self);
}

static slim_int
TWMGlobalData_SerializeUserData (TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len)
{
	iTWMGlobalData *iself;
	WMGlobalUserDataSerializeProc serialize_proc;
	slim_opaque user_data;
	slim_opaque context;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	serialize_proc = iself->fUserDataClass->fProc.fSerializeProc;
	context = iself->fUserDataClass->fContext;
	user_data = iself->fUserData;
	TWMGlobalData_Unlock(self);

	if (serialize_proc == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_SerializeUserData]Not Set WMGlobalUserDataSerializeProc"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	ret = serialize_proc(context, user_data, out_buf, in_buf_len);

escape_0:
	return ret;
}

static slim_int
TWMGlobalData_SerializeCustomSize(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	TOpaqueList *list;
	slim_int total_push_data_size;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	list = &iself->fDateInfoList;
	TWMGlobalData_Unlock(self);

	total_push_data_size = 0;

	pix = TOpaqueList_First(list);
	while (pix != slim_pix_nil) {
		/* Node ID */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_CREATE: Days */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_CREATE: Msec */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_UPDATE: Days */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_UPDATE: Msec */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_EXEC: Days */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_EXEC: Msec */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		pix = TOpaqueList_Next(list, pix);
	}

	return total_push_data_size;
}

static slim_int
TWMGlobalData_SerializeCustom(TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len)
{
	iTWMGlobalData *iself;
	TWMDateInfo *date_info;
	TOpaqueList *list;
	slim_pix pix;
	slim_int offset;
	slim_int size;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	size = TWMGlobalData_SerializeCustomSize(self);
	if (out_buf == slim_nil) {
		ret = size;
		goto escape_0;
	}
	if(in_buf_len < size) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_SerializeCustom] Argument in_buf_len is smaller than Syrian rye size"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	iself = TWMGlobalData_Lock(self);
	list = &iself->fDateInfoList;
	TWMGlobalData_Unlock(self);

	offset = 0;
	pix = TOpaqueList_First(list);
	while (pix != slim_pix_nil) {
		date_info = (TWMDateInfo *)TOpaqueList_GetItem(list, pix);

		/* Node ID */
		wmutil_serialized_data(out_buf, &offset, date_info->fNodeID);

		/* WM_DATEINFO_TYPE_CREATE: Days */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_CREATE].day);
		/* WM_DATEINFO_TYPE_CREATE: Msec */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_CREATE].msec);

		/* WM_DATEINFO_TYPE_UPDATE: Days */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_UPDATE].day);
		/* WM_DATEINFO_TYPE_UPDATE: Msec */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_UPDATE].msec);

		/* WM_DATEINFO_TYPE_EXEC: Days */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_EXEC].day);
		/* WM_DATEINFO_TYPE_EXEC: Msec */
		wmutil_serialized_data(out_buf, &offset, date_info->fTime[WM_DATEINFO_TYPE_EXEC].msec);

		pix = TOpaqueList_Next(list, pix);
	}
	SLIM_ASSERT(size == offset);

	ret = offset;

escape_0:
	return ret;
}

static slim_int
TWMGlobalData_SerializePrefInfoSize(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	slim_int total_push_data_size;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);

	total_push_data_size = 0;

	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		/* Node ID */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		/* size */
		total_push_data_size += WM_UTIL_32BIT_DATA_SIZE;

		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
	}
	TWMGlobalData_Unlock(self);

	return total_push_data_size;
}

static slim_int
TWMGlobalData_SerializePrefInfo(TWMGlobalData self, slim_byte *out_buf, slim_int in_buf_len)
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix pix;
	slim_int offset;
	slim_int size;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	size = TWMGlobalData_SerializePrefInfoSize(self);
	if (out_buf == slim_nil) {
		ret = size;
		goto escape_0;
	}
	if(in_buf_len < size) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_SerializePrefInfo] Argument in_buf_len is smaller than Syrian rye size"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	iself = TWMGlobalData_Lock(self);
	offset = 0;
	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		rms_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iself->fPrefInfoList, pix);

		/* Node ID */
		wmutil_serialized_data(out_buf, &offset, rms_info->fNodeID);

		/* size */
		wmutil_serialized_data(out_buf, &offset, rms_info->fSize);

		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
	}
	TWMGlobalData_Unlock(self);
	SLIM_ASSERT(size == offset);

	ret = offset;

escape_0:
	return ret;
}

static slim_int
TWMGlobalData_DeserializeUserData(TWMGlobalData self, slim_byte *in_data, slim_int in_buf_len)
{
	iTWMGlobalData *iself;
	WMGlobalUserDataDeserializeProc deserialize_proc;
	WMGlobalUserDataDeleteProc delete_proc;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	iself = TWMGlobalData_Lock(self);
	deserialize_proc = iself->fUserDataClass->fProc.fDeserializeProc;
	delete_proc = iself->fUserDataClass->fProc.fDeleteProc;
	TWMGlobalData_Unlock(self);

	if (deserialize_proc == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializeUserData]Not Set WMGlobalUserDataDeserializeProc"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	iself = TWMGlobalData_Lock(self);
	if ((iself->fUserDataState == WM_GLOUSR_DATA_STATE_SET)
		&& (delete_proc != slim_nil)){
			delete_proc(iself->fUserDataClass->fContext, iself->fUserData);
	}
	ret = deserialize_proc(iself->fUserDataClass->fContext, &iself->fUserData, in_data, in_buf_len);
	iself->fUserDataState = WM_GLOUSR_DATA_STATE_SET;
	TWMGlobalData_Unlock(self);

escape_0:
	return ret;
}

static slim_bool
WMGlobalData_CheckCustomDataSize(slim_int in_data_len)
{
	slim_bool ret;
	slim_int mod;

	SLIM_ASSERT(in_data_len >= 0);

	mod = in_data_len % WM_GLOBAL_DATA_COUSTOM_DATA_SIZE;

	if (mod == 0) {
		ret = slim_true;
	} else {
		ret = slim_false;
	}

	return ret;
	
}

static slim_int
TWMGlobalData_DeserializeCustom(TWMGlobalData self, slim_byte *in_data, slim_int in_data_len)
{
	iTWMGlobalData *iself;
	TWMDateInfo *date_info;
	slim_pix pix;
	slim_int offset;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	
	if (in_data == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializeCustom]Argument invalid (in_data Null)"));
		ret = SLIM_E_INVAL;
		goto err_escape0;
	}
	if (WMGlobalData_CheckCustomDataSize(in_data_len) == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializeCustom]Argument invalid (in_data_len)"));
		ret = SLIM_E_INVAL;
		goto err_escape0;
	}

	offset = 0;

	while (offset < in_data_len) {
		date_info = (TWMDateInfo *)wm_memory_alloc(sizeof(TWMDateInfo));
		if (date_info == slim_nil) {
			WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializeCustom]No Memory(wm_memory_alloc:TWMDateInfo Create error)"));
			ret = SLIM_E_NOMEM;
			goto err_escape1;
		}
	
		/* Node ID */
		date_info->fNodeID = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_CREATE: Days */
		date_info->fTime[WM_DATEINFO_TYPE_CREATE].day = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_CREATE: Msec */
		date_info->fTime[WM_DATEINFO_TYPE_CREATE].msec = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_UPDATE: Days */
		date_info->fTime[WM_DATEINFO_TYPE_UPDATE].day = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_UPDATE: Msec */
		date_info->fTime[WM_DATEINFO_TYPE_UPDATE].msec = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		/* WM_DATEINFO_TYPE_EXEC: Days */
		date_info->fTime[WM_DATEINFO_TYPE_EXEC].day = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;
		/* WM_DATEINFO_TYPE_EXEC: Msec */
		date_info->fTime[WM_DATEINFO_TYPE_EXEC].msec = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		iself = TWMGlobalData_Lock(self);
		pix = TOpaqueList_Append(&iself->fDateInfoList, (slim_opaque)date_info);
		TWMGlobalData_Unlock(self);
		if (pix == slim_pix_nil) {
			WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializeCustom]No Memory(TOpaqueList_Append error)"));
			ret = SLIM_E_NOMEM;
			goto err_escape2;
		}
	}
	SLIM_ASSERT(offset == in_data_len);

	return SLIM_E_OK;

err_escape2:
	wm_memory_free(date_info);
err_escape1:
	TWMGlobalData_DateInfoListFinalize(self);
err_escape0:
	return ret;
}

static slim_bool
WMGlobalData_CheckPrefDataSize(slim_int in_data_len)
{
	slim_bool ret;
	slim_int mod;

	SLIM_ASSERT(in_data_len >= 0);

	mod = in_data_len % WM_GLOBAL_DATA_PREF_DATA_SIZE;
	
	if (mod == 0) {
		ret = slim_true;
	} else {
		ret = slim_false;
	}

	return ret;
	
}

static slim_int
TWMGlobalData_DeserializePrefInfo(TWMGlobalData self, slim_byte *in_data, slim_int in_data_len)
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix pix;
	slim_int offset;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	
	if (in_data == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializePrefInfo]Argument invalid (in_data Null)"));
		ret = SLIM_E_INVAL;
		goto err_escape0;
	}
	if (WMGlobalData_CheckPrefDataSize(in_data_len) == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializePrefInfo]Argument invalid (in_data_len)"));
		ret = SLIM_E_INVAL;
		goto err_escape0;
	}

	offset = 0;

	while (offset < in_data_len) {
		rms_info = (TWMPrefInfo *)wm_memory_alloc(sizeof(TWMPrefInfo));
		if (rms_info == slim_nil) {
			WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializePrefInfo]No Memory(wm_memory_alloc:TWMPrefInfo Create error)"));
			ret = SLIM_E_NOMEM;
			goto err_escape1;
		}
	
		/* Node ID */
		rms_info->fNodeID = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		/* Size */
		rms_info->fSize = WM_UTIL_READ_INT32(in_data, offset);
		offset += WM_UTIL_32BIT_DATA_SIZE;

		iself = TWMGlobalData_Lock(self);
		pix = TOpaqueList_Append(&iself->fPrefInfoList, (slim_opaque)rms_info);
		TWMGlobalData_Unlock(self);
		if (pix == slim_pix_nil) {
			WM_DP(("[globaldata] ERR: [TWMGlobalData_DeserializePrefInfo]No Memory(TOpaqueList_Append error)"));
			ret = SLIM_E_NOMEM;
			goto err_escape2;
		}
	}
	SLIM_ASSERT(offset == in_data_len);

	return SLIM_E_OK;

err_escape2:
	wm_memory_free(rms_info);
err_escape1:
	TWMGlobalData_PrefInfoListDelete(self);
err_escape0:
	return ret;
}

WM_PROTECTED slim_int
TWMGlobalData_Serialize(TWMGlobalData self, slim_int in_file_type, slim_byte *out_buff, slim_int in_buff_len)
{
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR ||
			 
				in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM ||
				in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO);
	
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ret = TWMGlobalData_SerializeUserData(self, out_buff, in_buff_len);
		break;

	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ret = TWMGlobalData_SerializeCustom(self, out_buff, in_buff_len);
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ret = TWMGlobalData_SerializePrefInfo(self, out_buff, in_buff_len);
		break;
	default :
		SLIM_ASSERT(0);
		ret = SLIM_E_GENERIC;
	}
	
	return ret;
}

WM_PROTECTED slim_int
TWMGlobalData_Deserialize(TWMGlobalData self, slim_int in_file_type, slim_byte *in_data, slim_int in_data_len)
{
	slim_int ret = SLIM_E_GENERIC;
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR ||
				in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM ||
				in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO);
	SLIM_ASSERT(in_data != slim_nil);
	SLIM_ASSERT(in_data_len > 0);

	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ret = TWMGlobalData_DeserializeUserData(self, in_data, in_data_len);
		break;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ret = TWMGlobalData_DeserializeCustom(self, in_data, in_data_len);
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ret = TWMGlobalData_DeserializePrefInfo(self, in_data, in_data_len);
		break;
	default :
		SLIM_ASSERT(0);
	}

	return ret;
}

WM_PROTECTED slim_int
TWMGlobalData_AddPref(TWMGlobalData self, slim_int in_node_id, slim_int in_size) 
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix pix;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	if (in_node_id <= 0 || in_size < 0) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_AddPref] Argument invalid"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}

	rms_info = (TWMPrefInfo *)wm_memory_alloc(sizeof(TWMPrefInfo));
	if (rms_info == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_AddPref] No memory(wm_memory_alloc:TWMPrefInfo Create error)"));
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

	rms_info->fNodeID = in_node_id;
	rms_info->fSize = in_size;

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_Append(&iself->fPrefInfoList, (slim_opaque)rms_info);
	TWMGlobalData_Unlock(self);
	if (pix == slim_pix_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_AddPref] No memory(TOpaqueList_Append:Append error)"));
		wm_memory_free(rms_info);
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

	ret = SLIM_E_OK;

escape_0:
	return ret;
}

WM_PROTECTED void
TWMGlobalData_RemovePref(TWMGlobalData self, slim_int in_node_id) 
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		rms_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iself->fPrefInfoList, pix);
		if (rms_info->fNodeID == in_node_id) {
			wm_memory_free(rms_info);
			TOpaqueList_Remove(&iself->fPrefInfoList, pix);
			break;
		}
		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
	}
	TWMGlobalData_Unlock(self);
}

static TWMPrefInfo *
TWMGlobalData_PrefInfo(TWMGlobalData self, slim_int in_node_id)
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	TWMPrefInfo *rms_info_work;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);

	rms_info = slim_nil;

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		rms_info_work = (TWMPrefInfo *)TOpaqueList_GetItem(&iself->fPrefInfoList, pix);
		if (rms_info_work->fNodeID == in_node_id) {
			rms_info = rms_info_work;
			break;
		}
		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
	}
	TWMGlobalData_Unlock(self);

	return rms_info;
}

static slim_bool
TWMGlobalData_IsCreatedPref(TWMGlobalData self, slim_int in_node_id)
{
	iTWMGlobalData *iself;
	TWMPrefOpen *rms_open;
	slim_pix pix;
	slim_bool ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);

	ret = slim_false;

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefList);
	while (pix != slim_pix_nil) {
		rms_open = (TWMPrefOpen *)TOpaqueList_GetItem(&iself->fPrefList, pix);
		if (rms_open->fNodeID == in_node_id) {
			ret = slim_true;
			break;
		}
		pix = TOpaqueList_Next(&iself->fPrefList, pix);
	}
	TWMGlobalData_Unlock(self);

	return ret;
}

static slim_int
TWMGlobalData_OpenPref(TWMGlobalData self, slim_int in_node_id, TWMPref in_rms)
{
	iTWMGlobalData *iself;
	TWMPrefOpen *rms_open;
	slim_pix pix;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	SLIM_ASSERT(in_rms != slim_nil);

	rms_open = (TWMPrefOpen *)wm_memory_alloc(sizeof(TWMPrefOpen));
	if (rms_open == slim_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_OpenPref] No memory(wm_memory_alloc:TWMPrefOpen create error)"));
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

	rms_open->fNodeID = in_node_id;
	rms_open->fPref = in_rms;
	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_Append(&iself->fPrefList, (slim_opaque)rms_open);
	TWMGlobalData_Unlock(self);
	if (pix == slim_pix_nil) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_OpenPref] No memory(TOpaqueList_Append:Append error)"));
		wm_memory_free(rms_open);
		ret = SLIM_E_NOMEM;
		goto escape_0;
	}

	ret = SLIM_E_OK;

escape_0:
	return ret;
}

static void
TWMGlobalData_ClosePref(TWMGlobalData self, slim_int in_node_id)
{
	iTWMGlobalData *iself;
	TWMPrefOpen *rms_open;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefList);
	while (pix != slim_pix_nil) {
		rms_open = (TWMPrefOpen *)TOpaqueList_GetItem(&iself->fPrefList, pix);
		if (rms_open->fNodeID == in_node_id) {
			wm_memory_free(rms_open);
			TOpaqueList_Remove(&iself->fPrefList, pix);
			break;
		}
		pix = TOpaqueList_Next(&iself->fPrefList, pix);
	}
	SLIM_ASSERT(pix != slim_pix_nil);
	TWMGlobalData_Unlock(self);
}

WM_PROTECTED slim_int
TWMGlobalData_PrefDataSize(TWMGlobalData self, slim_int in_node_id)
{
	iTWMGlobalData *iself;
	TWMPrefInfo *rms_info;
	slim_pix pix;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_id > 0);

	ret = SLIM_E_NOTFOUND;

	iself = TWMGlobalData_Lock(self);
	pix = TOpaqueList_First(&iself->fPrefInfoList);
	while (pix != slim_pix_nil) {
		rms_info = (TWMPrefInfo *)TOpaqueList_GetItem(&iself->fPrefInfoList, pix);
		if (rms_info->fNodeID == in_node_id) {
			ret = rms_info->fSize;
			break;
		}
		pix = TOpaqueList_Next(&iself->fPrefInfoList, pix);
	}
	TWMGlobalData_Unlock(self);

	return ret;
}

WM_API slim_int 
TWMGlobalData_DateInfo(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *out_time)
{
	iTWMGlobalData *iself;
	TWMDateInfo *date_info;
	TOpaqueList *list;
	slim_pix pix;

	SLIM_ASSERT(out_time != slim_nil);

	if(in_type < 0 || in_type >= WM_DATEINFO_TYPES){
		return SLIM_E_INVAL;
	}
	
	iself = TWMGlobalData_Lock(self);
	list = &iself->fDateInfoList;
	TWMGlobalData_Unlock(self);

	pix = TOpaqueList_First(list);
	while (pix != slim_pix_nil) {
		date_info = (TWMDateInfo *)TOpaqueList_GetItem(list, pix);
		if(date_info->fNodeID == in_node_id){
			slim_memcpy(out_time, &date_info->fTime[in_type], sizeof(slim_time));
			goto bailout_0;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	return SLIM_E_NOTFOUND;
	
bailout_0:	
	return SLIM_E_OK;
}

/*	set dateinfo to dateinfolist.
*	inout_time: this fuction set  time from this param, if succeed, return old time to this param
*/
slim_int 
TWMGlobalData_DateInfoList_Set(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *inout_time)
{
	iTWMGlobalData *iself;
	TWMDateInfo *date_info;
	TOpaqueList *list;
	slim_pix pix;
	slim_int ret;
	slim_time tmp_time = {0}; 
	
	if(in_type < 0 && in_type >= WM_DATEINFO_TYPES){
		return SLIM_E_INVAL;
	}
	if (inout_time == slim_nil){
		return SLIM_E_INVAL;
	}
	
	iself = TWMGlobalData_Lock(self);
	list = &iself->fDateInfoList;
	TWMGlobalData_Unlock(self);

	pix = TOpaqueList_First(list);
	while (pix != slim_pix_nil) {
		date_info = (TWMDateInfo *)TOpaqueList_GetItem(list, pix);
		if(date_info->fNodeID == in_node_id){
			slim_memcpy(&tmp_time, &date_info->fTime[in_type], sizeof(slim_time));
			slim_memcpy(&date_info->fTime[in_type], inout_time, sizeof(slim_time));
			ret = SLIM_E_OK;
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	/*if not find, we create it*/
	if (pix == slim_pix_nil){
		date_info = (TWMDateInfo *)wm_memory_alloc(sizeof(TWMDateInfo));
		if (date_info == slim_nil){
			ret = SLIM_E_NOMEM;
			goto bailout_0;
		}
		date_info->fNodeID = in_node_id;
		slim_memcpy(&date_info->fTime[in_type], inout_time, sizeof(slim_time));
		pix = TOpaqueList_Append(list, (slim_opaque)date_info);
		if (pix == slim_pix_nil) {
			wm_memory_free(date_info);
			ret = SLIM_E_NOMEM;
			goto bailout_0;
		}
	}
	slim_memcpy(inout_time, &tmp_time, sizeof(slim_time));
	return SLIM_E_OK;
	
bailout_0:	
	return ret;
}

WM_API  slim_int 
TWMGlobalData_SetDateInfo(TWMGlobalData self, slim_int in_node_id, slim_int in_type, slim_time *in_time)
{
	iTWMGlobalData *iself;
	TWMStorage storage;
	slim_time inout_time;
	slim_int ret;

	slim_memcpy(&inout_time, in_time, sizeof(slim_time));
	ret = TWMGlobalData_DateInfoList_Set(self, in_node_id, in_type, &inout_time);
	if (ret != SLIM_E_OK){
		goto bailout_0;
	}

	iself = TWMGlobalData_Lock(self);
	storage = iself->fStorage;
	TWMGlobalData_Unlock(self);
	
	/*save dateinfo to storage*/
	do {
		ret = TWMStorage_SaveGlobalData(storage, self, WM_STORAGE_FILE_TYPE_CUSTOM);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	if (ret != SLIM_E_OK){
		/*rollback*/
		TWMGlobalData_DateInfoList_Set(self, in_node_id, in_type, &inout_time);
		goto bailout_0;
	}
	
	return SLIM_E_OK;
	
bailout_0:	
	return ret;
}

WM_API slim_int 
TWMGlobalData_SetUserDataProc(TWMGlobalData self, TWMGlobalUserDataProc *in_user_data_class, slim_opaque in_context)
{
	TWMGlobalUserDataClass *user_data_cls;
	iTWMGlobalData *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_user_data_class->fSerializeProc == slim_nil ||
		in_user_data_class->fDeserializeProc == slim_nil ||
		in_user_data_class->fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserDataProc] UserDataProc are not set"));
		ret = SLIM_E_INVAL;
		goto escape_0;
	}
	
	iself = TWMGlobalData_Lock(self);
	
	user_data_cls = iself->fUserDataClass;
	if (user_data_cls->fProc.fSerializeProc != slim_nil ||
		user_data_cls->fProc.fDeserializeProc != slim_nil ||
		user_data_cls->fProc.fDeleteProc != slim_nil) {
		WM_DP(("[appdata] ERR: [TWMAppData_SetUserDataProc] UserDataProc basics are sets"));
		ret = SLIM_E_INVAL;
		goto escape_1;
	}
	user_data_cls->fProc = *in_user_data_class;
	user_data_cls->fContext = in_context;
	
	ret = SLIM_E_OK;
	
escape_1:
	TWMGlobalData_Unlock(self);
escape_0:
	return ret;

}

WM_API  slim_int 
TWMGlobalData_SetUserData(TWMGlobalData self, slim_opaque in_user_data)
{
	iTWMGlobalData *iself;
	TWMStorage storage;
	slim_opaque tmp_user_data;
	TWMGlobalUserDataClass *user_data_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMGlobalData_Locate(self);
	user_data_cls = iself->fUserDataClass;
	TWMGlobalData_Unlocate(self);

	if (user_data_cls->fProc.fSerializeProc == slim_nil ||
		user_data_cls->fProc.fDeserializeProc == slim_nil ||
		user_data_cls->fProc.fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMGlobalData_SetUserData] UserDataProc are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	iself = TWMGlobalData_Lock(self);
	storage = iself->fStorage;
	tmp_user_data = iself->fUserData;
	iself->fUserData = in_user_data;
	
	do {
		ret = TWMStorage_SaveGlobalData(storage, self, WM_STORAGE_FILE_TYPE_GLOUSR);
	} while (ret == SLIM_E_WOULDBLOCK);
	
	if (ret == SLIM_E_OK){
		/* dispose old userdata */
		if (iself->fUserDataState == WM_GLOUSR_DATA_STATE_SET){
			user_data_cls->fProc.fDeleteProc(user_data_cls->fContext, tmp_user_data);
		}
		iself->fUserDataState = WM_GLOUSR_DATA_STATE_SET;
	}
	else {
		/* data rollback when saving failed */
		iself->fUserData = tmp_user_data;
	}
	TWMGlobalData_Unlock(self);
	
escape_0:	
	return ret;
}

WM_API slim_int 
TWMGlobalData_LoadUserData(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	TWMStorage   storage;
	TWMGlobalUserDataClass *user_data_cls;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMGlobalData_Lock(self);
	storage = iself->fStorage;
	user_data_cls = iself->fUserDataClass;
	TWMGlobalData_Unlock(self);

	if (user_data_cls->fProc.fSerializeProc == slim_nil ||
		user_data_cls->fProc.fDeserializeProc == slim_nil ||
		user_data_cls->fProc.fDeleteProc == slim_nil) {
		WM_DP(("[appdata] ERR: [TWMGlobalData_LoadUserData] UserDataProc are not set"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto escape_0;
	}
	
	ret = TWMStorage_LoadGlobalData(storage, self, WM_STORAGE_FILE_TYPE_GLOUSR);
	if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
		WM_DP(("[storage] ERR: [TWMGlobalData_LoadUserData] TWMStorage_LoadGlobalData Error[%d]", ret));		
	}
	
escape_0:	
	return ret;
}

WM_API slim_opaque 
TWMGlobalData_UserData(TWMGlobalData self)
{
	iTWMGlobalData *iself;
	slim_opaque  out_user_data;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMGlobalData_Lock(self);
	out_user_data = iself->fUserData;
	TWMGlobalData_Unlock(self);
	
	return out_user_data;
}

WM_API slim_int
TWMGlobalData_Reload(TWMGlobalData self)
{

	iTWMGlobalData *iself;
	TWMStorage   storage;
	slim_int num;
	slim_int i;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);
	
	/* empty old dateinfolist */

	TWMGlobalData_DateInfoListFinalize(self);
	
	/* empty old prefinfolist */
	TWMGlobalData_PrefInfoListDelete(self);

	/*initialize */
	iself = TWMGlobalData_Lock(self);
	ret = TOpaqueList_Initialize(&iself->fDateInfoList);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Reload] No memory(TOpaqueList_Initialize:fDateInfoList) "));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}

	ret = TOpaqueList_Initialize(&iself->fPrefInfoList);
	if (ret == slim_false) {
		WM_DP(("[globaldata] ERR: [TWMGlobalData_Reload] No memory(TOpaqueList_Initialize:fPrefInfoList)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	storage = iself->fStorage;
	TWMGlobalData_Unlock(self);
	
	num = sizeof(cGlobalDataType) / sizeof(slim_int);
	for (i = 0; i < num; i++) {
		ret = TWMStorage_LoadGlobalData(storage, self, cGlobalDataType[i]);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
			WM_DP(("[storage] ERR: [TWMGlobalData_Reload] TWMStorage_LoadGlobalData Error[%d]", ret));
			goto bailout_0;
		}
	}
	return SLIM_E_OK;

bailout_1:
	TWMGlobalData_Unlock(self);
bailout_0:
	return ret;

}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef WM_TEST
#include <unittest/libwidgetmgrtest/wm_globaldata_test.c>
#endif /* WM_TEST */
