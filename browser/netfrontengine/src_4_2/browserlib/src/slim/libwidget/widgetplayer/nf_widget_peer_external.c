/*
	nf_widget_peer_external.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/widget/widgetplayer/widget/wdgtpeer.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_packageunzip_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_package_p.h>

/* wmpackage_external_open */

/*
 * Don't use slim_handle_xxx and slim_vhandle_xxx.
 * Use wm_handle_xxx and wm_vhandle_xxx.
 */

struct STZipResource_External_ {
	STZipResource fBase;
	slim_opaque fStorage;
	slim_opaque fContentID;
	slim_opaque fFile;
	slim_int fBaseOffset;
	slim_int fSize;
};
typedef struct STZipResource_External_ STZipResource_External;

static slim_int
STZipResource_External_read(STZipResource *ibase, slim_int in_offset, slim_int in_len, slim_byte *out_buf)
{
	slim_int len, result;
	STZipResource_External *iself;

	iself = (STZipResource_External *)ibase;

	if (iself->fSize <= in_offset) {
		return 0;	/* EOF */
	}

	result = slimWidgetSeekFilePeer(iself->fStorage, iself->fFile, iself->fBaseOffset + in_offset,
		SLIM_SEEK_SET, &len);
	if (result == SLIM_E_OK) {
		result = slimWidgetReadFilePeer(iself->fStorage, iself->fFile, out_buf, in_len, &len);
	}

	if (result != SLIM_E_OK) {
		return kWM_IOError;
	}

	return len;
}

static slim_int
STZipResource_External_size(STZipResource *ibase)
{
	STZipResource_External *iself;

	iself = (STZipResource_External *)ibase;

	return iself->fSize;
}

static void
STZipResource_External_close(STZipResource *ibase)
{
	STZipResource_External *iself;

	iself = (STZipResource_External *)ibase;

	slimWidgetCloseFilePeer(iself->fStorage, iself->fFile);
}

static slim_handle
wmpackage_external_open(slim_opaque in_storage, slim_opaque in_content_id, slim_int in_offset,
	slim_int in_size, slim_int *out_result)
{
	slim_int result;
	slim_opaque file;
	slim_handle resource, package;
	STZipResource_External *iresource;

	resource = wm_handle_alloc(sizeof(STZipResource_External));
	if (resource == slim_nil) {
		*out_result = SLIM_E_NOMEM;
		return slim_nil;
	}

	result = slimWidgetOpenFilePeer(in_storage, in_content_id, SLIM_STREAM_READ,
		SLIM_WIDGET_FILE_PACKAGE, &file);
	if (result != SLIM_E_OK) {
		wm_handle_free(resource);
		return slim_nil;
	}

	iresource = (STZipResource_External *)wm_handle_locate(resource);
	iresource->fBase.read = STZipResource_External_read;
	iresource->fBase.size = STZipResource_External_size;
	iresource->fBase.close = STZipResource_External_close;
	iresource->fBase.stzr_locate = slim_nil;
	iresource->fBase.stzr_unlocate = slim_nil;
	iresource->fStorage = in_storage;
	iresource->fContentID = in_content_id;
	iresource->fFile = file;
	iresource->fBaseOffset = in_offset;
	iresource->fSize = in_size;
	wm_handle_unlocate(resource);

	package = package_open_unzip(resource, out_result);
	if (package == slim_nil) {
		/*
		 * Don't call wm_handle_free() for resoource.
		 * Because resouce has been freed in package_open_unzip()...
		 *
		 * But, slimWidgetCloseFilePeer() must be called.
		 * Because STZipResource::close is not called in package_open_unzip()...
		 */
		slimWidgetCloseFilePeer(in_storage, file);
		switch (*out_result) {
		case WMPACKAGE_ERROR_IO:
			*out_result = SLIM_E_GENERIC;
			break;
		case MPACKAGE_ERROR_PACKAGEFORMAT:
			*out_result = SLIM_E_INVAL;
			break;
		case MPACKAGE_ERROR_OUTOFMEMORY:
			*out_result = SLIM_E_NOMEM;
			break;
		default:
			SLIM_ASSERT(slim_false);
			*out_result = SLIM_E_GENERIC;
			break;
		}
		return slim_nil;
	}

	return package;
}

