/*
	nf_widget_peer_ucm.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_WIDGET_USE_UCM
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/wdgtpref.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>

struct iTUCMWidgetPackage_ {
	TWMStorage fStorage;
	slim_int fContentID;
	TWMAppData fAppData;
	slim_handle fPackageStream;
	slim_int fState;
};
typedef struct iTUCMWidgetPackage_ iTUCMWidgetPackage;
typedef struct iTUCMWidgetPackage_ **TUCMWidgetPackage;

enum {
	WMLIB_STATE_NEUTRAL,
	WMLIB_STATE_LOADED
};

#define TUCMWidgetPackage_Lock(self)		((iTUCMWidgetPackage *)slim_handle_lock((slim_handle)(self)))
#define TUCMWidgetPackage_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TUCMWidgetPackage_Locate(self)		((iTUCMWidgetPackage *)slim_handle_locate((slim_handle)(self)))
#define TUCMWidgetPackage_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

struct iTUCMWidgetPackageEntry_ {
	slim_byte *fEntryData;
	slim_int fEntryTotalSize;
	slim_int fOffset;
};
typedef struct iTUCMWidgetPackageEntry_ iTUCMWidgetPackageEntry;
typedef struct iTUCMWidgetPackageEntry_ **TUCMWidgetPackageEntry;

#define TUCMWidgetPackageEntry_Lock(self)		((iTUCMWidgetPackageEntry *)slim_handle_lock((slim_handle)(self)))
#define TUCMWidgetPackageEntry_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TUCMWidgetPackageEntry_Locate(self)		((iTUCMWidgetPackageEntry *)slim_handle_locate((slim_handle)(self)))
#define TUCMWidgetPackageEntry_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static TUCMWidgetPackage
UCMWidgetPackage_Open(TWMStorage in_storage, slim_int in_content_id)
{
	slim_handle obj;
	iTUCMWidgetPackage *iobj;

	SLIM_ASSERT(in_storage != slim_nil);
	SLIM_ASSERT(in_content_id > 0);

	obj = slim_handle_alloc(sizeof(iTUCMWidgetPackage));
	if (obj == slim_nil) {
		return slim_nil;
	}

	iobj = (iTUCMWidgetPackage *)slim_handle_locate(obj);
	iobj->fStorage = in_storage;
	iobj->fContentID = in_content_id;
	iobj->fAppData = slim_nil;
	iobj->fPackageStream = slim_nil;
	iobj->fState = WMLIB_STATE_NEUTRAL;
	slim_handle_unlocate(obj);

	return (TUCMWidgetPackage)obj;
}

static void
TUCMWidgetPackage_Close(TUCMWidgetPackage self)
{
	iTUCMWidgetPackage *iself;

	SLIM_ASSERT(self != slim_nil);

	iself = TUCMWidgetPackage_Lock(self);
	if (iself->fPackageStream != slim_nil) {
		wmpackage_close(iself->fPackageStream);
	}
	TWMStorage_DeleteAppData(iself->fStorage, iself->fAppData);
	TUCMWidgetPackage_Unlock(self);
	
	slim_handle_free((slim_handle)self);
}

static slim_int
TUCMWidgetPackage_Load(TUCMWidgetPackage self)
{
	iTUCMWidgetPackage *iself;
	TWMAppData appdata;
	slim_vhandle package_h;
	slim_int result, package_size, status;

	SLIM_ASSERT(self != slim_nil);
	
	iself = TUCMWidgetPackage_Lock(self);

	switch (iself->fState) {
	case WMLIB_STATE_NEUTRAL:
		result = TWMStorage_AppDataFromNodeID(iself->fStorage, iself->fContentID, &appdata);
		if (result != SLIM_E_OK) {
			break;
		}
		iself->fAppData = appdata;
		result = TWMAppData_LoadPackage(appdata);
		if (result != SLIM_E_OK) {
			break;
		}
		package_size = TWMAppData_Package(appdata, &package_h);
		if (package_size < 0) {
			result = SLIM_E_INVAL;
			break;
		}
		if (iself->fPackageStream == slim_nil) {
			iself->fPackageStream = wmpackage_open(package_h, package_size, &status);
			if (iself->fPackageStream == slim_nil) {
				result = status;
				break;
			}
		}
		iself->fState = WMLIB_STATE_LOADED;
		/* fall through */
	case WMLIB_STATE_LOADED:
		result = SLIM_E_OK;
		break;
	default:
		result = SLIM_E_GENERIC;
		SLIM_ASSERT(slim_false);
		break;
	}

	TUCMWidgetPackage_Unlock(self);

	return result;
}