/* TExternalWidgetPackage */

struct iTExternalWidgetPackage_ {
	slim_int fState;
	slim_int fProtectionDomainID;
	slim_int fPackageType;
	slim_opaque fStorage;
	slim_opaque fContentID;
	slim_int fOffset;
	slim_int fSize;
	slim_handle fStream;
};
typedef struct iTExternalWidgetPackage_ iTExternalWidgetPackage;
typedef struct iTExternalWidgetPackage_ **TExternalWidgetPackage;

enum {
	SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_CHECK_TAR_HEADER,
	SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_GET_SIZE,
	SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_OPEN_PACKAGE,
	SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_LOADED,
	SLIM_WIDGET_EXTERNAL_PACKAGE_STATES
};

#define TExternalWidgetPackage_Lock(self)		((iTExternalWidgetPackage *)slim_handle_lock((slim_handle)(self)))
#define TExternalWidgetPackage_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TExternalWidgetPackage_Locate(self)		((iTExternalWidgetPackage *)slim_handle_locate((slim_handle)(self)))
#define TExternalWidgetPackage_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

struct iTExternalWidgetPackageEntry_ {
	slim_byte *fEntryData;
	slim_int fEntryTotalSize;
	slim_int fOffset;
};
typedef struct iTExternalWidgetPackageEntry_ iTExternalWidgetPackageEntry;
typedef struct iTExternalWidgetPackageEntry_ **TExternalWidgetPackageEntry;

#define TExternalWidgetPackageEntry_Lock(self)		((iTExternalWidgetPackageEntry *)slim_handle_lock((slim_handle)(self)))
#define TExternalWidgetPackageEntry_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TExternalWidgetPackageEntry_Locate(self)	((iTExternalWidgetPackageEntry *)slim_handle_locate((slim_handle)(self)))
#define TExternalWidgetPackageEntry_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static TExternalWidgetPackage
ExternalWidgetPackage_New(slim_opaque in_storage, slim_opaque in_content_id, slim_int *out_result)
{
	slim_int result;
	slim_int domain_id;
	slim_int package_type;
	slim_handle obj;
	iTExternalWidgetPackage *iobj;

	SLIM_ASSERT(out_result != slim_nil);

	result = slimWidgetGetProtectionDomainIDPeer(in_storage, in_content_id, &domain_id);
	if (result != SLIM_E_OK) {
		*out_result = SLIM_E_GENERIC;
		return slim_nil;
	}

	result = slimWidgetGetPackageTypePeer(in_storage, in_content_id, &package_type);
	if (result != SLIM_E_OK) {
		*out_result = SLIM_E_GENERIC;
		return slim_nil;
	}

	obj = slim_handle_alloc(sizeof(iTExternalWidgetPackage));
	if (obj == slim_nil) {
		*out_result = SLIM_E_NOMEM;
		return slim_nil;
	}

	iobj = (iTExternalWidgetPackage *)slim_handle_locate(obj);
	if (package_type == SLIM_WIDGET_PACKAGE_TYPE_TAR) {
		iobj->fState = SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_CHECK_TAR_HEADER;
	} else {
		iobj->fState = SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_GET_SIZE;
	}
	iobj->fProtectionDomainID = domain_id;
	iobj->fPackageType = package_type;
	iobj->fStorage = in_storage;
	iobj->fContentID = in_content_id;
	iobj->fOffset = 0;
	iobj->fSize = 0;
	iobj->fStream = slim_nil;
	slim_handle_unlocate(obj);

	*out_result = SLIM_E_OK;

	return (TExternalWidgetPackage)obj;
}

static void
TExternalWidgetPackage_Delete(TExternalWidgetPackage self)
{
	iTExternalWidgetPackage *iself;

	iself = TExternalWidgetPackage_Lock(self);
	if (iself->fStream != slim_nil) {
		wmpackage_close(iself->fStream);
	}
	TExternalWidgetPackage_Unlock(self);

	slim_handle_free((slim_handle)self);
}

static slim_int
TExternalWidgetPackage_ProtectionDomainID(TExternalWidgetPackage self)
{
	slim_int domain_id;
	iTExternalWidgetPackage *iself;

	iself = TExternalWidgetPackage_Locate(self);
	domain_id = iself->fProtectionDomainID;
	TExternalWidgetPackage_Unlocate(self);

	return domain_id;
}

#define SLIM_WIDGET_EXTERNAL_TAR_HEADER_SIZE	512

#ifndef SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME
#define SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME		SLIM_T("widget.wgt")
#endif

#ifndef SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME_LEN
#define SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME_LEN	10
#endif

static slim_int
iTExternalWidgetPackage_OnCheckTARHeader(iTExternalWidgetPackage *iself)
{
	slim_byte buf[SLIM_WIDGET_EXTERNAL_TAR_HEADER_SIZE];
	slim_int len, offset, result, size, rest;
	slim_opaque file;

	result = slimWidgetOpenFilePeer(iself->fStorage, iself->fContentID, SLIM_STREAM_READ,
		SLIM_WIDGET_FILE_PACKAGE, &file);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = slimWidgetGetFileSizePeer(iself->fStorage, file, &len);
	if (result != SLIM_E_OK) {
		slimWidgetCloseFilePeer(iself->fStorage, file);
		return result;
	}

	if (len <= 1024) {
		return SLIM_E_INVAL;
	}

	offset = 0;
	while (offset < SLIM_WIDGET_EXTERNAL_TAR_HEADER_SIZE) {
		result = slimWidgetReadFilePeer(iself->fStorage, file, buf + offset,
			SLIM_WIDGET_EXTERNAL_TAR_HEADER_SIZE - offset, &len);
		if (result != SLIM_E_OK) {
			break;
		}
		offset += len;
	}

	slimWidgetCloseFilePeer(iself->fStorage, file);

	if (result != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	if (!slim_ss_streq_cs((slim_char *)buf, SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME_LEN, SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME) ||
		buf[SLIM_WIDGET_EXTERNAL_WGT_FILE_NAME_LEN] != SLIM_C('\0')) {
		return SLIM_E_INVAL;
	}

	size = slim_ss_strtoi(buf + 124, 11, slim_nil, &rest, 8);
	if (buf[124 + 11] != SLIM_C('\0')) {
		size = -1;
	}
	if (rest != 0 || size <= 0) {
		return SLIM_E_INVAL;
	}

	iself->fOffset = SLIM_WIDGET_EXTERNAL_TAR_HEADER_SIZE;
	iself->fSize = size;

	iself->fState = SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_OPEN_PACKAGE;

	return SLIM_E_OK;
}

static slim_int
iTExternalWidgetPackage_OnGetSize(iTExternalWidgetPackage *iself)
{
	slim_int result, size;
	slim_opaque file;

	result = slimWidgetOpenFilePeer(iself->fStorage, iself->fContentID, SLIM_STREAM_READ,
		SLIM_WIDGET_FILE_PACKAGE, &file);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = slimWidgetGetFileSizePeer(iself->fStorage, file, &size);
	slimWidgetCloseFilePeer(iself->fStorage, file);

	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fOffset = 0;
	iself->fSize = size;

	iself->fState = SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_OPEN_PACKAGE;

	return SLIM_E_OK;
}

static slim_int
iTExternalWidgetPackage_OnOpenPackage(iTExternalWidgetPackage *iself)
{
	slim_int result;

	iself->fStream = wmpackage_external_open(iself->fStorage, iself->fContentID, iself->fOffset,
		iself->fSize, &result);
	if (iself->fStream == slim_nil) {
		return result;
	}

	iself->fState = SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_LOADED;

	return SLIM_E_OK;
}

static slim_int
TExternalWidgetPackage_Load(TExternalWidgetPackage self)
{
	slim_bool loaded;
	slim_int result;
	iTExternalWidgetPackage *iself;

	loaded = slim_false;

	iself = TExternalWidgetPackage_Lock(self);
	for (;;) {
		switch (iself->fState) {
		case SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_CHECK_TAR_HEADER:
			result = iTExternalWidgetPackage_OnCheckTARHeader(iself);
			break;
		case SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_GET_SIZE:
			result = iTExternalWidgetPackage_OnGetSize(iself);
			break;
		case SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_OPEN_PACKAGE:
			result = iTExternalWidgetPackage_OnOpenPackage(iself);
			break;
		case SLIM_WIDGET_EXTERNAL_PACKAGE_STATE_LOADED:
			result = SLIM_E_OK;
			loaded = slim_true;
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_E_GENERIC;
			break;
		}

		if (result != SLIM_E_OK || loaded) {
			break;
		}
	}
	TExternalWidgetPackage_Unlock(self);

	return result;
}

static slim_int
TExternalWidgetPackage_OpenPackageEntry(TExternalWidgetPackage self, slim_char *in_name,
	TExternalWidgetPackageEntry *out_entry)
{
	iTExternalWidgetPackage *iself;
	slim_handle stream_h;
	TWMPackage package;
	TExternalWidgetPackageEntry package_entry;
	iTExternalWidgetPackageEntry *ipackageentry;
	slim_int ret;

	if (in_name == slim_nil || out_entry == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	iself = TExternalWidgetPackage_Locate(self);
	stream_h = iself->fStream;
	TExternalWidgetPackage_Unlocate(self);

	ret = wmpackage_extract(stream_h, in_name, slim_strlen(in_name), &package);
	if (ret != SLIM_E_OK) {
		*out_entry = slim_nil;
		ret = SLIM_E_NOTFOUND;
		goto bailout_0;
	}

	package_entry = (TExternalWidgetPackageEntry)slim_handle_alloc(sizeof(iTExternalWidgetPackageEntry));
	if (package_entry == slim_nil) {
		*out_entry = slim_nil;
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}

	ipackageentry = TExternalWidgetPackageEntry_Lock(package_entry);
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
	TExternalWidgetPackageEntry_Unlock(package_entry);

	*out_entry = package_entry;
	ret = SLIM_E_OK;
	goto bailout_1;
	
bailout_2:
	TExternalWidgetPackageEntry_Unlock(package_entry);
	slim_handle_free((slim_handle)package_entry);
bailout_1:
	if (package.data_h) {
		wm_handle_free(package.data_h);
	}
bailout_0:
	return ret;
}

static slim_int
TExternalWidgetPackageEntry_StreamRead(TExternalWidgetPackageEntry self, slim_byte *out_buf, slim_int in_len)
{
	iTExternalWidgetPackageEntry *iself;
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

	iself = TExternalWidgetPackageEntry_Lock(self);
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
	TExternalWidgetPackageEntry_Unlock(self);

	return ret;
}

static void
TExternalWidgetPackageEntry_Close(TExternalWidgetPackageEntry self)
{
	iTExternalWidgetPackageEntry *iself;

	iself = TExternalWidgetPackageEntry_Lock(self);
	if (iself->fEntryData != slim_nil) {
		slim_memory_free(iself->fEntryData);
	}
	TExternalWidgetPackageEntry_Unlock(self);

	slim_handle_free((slim_handle)self);
}

/* Peer */

SLIM_API slim_int
slimWidgetContentOpenPeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_opaque *out_widget_handle)
{
	slim_int result;
	TExternalWidgetPackage package;

	package = ExternalWidgetPackage_New(in_storage, in_content_id, &result);
	if (package == slim_nil) {
		return result;
	}

	*out_widget_handle = (slim_opaque)package;

	return SLIM_E_OK;
}

SLIM_API void
slimWidgetContentClosePeer(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	TExternalWidgetPackage_Delete((TExternalWidgetPackage)in_widget_handle);
}

SLIM_API slim_int
slimWidgetContentLoadPeer(slim_opaque in_userdata, slim_opaque in_widget_handle)
{
	slim_int result;
	
	result = TExternalWidgetPackage_Load((TExternalWidgetPackage)in_widget_handle);
	if (result == SLIM_E_OK || result == SLIM_E_WOULDBLOCK || result == SLIM_E_NOTFOUND) {
		return result;
	}

	return SLIM_E_GENERIC;
}

SLIM_API slim_int 
slimWidgetContentProtectionDomainPeer(slim_opaque in_storage, slim_opaque in_widget_handle,
	slim_int in_sig_type, slim_int *out_domain_id, slim_bool *out_trusted)
{
	*out_domain_id = TExternalWidgetPackage_ProtectionDomainID((TExternalWidgetPackage)in_widget_handle);
	if (*out_domain_id == 0) {
		*out_trusted = slim_false;
	} else {
		*out_trusted = slim_true;
	}

	return SLIM_E_OK;
}

SLIM_API slim_int
slimWidgetContentEntryOpenPeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque *out_entry_handle, slim_char *in_name, slim_int in_name_len)
{
	slim_int result;
	TExternalWidgetPackageEntry widget_package_entry;
	
	result = TExternalWidgetPackage_OpenPackageEntry((TExternalWidgetPackage)in_widget_handle, in_name,
		&widget_package_entry);
	if (result != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	*out_entry_handle = (slim_opaque)widget_package_entry;

	return SLIM_E_OK;
}

SLIM_API slim_int
slimWidgetContentEntryReadPeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle, slim_byte *out_buf, slim_int in_len, slim_int *out_len)
{
	SLIM_ASSERT(in_len > 0);
	
	*out_len = TExternalWidgetPackageEntry_StreamRead((TExternalWidgetPackageEntry)in_entry_handle,
		out_buf, in_len);
	if (*out_len == 0 && in_len > 0) {
		return SLIM_E_OK;
	} else if (*out_len == 0 || (*out_len > 0 && *out_len <= in_len)) {
		return SLIM_E_WOULDBLOCK;
	}
	return SLIM_E_GENERIC;
}