static slim_int
TUCMWidgetPackage_ProtectionDomainID(TUCMWidgetPackage self, slim_int in_sig_type)
{
	iTUCMWidgetPackage *iself;
	TWMAppData appdata;

	iself = TUCMWidgetPackage_Locate(self);
	appdata = iself->fAppData;
	TUCMWidgetPackage_Unlocate(self);

	return TWMAppData_DomainID(appdata, in_sig_type);
}

static slim_bool
TUCMWidgetPackage_IsTrusted(TUCMWidgetPackage self, slim_int in_sig_type)
{
	iTUCMWidgetPackage *iself;
	TWMAppData appdata;

	iself = TUCMWidgetPackage_Locate(self);
	appdata = iself->fAppData;
	TUCMWidgetPackage_Unlocate(self);

	if (TWMAppData_IsTrusted(appdata, in_sig_type) != WM_TRUSTED) {
		return slim_false;
	}

	return slim_true;
}

static slim_int
TUCMWidgetPackage_OpenPackageEntry(TUCMWidgetPackage self, slim_char *in_name, slim_int in_name_len,
	TUCMWidgetPackageEntry *out_entry)
{
	iTUCMWidgetPackage *iself;
	slim_handle stream_h;
	TWMPackage package;
	TUCMWidgetPackageEntry package_entry;
	iTUCMWidgetPackageEntry *ipackageentry;
	slim_int ret;

	if (in_name == slim_nil || in_name_len <= 0 || out_entry == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	iself = TUCMWidgetPackage_Locate(self);
	stream_h = iself->fPackageStream;
	TUCMWidgetPackage_Unlocate(self);

	ret = wmpackage_extract(stream_h, in_name, in_name_len, &package);
	if (ret != SLIM_E_OK) {
		*out_entry = slim_nil;
		ret = SLIM_E_NOTFOUND;
		goto bailout_0;
	}

	package_entry = (TUCMWidgetPackageEntry)slim_handle_alloc(sizeof(iTUCMWidgetPackageEntry));
	if (package_entry == slim_nil) {
		*out_entry = slim_nil;
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}

	ipackageentry = TUCMWidgetPackageEntry_Lock(package_entry);
	ipackageentry->fEntryTotalSize = package.data_len;

	if (package.data_len == 0) {
		ipackageentry->fEntryData = slim_nil;
	} else {
		SLIM_ASSERT(package.data_len > 0 && package.data_h);

		ipackageentry->fEntryData = (slim_byte *)slim_memory_alloc(package.data_len);
		if (ipackageentry->fEntryData == slim_nil) {
			*out_entry = slim_nil;
			ret = SLIM_E_NOMEM;
			goto bailout_2;	
		}
		slim_memcpy(ipackageentry->fEntryData, wm_handle_lock(package.data_h), package.data_len);
		wm_handle_unlock(package.data_h);
	}

	ipackageentry->fOffset = 0;
	TUCMWidgetPackageEntry_Unlock(package_entry);

	*out_entry = package_entry;
	ret = SLIM_E_OK;
	goto bailout_1;
	
bailout_2:
	TUCMWidgetPackageEntry_Unlock(package_entry);
	slim_handle_free((slim_handle)package_entry);
bailout_1:
	if (package.data_h) {
		wm_handle_free(package.data_h);
	}
bailout_0:
	return ret;
}

static slim_int
TUCMWidgetPackageEntry_StreamRead(TUCMWidgetPackageEntry self, slim_byte *out_buf, slim_int in_len)
{
	iTUCMWidgetPackageEntry *iself;
	slim_int offset;
	slim_int totalsize;
	slim_byte *entrydata;
	slim_int ret;

	if (in_len < 0 || (out_buf == slim_nil && in_len != 0)) {
		return SLIM_E_INVAL;
	}

	if (out_buf == slim_nil || in_len == 0) {
		return SLIM_E_OK;
	}

	iself = TUCMWidgetPackageEntry_Lock(self);
	entrydata = iself->fEntryData;
	totalsize = iself->fEntryTotalSize;
	offset = iself->fOffset;
	if (offset < totalsize) {
		ret = (in_len < totalsize -offset)?in_len:(totalsize -offset);
		slim_memcpy(out_buf, entrydata + offset, ret);
		offset += ret;
	} else {
		ret = 0;
	}
	iself->fOffset = offset;
	TUCMWidgetPackageEntry_Unlock(self);

	return ret;
}

static void
TUCMWidgetPackageEntry_Close(TUCMWidgetPackageEntry self)
{
	iTUCMWidgetPackageEntry *iself;

	iself = TUCMWidgetPackageEntry_Lock(self);
	if (iself->fEntryData != slim_nil) {
		slim_memory_free(iself->fEntryData);
	}
	TUCMWidgetPackageEntry_Unlock(self);

	slim_handle_free((slim_handle)self);
}

/* Peer */

struct TWidgetPrefHandle_ {
	slim_int fLen;
	slim_int fOffset;
	slim_char *fBuf;
};
typedef struct TWidgetPrefHandle_ TWidgetPrefHandle;

SLIM_API slim_int
UCM_WidgetContentOpen(slim_opaque in_storage, slim_opaque in_content_id,
	slim_opaque *out_widget_handle)
{
	slim_int content_id;
	TWMStorage storage;
	TUCMWidgetPackage widget_content;

	storage = (TWMStorage)in_storage;
	SLIM_ASSERT(storage != slim_nil);

	content_id = (slim_int)in_content_id;

	widget_content = UCMWidgetPackage_Open(storage, content_id);
	if (widget_content == slim_nil) {
		return SLIM_E_GENERIC;
	}

	*out_widget_handle = (slim_opaque)widget_content;

	return SLIM_E_OK;
}

SLIM_API void
UCM_WidgetContentClose(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	TUCMWidgetPackage_Close((TUCMWidgetPackage)in_widget_handle);
}

SLIM_API slim_int
UCM_WidgetContentLoad(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	slim_int result;
	
	result = TUCMWidgetPackage_Load((TUCMWidgetPackage)in_widget_handle);
	if (result == SLIM_E_OK || result == SLIM_E_WOULDBLOCK || result == SLIM_E_NOTFOUND) {
		return result;
	}

	return SLIM_E_GENERIC;
}

SLIM_API slim_int 
UCM_WidgetContentProtectionDomain(slim_opaque in_userdata, slim_opaque in_widget_handle, slim_int in_sig_type,
								  slim_int *out_domain_id, slim_bool *out_trusted)
{
	slim_int converted_sig_type;

	switch (in_sig_type) {
	case SLIM_WIDGET_SIGNATURE_TYPE_SIGNATURE:
		converted_sig_type = WM_SIGNATURE_TYPE_SIGNATURE;
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case SLIM_WIDGET_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE:
		converted_sig_type = WM_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE;
		break;
	case SLIM_WIDGET_SIGNATURE_TYPE_AUTHORSIGNATURE:
		converted_sig_type = WM_SIGNATURE_TYPE_AUTHORSIGNATURE;
		break;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	default:
		SLIM_ASSERT(slim_false);
		converted_sig_type = -1;
		break;
	}
	*out_domain_id = TUCMWidgetPackage_ProtectionDomainID((TUCMWidgetPackage)in_widget_handle, converted_sig_type);
	*out_trusted = TUCMWidgetPackage_IsTrusted((TUCMWidgetPackage)in_widget_handle, converted_sig_type);
	return SLIM_E_OK;
}

SLIM_API slim_int
UCM_WidgetContentEntryOpen(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque *out_entry_handle, slim_char *in_name, slim_int in_name_len)
{
	slim_int result;
	TUCMWidgetPackageEntry widget_package_entry;
	
	result = TUCMWidgetPackage_OpenPackageEntry((TUCMWidgetPackage)in_widget_handle, in_name,
		in_name_len, &widget_package_entry);
	if (result != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	*out_entry_handle = (slim_opaque)widget_package_entry;

	return SLIM_E_OK;
}

SLIM_API slim_int
UCM_WidgetContentEntryRead(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle, slim_byte *out_buf, slim_int in_len, slim_int *out_len)
{
	SLIM_ASSERT(in_len > 0);
	
	*out_len = TUCMWidgetPackageEntry_StreamRead((TUCMWidgetPackageEntry)in_entry_handle,
		out_buf, in_len);
	if (*out_len == 0 && in_len > 0) {
		return SLIM_E_OK;
	} else if (*out_len == 0 || (*out_len > 0 && *out_len <= in_len)) {
		return SLIM_E_WOULDBLOCK;
	}
	return SLIM_E_GENERIC;
}

SLIM_API void
UCM_WidgetContentEntryClose(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle)
{
	TUCMWidgetPackageEntry_Close((TUCMWidgetPackageEntry)in_entry_handle);
}

SLIM_API slim_int
UCM_OpenPreferenceFile(slim_opaque in_storage, slim_opaque in_content_id, slim_int in_flag,
	slim_opaque *out_file)
{
	slim_int result;
	TWMStorage storage;
	TWMGlobalData gdata;
	TWMPref pref;

	storage = (TWMStorage)in_storage;
	SLIM_ASSERT(storage != slim_nil);

	result = TWMStorage_GlobalData(storage, &gdata);
	if (result != SLIM_E_OK) {
		return result;
	}
	SLIM_ASSERT(gdata != slim_nil);

	result = TWMGlobalData_CreatePreference(gdata, (slim_int)in_content_id, &pref);
	if (result != SLIM_E_OK) {
		SLIM_DP(("UCM_OpenPreferenceFile: ERROR: Fail to create TWMPref"));
		return result;
	}

	if (in_flag == SLIM_STREAM_READ) {
		result = TWMPref_Open(pref, WM_PREF_MODE_READ);
	} else {
		result = TWMPref_Open(pref, WM_PREF_MODE_WRITE);
	}
	if (result != SLIM_E_OK) {
		SLIM_DP(("UCM_OpenPreferenceFile: ERROR: Fail to open TWMPref"));
		TWMPref_Delete(pref);
		return result;
	}

	*out_file = (slim_opaque)pref;

	return SLIM_E_OK;
}

SLIM_API slim_int
UCM_GetPreferenceFileSize(slim_opaque in_storage, slim_opaque in_file, slim_int *out_len)
{
	TWMPref pref;

	pref = (TWMPref)in_file;
	SLIM_ASSERT(pref != slim_nil);

	SLIM_ASSERT(out_len != slim_nil);

	*out_len = TWMPref_Size(pref);

	return SLIM_E_OK;
}

SLIM_API slim_int
UCM_ReadPreferenceFile(slim_opaque in_storage, slim_opaque in_file, slim_byte *out_buf, slim_int in_len,
	slim_int *out_len)
{
	slim_int result;
	TWMPref pref;

	pref = (TWMPref)in_file;
	SLIM_ASSERT(pref != slim_nil);
	
	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT(out_len != slim_nil);

	result = TWMPref_Read(pref, out_buf, in_len);
	if (result < 0) {
		return SLIM_E_GENERIC;
	}

	*out_len = result;

	return SLIM_E_OK;
}

SLIM_API slim_int
UCM_WritePreferenceFile(slim_opaque in_storage, slim_opaque in_file, slim_byte *in_buf, slim_int in_len,
	slim_int *out_len)
{
	slim_int result;
	TWMPref pref;

	pref = (TWMPref)in_file;
	SLIM_ASSERT(pref != slim_nil);
	
	SLIM_ASSERT(in_buf != slim_nil);
	SLIM_ASSERT(in_len > 0);
	SLIM_ASSERT(out_len != slim_nil);

	result = TWMPref_Write(pref, in_buf, in_len);
	if (result != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	*out_len = in_len;

	return SLIM_E_OK;
}

SLIM_API void
UCM_ClosePreferenceFile(slim_opaque in_storage, slim_opaque in_file, slim_bool in_rollback)
{
	TWMPref pref;

	pref = (TWMPref)in_file;
	SLIM_ASSERT(pref != slim_nil);

	if (in_rollback) {
		TWMPref_Rollback(pref);
	} else {
		TWMPref_Close(pref);
	}

	TWMPref_Delete(pref);
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

struct TUCMWidgetPackageHandle_ {
	slim_vhandle fPackage;
	slim_int fPackageSize;
	slim_int fOffset;
};
typedef struct TUCMWidgetPackageHandle_ TUCMWidgetPackageHandle;

SLIM_API slim_bool
UCM_WidgetPackageOpen(slim_opaque in_storage, slim_opaque in_node_id, slim_opaque *out_package_handle)
{
	TUCMWidgetPackageHandle *package_handle;
	TWMAppData appdata;
	slim_vhandle package;
	slim_int result;

	if (out_package_handle == slim_nil) {
		return slim_false;
	}

	package_handle = slim_memory_alloc(sizeof(TUCMWidgetPackageHandle));
	if (package_handle == slim_nil) {
		return slim_false;
	}

	result = TWMStorage_AppDataFromNodeID((TWMStorage)in_storage, (slim_int)in_node_id, &appdata);
	if (result != SLIM_E_OK) {
		slim_memory_free(package_handle);
		return slim_false;
	}

	result = TWMAppData_LoadPackage(appdata);
	if (result != SLIM_E_OK) {
		slim_memory_free(package_handle);
		return slim_false;
	}

	result = TWMAppData_Package(appdata, &package);
	if (result <= 0) {
		slim_memory_free(package_handle);
		return slim_false;
	}

	package_handle->fPackage = package;
	package_handle->fPackageSize = result;
	package_handle->fOffset = 0;

	*out_package_handle = (slim_opaque)package_handle;

	return slim_true;
}

SLIM_API slim_int
UCM_WidgetPackageRead(slim_opaque in_storage, slim_opaque in_package_handle, slim_byte *out_buf, slim_int in_len)
{
	TUCMWidgetPackageHandle *package_handle;
	slim_vhandle package;
	slim_byte *buf;
	slim_int len;

	package_handle = (TUCMWidgetPackageHandle *)in_package_handle;
	if (package_handle->fOffset == package_handle->fPackageSize) {
		return 0;
	}
	package = package_handle->fPackage;
	buf = wm_vhandle_lock(package);
	buf += package_handle->fOffset;

	len = package_handle->fPackageSize - package_handle->fOffset - in_len;
	if ( len >= 0) {
		len = in_len;
	} else {
		len = package_handle->fPackageSize - package_handle->fOffset;
	}

	slim_memcpy(out_buf, buf, len);
	package_handle->fOffset += len;

	wm_vhandle_unlock(package);

	return len;
}

SLIM_API void
UCM_WidgetPackageClose(slim_opaque in_storage, slim_opaque in_package_handle)
{
	slim_memory_free(in_package_handle);
}

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
slim_int
UCM_WidgetContentDistributorFileID(slim_opaque in_storage, slim_opaque in_widget_handle)
{
	iTUCMWidgetPackage *iself;
	TWMAppData appdata;

	iself = TUCMWidgetPackage_Locate((TUCMWidgetPackage)in_widget_handle);
	appdata = iself->fAppData;
	TUCMWidgetPackage_Unlocate(in_widget_handle);

	return TWMAppData_DistributorFileID(appdata);
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_WIDGET_USE_UCM */