SLIM_API void
slimWidgetContentEntryClosePeer(slim_opaque in_userdata, slim_opaque in_widget_handle,
	slim_opaque in_entry_handle)
{
	TExternalWidgetPackageEntry_Close((TExternalWidgetPackageEntry)in_entry_handle);
}

SLIM_API slim_int
slimWidgetOpenPreferenceFilePeer(slim_opaque in_storage, slim_opaque in_content_id,
	slim_int in_flag, slim_opaque *out_file)
{
	return slimWidgetOpenFilePeer(in_storage, in_content_id, in_flag, SLIM_WIDGET_FILE_PREFERENCE, out_file);
}

SLIM_API void
slimWidgetClosePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file)
{
	slimWidgetCloseFilePeer(in_storage, in_file);
}

SLIM_API slim_int
slimWidgetGetPreferenceFileSizePeer(slim_opaque in_storage, slim_opaque in_file, slim_int *out_len)
{
	return slimWidgetGetFileSizePeer(in_storage, in_file, out_len);
}

SLIM_API slim_int
slimWidgetReadPreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file, slim_byte *out_buf,
	slim_int in_len, slim_int *out_len)
{
	return slimWidgetReadFilePeer(in_storage, in_file, out_buf, in_len, out_len);
}

SLIM_API slim_int
slimWidgetWritePreferenceFilePeer(slim_opaque in_storage, slim_opaque in_file, slim_byte *in_buf,
	slim_int in_len, slim_int *out_len)
{
	return SLIM_E_GENERIC;
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE

SLIM_API slim_bool
External_WidgetPackageOpen(slim_opaque in_storage, slim_opaque in_node_id, slim_opaque *out_package_handle)
{
	return slim_false;
}

SLIM_API slim_int
External_WidgetPackageRead(slim_opaque in_storage, slim_opaque in_package_handle, slim_byte *out_buf, slim_int in_len)
{
	return 0;
}

SLIM_API void
External_WidgetPackageClose(slim_opaque in_storage, slim_opaque in_package_handle)
{
}

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL */
