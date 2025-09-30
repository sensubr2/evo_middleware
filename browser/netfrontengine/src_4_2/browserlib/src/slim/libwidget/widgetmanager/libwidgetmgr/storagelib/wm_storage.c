/*
 * wm_storage.c
 * Copyright (C) 2006-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libwidgetmgr/wmconfig.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_storage_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_persistentappdata_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_globaldata_p.h> 
#include <slim/private/widget/widgetmanager/libamsfs/nodefsfolder_p.h>
#include <slim/widget/widgetmanager/libamsfs/nodefs.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cLockFname[] = {
	WM_STORAGE_FNAME_LOCKF,
	WM_STORAGE_FNAME_LOCKB
};

SLIM_PRIVATE SLIM_ROM slim_int cGlobalDataType[] = {
	
	WM_STORAGE_FILE_TYPE_PREF_INFO,
	WM_STORAGE_FILE_TYPE_CUSTOM
};

SLIM_PRIVATE SLIM_ROM TWMStorageFileList cSaveFileList[] = {	
	{WM_STORAGE_FILE_TYPE_WDF, slim_true},
	{WM_STORAGE_FILE_TYPE_PACKAGE, slim_true},	
	{WM_STORAGE_FILE_TYPE_PREF_DATA, slim_true},
	{WM_STORAGE_FILE_TYPE_APPUSR, slim_true},
	{WM_STORAGE_FILE_TYPE_APPMAD, slim_true},
	{WM_STORAGE_FILE_TYPE_APPCOM, slim_true},
	{WM_STORAGE_FILE_TYPE_CUSTOM, slim_true},
	{WM_STORAGE_FILE_TYPE_PREF_INFO, slim_true}
};
SLIM_PRIVATE SLIM_ROM TWMStorageFileList cDeleteFileList[] = {
	{WM_STORAGE_FILE_TYPE_WDF, slim_true},
	{WM_STORAGE_FILE_TYPE_PACKAGE, slim_true},
	{WM_STORAGE_FILE_TYPE_APPUSR, slim_true},
	{WM_STORAGE_FILE_TYPE_APPMAD, slim_true},
	{WM_STORAGE_FILE_TYPE_PREF_DATA, slim_true},
	{WM_STORAGE_FILE_TYPE_APPCOM, slim_true},
	{WM_STORAGE_FILE_TYPE_CUSTOM, slim_true},
	
	{WM_STORAGE_FILE_TYPE_PREF_INFO, slim_true}
};
static TFSTransaction TWMStorage_CreateTransaction(TWMStorage self, TFSFile *out_lockf, TFSFile *out_lockb);
static TFSFile TWMStorage_CreateFileInstance(TWMStorage self, TWMFileInstanceParam *in_param);
static slim_int WMStorage_FileBufAlloc(TFSFile in_file, slim_byte **out_buf);
static slim_int WMStorage_FileReadOnce(TFSStream in_stream, slim_byte *out_buf, slim_int in_size);
static slim_int TWMStorage_UpdateNodeInfo(TWMStorage self, TWMNodeCustomClass *in_class);
static slim_int TWMStorage_CreateInstanceFromStorage(TWMStorage self, TWMCreateInstanceClass *in_proc, slim_opaque *out_ins);
static TWMAppCommonInfo TWMStorage_AppCommonInfoFromNodeID(TWMStorage self, slim_int in_node_id);
static TWMAppCommonInfo TWMStorage_AppCommonInfoFromSerialID(TWMStorage self, slim_int in_serial_id);
static TFSExtChecksum TWMStorage_CreateExtChecksum(TWMStorage self, TFSTransaction tr);
static void TWMStorage_DeleteApplicationInfo(TWMStorage self, TWMStorageNode in_node, slim_bool in_leave_rms);
static slim_int WMStorage_DeserializeString(slim_byte *in_data, TString *out_string);
static slim_char *WMStorage_NodeID2Name(slim_char *out_buf, slim_int in_id, const slim_char *in_extension);
static void TWMAppCommonInfo_Delete(TWMAppCommonInfo appcom);
static slim_int TWMStorage_NodeFSLoad(TWMStorage self);
static slim_int TWMStorage_CreateRootDirProc(TWMStorage self, slim_opaque in_context);
static slim_int WMStorage_SetConfigString(slim_char **out_str, slim_char *in_str);
static slim_int WMStorage_CheckRecover(TWMStorageConfig *in_config);
static slim_int TWMStorage_SetupFromAppCommonInfo(TWMStorage self);
static slim_int TWMStorage_DeserializeAppCommonInfo(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len);
static slim_int TWMStorage_AppDataFromNodeByNodeID(TWMStorage self, slim_int in_node_id, TWMAppData *out_appdata);
static slim_int TWMStorage_AppDataFromStorageByNodeID(TWMStorage self, slim_int in_node_id, TWMAppData *out_appdata);
static slim_int TWMStorage_DeserializeAppDataByNodeID(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len);
static slim_int TWMStorage_AppDataFromNode(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata);
static slim_int TWMStorage_AppDataFromStorage(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata);
static slim_int TWMStorage_DeserializeAppData(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len);
static slim_int TWMStorage_FindProc(TWMStorage self, slim_opaque in_context, slim_opaque in_search, TWMStorageNode in_node);
static TWMStorageNode TWMStorage_AppNode(TWMStorage self, TWMAppData in_app_data);
static TWMSaver WMSaver_New(TWMStorage in_storage, TWMStorageSaveParam *in_param);
static slim_int TWMSaver_Initialize(TWMSaver self, TWMStorage in_storage, TWMStorageSaveParam *in_param);
static void TWMSaver_Finalize(TWMSaver self);
static slim_int WMSaver_SaveStartProc(TWMStorage storage, slim_opaque in_context);
static slim_int WMSaver_SaveWriteProc(TWMStorage storage, slim_opaque in_context);
static slim_int WMSaver_SaveCancelProc(TWMStorage storage, slim_opaque in_context);
static slim_int TWMSaver_PrefBufAlloc(TWMSaver self, slim_byte **out_buffer);
static slim_int TWMSaver_CreatePrefData(TWMSaver self);

#ifndef STB_PATCHES_ST20
static slim_int WMStorage_MIDlet_NAttributeString(TWMAppData in_app_data, slim_byte *in_buf, slim_int in_size);
#endif /* STB_PATCHES_ST20 */
static slim_int WMStorage_CreatePackageStream(TWMAppData in_app_data, slim_byte **out_buffer);
static slim_int WMStorage_CreateWDFStream(TWMAppData in_app_data, slim_byte **out_buffer);
static slim_int WMStorage_CreateUserStream(TWMAppData in_app_data, slim_byte **out_buffer);
static slim_int WMStorage_CreateAppMadStream(TWMAppData in_app_data, slim_byte **out_buffer);
static slim_int WMStorage_CreateAppCommonStream(TOpaqueList *inout_app_common_info, slim_byte **out_buffer, slim_int in_next_serial_id);
static slim_int WMStorage_CreateGlobalDataStream(TWMGlobalData in_global_data, slim_int in_file_type, slim_byte **out_buffer);
static slim_int WMStorage_CreateNodeOnFS(TWMStorageSaveParam *in_param, TWMStorageNode *out_node);
static slim_int TWMStorage_CreateDirProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_RenameDirProc(TWMStorage self, slim_opaque in_context);
#ifndef STB_PATCHES_ST20
static slim_int TWMStorage_DeleteDir(TWMStorage self, TWMStorageNode in_node);
static slim_int WMStorage_DeleteDirProc(TWMStorage self, slim_opaque in_context);
#endif /* STB_PATCHES_ST20 */
static slim_int TWMStorage_ReorderProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_MoveProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_NodeCountProc(TWMStorage self, slim_opaque in_context, slim_opaque in_search, TWMStorageNode in_node);
static slim_int TWMStorage_EditStart(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls);
static slim_int TWMStorage_EditWrite(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls);
static slim_int TWMStorage_EditEnd(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls);
static void TWMStorage_EditCancel(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls);
static slim_int TWMStorage_DeleteStartProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_DeleteWriteProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_DeleteCancelProc(TWMStorage self, slim_opaque in_context);
static slim_int TWMStorage_CreateEditFile(TWMStorage self, TWMStorageFileList *in_file, TWMStorageNode in_node);
static slim_int TWMStorage_DeleteNodeFromFS(TWMStorage self, TWMStorageNode in_node);
static void TWMStorage_DeleteAppDataByNode(TWMStorage self, TWMStorageNode in_node);
static slim_pix TWMStorage_FindAppDataByNode(TWMStorage self, TWMStorageNode in_node);
static slim_pix TWMStorage_FindAppData(TWMStorage self, TWMAppData in_appdata);
static slim_int TWMStorageEditParam_Initialize(TWMStorageEditParam *self, slim_int in_edit_type, TWMStorageNode in_edit_node);
static void TWMStorageEditParam_Finalize(TWMStorageEditParam *self);
static slim_int TWMStorageFileStore_Initialize(TWMStorageFileStore *self);
static void TWMStorageFileStore_Finalize(TWMStorageFileStore *self);
static slim_pix WMStorageFileStore_NextEditFile(TSpecList *in_edit_file_list, slim_pix in_current_pix);
#ifndef STB_PATCHES_ST20
static slim_int TWMStorageFileStore_PrepareWritingg(TWMStorageFileStore *self, TNodeFS in_node_fs);
#endif /* STB_PATCHES_ST20 */
static slim_int TWMStorageFileStore_PrepareExtChecksumLoading(TWMStorageFileStore *self);
static slim_int TWMStorageFileStore_ExtChecksumLoading(TWMStorageFileStore *self);
static slim_int TWMStorageFileStore_PrepareWriting(TWMStorageFileStore *self);
static slim_int TWMStorageFileStore_ExtChecksumSaving(TWMStorageFileStore *self);
static slim_int TWMStorageEditFile_Initialize(TWMStorageEditFile *self, slim_int in_file_type, slim_bool in_update_flag);
static void TWMStorageEditFile_Finalize(TWMStorageEditFile *self);
static slim_bool TWMStorageEditFile_IsOpen(TWMStorageEditFile *self);
static slim_int TWMStorageEditFile_OpenFile(TWMStorageEditFile *self, slim_int in_open_mode);
static slim_int TWMStorageEditFile_WriteFile(TWMStorageEditFile *self);
static slim_int TWMStorageEditFile_CloseFile(TWMStorageEditFile *self);
static slim_int WMAppCommonInfo_SerializeSize(TOpaqueList *in_app_common_info);
static slim_int WMAppCommonInfo_Serialize(TOpaqueList *in_app_common_info, slim_byte *out_buf, slim_int in_buf_len, slim_int in_next_serial_id);
static slim_int WMAppCommonInfo_CreateInfo(TOpaqueList *out_app_common_info, slim_int in_node_id, slim_int in_serial_id, TWMAppData in_app_data);
static void WMAppCommonInfo_DeleteInfo(TOpaqueList *inout_app_common_info, slim_int in_node_id);
static slim_pix WMAppCommonInfo_FindInfo(TOpaqueList *in_app_common_info, slim_int in_node_id);
static slim_int WMAppCommonInfo_SerialID(TOpaqueList *in_app_common_info, slim_int in_node_id);
static slim_int TWMStorage_SerializeAppData(TWMStorage self, slim_int in_file_type, TWMAppData in_app_data);
static TFSFile TWMStorage_CreateFileInstanceOfAppData(TWMStorage self, slim_int in_file_type, TWMAppData in_app_data);
static slim_int TWMStorage_SerializeGlobalData(TWMStorage self, slim_int in_file_type, TWMGlobalData in_global_data);
static TFSFile TWMStorage_CreateFileInstanceOfGlobalData(TWMStorage self, slim_int in_file_type);
static void TWMStorage_SetEditingFlag(TWMStorage self);
static slim_bool TWMStorage_EditingFlag(TWMStorage self);
static void TWMStorage_UnsetEditingFlag(TWMStorage self);

static TFSFile TWMStorage_CreateFileInstanceAppCommon(TWMStorage self);
static slim_int TWMStorage_SerializeAppCommonInfoData(TWMStorage self);
static slim_int TWMStorage_FileSize(TWMStorage self,slim_int in_node_id, slim_int in_file_type);

static slim_int WMStorage_RecoverFile(slim_opaque in_context, TString in_filename, slim_int in_param);

static void
TWMStorage_SetEditingFlag(TWMStorage self)
{
	iTWMStorage *iself;

	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMStorage_Lock(self);
	iself->fEditingFlag = slim_true;
	TWMStorage_Unlock(self);
}

static slim_bool
TWMStorage_EditingFlag(TWMStorage self)
{
	iTWMStorage *iself;
	slim_bool retb;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMStorage_Lock(self);
	retb = iself->fEditingFlag;
	TWMStorage_Unlock(self);
	
	return retb;
}

static void
TWMStorage_UnsetEditingFlag(TWMStorage self)
{
	iTWMStorage *iself;

	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMStorage_Lock(self);
	iself->fEditingFlag = slim_false;
	TWMStorage_Unlock(self);
}

static TFSTransaction
TWMStorage_CreateTransaction(TWMStorage self, TFSFile *out_lockf, TFSFile *out_lockb)
{
	iTWMStorage *iself;
	TFSTransaction trans;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_lockf);
	SLIM_ASSERT(out_lockb);
	
	iself = TWMStorage_Lock(self);
	*out_lockf = (TFSFile)FSSLIMFile_New(iself->fSystemDir, iself->fBasePrefix);
	if (*out_lockf == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateTransaction] No memory(FSSLIMFile_New)"));
		goto bailout_0;
	}
	ret = TFSFile_SetFileName(*out_lockf, cLockFname[0]);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		WM_DP(("[storage] ERR: [TWMStorage_CreateTransaction] No memory(TFSFile_SetFileName)"));
		goto bailout_1;
	}
	*out_lockb = (TFSFile)FSSLIMFile_New(iself->fSystemDir, iself->fBasePrefix);
	if (*out_lockb == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateTransaction] No memory(FSSLIMFile_New)"));
		goto bailout_1;
	}
	ret = TFSFile_SetFileName(*out_lockb, cLockFname[1]);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_NOMEM);
		WM_DP(("[storage] ERR: [TWMStorage_CreateTransaction] No memory(TFSFile_SetFileName)"));
		goto bailout_2;
	}
	trans = FSTransaction_New(*out_lockf, *out_lockb);
	if (trans == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateTransaction] No memory(FSTransaction_New)"));
		goto bailout_2;
	}
	TWMStorage_Unlock(self);
	return trans;
bailout_2:
	TFSFile_Delete(*out_lockb);
bailout_1:
	TFSFile_Delete(*out_lockf);
bailout_0:
	TWMStorage_Unlock(self);
	return slim_nil;
}

static TFSFile
TWMStorage_CreateFileInstance(TWMStorage self, TWMFileInstanceParam *in_param)
{
	iTWMStorage *iself;
	TFSFile tmpf;
	TFSFile file;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_param);
	
	iself = TWMStorage_Lock(self);
	if (in_param->fDirType == WM_STORAGE_DIRTYPE_SYSTEM) {
		tmpf = (TFSFile)FSSLIMFile_New(iself->fSystemDir, iself->fBasePrefix);
	} else {
		SLIM_ASSERT(in_param->fDirType == WM_STORAGE_DIRTYPE_USER);
		tmpf = (TFSFile)FSSLIMFile_New(iself->fBaseDir, iself->fBasePrefix);
	}
	TWMStorage_Unlock(self);
	if (tmpf == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(FSSLIMFile_New)"));
		goto bailout_0;
	}
	file = tmpf;
	tmpf = (TFSFile)FSTransactedFile_NewWithParam(file, in_param->fTran, in_param->fDirType);
	if (tmpf == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(FSTransactedFile_NewWithParam)"));
		goto bailout_1;
	}
	file = tmpf;
	
	if (in_param->fType & WM_STORAGE_ITYPE_CHKSUM) {
		tmpf = (TFSFile)FSChecksummedFile_New(file, WM_STORAGE_CHECKSUM_SIZE);
		if (tmpf == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(FSChecksummedFile_New)"));
			goto bailout_1;
		}
		file = tmpf;
	}
	
	if (in_param->fType & WM_STORAGE_ITYPE_EXTSUM) {
		/*in_param->fCsum == slim_nil  only if called from TWMStorage_FileSize() */
		if (in_param->fCsum != slim_nil) {
			tmpf = (TFSFile)FSExtChecksummedFile_New(file, in_param->fCsum);
			if (tmpf == slim_nil) {
				WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(FSExtChecksummedFile_New)"));
				goto bailout_1;
			}
			file = tmpf;
		}
	}
	
	if (in_param->fType & WM_STORAGE_ITYPE_MIRROR) {
		tmpf = (TFSFile)FSMirroredFile_New(file);
		if (tmpf == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(FSMirroredFile_New)"));
			goto bailout_1;
		}
		file = tmpf;
	}
	
	ret = TFSFile_SetFileName(file, in_param->fFileName);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateFileInstance] No memory(TFSFile_SetFileName)"));
		goto bailout_1;
	}
	return file;
	
bailout_1:
	TFSFile_Delete(file);
bailout_0:
	return slim_nil;
}

static slim_int
WMStorage_FileBufAlloc(TFSFile in_file, slim_byte **out_buf)
{
	slim_int size;
	
	SLIM_ASSERT(in_file);
	SLIM_ASSERT(out_buf);
	
	*out_buf = slim_nil;
	size = TFSFile_Size(in_file);
	if (size < 0) {
		if (size == SLIM_E_NOTFOUND) {
			WM_DP(("[storage] INFO: [WMStorage_FileBufAlloc] File not found"));
		} else {
			WM_DP(("[storage] ERR: [WMStorage_FileBufAlloc] TFSFile_Size Error[%d]", size));
		}
		size = wmutil_ErrorConvertFromAMSFS(size);
		return size;
	} else if (size == 0) {
		WM_DP(("[storage] INFO: [WMStorage_FileBufAlloc] TFSFile_Size = 0"));
		return 0;
	}
	
	*out_buf = wm_memory_alloc(size);
	if (*out_buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_FileBufAlloc] No memory(wm_memory_alloc) size[%d]", size));
		return SLIM_E_NOMEM;
	}
	return size;
}

static slim_int
WMStorage_FileReadOnce(TFSStream in_stream, slim_byte *out_buf, slim_int in_size)
{
	slim_int ret;
	slim_int offset = 0;
	
	SLIM_ASSERT(in_stream);
	SLIM_ASSERT(out_buf);
	SLIM_ASSERT(in_size >= 0);
	
	do {
		ret = TFSStream_Read(in_stream, &out_buf[offset], in_size - offset);
		if (ret < 0 && ret != SLIM_E_WOULDBLOCK) {
			WM_DP(("[storage] ERR: [WMStorage_FileReadOnce] TFSStream_Read Error[%d]", ret));
			return wmutil_ErrorConvertFromAMSFS(ret);
		} else if (ret == 0) {
			break;
		} else if (ret > 0) {
			offset += ret;
		}
	} while (offset < in_size);
	return offset;
}

static slim_int
TWMStorage_UpdateNodeInfo(TWMStorage self, TWMNodeCustomClass *in_class)
{
	iTWMStorage *iself;
	TNodeFS nodefs;
	slim_int ret;
	TFSFile lockf;
	TFSFile lockb;
	TFSTransaction trans;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_class);
	
	trans = TWMStorage_CreateTransaction(self, &lockf, &lockb);
	if (trans == slim_nil) {
		ret = SLIM_E_NOMEM;
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] No memory(TWMStorage_CreateTransaction)"));
		goto bailout_0;
	}
	iself = TWMStorage_Locate(self);
	nodefs = iself->fNodeFS;
	TWMStorage_Unlocate(self);
	
	ret = TNodeFS_EditStart(nodefs, trans);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] TNodeFS_EditStart Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_1;
	}

	ret = in_class->fProc(self, in_class->fContext);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] in_class->fProc Error[%d]", ret));
		goto bailout_2;
	}
	ret = TFSTransaction_Begin(trans);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] TFSTransaction_Begin Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_2;
	}
	do {
		ret = TNodeFS_EditWrite(nodefs);
	} while (ret == SLIM_E_WOULDBLOCK);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] TNodeFS_EditWrite Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_3;
	}
	/* Commits Transaction */
	ret = TFSTransaction_Commit(trans);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_UpdateNodeInfo] TFSTransaction_Commit Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_3;
	}
	TNodeFS_EditEnd(nodefs);
	goto bailout_1;

bailout_3:
	(void)TFSTransaction_Rollback(trans);
bailout_2:
	TNodeFS_EditCancel(nodefs);
bailout_1:
	TFSTransaction_Delete(trans);
	TFSFile_Delete(lockf);
	TFSFile_Delete(lockb);
bailout_0:
	return ret;	
}

static slim_int
TWMStorage_CreateInstanceFromStorage(TWMStorage self, TWMCreateInstanceClass *in_proc, slim_opaque *out_ins)
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	slim_int buf_size, read_size;
	slim_byte *buf;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_proc);
	SLIM_ASSERT(out_ins);
	
	file = TWMStorage_CreateFileInstance(self, &in_proc->fParam);
	if (file == slim_nil) {
		ret = SLIM_E_NOMEM;
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] No memory(TWMStorage_CreateFileInstance)"));
		goto bailout_0;
	}
	
	buf_size = WMStorage_FileBufAlloc(file, &buf);
	if (buf_size == 0 || buf_size == SLIM_E_NOTFOUND) {
		ret = SLIM_E_NOTFOUND;
		WM_DP(("[storage] WRN: [TWMStorage_CreateInstanceFromStorage] File not found"));
		goto bailout_1;
	} else if (buf_size < 0) {
		ret = buf_size;
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] TFSTransaction_Commit Error[%d]", ret));
		goto bailout_1;
	}
	
	ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] TFSFile_Open Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_2;
	}
	SLIM_ASSERT(stream != slim_nil);
	
	read_size = WMStorage_FileReadOnce(stream, buf, buf_size);
	ret = TFSStream_Close(stream);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	if (read_size < 0) {
		ret = read_size;
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] WMStorage_FileReadOnce Error[%d]", ret));
		wm_memory_free(buf);
		goto bailout_0;
	}
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] TFSStream_Close Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		wm_memory_free(buf);
		goto bailout_0;
	}
	if (read_size < buf_size) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateInstanceFromStorage] WMStorage_FileReadOnce File I/O Error[%d:%d]", read_size, buf_size));
		ret = SLIM_WM_E_FILEIO;
		wm_memory_free(buf);
		goto bailout_0;
	}
	SLIM_ASSERT(read_size == buf_size);
	
	ret = in_proc->fProc(self, in_proc->fContext, out_ins, buf, buf_size);
	wm_memory_free(buf);
	goto bailout_0;
	
bailout_2:
	wm_memory_free(buf);
bailout_1:
	TFSFile_Delete(file);
bailout_0:
	return ret;
}

/**
 * @brief Tests if the specified file can be opened for read
 */
static slim_int
TWMStorage_CanCreateInstanceFromStorage(TWMStorage self, TWMCreateInstanceClass *in_proc)
{
	TFSFile file;
	slim_int ret;
	slim_int size;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_proc);
	
	file = TWMStorage_CreateFileInstance(self, &in_proc->fParam);
	if (file == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CanCreateInstanceFromStorage] No memory(TWMStorage_CreateFileInstance)"));
		return SLIM_E_NOMEM;
	}
	
	size = TFSFile_Size(file);
	if (size < 0) {
		size = wmutil_ErrorConvertFromAMSFS(size);
	}
	if (size == 0 || size == SLIM_E_NOTFOUND) {
		ret = SLIM_E_NOTFOUND;
		WM_DP(("[storage] WRN: [TWMStorage_CanCreateInstanceFromStorage] File not found"));
		goto bailout_1;
	} else if (size < 0) {
		ret = size;
		WM_DP(("[storage] ERR: [TWMStorage_CanCreateInstanceFromStorage] Error[%d]", ret));
		goto bailout_1;
	}
	
	ret = SLIM_E_OK;
	
bailout_1:
	TFSFile_Delete(file);
	return ret;
}

static TWMAppCommonInfo
TWMStorage_AppCommonInfoFromNodeID(TWMStorage self, slim_int in_node_id)
{
	iTWMStorage *iself;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	slim_int node_id;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	
	if (in_node_id <= 0) {
		return slim_nil;
	}
	iself = TWMStorage_Lock(self);
	pix = TOpaqueList_First(&iself->fAppCommonInfo);
	appcom = slim_nil;
	while (pix != slim_pix_nil) {
		appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
		iappcom = TWMAppCommonInfo_Locate(appcom);
		node_id = iappcom->fNodeID;
		TWMAppCommonInfo_Unlocate(appcom);
		if (node_id == in_node_id) {
			break;
		}
		pix = TOpaqueList_Next(&iself->fAppCommonInfo, pix);
	}
	TWMStorage_Unlock(self);
	if (pix == slim_pix_nil) {
		WM_DP(("[storage] INFO: [TWMStorage_AppCommonInfoFromNodeID] Node not found[NodeID:%d]", in_node_id));
		return slim_nil;
	}
	return appcom;
}

static TWMAppCommonInfo
TWMStorage_AppCommonInfoFromSerialID(TWMStorage self, slim_int in_serial_id)
{
	iTWMStorage *iself;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	slim_int serial_id;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	pix = TOpaqueList_First(&iself->fAppCommonInfo);
	appcom = slim_nil;
	while (pix != slim_pix_nil) {
		appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
		iappcom = TWMAppCommonInfo_Locate(appcom);
		serial_id = iappcom->fSerialID;
		TWMAppCommonInfo_Unlocate(appcom);
		if (serial_id == in_serial_id) {
			break;
		}
		pix = TOpaqueList_Next(&iself->fAppCommonInfo, pix);
	}
	TWMStorage_Unlock(self);
	if (pix == slim_pix_nil) {
		WM_DP(("[storage] INFO: [TWMStorage_AppCommonInfoFromSerialID] Node not found[SerialID:%d]", in_serial_id));
		return slim_nil;
	}
	return appcom;
}

static TFSExtChecksum
TWMStorage_CreateExtChecksum(TWMStorage self, TFSTransaction tr)
{
	TFSFile file;
	TFSExtChecksum csum;
	TWMFileInstanceParam param;
	
	SLIM_ASSERT(self);
	
	csum = slim_nil;
	param.fType = WM_STORAGE_ITYPE_FILE_CHKSUM;
	param.fFileName = WM_STORAGE_FNAME_CSUM;
	param.fTran = tr;
	param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
	file = TWMStorage_CreateFileInstance(self, &param);
	if (file == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateExtChecksum] No memory(TWMStorage_CreateFileInstance)"));
		goto bailout_0;
	}
	csum = FSExtChecksum_New(file);
	if (csum == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateExtChecksum] No memory(FSExtChecksum_New)"));
		TFSFile_Delete(file);
		goto bailout_0;
	}
bailout_0:
	return csum;
}

static void
TWMStorage_DeleteApplicationInfo(TWMStorage self, TWMStorageNode in_node, slim_bool in_leave_rms)
{
	slim_int node_id, ret;
	iTWMStorage *iself;
	TWMGlobalData global_data;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node != WM_STORAGE_INVALID_NODE);
	
	node_id = TWMStorage_NodeID(self, in_node);
	
	iself = TWMStorage_Lock(self);
	
	if (in_leave_rms == slim_false) {
		ret = TWMStorage_GlobalData(self, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteApplicationInfo] TWMStorage_GlobalData:[%d]", ret));
			TWMStorage_Unlock(self);
			return;
		}
		TWMGlobalData_RemovePref(global_data, node_id);
	}
	
	WMAppCommonInfo_DeleteInfo(&iself->fAppCommonInfo, node_id);
	
	TWMStorage_Unlock(self);
	
	TWMStorage_DeleteAppDataByNode(self, in_node);
	
	return;
}

static slim_int
WMStorage_DeserializeString(slim_byte *in_data, TString *out_string)
{
	slim_int str_len;
	
	SLIM_ASSERT(in_data != slim_nil);
	SLIM_ASSERT(out_string != slim_nil);
	
	/* read the length  */
	str_len = WM_UTIL_READ_INT32(in_data, 0);
	SLIM_ASSERT(str_len >= 0);
	if (str_len == 0) {
		*out_string = String_NewSS(SLIM_T(""), 0);
		return str_len;
	}
	/* read the string */
	*out_string = String_NewSS(in_data + WM_UTIL_32BIT_DATA_SIZE, str_len);
	if (*out_string == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_DeserializeString] No memory(String_NewSS)"));
		return SLIM_E_NOMEM;
	}
	return str_len;
}

static slim_char *
WMStorage_NodeID2Name(slim_char *out_buf, slim_int in_id, const slim_char *in_extension)
{
	slim_char *file_name;
	
	file_name = NodeFS_ID2Name(out_buf, in_id, in_extension);
	SLIM_ASSERT(file_name != slim_nil);
	SLIM_ASSERT(slim_strlen(file_name) < WM_STORAGE_FNAME_SIZE);
	
	return file_name;
}

/**
 * @brief Creates an instance of TWMStorage
 *
 * @param   None
 *
 * @return  Address of TWMStorage
 */
WM_API TWMStorage
WMStorage_New()
{
	TWMStorage self;
	iTWMStorage *iself;
	
	self = (TWMStorage)wm_handle_alloc(sizeof(iTWMStorage));
	if (self != slim_nil) {
		iself = TWMStorage_Lock(self);
		slim_memset(iself, 0, sizeof(iTWMStorage));
		iself->fNodeFS = slim_nil;
		iself->fEditingFlag = slim_false;
		TWMStorage_Unlock(self);
	}
	return self;
}

/**
 * @brief Deletes an instance of TWMStorage
 *
 * @param[in] self Instance of TWMStorage
 *
 * @return    None
 */
WM_API void
TWMStorage_Delete(TWMStorage self)
{
	iTWMStorage *iself;
	slim_pix pix;
	TWMAppCommonInfo appcom;
	TWMAppData appdata;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	if (iself->fNodeFS != slim_nil) {
		TNodeFS_Delete(iself->fNodeFS);
		wm_memory_free(iself->fBaseDir);
		wm_memory_free(iself->fSystemDir);
		wm_memory_free(iself->fBasePrefix);
		
		while ((pix = TOpaqueList_Nth(&iself->fAppCommonInfo, 0)) != slim_pix_nil) {
			appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
			TWMAppCommonInfo_Delete(appcom);
			TOpaqueList_Remove(&iself->fAppCommonInfo, pix);
		}
		TOpaqueList_Finalize(&iself->fAppCommonInfo);
		
		while ((pix = TOpaqueList_Nth(&iself->fAppData, 0)) != slim_pix_nil) {
			appdata = (TWMAppData)TOpaqueList_GetItem(&iself->fAppData, pix);
			TWMAppData_Delete(appdata);
			TOpaqueList_Remove(&iself->fAppData, pix);
		}
		TOpaqueList_Finalize(&iself->fAppData);
		if (iself->fGlobalData != slim_nil) {
			TWMGlobalData_Delete(iself->fGlobalData);
		}
	}
	if (iself->fEditingFlag == slim_true) {
		TWMStorageEditParam_Finalize(&iself->fEditParam);
	}
	TWMStorage_Unlock(self);
	wm_handle_free((slim_handle)self);
	return;
}

static void
TWMAppCommonInfo_Delete(TWMAppCommonInfo appcom)
{
	iTWMAppCommonInfo *iappcom;
	
	SLIM_ASSERT(appcom);
	
	iappcom = TWMAppCommonInfo_Lock(appcom);
	TString_Delete(iappcom->fAliasName);
	TString_Delete(iappcom->fAppName);
	TString_Delete(iappcom->fVersion);
	TWMAppCommonInfo_Unlock(appcom);
	wm_handle_free((slim_handle)appcom);
	return;
}

WM_API slim_int
TWMStorage_Setup(TWMStorage self)
{
	TWMStorageConfig config;

	WMUtil_GetStorageConfig(&config);

	return TWMStorage_SetupWithConfig(self, &config);
}

/**
 * @brief Setup of TWMMISPStorage instance
 *
 * @param[in] self       Instance of TWMStorage
 * @param[in] in_config  Configration of TWMStorage
 * @param[in] in_proc    User expansion storage functions
 * @param[in] in_context User expansion storage function callback
 *
 * @return SLIM_E_OK               Setup succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_E_INVAL            Argument invalid
 * @return SLIM_WM_E_RECOVER Recovery required
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_SetupWithConfig(TWMStorage self, TWMStorageConfig *in_config)
{
	iTWMStorage *iself;
	TNodeFSConfig node_config;
	TNodeFS nodefs;
	slim_int ret;
	slim_char *work_base_dir;
	slim_char *work_system_dir;
	slim_char *work_base_prefix;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	
	if (in_config == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	node_config.fBaseDir = in_config->fSystemDir;
	node_config.fBasePrefix = in_config->fBasePrefix;
	node_config.fMaxAppCount = in_config->fMaxAppCount;
	node_config.fMaxFolderCount = in_config->fMaxFolderCount;
	node_config.fMaxFolderNameLen = in_config->fMaxFolderNameLen;
	node_config.fProgressBlockSize = WM_STORAGE_PROGRESS_SIZE;
	node_config.fTreeFileName = WM_STORAGE_FNAME_TREE;
	node_config.fNameFileName = WM_STORAGE_FNAME_NAME;
	node_config.fNodeFinalizeProc = slim_nil;
	node_config.fNodeFinalizeProcContext = slim_nil;
	
	nodefs = NodeFS_New(&node_config);
	if (nodefs == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] No memory(NodeFS_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = WMStorage_SetConfigString(&work_base_dir, in_config->fBaseDir);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] WMStorage_SetConfigString Error[%d]", ret));
		goto bailout_1;
	}
	ret = WMStorage_SetConfigString(&work_system_dir, in_config->fSystemDir);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] WMStorage_SetConfigString Error[%d]", ret));
		goto bailout_2;
	}

	ret = WMStorage_SetConfigString(&work_base_prefix, in_config->fBasePrefix);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] WMStorage_SetConfigString Error[%d]", ret));
		goto bailout_3;
	}
	
	if (!TOpaqueList_Initialize(&iself->fAppCommonInfo)) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] No memory(TOpaqueList_Initialize)"));
		ret = SLIM_E_NOMEM;
		goto bailout_4;
	}
	if (!TOpaqueList_Initialize(&iself->fAppData)) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] No memory(TOpaqueList_Initialize)"));
		ret = SLIM_E_NOMEM;
		goto bailout_5;
	}
	
	iself->fNodeFS = nodefs;
	iself->fBaseDir = work_base_dir;
	iself->fSystemDir = work_system_dir;
	iself->fBasePrefix = work_base_prefix;
	iself->fMaxAppCount = in_config->fMaxAppCount;
	iself->fMaxFolderCount = in_config->fMaxFolderCount;
	iself->fMaxAppNameLen= in_config->fMaxAppNameLen;
	
	iself->fGlobalData = slim_nil;
	iself->fEditingFlag = slim_false;
	iself->fPrefNodeID = 0;
	iself->fProgressState.fState = WM_STORAGE_STATE_NEUTRAL;
	iself->fMaxPreferenceSize = WM_STORAGE_PREFERENCE_SIZE;
	ret = WMStorage_CheckRecover(in_config);
	if (ret == SLIM_WM_E_NEED_RECOVER) {
		goto bailout_0;
	} else if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] WMStorage_CheckRecover Error[%d]", ret));
		goto bailout_6;
	}
	
	
	TWMStorage_Unlock(self);
	return SLIM_E_OK;
	
bailout_6:
	TOpaqueList_Finalize(&iself->fAppData);
bailout_5:
	TOpaqueList_Finalize(&iself->fAppCommonInfo);
bailout_4:
	wm_memory_free(work_base_prefix);
bailout_3:
	wm_memory_free(work_system_dir);
bailout_2:
	wm_memory_free(work_base_dir);
bailout_1:
	TNodeFS_Delete(nodefs);
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

WM_API slim_int 
TWMStorage_Load(TWMStorage self)
{
	slim_int ret;
	
	ret = TWMStorage_SetupFromAppCommonInfo(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] TWMStorage_SetupFromAppCommonInfo Error[%d]", ret));
		goto bailout_0;
	}
	
	ret = TWMStorage_NodeFSLoad(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Setup] TWMStorage_NodeFSLoad Error[%d]", ret));
		goto bailout_0;
	}
	
	return SLIM_E_OK;
	
bailout_0:
	return ret;
}

static slim_int
TWMStorage_NodeFSLoad(TWMStorage self)
{
	TWMNodeCustomClass class;
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	do {
		ret = TNodeFS_Load(iself->fNodeFS);
	} while(ret == SLIM_E_WOULDBLOCK);
	TWMStorage_Unlock(self);
	
	if (ret == SLIM_E_NOTFOUND) {
		class.fProc = TWMStorage_CreateRootDirProc;
		class.fContext = slim_nil;
		ret = TWMStorage_UpdateNodeInfo(self, &class);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_NodeFSLoad] TWMStorage_UpdateNodeInfo Error[%d]", ret));
			return ret;
		}
	} else if(ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_NodeFSLoad] TNodeFS_Load Error[%d]", ret));
		return wmutil_ErrorConvertFromAMSFS(ret);
	}
	return SLIM_E_OK;
}

static slim_int
TWMStorage_CreateRootDirProc(TWMStorage self, slim_opaque in_context)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	ret = TNodeFS_CreateRootFolder((TNodeFS)iself->fNodeFS);
	TWMStorage_Unlock(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateRootDirProc] TNodeFS_CreateRootFolder Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

static slim_int
WMStorage_SetConfigString(slim_char **out_str, slim_char *in_str)
{
	slim_int  length;
	slim_bool no_char;
	
	SLIM_ASSERT(out_str);
	
	no_char = slim_false;
	
	if (!in_str || (length = slim_strlen(in_str)) == 0) {
		length  = 0;
		no_char = slim_true;
	}
	
	*out_str = wm_memory_alloc(length + 1);
	if (!(*out_str)) {
		WM_DP(("[storage] ERR: [WMStorage_SetConfigString] No memory(wm_memory_alloc) size[%d]", (length + 1)));
		return SLIM_E_NOMEM;
	}
	
	if (no_char) {
		*(*out_str) = '\0';
	} else {
		slim_memcpy(*out_str, in_str, length);
		*(*out_str + length) = '\0';
	}
	
	return SLIM_E_OK;
}

static slim_int
WMStorage_CheckRecover(TWMStorageConfig *in_config)
{
	TFSFile  lock_file;
	slim_int ret;
	slim_int i;
	
	SLIM_ASSERT(in_config);
	
	for (i = 0; i < 2; i++) {
		lock_file = (TFSFile)FSSLIMFile_New(in_config->fSystemDir, in_config->fBasePrefix);
		if (lock_file == slim_nil) {
			WM_DP(("[storage] ERR: [WMStorage_CheckRecover] No memory(FSSLIMFile_New)"));
			return SLIM_E_NOMEM;
		}
		ret = TFSFile_SetFileName(lock_file, cLockFname[i]);
		if (ret != SLIM_E_OK) {
			TFSFile_Delete(lock_file);
			WM_DP(("[storage] ERR: [WMStorage_CheckRecover] TFSFile_SetFileName Error[%d]", ret));
			return wmutil_ErrorConvertFromAMSFS(ret);
		}
		ret = TFSFile_Exist(lock_file);
		if (ret > 0) {
			TFSFile_Delete(lock_file);
			WM_DP(("[storage] WRN: [WMStorage_CheckRecover] Lock file exist[%s]", cLockFname[i]));
			return SLIM_WM_E_NEED_RECOVER;
		}
		SLIM_ASSERT(ret == 0);
		TFSFile_Delete(lock_file);
	}
	return SLIM_E_OK;
}

static slim_int
TWMStorage_SetupFromAppCommonInfo(TWMStorage self)
{
	TWMCreateInstanceClass instance_class;
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	instance_class.fProc = TWMStorage_DeserializeAppCommonInfo;
	instance_class.fParam.fType = WM_STORAGE_ITYPE_FILE_APPCOM;
	instance_class.fParam.fFileName = WM_STORAGE_FNAME_APPCOM;
	instance_class.fParam.fTran = slim_nil;
	instance_class.fParam.fCsum = slim_nil;
	instance_class.fParam.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
	instance_class.fContext = slim_nil;

	ret = TWMStorage_CreateInstanceFromStorage(self, &instance_class, (slim_opaque *)&self);
	if (ret == SLIM_E_NOTFOUND) {
		iself = TWMStorage_Locate(self);
		iself->fNextSerialID = 1;
		TWMStorage_Unlocate(self);
		ret = SLIM_E_OK;
	}
	return ret;
}

static slim_int
TWMStorage_DeserializeAppCommonInfo(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len)
{
	iTWMStorage *iself;
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_int read_offset;
	slim_int str_len;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(out_ins != slim_nil);
	SLIM_ASSERT(in_data != slim_nil);
	SLIM_ASSERT(in_data_len > 0);
	
	iself = TWMStorage_Lock(*out_ins);
	
	read_offset = 0;
	
	/* read the next serial ID */
	iself->fNextSerialID = WM_UTIL_READ_INT32(in_data, read_offset);
	read_offset += WM_UTIL_32BIT_DATA_SIZE;
	SLIM_ASSERT(read_offset <= in_data_len);
	
	while (read_offset < in_data_len) {
		app_cmn_inf = (TWMAppCommonInfo)wm_handle_alloc(sizeof(iTWMAppCommonInfo));
		if (app_cmn_inf == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppCommonInfo] No memory(wm_handle_alloc) size[%d]", sizeof(iTWMAppCommonInfo)));
			ret = SLIM_E_NOMEM;
			goto failure_0;
		}
		
		iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
		
		/* read the node ID */
		iapp_cmn_inf->fNodeID = WM_UTIL_READ_INT32(in_data, read_offset);
		read_offset += WM_UTIL_32BIT_DATA_SIZE;
		SLIM_ASSERT(read_offset <= in_data_len);
		
		/* read the serial ID */
		iapp_cmn_inf->fSerialID = WM_UTIL_READ_INT32(in_data, read_offset);
		read_offset += WM_UTIL_32BIT_DATA_SIZE;
		SLIM_ASSERT(read_offset <= in_data_len);

		/* read the app alias name */
		str_len = WMStorage_DeserializeString(in_data + read_offset, &iapp_cmn_inf->fAliasName);
		if (str_len < 0) {
			SLIM_ASSERT(str_len == SLIM_E_NOMEM);
			WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppCommonInfo] No memory(WMStorage_DeserializeString(fAliasName))"));
			ret = SLIM_E_NOMEM;
			goto failure_01;
		}
		read_offset = read_offset + WM_UTIL_32BIT_DATA_SIZE + str_len;
		SLIM_ASSERT(read_offset <= in_data_len);
		
		/* read the app name */
		str_len = WMStorage_DeserializeString(in_data + read_offset, &iapp_cmn_inf->fAppName);
		if (str_len <= 0) {
			SLIM_ASSERT(str_len == SLIM_E_NOMEM);
			WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppCommonInfo] No memory(WMStorage_DeserializeString(fAppName))"));
			ret = SLIM_E_NOMEM;
			goto failure_1;
		}
		read_offset = read_offset + WM_UTIL_32BIT_DATA_SIZE + str_len;
		SLIM_ASSERT(read_offset <= in_data_len);
		
		/* read the version */
		str_len = WMStorage_DeserializeString(in_data + read_offset, &iapp_cmn_inf->fVersion);
		if (str_len < 0) {
			SLIM_ASSERT(str_len == SLIM_E_NOMEM);
			WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppCommonInfo] No memory(WMStorage_DeserializeString(fVersion))"));
			ret = SLIM_E_NOMEM;
			goto failure_2;
		}
		read_offset = read_offset + WM_UTIL_32BIT_DATA_SIZE + str_len;
		SLIM_ASSERT(read_offset <= in_data_len);
		
		TWMAppCommonInfo_Unlock(app_cmn_inf);
		
		if (TOpaqueList_Append(&iself->fAppCommonInfo, (slim_opaque)app_cmn_inf) == slim_pix_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppCommonInfo] No memory(TOpaqueList_Append)"));
			ret = SLIM_E_NOMEM;
			goto failure_3;
		}
	}
	SLIM_ASSERT(read_offset == in_data_len);
	
	TWMStorage_Unlock(*out_ins);
	
	return SLIM_E_OK;
	
failure_3:
	TString_Delete(iapp_cmn_inf->fVersion);
failure_2:
	TString_Delete(iapp_cmn_inf->fAppName);
failure_01:
	TString_Delete(iapp_cmn_inf->fAliasName);
failure_1:
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	wm_memory_free(app_cmn_inf);
failure_0:
	TWMStorage_Unlock(*out_ins);
	return ret;
}

/**
 * @brief Recovery of storage
 *
 * @param[in] self       Instance of TWMStorage
 *
 * @return SLIM_E_OK               Setup succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_Recover(TWMStorage self)
{
	iTWMStorage *iself;
	TFSTransaction transaction;
	TFSFile file;
	TFSFile lock_f;
	TFSFile lock_b;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	transaction = TWMStorage_CreateTransaction(self, &lock_f, &lock_b);
	if (transaction == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_Recover] No memory(TWMStorage_CreateTransaction)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	iself = TWMStorage_Lock(self);
	
	/* file recover */
	file = (TFSFile)FSSLIMFile_New(iself->fBaseDir, iself->fBasePrefix);
	if (file == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_Recover] No memory(FSSLIMFile_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	ret = TFSTransaction_Recover(transaction, file, slim_nil, slim_nil, WMStorage_RecoverFile, (slim_opaque)self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Recover] TFSTransaction_Recover Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_2;
	}
	
	ret = TWMStorage_SetupFromAppCommonInfo(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_Recover] TWMStorage_SetupFromAppCommonInfo Error[%d]", ret));
		goto bailout_2;
	}
	
	ret = TWMStorage_NodeFSLoad(self);
	
bailout_2:
	TFSFile_Delete(file);
bailout_1:
	TWMStorage_Unlock(self);
	TFSTransaction_Delete(transaction);
	TFSFile_Delete(lock_b);
	TFSFile_Delete(lock_f);
bailout_0:
	return ret;
}

WM_API slim_int 
TWMStorage_AppDataFromNodeIDWithoutCache(TWMStorage self, slim_int in_node_id,TWMAppData *out_appdata)
{
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if ((in_node_id <= 0) || (out_appdata == slim_nil)) {
		return SLIM_E_INVAL;
	}
	/* Note: this function does not check whether AppData is cached,
	   since Manager application may have installed different
	   application for the same content ID.  (Pieris0038445)
	 */
	ret = TWMStorage_AppDataFromStorageByNodeID(self, in_node_id, out_appdata);
	
	return ret;
}

WM_API slim_int 
TWMStorage_AppDataFromNodeID(TWMStorage self, slim_int in_node_id,TWMAppData *out_appdata)
{
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if ((in_node_id <= 0) || (out_appdata == slim_nil)) {
		return SLIM_E_INVAL;
	}
	ret = TWMStorage_AppDataFromNodeByNodeID(self, in_node_id, out_appdata);
	if (ret == SLIM_E_OK) {
		goto bailout_0;
	}
	ret = TWMStorage_AppDataFromStorageByNodeID(self, in_node_id, out_appdata);
	
bailout_0:
	return ret;
}

static slim_int
TWMStorage_AppDataFromNodeByNodeID(TWMStorage self, slim_int in_node_id, TWMAppData *out_appdata)
{
	iTWMStorage *iself;
	TWMAppData appdata;
	slim_int appdata_node_id;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node_id > 0);
	SLIM_ASSERT(out_appdata);
	
	iself = TWMStorage_Lock(self);
	pix = TOpaqueList_First(&iself->fAppData);
	while (pix != slim_pix_nil) {
		appdata = (TWMAppData)TOpaqueList_GetItem(&iself->fAppData, pix);
		appdata_node_id = TWMAppData_NodeID(appdata);
		if (appdata_node_id == in_node_id) {
			TWMAppData_Use(appdata);
			*out_appdata = appdata;
			break;
		}
		pix = TOpaqueList_Next(&iself->fAppData, pix);
	}
	TWMStorage_Unlock(self);
	
	if (pix == slim_pix_nil) {
		return SLIM_E_NOTFOUND;
	} else {
		return SLIM_E_OK;
	}
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TWMStorage_IsAppDataCachedForNodeID(TWMStorage self, slim_int in_node_id)
{
	TWMAppData appdata;
	slim_int ret;

	ret = TWMStorage_AppDataFromNodeByNodeID(self, in_node_id, &appdata);
	if (ret == SLIM_E_OK) {
		TWMAppData_Disuse(appdata);
	}
	return (ret == SLIM_E_OK);
}
#endif /* SLIM_CONFIG_DEBUG */

static slim_int
TWMStorage_AppDataFromStorageByNodeID(TWMStorage self, slim_int in_node_id, TWMAppData *out_appdata)
{
	iTWMStorage *iself;
	TWMCreateInstanceClass class;
	TWMAppData appdata;
	slim_char fname[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node_id > 0);
	SLIM_ASSERT(out_appdata);
	
	class.fContext = (slim_opaque)in_node_id;
	class.fProc = TWMStorage_DeserializeAppDataByNodeID;
	class.fParam.fType = WM_STORAGE_ITYPE_FILE_APPMAD;
	class.fParam.fFileName = WMStorage_NodeID2Name(fname, in_node_id, WM_STORAGE_EXTENSION_APPMAD);
	class.fParam.fTran = slim_nil;
	class.fParam.fDirType = WM_STORAGE_DIRTYPE_USER;
	
	ret = TWMStorage_CreateInstanceFromStorage(self, &class, (slim_opaque *)&appdata);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_AppDataFromStorage] TWMStorage_CreateInstanceFromStorage Error[%d]", ret));
		return ret;
	}
	iself = TWMStorage_Lock(self);
	SLIM_ASSERT(! TWMStorage_IsAppDataCachedForNodeID(self, in_node_id));
	pix = TOpaqueList_Append(&iself->fAppData, (slim_opaque)appdata);
	if (pix == slim_pix_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_AppDataFromStorage] No memory(TOpaqueList_Append)"));
		TWMAppData_Delete(appdata);
		TWMStorage_Unlock(self);
		return SLIM_E_NOMEM;
	}
	TWMStorage_Unlock(self);
	TWMAppData_Use(appdata);
	*out_appdata = appdata;
	return SLIM_E_OK;
}

static slim_int
TWMStorage_DeserializeAppDataByNodeID(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len)
{
	TWMAppData appdata;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	slim_int node_id = (slim_int)in_context;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_data_len >= 0);
	
	appdata = (TWMAppData)WMPersistentAppData_NewByNodeID(self, node_id);
	if (appdata == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppData] No memory(WMPersistentAppData_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}

	appcom = TWMStorage_AppCommonInfoFromNodeID(self, node_id);
	iappcom = TWMAppCommonInfo_Lock(appcom);
	
	ret = TWMAppData_SetAppComInfo(appdata, iappcom->fSerialID, iappcom->fAliasName,iappcom->fAppName,
			iappcom->fVersion);
	TWMAppCommonInfo_Unlock(appcom);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppDataByNodeID] TWMAppData_SetAppComInfo Error[%d]", ret));
		goto bailout_1;
	}

	ret = TWMAppData_Deserialize(appdata, WM_STORAGE_FILE_TYPE_APPMAD, in_data, in_data_len);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppDataByNodeID] TWMAppData_Deserialize Error[%d]", ret));
		goto bailout_1;
	}
	
	*out_ins = (slim_opaque)appdata;
	
	return	SLIM_E_OK;
	
bailout_1:
	TWMAppData_Delete(appdata);
bailout_0:
	return ret;
}

/**
 * @brief Tests if content exists for the specified node ID.
 *
 * @param[in] self        Instance of TWMStorage
 * @param[in] in_node_id  Node ID
 *
 * @return  SLIM_E_OK        Content exists
 * @return  SLIM_E_NOTFOUND  Content does not exist
 * @return  SLIM_E_NOMEM     Memory not enough
 * @return  < 0              Other error
 *
 * @note Test is done by checking the existence of .mad file.
 * @note This function can be used without calling TWMStorage_Load(),
 *       because it checks the existence of file directly.
 */
WM_API slim_int
TWMStorage_ContentExists(TWMStorage self, slim_int in_node_id)
{
	TWMCreateInstanceClass classe;
	slim_char fname[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	
	classe.fContext = slim_nil;
	classe.fProc = slim_nil;
	classe.fParam.fType = WM_STORAGE_ITYPE_FILE_APPMAD;
	classe.fParam.fFileName = WMStorage_NodeID2Name(fname, in_node_id, WM_STORAGE_EXTENSION_APPMAD);
	classe.fParam.fTran = slim_nil;
	classe.fParam.fDirType = WM_STORAGE_DIRTYPE_USER;

	ret = TWMStorage_CanCreateInstanceFromStorage(self, &classe);
	return ret;
}

/**
 * @brief Gets the TWMAppData instance
 *
 * @param[in] self       Instance of TWMStorage
 * @param[in] in_config  Configration of TWMStorage
 * @param[in] in_proc    User expansion storage functions
 * @param[in] in_context User expansion storage function callback
 *
 * @return SLIM_E_OK               Setup succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_E_INVAL            Argument invalid
 * @return SLIM_WM_E_RECOVER Recovery required
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_AppData(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata)
{
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if ((in_node == WM_STORAGE_INVALID_NODE) || (out_appdata == slim_nil)) {
		return SLIM_E_INVAL;
	}
	ret = TWMStorage_AppDataFromNode(self, in_node, out_appdata);
	if (ret == SLIM_E_OK) {
		goto bailout_0;
	}
	ret = TWMStorage_AppDataFromStorage(self, in_node, out_appdata);
	
bailout_0:
	return ret;
}

static slim_int
TWMStorage_AppDataFromNode(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata)
{
	slim_int node_node_id;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	SLIM_ASSERT(out_appdata);
	
	node_node_id = TNodeFSNode_ID((TNodeFSNode)in_node);
	ret = TWMStorage_AppDataFromNodeByNodeID(self, node_node_id, out_appdata);

	return ret;
}

static slim_int
TWMStorage_AppDataFromStorage(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata)
{
	iTWMStorage *iself;
	TWMCreateInstanceClass class;
	TWMAppData appdata;
	slim_char fname[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	SLIM_ASSERT(out_appdata);
	
	class.fContext = (slim_opaque)in_node;
	class.fProc = TWMStorage_DeserializeAppData;
	class.fParam.fType = WM_STORAGE_ITYPE_FILE_APPMAD;
	class.fParam.fFileName = WMStorage_NodeID2Name(fname, TWMStorage_NodeID(self, in_node), WM_STORAGE_EXTENSION_APPMAD);
	class.fParam.fTran = slim_nil;
	class.fParam.fDirType = WM_STORAGE_DIRTYPE_USER;
	
	ret = TWMStorage_CreateInstanceFromStorage(self, &class, (slim_opaque *)&appdata);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_AppDataFromStorage] TWMStorage_CreateInstanceFromStorage Error[%d]", ret));
		return ret;
	}
	iself = TWMStorage_Lock(self);
	pix = TOpaqueList_Append(&iself->fAppData, (slim_opaque)appdata);
	if (pix == slim_pix_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_AppDataFromStorage] No memory(TOpaqueList_Append)"));
		TWMAppData_Delete(appdata);
		TWMStorage_Unlock(self);
		return SLIM_E_NOMEM;
	}
	TWMStorage_Unlock(self);
	TWMAppData_Use(appdata);
	*out_appdata = appdata;
	return SLIM_E_OK;
}

static slim_int
TWMStorage_DeserializeAppData(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len)
{
	TWMAppData appdata;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	TWMStorageNode node = (TWMStorageNode)in_context;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_data);
	SLIM_ASSERT(in_data_len >= 0);
	
	appdata = (TWMAppData)WMPersistentAppData_New(self, node);
	if (appdata == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppData] No memory(WMPersistentAppData_New)"));
		ret = SLIM_E_NOMEM;
		goto failure_0;
	}
	
	appcom = TWMStorage_AppCommonInfoFromNodeID(self, TNodeFSNode_ID((TNodeFSNode)node));
	iappcom = TWMAppCommonInfo_Lock(appcom);
	
	ret = TWMAppData_SetAppComInfo(appdata, iappcom->fSerialID, iappcom->fAliasName,iappcom->fAppName,
			iappcom->fVersion);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppData] TWMAppData_SetAppComInfo Error[%d]", ret));
		goto failure_1;
	}
	
	ret = TWMAppData_Deserialize(appdata, WM_STORAGE_FILE_TYPE_APPMAD, in_data, in_data_len);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeserializeAppData] TWMAppData_Deserialize Error[%d]", ret));
		goto failure_1;
	}
	
	*out_ins = (slim_opaque)appdata;
	
	TWMAppCommonInfo_Unlock(appcom);
	
	return SLIM_E_OK;
	
failure_1:
	TWMAppData_Delete(appdata);
	TWMAppCommonInfo_Unlock(appcom);
failure_0:
	return ret;
}

/**
 * @brief Serch of a MIDlet Suite from node ID
 *
 * @param[in]  self       Instance of TWMStorage
 * @param[in]  in_node_id NodeID of MIDlet Suite
 *
 * @return TWMStorageNode Node of MIDlet Suite
 */
WM_API TWMStorageNode
TWMStorage_FindNodeFromNodeID(TWMStorage self, slim_int in_node_id)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	TWMStorageNode node;
	slim_char *appname, *version;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_node_id <= 0) {
		WM_DP(("[storage] ERR: [TWMStorage_FindNodeFromNodeID] Invalid nodeID[%d]", in_node_id));
		node = WM_STORAGE_INVALID_NODE;
		goto bailout_0;
	}
	app_cmn_inf = TWMStorage_AppCommonInfoFromNodeID(self, in_node_id);
	if (app_cmn_inf == slim_nil) {
		WM_DP(("[storage] INFO: [TWMStorage_FindNodeFromNodeID] Invalid nodeID[%d]", in_node_id));
		node = WM_STORAGE_INVALID_NODE;
		goto bailout_0;
	}
	
	iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
	
	appname = slim_nil;
	if (iapp_cmn_inf->fAppName != slim_nil) {
		appname = TString_Lock(iapp_cmn_inf->fAppName);
	}
	version = TString_Lock(iapp_cmn_inf->fVersion);

	node = TWMStorage_Find(self, appname, version);

	TString_Unlock(iapp_cmn_inf->fVersion);
	if (iapp_cmn_inf->fAppName != slim_nil) {
		TString_Unlock(iapp_cmn_inf->fAppName);
	}
	
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	
bailout_0:
	return node;
}

/**
 * @brief Serch of a MIDlet Suite from serial ID
 *
 * @param[in]  self         Instance of TWMStorage
 * @param[in]  in_serial_id SerialID of MIDlet Suite
 *
 * @return TWMStorageNode Node of MIDlet Suite
 */
WM_API TWMStorageNode
TWMStorage_FindNodeFromSerialID(TWMStorage self, slim_int in_serial_id)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	TWMStorageNode node;
	slim_char *appname, *version;
	
	SLIM_ASSERT(self != slim_nil);
	
	app_cmn_inf = TWMStorage_AppCommonInfoFromSerialID(self, in_serial_id);
	if (app_cmn_inf == slim_nil) {
		WM_DP(("[storage] INFO: [TWMStorage_FindNodeFromSerialID] Invalid serialID[%d]", in_serial_id));
		node = WM_STORAGE_INVALID_NODE;
		goto bailout_0;
	}
	
	iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
	
	appname = slim_nil;
	if (iapp_cmn_inf->fAppName != slim_nil) {
		appname = TString_Lock(iapp_cmn_inf->fAppName);
	}
	version = TString_Lock(iapp_cmn_inf->fVersion);

	node = TWMStorage_Find(self, appname, version);

	TString_Unlock(iapp_cmn_inf->fVersion);
	if (iapp_cmn_inf->fAppName != slim_nil) {
		TString_Unlock(iapp_cmn_inf->fAppName);
	}
	
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	
bailout_0:
	return node;
}

/**
 * @brief Serch of a MIDlet Suite
 *
 * @param[in]  self       Instance of TWMStorage
 * @param[in]  in_name    Name of MIDlet Suite
 * @param[in]  in_version Version of MIDlet Suite
 *
 * @return TWMStorageNode Node of MIDlet Suite
 */
WM_API TWMStorageNode
TWMStorage_Find(TWMStorage self, slim_char *in_name, slim_char *in_version)
{
	TWMFindCondition param;
	TWMStorageNode node;
	TWMStorageNode parent;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	param.fAppName = in_name;
	param.fVersion = in_version;
	
	parent = TWMStorage_RootDir(self);
	if (parent == WM_STORAGE_INVALID_NODE) {
		return WM_STORAGE_INVALID_NODE;
	}
	
	ret = TWMStorage_Search(self, (slim_opaque)&param, slim_nil, TWMStorage_FindProc, parent, &node, 1);
	if (ret != 1) {
		WM_DP(("[storage] INFO: [TWMStorage_Find] Invalid node[name:%s,version:%s]", in_name,
				in_version != slim_nil ? in_version : SLIM_T("")));
		SLIM_ASSERT(ret < 1);
		return WM_STORAGE_INVALID_NODE;
	}
	return node;
}

static slim_int
TWMStorage_FindProc(TWMStorage self, slim_opaque in_context, slim_opaque in_search, TWMStorageNode in_node)
{
	TWMFindCondition *param = (TWMFindCondition *)in_search;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	slim_int node_id;
	slim_int ret;
	slim_bool bret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	
	node_id = TNodeFSNode_ID((TNodeFSNode)in_node);
	appcom = TWMStorage_AppCommonInfoFromNodeID(self, node_id);
	if (appcom == slim_nil) {
		ret = SLIM_E_NOTFOUND;
		goto bailout_0;
	}
	iappcom = TWMAppCommonInfo_Lock(appcom);
	if ((param->fAppName != slim_nil) && (slim_strlen(param->fAppName) != 0)) {
		bret = TString_EqualCS(iappcom->fAppName, param->fAppName);
		if (bret == slim_false) {
			ret = SLIM_E_NOTFOUND;
			goto bailout_1;
		}
	}
	if ((param->fVersion != slim_nil) && (slim_strlen(param->fVersion) != 0)) {
		bret = TString_EqualCS(iappcom->fVersion, param->fVersion);
		if (bret == slim_false) {
			ret = SLIM_E_NOTFOUND;
			goto bailout_1;
		}
	}
	ret = SLIM_E_OK;
bailout_1:
	TWMAppCommonInfo_Unlock(appcom);
bailout_0:
	return ret;
}

/**
 * @brief Serch of a node
 *
 * @param[in]  self        Instance of TWMStorage
 * @param[in]  in_serch    Parameter of search
 * @param[in]  in_context  User context
 * @param[in]  in_proc     Callback for judgments
 * @param[in]  in_parent   A node to show a folder to search
 * @param[out] out_nodes   A pointer to a domain storing a found node
 * @param[in]  in_node_num The number of the elements of out_node
 *
 * @return > 1             The number of the node that accorded in search condition
 * @return SLIM_E_NOTFOUND Node notfound
 * @return SLIM_E_NOMEM    Memory shortage
 * @return SLIM_E_INVAL    Argument invalid
 * @return etc             
 */
WM_API slim_int
TWMStorage_Search(TWMStorage self, slim_opaque in_search, slim_opaque in_context, TWMStorageSearchProc in_proc,
                       TWMStorageNode in_parent, TWMStorageNode *out_nodes, slim_int in_node_num)
{
	TWMStorageVisit *visit;
	TWMStorageVisit *work_visit;
	TWMStorageNode node;
	TOpaqueList visit_stack;
	slim_int node_num = 0;
	slim_pix pix;
	slim_int ret;
	slim_bool bret;
	
	SLIM_ASSERT(self);
	
	if ((out_nodes == slim_nil) || (in_node_num <= 0) || (in_proc == slim_nil)) {
		WM_DP(("[storage] ERR: [TWMStorage_Search] Invalid argments[out_node:%x,in_node_num:%d,in_proc:%x]", out_nodes, in_node_num, in_proc));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_parent);
	if (bret == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorage_Search] Parent is not folder"));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	if (!TOpaqueList_Initialize(&visit_stack)) {
		WM_DP(("[storage] ERR: [TWMStorage_Search] No memory(TOpaqueList_Initialize)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	visit = wm_memory_alloc(sizeof(TWMStorageVisit));
	if (visit == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_Search] No memory(wm_memory_alloc) size[%d]", sizeof(TWMStorageVisit)));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	ret = TWMStorage_BeginVisit(self, in_parent, WM_STORAGE_NODE_TYPE_ANY, visit);
	if (ret != SLIM_E_OK) {
		if (ret != SLIM_E_NOTFOUND) {
			WM_DP(("[storage] ERR: [TWMStorage_Search] TWMStorage_BeginVisit Error[%d]", ret));
		}
		goto bailout_2;
	}
	node = TWMStorage_VisitFirst(self, visit);
	do {
		while (node != WM_STORAGE_INVALID_NODE) {
			ret = in_proc(self, in_context, in_search, node);
			if (ret == SLIM_E_OK) {
				out_nodes[node_num] = node;
				node_num++;
				if (node_num >= in_node_num) {
					SLIM_ASSERT(node_num == in_node_num);
					ret = node_num;
					goto bailout_3;
				}
			}
			bret = TNodeFSNode_IsFolder((TNodeFSNode)node);
			if (bret != slim_false) {
				pix = TOpaqueList_Append(&visit_stack, (slim_opaque)visit);
				if (pix == slim_pix_nil) {
					WM_DP(("[storage] ERR: [TWMStorage_Search] No memory(TOpaqueList_Append)"));
					ret = SLIM_E_NOMEM;
					goto bailout_3;
				}
				visit = wm_memory_alloc(sizeof(TWMStorageVisit));
				if (visit == slim_nil) {
					WM_DP(("[storage] ERR: [TWMStorage_Search] No memory(wm_memory_alloc) size[%d]", sizeof(TWMStorageVisit)));
					ret = SLIM_E_NOMEM;
					goto bailout_3;
				}
				ret = TWMStorage_BeginVisit(self, node, WM_STORAGE_NODE_TYPE_ANY, visit);
				if (ret != SLIM_E_OK) {
					pix = TOpaqueList_Last(&visit_stack);
					work_visit = visit;
					visit = (TWMStorageVisit *)TOpaqueList_GetItem(&visit_stack, pix);
					TOpaqueList_Remove(&visit_stack, pix);
					if (ret == SLIM_E_NOTFOUND) {
						wm_memory_free(work_visit);
						node = TWMStorage_VisitNext(self, visit);
						continue;
					}
					goto bailout_3;
				} else {
					node = TWMStorage_VisitFirst(self, visit);
				}
			} else {
				node = TWMStorage_VisitNext(self, visit);
			}
		}
		TWMStorage_EndVisit(self, visit);
		wm_memory_free(visit);
		pix = TOpaqueList_Last(&visit_stack);
		if (pix == slim_pix_nil) {
			break;
		}
		visit = (TWMStorageVisit *)TOpaqueList_GetItem(&visit_stack, pix);
		TOpaqueList_Remove(&visit_stack, pix);
		node = TWMStorage_VisitNext(self, visit);
	} while (pix != slim_pix_nil);
	
	ret = node_num;
	if (node_num == 0) {
		ret = SLIM_E_NOTFOUND;
		SLIM_ASSERT(pix == slim_pix_nil);
	}
	goto bailout_1;

bailout_3:
	pix = TOpaqueList_First(&visit_stack);
	while (pix != slim_pix_nil) {
		work_visit = (TWMStorageVisit *)TOpaqueList_GetItem(&visit_stack, pix);
		TWMStorage_EndVisit(self, work_visit);
		wm_memory_free(work_visit);
		pix = TOpaqueList_Next(&visit_stack, pix);
	}
	TWMStorage_EndVisit(self, visit);
bailout_2:
	wm_memory_free(visit);
bailout_1:
	TOpaqueList_Finalize(&visit_stack);
bailout_0:
	return ret;
}

/**
 * @brief Save prepare of MIDlet Suite
 *
 * @param[in]  self      Instance of TWMStorage
 * @param[in]  in_param  Save info
 * @param[out] out_saver Instance of TWMSaver
 *
 * @return SLIM_E_OK    Preparations succeeded
 * @return SLIM_E_NOMEM Memory shortage
 * @return SLIM_E_INVAL input value is incorrect
 */
WM_API slim_int
TWMStorage_PrepareSave(TWMStorage self, TWMStorageSaveParam *in_param, TWMSaver *out_saver)
{
	TWMStorageNode fs_app_node;
	TWMAppData fs_app_data;
	slim_int node_type;
	slim_int ret, type;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_param);
	
	/* argment check */
	if (in_param->fAppData == slim_nil ||
	    in_param->fFolder == WM_STORAGE_INVALID_NODE ||
	    out_saver == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] Invalid argments[fAppData:%x,fFolder:%x,out_server:%x]", in_param->fAppData, in_param->fFolder, out_saver));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}

	/* folder constitution check */
	node_type = TWMStorage_NodeType(self, in_param->fFolder);
	if (node_type != WM_STORAGE_NODE_TYPE_ROOT && node_type != WM_STORAGE_NODE_TYPE_DIR) {
		WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] fFolder is not folder[%d]", node_type));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	if (in_param->fPosition != WM_STORAGE_INVALID_NODE &&
		TWMStorage_ParentDir(self, in_param->fPosition) != in_param->fFolder) {
		WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] fPosition fail"));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	
	/* install check */
	fs_app_node = TWMStorage_AppNode(self, in_param->fAppData);
	if (in_param->fUpdatingNode == WM_STORAGE_INVALID_NODE) {
		/* newly */
		if (fs_app_node != WM_STORAGE_INVALID_NODE) {
			WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] Application exist"));
			ret = SLIM_E_INVAL;
			goto bailout_0;
		}
	} else {
		/* overwrite */
		if (fs_app_node == WM_STORAGE_INVALID_NODE ||
		   (TWMStorage_NodeID(self, fs_app_node) !=
		    TWMStorage_NodeID(self, in_param->fUpdatingNode))) {
			WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] Application not found"));
			ret = SLIM_E_INVAL;
			goto bailout_0;
		}
		
		ret = TWMStorage_AppData(self, fs_app_node, &fs_app_data);
		if (ret != SLIM_E_OK || fs_app_data == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] TWMStorage_AppData Error[%d]", ret));
			ret = SLIM_E_INVAL;
			goto bailout_0;
		}
		
		/* check for trasted -> untrasted */
		for (type = 0; type < WM_SIGNATURE_TYPES; type++) {
			if (TWMAppData_IsTrusted(fs_app_data, type) != -1 && TWMAppData_IsTrusted(fs_app_data, type) != 0 &&
				TWMAppData_IsTrusted(in_param->fAppData, type) == 0) {
				WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] Change untrusted from trusted (type is %d)", type));
				ret = SLIM_E_INVAL;
				goto bailout_0;
			}
		}
		
	}
	
	/* create instance of TWMSaver */
	*out_saver = WMSaver_New(self, in_param);
	if(*out_saver == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_PrepareSave] No Memory(WMSaver_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	ret = SLIM_E_OK;
	
bailout_0:
	if (ret != SLIM_E_OK) {
		if (out_saver != slim_nil) {
			*out_saver = slim_nil;
		}
	}
	return ret;
}

static TWMStorageNode
TWMStorage_AppNode(TWMStorage self, TWMAppData in_app_data)
{
	TString str_name;
	slim_char *name;
	TWMStorageNode app_node;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_app_data);
	
	str_name = TWMAppData_IDInternalName(in_app_data);
	SLIM_ASSERT(str_name != slim_nil);
	name = TString_Lock(str_name);
	
	app_node = TWMStorage_Find(self, name, slim_nil);
	
	TString_Unlock(str_name);
	
	return app_node;
}

static TWMSaver
WMSaver_New(TWMStorage in_storage, TWMStorageSaveParam *in_param)
{
	TWMSaver self;
	slim_int ret;
	
	SLIM_ASSERT(in_storage != slim_nil);
	SLIM_ASSERT(in_param != slim_nil);
	
	/* create instance */
	self = (TWMSaver)wm_handle_alloc(sizeof(iTWMSaver));
	if (self == slim_nil) {
		WM_DP(("[storage] ERR: [WMSaver_New] No Memory(wm_handle_alloc)"));
		goto bailout_0;
	}
	
	/* initialize instance */
	ret = TWMSaver_Initialize(self, in_storage, in_param);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMSaver_New] TWMSaver_Initialize Error[%d]", ret));
		goto bailout_1;
	}
	
	goto bailout_0;
	
bailout_1:
	wm_handle_free((slim_handle)self);
bailout_0:
	return self;
}

static slim_int
TWMSaver_Initialize(TWMSaver self, TWMStorage in_storage, TWMStorageSaveParam *in_param)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_storage != slim_nil);
	SLIM_ASSERT(in_param != slim_nil);
	
	iself = TWMSaver_Lock(self);
	
	iself->fStorage = in_storage;
	iself->fTotalSize = 0;
	iself->fParam.fAppData = in_param->fAppData;
	iself->fParam.fFolder = in_param->fFolder;
	iself->fParam.fPosition = in_param->fPosition;
	iself->fParam.fUpdatingNode = in_param->fUpdatingNode;
	iself->fParam.fInheritPref = in_param->fInheritPref;

	iself->fParam.fOverwriteInstall = in_param->fOverwriteInstall;
	
	istorage = TWMStorage_Lock(iself->fStorage);
	
	ret = TWMStorageEditParam_Initialize(&istorage->fEditParam, WM_STORAGE_EDIT_TYPE_SAVE, WM_STORAGE_INVALID_NODE);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMSaver_Initialize] TWMStorageEditParam_Initialize Error[%d]", ret));
		goto bailout_0;
	}
	
	TWMStorage_SetEditingFlag(iself->fStorage);
	
	ret = SLIM_E_OK;
	
bailout_0:
	TWMStorage_Unlock(iself->fStorage);
	TWMSaver_Unlock(self);
	return ret;
}

static void
TWMSaver_Finalize(TWMSaver self)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMSaver_Lock(self);
	
	istorage = TWMStorage_Lock(iself->fStorage);
	
	if (TWMStorage_EditingFlag(iself->fStorage)) {
		TWMStorageEditParam_Finalize(&istorage->fEditParam);
		TWMStorage_UnsetEditingFlag(iself->fStorage);
	}
	
	TWMStorage_Unlock(iself->fStorage);
	
	TWMSaver_Unlock(self);
}
/**
 * @brief get saved size of current widget, only calculate size of wdf, package, preference data. 
 *
 * @param[in]  self      Instance of TWMSaver
 * @param[out] out_total_size       output total size  of  widget
 * @param[out] out_saved_size     output size saved of widget
 * @return SLIM_E_OK           get saved size of widget  
 * @return SLIM_WM_E_ILLEGAL_STATE     if current widget is not being  saved
 */
WM_API slim_int 
TWMSaver_SavedSize(TWMSaver self, slim_int *out_total_size, slim_int *out_saved_size)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	TWMStorageFileStore *file_store;
	TWMStorageEditFile edited_file;
	TWMStorageEditFile *editing_file;
	TWMStorageNode edit_node;
	TSpecList *edit_file_list;
	slim_pix current_pix;
	slim_pix  pix;
	slim_int file_type;
	slim_int  eidt_node_id;
	slim_int  edit_state;
	slim_int file_size=0;
	slim_int saved_size=0;
	slim_int total_size=0;
	slim_int wdf_len=0;
	slim_int package_len=0;
	slim_int  ret=SLIM_E_OK;
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMSaver_Lock(self);
	istorage = TWMStorage_Lock(iself->fStorage);
	file_store = &istorage->fEditParam.fFileStore;
	edit_node = istorage->fEditParam.fEditNode;
	/*node must be create*/
	if(edit_node == WM_STORAGE_INVALID_NODE){
		WM_DP(("[storage] ERR: [TWMSaver_SavedSize] fEidtNode == slim_nil"));
		ret  = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	/*edit flag*/
	if(TWMStorage_EditingFlag(iself->fStorage) == slim_false){
		WM_DP(("[storage] ERR: [TWMSaver_SavedSize] eidtflag == slim_false"));
		ret  = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	edit_state = istorage->fEditParam.fProgressState;
	/*edit state*/
	if(!(edit_state>=WM_STORAGE_STATE_NEUTRAL&&
		edit_state<=WM_STORAGE_STATE_SAVE_END)) {
		WM_DP(("[storage] ERR: [TWMSaver_SavedSize] edit_state is %d", edit_state));
		ret  = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	
	edit_file_list = &file_store->fEditFileList;
	current_pix =  file_store->fEditingPix;
	
	eidt_node_id = TWMStorage_NodeID(iself->fStorage, edit_node);

	/*tatal size inlcude wdf package pre data*/
	if (iself->fTotalSize <= 0)
	{
		wdf_len = TWMAppData_WDF( iself->fParam.fAppData, slim_nil);
		if (wdf_len > 0) {
			total_size += wdf_len;
		}
		package_len = TWMAppData_Package( iself->fParam.fAppData, slim_nil);
		if (package_len > 0) {
			total_size += package_len;
		}
		total_size += WM_STORAGE_PREFERENCE_SIZE;
		iself->fTotalSize = total_size;		
	}
	*out_total_size = iself->fTotalSize;	
	
	/*if current_pix is not slin_nil, calculate size of all file saved */
	if (current_pix != slim_pix_nil) {
		pix = TSpecList_First(edit_file_list);
		
		while (pix != slim_pix_nil) {
			if (pix ==  current_pix) {
				break;
			}
			TSpecList_GetItem(edit_file_list, pix, &edited_file);
			/*get current file size, only include wdf, package, pre data*/
			file_type = edited_file.fFileType;
			if (file_type == WM_STORAGE_FILE_TYPE_PACKAGE ||
				file_type == WM_STORAGE_FILE_TYPE_WDF ||
				file_type == WM_STORAGE_FILE_TYPE_PREF_DATA) {
				if (iself->fParam.fUpdatingNode == WM_STORAGE_INVALID_NODE) {
					file_size = TWMStorage_FileSize(iself->fStorage, eidt_node_id, file_type);
				} else {
					if (edited_file.fFile == slim_nil)
						file_size = 0;
					else
						file_size = TFSFile_Size(edited_file.fFile);
				}
				if (file_size > 0) {
					saved_size += file_size;
				}				
			} 		
			pix = TSpecList_Next(edit_file_list, pix);
		}
	} else {
		if (edit_state == WM_STORAGE_STATE_EXTCHECKSUM_SAVING ||
			edit_state == WM_STORAGE_STATE_SAVE_END ) {
			saved_size =  iself->fTotalSize;	
			goto bailout_0;
		} else {
			WM_DP(("[storage] ERR: [TWMSaver_SavedSize] edit_state is %d", edit_state));
		}
	
	}	
	editing_file = TSpecList_LockItem(edit_file_list, current_pix);
	
	/*if current file has been open, then calculate size of current file saved*/	
	if (TWMStorageEditFile_IsOpen(editing_file) == slim_true) {
		file_type = editing_file->fFileType;
		if (file_type == WM_STORAGE_FILE_TYPE_PACKAGE ||
				file_type == WM_STORAGE_FILE_TYPE_WDF ||
				file_type == WM_STORAGE_FILE_TYPE_PREF_DATA) {
			saved_size += editing_file->fOffset;
		}
	}
	TSpecList_UnlockItem(edit_file_list, current_pix);
bailout_0:
	TWMStorage_Unlock(iself->fStorage);	
	TWMSaver_Unlock(self);
	*out_saved_size = saved_size;
	return ret;
}

/**
 * @brief Save of widget
 *
 * @param[in]  self      Instance of TWMStorage
 *
 * @return SLIM_E_OK             Save was completed
 * @return SLIM_E_WOULDBLOCK     Call this function once again
 * @return SLIM_E_NOMEM          Memory shortage
 * @return SLIM_E_INVAL          Application data or grobal data is not set
 * @returnSLIM_WM_E_FILEIO File IO error
 */
WM_API slim_int
TWMSaver_Save(TWMSaver self)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	TWMStorageFileStore *file_store;
	TWMNodeCustomClass edit_node_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMSaver_Lock(self);
	
	if (iself->fParam.fAppData == slim_nil) {
		WM_DP(("[storage] ERR: [TWMSaver_Save] fAppData == slim_nil"));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	
	istorage = TWMStorage_Lock(iself->fStorage);
	
	file_store = &istorage->fEditParam.fFileStore;
	
	switch (istorage->fEditParam.fProgressState) {
	case WM_STORAGE_STATE_NEUTRAL:
		edit_node_cls.fProc = WMSaver_SaveStartProc;
		edit_node_cls.fContext = (slim_opaque)&iself->fParam;
		ret = TWMStorage_EditStart(iself->fStorage, &edit_node_cls);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorage_EditStart Error[%d]", ret));
			goto bailout_1;
		}
		
		/* preparations for checksum loading with external */
		ret = TWMStorageFileStore_PrepareExtChecksumLoading(file_store);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorageFileStore_PrepareExtChecksumLoading Error[%d]", ret));
			goto err_escape0;
		}
		
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		/* load of external checksum */
		ret = TWMStorageFileStore_ExtChecksumLoading(file_store);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		} else if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorageFileStore_ExtChecksumLoading Error[%d]", ret));
			goto err_escape0;
		}
		
		/* Initialize Pref Parameter */
		iself->fPrefParam.fPrefFilePix = slim_pix_nil;
		
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_PREFDATA_CREATING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_PREFDATA_CREATING:
		ret = TWMSaver_CreatePrefData(self);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		} else if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMSaver_CreatePrefData Error[%d]", ret));
			goto err_escape0;
		}
		/* preparations for saving file */
		ret = TWMStorageFileStore_PrepareWriting(file_store);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorageFileStore_PrepareWriting Error[%d]", ret));
			goto err_escape0;
		}
		
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_NODEFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_NODEFILE_SAVING:
		ret = TNodeFS_EditWrite(istorage->fNodeFS);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		} else if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TNodeFS_EditWrite Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto err_escape0;
		}
		
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		edit_node_cls.fProc = WMSaver_SaveWriteProc;
		edit_node_cls.fContext = (slim_opaque)&iself->fParam;
		ret = TWMStorage_EditWrite(iself->fStorage, &edit_node_cls);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		}else if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorage_EditWrite Error[%d]", ret));
			goto err_escape0;
		}
		
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		/* save of external checksum */
		ret = TWMStorageFileStore_ExtChecksumSaving(file_store);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		} else if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_Save] TWMStorageFileStore_ExtChecksumSaving Error[%d]", ret));
			goto err_escape0;
		}
		istorage->fEditParam.fProgressState = WM_STORAGE_STATE_SAVE_END;
		break;
	case WM_STORAGE_STATE_SAVE_END:
		break;
	default:
		SLIM_ASSERT(0);
	}
	
	/* save end */
	edit_node_cls.fProc = slim_nil;
	edit_node_cls.fContext = (slim_opaque)&iself->fParam;
	ret = TWMStorage_EditEnd(iself->fStorage, &edit_node_cls);
	if (ret == SLIM_E_OK) {
		goto bailout_1;
	}
	
err_escape0:
	/* save cancel */
	edit_node_cls.fProc = WMSaver_SaveCancelProc;
	edit_node_cls.fContext = (slim_opaque)&iself->fParam;
	TWMStorage_EditCancel(iself->fStorage, &edit_node_cls);
bailout_1:
	TWMStorage_Unlock(iself->fStorage);
bailout_0:
	TWMSaver_Unlock(self);
	return ret;
}

static slim_int
WMSaver_SaveStartProc(TWMStorage storage, slim_opaque in_context)
{
	iTWMStorage *istorage;
	TWMStorageSaveParam *save_param;
	TWMStorageNode new_node;
	TWMGlobalData global_data;
	slim_int node_id;
	slim_int ret;
	slim_int serial_id;
	slim_time time;
	slim_bool ret_bool;
	
	SLIM_ASSERT(storage != slim_nil);
	SLIM_ASSERT(in_context != slim_nil);
	
	save_param = (TWMStorageSaveParam *)in_context;
	
	istorage = TWMStorage_Lock(storage);
	
	/* for overwrite */
	if (save_param->fUpdatingNode != WM_STORAGE_INVALID_NODE) {
		istorage->fEditParam.fEditNode = save_param->fUpdatingNode;
		node_id = TWMStorage_NodeID(storage, istorage->fEditParam.fEditNode);
		serial_id = WMAppCommonInfo_SerialID(&istorage->fAppCommonInfo, node_id);
		
		TWMStorage_DeleteApplicationInfo(storage, save_param->fUpdatingNode, save_param->fInheritPref);
	} else {
		/* create node on FS */
		ret = WMStorage_CreateNodeOnFS(save_param, &new_node);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_SaveStartProc] WMStorage_CreateNodeOnFS Error[%d]", ret));
			goto bailout_0;
		}
		istorage->fEditParam.fEditNode = new_node;
		node_id = TWMStorage_NodeID(storage, istorage->fEditParam.fEditNode);
		serial_id = istorage->fNextSerialID;
		istorage->fNextSerialID++;
	}
	
	/* create application common infomation */
	ret = WMAppCommonInfo_CreateInfo(&istorage->fAppCommonInfo, node_id, serial_id, save_param->fAppData);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMSaver_SaveStartProc] WMAppCommonInfo_CreateInfo Error[%d]", ret));
		goto bailout_0;
	}
	
	/*set datainfo */
	ret_bool = slim_time_currenttime(&time);
	if (ret_bool == slim_false){
		
	}
	ret = TWMStorage_GlobalData(storage, &global_data);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMSaver_SaveStartProc] TWMStorage_GlobalData:[%d]", ret));
		goto bailout_0;
	}
	if (save_param->fUpdatingNode == slim_nil){
		/*install*/
		ret = TWMGlobalData_DateInfoList_Set(global_data, node_id,  WM_DATEINFO_TYPE_CREATE, &time);
		if (ret != SLIM_E_OK){
			goto bailout_0;
		}
		slim_memset(&time, 0, sizeof(slim_time));
		ret = TWMGlobalData_DateInfoList_Set(global_data, node_id,  WM_DATEINFO_TYPE_EXEC, &time);
		if (ret != SLIM_E_OK){
			goto bailout_0;
		}
	}else{
		/*updata*/
		ret = TWMGlobalData_DateInfoList_Set(global_data, node_id,  WM_DATEINFO_TYPE_UPDATE, &time);
		if (ret != SLIM_E_OK){
			goto bailout_0;
		}
	}
	ret =  SLIM_E_OK;
	
bailout_0:
	TWMStorage_Unlock(storage);
	return ret;
}

static slim_int
WMSaver_SaveWriteProc(TWMStorage storage, slim_opaque in_context)
{
	iTWMStorage *istorage;
	TWMStorageSaveParam *save_param;
	TWMStorageFileStore *file_store;
	TWMStorageEditFile *edit_file;
	TWMGlobalData global_data;
	slim_byte *buf = slim_nil;
	slim_int ret = SLIM_E_OK;
	
	SLIM_ASSERT(storage != slim_nil);
	SLIM_ASSERT(in_context != slim_nil);
	
	istorage = TWMStorage_Lock(storage);
	
	save_param = (TWMStorageSaveParam *)in_context;
	file_store = &istorage->fEditParam.fFileStore;
	
	edit_file = TSpecList_LockItem(&file_store->fEditFileList,  file_store->fEditingPix);
	
	switch (edit_file->fFileType) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		ret = WMStorage_CreatePackageStream(save_param->fAppData, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreatePackageStream Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		ret = WMStorage_CreateWDFStream(save_param->fAppData, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateWDFStream Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		ret = WMStorage_CreateUserStream(save_param->fAppData, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateUserStream Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		ret = WMStorage_CreateAppMadStream(save_param->fAppData, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateAppMadStream Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ret = TWMStorage_GlobalData(storage, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] TWMStorage_GlobalData:[%d]", ret));
			goto bailout_0;
		}
		ret = WMStorage_CreateGlobalDataStream(global_data, WM_STORAGE_FILE_TYPE_CUSTOM, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateGlobalDataStream(CUSTOM) Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		ret = WMStorage_CreateAppCommonStream(&istorage->fAppCommonInfo, &buf, istorage->fNextSerialID);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateAppCommonStream Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ret = SLIM_E_OK;
		goto bailout_0;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ret = TWMStorage_GlobalData(storage, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] TWMStorage_GlobalData:[%d]", ret));
			goto bailout_0;
		}
		ret = WMStorage_CreateGlobalDataStream(global_data, WM_STORAGE_FILE_TYPE_PREF_INFO, &buf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveWriteProc] WMStorage_CreateGlobalDataStream(PREF_INFO) Error[%d]", ret));
			goto bailout_0;
		}
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
	
	if (ret == 0) {
		WM_DP(("[storage] INFO: [TWMStorage_SaveWriteProc] Data not found[%d]", edit_file->fFileType));
		edit_file->fBuf = slim_nil;
		edit_file->fBufSize = 0;
		ret = SLIM_E_NOTFOUND;
	} else {
		SLIM_ASSERT(ret > 0);
		edit_file->fBuf = buf;
		edit_file->fBufSize = ret;
		ret = SLIM_E_OK;
	}
	
bailout_0:
	TSpecList_UnlockItem(&file_store->fEditFileList, file_store->fEditingPix);
	TWMStorage_Unlock(storage);
	return ret;
}

static slim_int
WMSaver_SaveCancelProc(TWMStorage storage, slim_opaque in_context)
{
	iTWMStorage *istorage;
	TWMAppCommonInfo appcom;
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(storage != slim_nil);
	SLIM_ASSERT(in_context != slim_nil);
	
	istorage = TWMStorage_Lock(storage);
	if (istorage->fEditParam.fEditNode == WM_STORAGE_INVALID_NODE) {
		TWMStorage_Unlock(storage);
		return SLIM_E_OK;
	}

	TWMStorage_DeleteApplicationInfo(storage, istorage->fEditParam.fEditNode, slim_false);
	istorage->fEditParam.fEditNode = WM_STORAGE_INVALID_NODE;
	
	SLIM_ASSERT(istorage->fGlobalData != slim_nil);
	TWMGlobalData_Delete(istorage->fGlobalData);
	istorage->fGlobalData = slim_nil;
	
	while ((pix = TOpaqueList_First(&istorage->fAppCommonInfo)) != slim_pix_nil) {
		appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&istorage->fAppCommonInfo, pix);
		TWMAppCommonInfo_Delete(appcom);
		TOpaqueList_Remove(&istorage->fAppCommonInfo, pix);
	}
	
	ret = TWMStorage_SetupFromAppCommonInfo(storage);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMSaver_SaveCancelProc] TWMStorage_SetupFromAppCommonInfo Error[%d]", ret));
	}
	TWMStorage_Unlock(storage);
	return ret;
}

static slim_int
TWMSaver_PrefBufAlloc(TWMSaver self, slim_byte **out_buffer)
{
	iTWMSaver *iself;
	slim_int ret=0;
	slim_int pre_size;
	iTWMStorage *istorgaeself;
	
	
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_buffer);
	
	iself = TWMSaver_Lock(self);
	
	istorgaeself = TWMStorage_Lock(iself->fStorage);	
	
	pre_size = istorgaeself->fMaxPreferenceSize;
	
	if (pre_size > 0) {
		*out_buffer = wm_memory_zeroalloc(pre_size);
		if (*out_buffer == slim_nil) {
			WM_DP(("[storage] ERR: [TWMSaver_PrefBufAlloc] No Memory(wm_memory_zeroalloc) size[%d]", ret));
			ret = SLIM_E_NOMEM;
			goto bailout_0;
		}
	} else {
		SLIM_ASSERT(pre_size == 0);
		*out_buffer = slim_nil;
	}
	ret = pre_size;
bailout_0:
	TWMStorage_Unlock(iself->fStorage);
	TWMSaver_Unlock(self);
	
	return ret;
}
static slim_int
TWMSaver_CreatePrefData(TWMSaver self)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	slim_int ret;
	slim_int read_size;
	slim_int node_id;
	slim_pix pix;
	slim_byte *buf;
	TSpecList edit_file_list;
	TWMStorageEditFile edit_file;
	TWMGlobalData tmp_globaldata;
	
	SLIM_ASSERT(self);
	
	iself = TWMSaver_Lock(self);
	SLIM_ASSERT(iself->fStorage);
	ret = TWMStorage_GlobalData(iself->fStorage, &tmp_globaldata);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] TWMStorage_GlobalData Error[%d]", ret));
		TWMSaver_Unlock(self);
		return ret;
	}
	
	istorage = TWMStorage_Lock(iself->fStorage);
	edit_file_list = istorage->fEditParam.fFileStore.fEditFileList;
	
	if (iself->fPrefParam.fPrefFilePix == slim_pix_nil) {
		pix = TSpecList_First(&edit_file_list);
		while (pix != slim_pix_nil) {
			TSpecList_GetItem(&edit_file_list, pix, &edit_file);
			if (edit_file.fFileType == WM_STORAGE_FILE_TYPE_PREF_DATA) {
				break;
			}
			pix = TSpecList_Next(&edit_file_list, pix);
		}
		SLIM_ASSERT(pix != slim_pix_nil);
		iself->fPrefParam.fPrefFilePix = pix;
		
		edit_file.fBufSize = TWMSaver_PrefBufAlloc(self, &edit_file.fBuf);
		if (edit_file.fBufSize < 0) {
			ret = edit_file.fBufSize;
			WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] TWMSaver_PrefBufAlloc Error[%d]", ret));
			goto bailout_1;
		}
		
		if (iself->fParam.fInheritPref == slim_false) {
			TSpecList_SetItem(&edit_file_list, pix, &edit_file);
			iself->fPrefParam.fPrefSize = 0;
			ret = SLIM_E_OK;
			goto bailout_1;
		} else {
			node_id = TWMStorage_NodeID(iself->fStorage, istorage->fEditParam.fEditNode);
			ret = TWMGlobalData_PrefDataSize(tmp_globaldata, node_id);
			SLIM_ASSERT(ret >= 0);
			iself->fPrefParam.fPrefSize = SLIM_MIN(ret, edit_file.fBufSize);
			
			ret = TFSFile_Open(edit_file.fFile, FS_OPENMODE_READ, &edit_file.fStream);
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] TFSFile_Open Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_1;
			}
		}
	} else {
		TSpecList_GetItem(&edit_file_list, iself->fPrefParam.fPrefFilePix, &edit_file);
	}
	buf = edit_file.fBuf + edit_file.fOffset;
	if (iself->fPrefParam.fPrefSize - edit_file.fOffset == 0) {
		/* Skip read when initial value of iself->fPrefParam.fPrefSize is 0 */
		read_size = 0;
	} else {
		read_size = TFSStream_Read(edit_file.fStream, buf, iself->fPrefParam.fPrefSize - edit_file.fOffset);
		if (read_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_0;
		}
		if (read_size < 0) {
			WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] TFSStream_Read Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(read_size);
			goto bailout_2;
		}
		if (read_size == 0) {
			WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] End of File"));
			ret = SLIM_E_EOF;
			goto bailout_2;
		}
	}
	edit_file.fOffset += read_size;
	if (edit_file.fOffset < iself->fPrefParam.fPrefSize) {
		ret = SLIM_E_WOULDBLOCK;
		goto bailout_0;
	}
	SLIM_ASSERT(edit_file.fOffset == iself->fPrefParam.fPrefSize);
	ret = SLIM_E_OK;
bailout_2:
	(void)TFSStream_Close(edit_file.fStream);
	TFSStream_Delete(edit_file.fStream);
	edit_file.fStream = slim_nil;
	edit_file.fOffset = 0;
bailout_1:
	if (ret == SLIM_E_OK) {
		node_id = TWMStorage_NodeID(iself->fStorage, istorage->fEditParam.fEditNode);
		TWMGlobalData_RemovePref(tmp_globaldata, node_id);
		ret = TWMGlobalData_AddPref(tmp_globaldata, node_id, iself->fPrefParam.fPrefSize);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMSaver_CreatePrefData] TWMGlobalData_SetPref Error[%d]", ret));
		}
	}
bailout_0:
	if ((ret == SLIM_E_OK) || (ret == SLIM_E_WOULDBLOCK)) {
		TSpecList_SetItem(&edit_file_list, iself->fPrefParam.fPrefFilePix, &edit_file);
	}
	if (ret != SLIM_E_WOULDBLOCK) {
		iself->fPrefParam.fPrefFilePix = slim_pix_nil;
	}
	TWMStorage_Unlock(iself->fStorage);
	TWMSaver_Unlock(self);
	return ret;
}

static slim_int
WMStorage_CreatePackageStream(TWMAppData in_app_data, slim_byte **out_buffer)
{
	slim_byte *buf;
	slim_int buf_size;
	slim_int offset;
	slim_int ret;
	
	SLIM_ASSERT(in_app_data != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	
	buf = slim_nil;
	
	/* jar serialization */
	buf_size = TWMAppData_SerializedPackageDataSize(in_app_data, slim_false);
	SLIM_ASSERT(buf_size >= 0);
	if (buf_size == 0) {
		WM_DP(("[storage] WRN: [WMStorage_CreatePackageStream] Package file not found"));
		ret = 0;	/* no data */
		goto bailout_0;
	}
	
	buf = wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreatePackageStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	offset = 0;
	ret = TWMAppData_SerializedPackageData(in_app_data, buf, buf_size, &offset, slim_false);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMStorage_CreatePackageStream] TWMAppData_SerializedPackageData Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(buf_size == offset);
	
	ret = buf_size;
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	*out_buffer = buf;
	return ret;
}

static slim_int
WMStorage_CreateWDFStream(TWMAppData in_app_data, slim_byte **out_buffer)
{
	slim_byte *buf;
	slim_int buf_size;
	slim_int offset;
	slim_int ret;
	
	SLIM_ASSERT(in_app_data != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	
	buf = slim_nil;
	
	/* adf serialization */
	buf_size = TWMAppData_SerializedWDFDataSize(in_app_data, slim_false);
	SLIM_ASSERT(buf_size >= 0);
	if (buf_size == 0) {
		WM_DP(("[storage] WRN: [WMStorage_CreateWDFStream] WDF file not found"));
		ret = 0;	/* no data */
		goto bailout_0;
	}
	
	buf = wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreateWDFStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	offset = 0;
	ret = TWMAppData_SerializedWDFData(in_app_data, buf, buf_size, &offset, slim_false);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMStorage_CreateWDFStream] TWMAppData_SerializedWDFData Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(buf_size == offset);
	
	ret = buf_size;
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	*out_buffer = buf;
	return ret;
}

static slim_int
WMStorage_CreateUserStream(TWMAppData in_app_data, slim_byte **out_buffer)
{
	iTWMAppData *iapp_data;
	TWMUserDataClass *usr_cls;
	slim_byte *buf;
	slim_int buf_size;
	slim_int ret;
	
	SLIM_ASSERT(in_app_data != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	
	buf = slim_nil;
	
	iapp_data = TWMAppData_Lock(in_app_data);
	
	/* user data serialization */
	usr_cls = &iapp_data->fUserDataClass;
	
	if (usr_cls->fState == WM_USER_DATA_STATE_UNSET ||
		usr_cls->fUserDataProc.fSerializeProc == slim_nil) {
		ret = 0;
		goto bailout_0;
	}
	
	ret = usr_cls->fUserDataProc.fSerializeProc(usr_cls->fContext, usr_cls->fUserData, slim_nil, 0);
	if (ret <= 0) {
		if (ret < 0) {
			WM_DP(("[storage] ERR: [WMStorage_CreateUserStream] fSerializeProc Error[%d]", ret));
		}
		goto bailout_0;
	}
	
	buf_size = ret;
	buf = wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreateUserStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	ret = usr_cls->fUserDataProc.fSerializeProc(usr_cls->fContext, usr_cls->fUserData, buf, buf_size);
	if (ret < 0) {
		WM_DP(("[storage] ERR: [WMStorage_CreateUserStream] fSerializeProc Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(ret == buf_size);
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	TWMAppData_Unlock(in_app_data);
	*out_buffer = buf;
	return ret;
}

static slim_int
WMStorage_CreateAppMadStream(TWMAppData in_app_data, slim_byte **out_buffer)
{
	slim_byte *buf;
	slim_int buf_size;
	slim_int offset;
	slim_int ret;
	
	SLIM_ASSERT(in_app_data != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	
	/* app mad serialization */
	buf_size = TWMAppData_SerializedMadDataSize(in_app_data);
	SLIM_ASSERT(buf_size > 0);
	
	buf = wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreateAppMadStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	offset = 0;
	ret = TWMAppData_SerializedMadData(in_app_data, buf, buf_size, &offset);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMStorage_CreateAppMadStream] TWMAppData_SerializedMadData Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(buf_size == offset);
	
	ret = buf_size;
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	*out_buffer = buf;
	return ret;
}

static slim_int
WMStorage_CreateGlobalDataStream(TWMGlobalData in_global_data, slim_int in_file_type, slim_byte **out_buffer)
{
	slim_int buf_size;
	slim_int ret;
	slim_byte *buf;
	
	SLIM_ASSERT(in_global_data != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	SLIM_ASSERT(/*(in_file_type == WM_STORAGE_FILE_TYPE_PUSH) ||*/
	            (in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM));
	            
	buf = slim_nil;
	
	buf_size = TWMGlobalData_Serialize(in_global_data, in_file_type, slim_nil, 0);
	if (buf_size < 0) {
		WM_DP(("[storage] ERR: [WMStorage_CreateGlobalDataStream] TWMGlobalData_Serialize Error[%d]", buf_size));
		ret = buf_size;
		goto bailout_0;
	}
	if (buf_size == 0) {
		WM_DP(("[storage] WRN: [WMStorage_CreateGlobalDataStream] Global data not found[%d]", in_file_type));
		ret = 0;	/* no data */
		goto bailout_0;
	}
	
	buf = wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreateGlobalDataStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	ret = TWMGlobalData_Serialize(in_global_data, in_file_type, buf, buf_size);
	if (ret < 0) {
		WM_DP(("[storage] ERR: [WMStorage_CreateGlobalDataStream] TWMGlobalData_Serialize Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(ret == buf_size);
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	*out_buffer = buf;
	return ret;
}

static slim_int
WMStorage_CreateNodeOnFS(TWMStorageSaveParam *in_param, TWMStorageNode *out_node)
{
	TWMStorageNode new_node;
	slim_int ret;
	
	SLIM_ASSERT(in_param != slim_nil);
	SLIM_ASSERT(out_node != slim_nil);
	
	ret = TNodeFSFolder_CreateAppNode((TNodeFSFolder)in_param->fFolder, WM_STORAGE_NODE_TYPE_APP,
		(TNodeFSNode)in_param->fPosition, (TNodeFSNode *)&new_node);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMStorage_CreateNodeOnFS] TNodeFSFolder_CreateAppNode Error[%d]", ret));
		new_node = WM_STORAGE_INVALID_NODE;
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	
	*out_node = new_node;
	
	return ret;
}

/**
 * @brief Gets a saved node
 *
 * @param[in]  self Instance of TWMSaver
 *
 * @return Node
 */
WM_API TWMStorageNode
TWMSaver_Node(TWMSaver self)
{
	TWMStorageNode node;
	iTWMSaver *iself;
	iTWMStorage *istorage;
	slim_int status;
	
	SLIM_ASSERT(self);
	
	iself = TWMSaver_Lock(self);
	SLIM_ASSERT(iself->fStorage);
	
	istorage = TWMStorage_Locate(iself->fStorage);
	
	node = istorage->fEditParam.fEditNode;
	status = istorage->fEditParam.fProgressState;
	
	TWMStorage_Unlocate(iself->fStorage);
	TWMSaver_Unlock(self);
	
	if (status != WM_STORAGE_STATE_SAVE_END) {
		WM_DP(("[storage] WRN: [TWMSaver_Node] Status illegal[%d]", status));
		node = WM_STORAGE_INVALID_NODE;
	}
	
	return node;
}
/**
 * @brief Tidy up data about a save
 *
 * @param[in]  self Instance of TWMSaver
 *
 * @return None
 */
WM_API void
TWMSaver_TidySave(TWMSaver self)
{
	SLIM_ASSERT(self != slim_nil);
	
	TWMSaver_Finalize(self);
	wm_handle_free((slim_handle)self);
}

/**
 * @brief Abort a save of MIDlet Suite
 *
 * @param[in]  self Instance of TWMSaver
 *
 * @return SLIM_E_OK             Aborting of save was completed
 * @return SLIM_E_WOULDBLOCK     Call this function once again
 * @returnSLIM_WM_E_FILEIO File IO error
 */
WM_API slim_int
TWMSaver_AbortSave(TWMSaver self)
{
	iTWMSaver *iself;
	iTWMStorage *istorage;
	TWMNodeCustomClass edit_node_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMSaver_Lock(self);
	
	istorage = TWMStorage_Lock(iself->fStorage);
	
	if (!TWMStorage_EditingFlag(iself->fStorage)) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	
	switch (istorage->fEditParam.fProgressState) {
	case WM_STORAGE_STATE_NEUTRAL:
		break;
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
	case WM_STORAGE_STATE_DATAFILE_SAVING:
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		edit_node_cls.fProc = WMSaver_SaveCancelProc;
		edit_node_cls.fContext = (slim_opaque)&iself->fParam;
		TWMStorage_EditCancel(iself->fStorage, &edit_node_cls);
		break;
	default:
		SLIM_ASSERT(0);
	}
	
	ret = SLIM_E_OK;
	
bailout_0:
	TWMStorage_Unlock(iself->fStorage);
	TWMSaver_Unlock(self);
	return ret;
}

static slim_int
WMStorage_CreateAppCommonStream(TOpaqueList *in_app_common_info, slim_byte **out_buffer, slim_int in_next_serial_id)
{
	slim_byte *buf;
	slim_int buf_size;
	slim_int ret;
	
	SLIM_ASSERT(in_app_common_info != slim_nil);
	SLIM_ASSERT(out_buffer != slim_nil);
	
	buf = slim_nil;
	
	/* app common info serialization */
	buf_size = WMAppCommonInfo_SerializeSize(in_app_common_info);
	SLIM_ASSERT(buf_size >= WM_UTIL_32BIT_DATA_SIZE);
	
	buf = (slim_byte *)wm_memory_alloc(buf_size);
	if (buf == slim_nil) {
		WM_DP(("[storage] ERR: [WMStorage_CreateAppCommonStream] No memory(wm_memory_alloc) size[%d]", buf_size));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = WMAppCommonInfo_Serialize(in_app_common_info, buf, buf_size, in_next_serial_id);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [WMStorage_CreateAppCommonStream] WMAppCommonInfo_Serialize Error[%d]", ret));
		goto bailout_1;
	}
	
	ret = buf_size;
	
bailout_1:
	if (ret < 0) {
		wm_memory_free(buf);
		buf = slim_nil;
	}
bailout_0:
	*out_buffer = buf;
	return ret;
}

/**
 * @brief Creates the directory node
 *
 * @param[in]  self        Instance of TWMStorage
 * @param[in]  in_parent   Parent directory
 * @param[in]  in_dir_name Directory name
 * @param[in]  in_type     Node type
 * @param[in]  in_base_pos An insertion point of moved node
 * @param[out] out_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return SLIM_E_OK              Initialization succeeded
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_E_INVAL           Argument invalid
 * @return SLIM_WM_E_FILEIO File IO error
 */
WM_API slim_int
TWMStorage_CreateDir(TWMStorage self, TWMStorageNode in_parent, slim_char *in_dir_name, slim_int in_type, TWMStorageNode in_base_pos, TWMStorageNode *out_node)
{
	TWMNodeCustomClass class;
	TWMCreateDirParam param;
	slim_bool bret;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if (in_parent == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateDir] Parent is invalid"));
		return SLIM_E_INVAL;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_parent);
	if (bret == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateDir] Parent is not folder"));
		return SLIM_E_INVAL;
	}
	
	param.fNode = in_parent;
	param.fName = in_dir_name;
	param.fNameLen = slim_strlen(in_dir_name);
	param.fType = in_type;
	param.fBasePos = in_base_pos;
	param.fDir = out_node;
	class.fProc = TWMStorage_CreateDirProc;
	class.fContext = (slim_opaque)&param;
	ret = TWMStorage_UpdateNodeInfo(self, &class);

	return ret;
}

static slim_int
TWMStorage_CreateDirProc(TWMStorage self, slim_opaque in_context)
{
	TWMCreateDirParam *param = (TWMCreateDirParam *)in_context;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_context);
	
	ret = TNodeFSFolder_CreateFolder((TNodeFSFolder)param->fNode, param->fName, param->fNameLen, param->fType,
	                                 (TNodeFSNode)param->fBasePos, (TNodeFSFolder *)*param->fDir);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateDirProc] TNodeFSFolder_CreateFolder Error[%d]", ret));
		return wmutil_ErrorConvertFromAMSFS(ret);
	}
	SLIM_ASSERT(*param->fDir);
	return SLIM_E_OK;
}

/**
 * @brief Rename the app name
 *
 * @param[in]  self        Instance of TWMStorage
 * @param[in]  in_node     node
 * @param[in]  in_app_name Directory name
 *
 * @return SLIM_E_OK              Initialization succeeded
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_E_INVAL           Argument invalid
 * @return SLIM_WM_E_FILEIO File IO error
 */
WM_PROTECTED slim_int
TWMStorage_RenameApp(TWMStorage self, TWMStorageNode in_node, slim_char *in_app_name, slim_int in_name_len)
{
	slim_int ret;
	slim_int node_id;
	iTWMStorage *iself;
	slim_pix pix;
	TWMAppCommonInfo appinf;
	iTWMAppCommonInfo *iappinf;
	
	SLIM_ASSERT(self);
	iself = TWMStorage_Lock(self);
	if (in_name_len > iself->fMaxAppNameLen || in_name_len < 0) {	   
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	
	node_id = TNodeFSNode_ID((TNodeFSNode)in_node);
	pix = TOpaqueList_First(&iself->fAppCommonInfo);
	while (pix != slim_pix_nil) {
		appinf = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
		iappinf = TWMAppCommonInfo_Lock(appinf);
		if (iappinf->fNodeID == node_id) {
			iappinf->fAliasName =  TString_SetSS(iappinf->fAliasName, in_app_name, in_name_len);;
			TWMAppCommonInfo_Unlock(appinf);
			break;
		}
		TWMAppCommonInfo_Unlock(appinf);
		pix = TOpaqueList_Next(&iself->fAppCommonInfo, pix);
	}

	do {
		ret = TWMStorage_SaveAppCommonInfoData( self);
	} while (ret == SLIM_E_WOULDBLOCK); 
	
exit_0:
	TWMStorage_Unlock(self);
	return ret;
}


/**
 * @brief Rename the directory node
 *
 * @param[in]  self        Instance of TWMStorage
 * @param[in]  in_node     node
 * @param[in]  in_dir_name Directory name
 *
 * @return SLIM_E_OK              Initialization succeeded
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_E_INVAL           Argument invalid
 * @return SLIM_WM_E_FILEIO File IO error
 */
WM_PROTECTED slim_int
TWMStorage_RenameDir(TWMStorage self, TWMStorageNode in_node, slim_char *in_dir_name, slim_int in_name_len)
{
	TWMNodeCustomClass class;
	TWMRenameDirParam param;
	slim_int ret;
	
	SLIM_ASSERT(self);

	
	param.fNode = in_node;
	param.fName = in_dir_name;
	param.fNameLen = in_name_len;
	class.fProc = TWMStorage_RenameDirProc;
	class.fContext = (slim_opaque)&param;
	ret = TWMStorage_UpdateNodeInfo(self, &class);

	return ret;
}


static slim_int
TWMStorage_RenameDirProc(TWMStorage self, slim_opaque in_context)
{
	TWMRenameDirParam *param = (TWMRenameDirParam *)in_context;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_context);
	
	ret = TNodeFSFolder_Rename((TNodeFSFolder)param->fNode, param->fName, param->fNameLen);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_RenameDirProc] TNodeFSFolder_Rename Error[%d]", ret));
		return wmutil_ErrorConvertFromAMSFS(ret);
	}
	return SLIM_E_OK;
}


/**
 * @brief Rename the widget 
 *
 * @param[in]  self        Instance of TWMStorage
 * @param[in]  in_node     node
 * @param[in]  in_name Directory name
 *
 * @return SLIM_E_OK              Initialization succeeded
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_E_INVAL           Argument invalid
 * @return SLIM_WM_E_FILEIO File IO error
 */


WM_API slim_int 
TWMStorage_Rename(TWMStorage self, TWMStorageNode in_node, slim_char *in_name, slim_int in_name_len)
{
	slim_bool bret;
	slim_int ret = SLIM_E_INVAL;
	SLIM_ASSERT(self);

	if (in_node == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_RenameApp] Node is invalid"));
		return SLIM_E_INVAL;
	}
	bret = TNodeFSNode_IsApp((TNodeFSNode)in_node);
	if (bret ) {
		WM_DP(("[storage] ERR: [TWMStorage_RenameWidget] Node is  app"));
		ret = TWMStorage_RenameApp(self, in_node, in_name, in_name_len);
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_node);
	if (bret ) {
		WM_DP(("[storage] ERR: [TWMStorage_RenameWidget] Node is  folder"));
		ret = TWMStorage_RenameDir(self, in_node, in_name, in_name_len);
	}
	return ret;
}




/**
 * @brief Start enumeration of a node of TWMStorageNode
 *
 * @param[in]  self      Instance of TWMStorage
 * @param[in]  in_dir    Parent directory
 * @param[in]  in_type   Node type of searh object
 * @param[out] out_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return SLIM_E_OK       Initialization succeeded
 * @return SLIM_E_NOMEM    Memory shortage
 * @return SLIM_E_INVAL    Argument invalid
 * @return SLIM_E_NOTFOUND Node notfound
 */
WM_API slim_int
TWMStorage_BeginVisit(TWMStorage self, TWMStorageNode in_dir, slim_int in_type, TWMStorageVisit *out_visit)
{
	slim_bool bret;
	TNodeFSNode work_node;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_visit);
	
	if (in_dir == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_BeginVisit] Node is invalid"));
		return SLIM_E_INVAL;
	}
	if ((in_type != WM_STORAGE_NODE_TYPE_DIR) &&
	    (in_type != WM_STORAGE_NODE_TYPE_APP) &&
	    (in_type != WM_STORAGE_NODE_TYPE_ANY)) {
		WM_DP(("[storage] ERR: [TWMStorage_BeginVisit] Invalid node type[%d]", in_type));
		return SLIM_E_INVAL;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_dir);
	if (bret == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorage_BeginVisit] Node is not folder"));
		return SLIM_E_INVAL;
	}
	
	bret = TNodeFSFolder_BeginVisit((TNodeFSFolder)in_dir, &out_visit->fVisit);
	if (bret == slim_false) {
		WM_DP(("[storage] INFO: [TWMStorage_BeginVisit] Node not found"));
		return SLIM_E_NOTFOUND;
	}
	
	out_visit->fDir = in_dir;
	out_visit->fType = in_type;
	out_visit->fVisitNum = 0;
	work_node = TNodeFSFolder_VisitFirst((TNodeFSFolder)in_dir, &out_visit->fVisit);
	while (work_node != NODEFS_NODE_NIL) {
		bret = TNodeFSNode_IsApp(work_node);
		if (bret != slim_false) {
			if ((in_type == WM_STORAGE_NODE_TYPE_APP) ||
			    (in_type == WM_STORAGE_NODE_TYPE_ANY)) {
				out_visit->fVisitNum++;
			}
		}
		bret = TNodeFSNode_IsFolder(work_node);
		if (bret != slim_false) {
			if ((in_type == WM_STORAGE_NODE_TYPE_DIR) ||
			    (in_type == WM_STORAGE_NODE_TYPE_ANY)) {
				out_visit->fVisitNum++;
			}
		}
		work_node = TNodeFSFolder_VisitNext((TNodeFSFolder)in_dir, &out_visit->fVisit);
	}
	return SLIM_E_OK;
}

/**
 * @brief End enumeration of a child node of TWMStorageNode
 *
 * @param[in]    self        Instance of TWMStorage
 * @param[inout] inout_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return None
 */
WM_API void
TWMStorage_EndVisit(TWMStorage self, TWMStorageVisit *inout_visit)
{
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_visit);
	
	TNodeFSFolder_EndVisit((TNodeFSFolder)inout_visit->fDir, &inout_visit->fVisit);
	return;
}

/**
 * @brief Gets the first child node from TWMStorageNode
 *
 * @param[in]    self        Instance of TWMStorage
 * @param[inout] inout_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return TWMStorageNode instance
 */
WM_API TWMStorageNode
TWMStorage_VisitFirst(TWMStorage self, TWMStorageVisit *inout_visit)
{
	TNodeFSNode work_node;
	slim_bool bret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_visit);
	SLIM_ASSERT(TNodeFSNode_IsFolder((TNodeFSNode)inout_visit->fDir) != slim_false);
	SLIM_ASSERT((inout_visit->fType == WM_STORAGE_NODE_TYPE_APP) ||
	            (inout_visit->fType == WM_STORAGE_NODE_TYPE_DIR) ||
	            (inout_visit->fType == WM_STORAGE_NODE_TYPE_ANY));
	
	work_node = TNodeFSFolder_VisitFirst((TNodeFSFolder)inout_visit->fDir, &inout_visit->fVisit);
	while (work_node != NODEFS_NODE_NIL) {
		if (inout_visit->fType == WM_STORAGE_NODE_TYPE_ANY) {
			return (TWMStorageNode)work_node;
		}
		bret = TNodeFSNode_IsApp(work_node);
		if (bret != slim_false) {
			if (inout_visit->fType == WM_STORAGE_NODE_TYPE_APP) {
				return (TWMStorageNode)work_node;
			}
		}
		bret = TNodeFSNode_IsFolder(work_node);
		if (bret != slim_false) {
			if (inout_visit->fType == WM_STORAGE_NODE_TYPE_DIR) {
				return (TWMStorageNode)work_node;
			}
		}
		work_node = TNodeFSFolder_VisitNext((TNodeFSFolder)inout_visit->fDir, &inout_visit->fVisit);
	}
	return WM_STORAGE_INVALID_NODE;
}

/**
 * @brief Gets the next child node from TWMStorageNode
 *
 * @param[in]    self        Instance of TWMStorage
 * @param[inout] inout_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return TWMStorageNode instance
 */
WM_API TWMStorageNode
TWMStorage_VisitNext(TWMStorage self, TWMStorageVisit *inout_visit)
{
	TNodeFSNode work_node;
	slim_bool bret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_visit);
	SLIM_ASSERT(TNodeFSNode_IsFolder((TNodeFSNode)inout_visit->fDir) != slim_false);
	SLIM_ASSERT((inout_visit->fType == WM_STORAGE_NODE_TYPE_APP) ||
	            (inout_visit->fType == WM_STORAGE_NODE_TYPE_DIR) ||
	            (inout_visit->fType == WM_STORAGE_NODE_TYPE_ANY));
	
	work_node = TNodeFSFolder_VisitNext((TNodeFSFolder)inout_visit->fDir, &inout_visit->fVisit);
	while (work_node != NODEFS_NODE_NIL) {
		if (inout_visit->fType == WM_STORAGE_NODE_TYPE_ANY) {
			return (TWMStorageNode)work_node;
		}
		bret = TNodeFSNode_IsApp(work_node);
		if (bret != slim_false) {
			if (inout_visit->fType == WM_STORAGE_NODE_TYPE_APP) {
				return (TWMStorageNode)work_node;
			}
		}
		bret = TNodeFSNode_IsFolder(work_node);
		if (bret != slim_false) {
			if (inout_visit->fType == WM_STORAGE_NODE_TYPE_DIR) {
				return (TWMStorageNode)work_node;
			}
		}
		work_node = TNodeFSFolder_VisitNext((TNodeFSFolder)inout_visit->fDir, &inout_visit->fVisit);
	}
	return WM_STORAGE_INVALID_NODE;
}

/**
 * @brief Gets the count of child nodes from TWMStorageNode
 *
 * @param[in] self     Instance of TWMStorage
 * @param[in] in_visit A pointer to TWMStorageVisit type becoming a cookie
 *
 * @return Number of nodes
 */
WM_API slim_int
TWMStorage_VisitCount(TWMStorage self, TWMStorageVisit *in_visit)
{
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_visit);
	SLIM_ASSERT(in_visit->fVisitNum >= 0);
	
	return in_visit->fVisitNum;
}

/**
 * @brief Gets the node type
 *
 * @param[in] self    Instance of TWMStorage
 * @param[in] in_node Node
 *
 * @return WM_STORAGE_NODE_TYPE_ROOT    Root directory node
 * @return WM_STORAGE_NODE_TYPE_DIR     Sub directory node
 * @return WM_STORAGE_NODE_TYPE_APP     Application node
 * @return WM_STORAGE_NODE_TYPE_INVALID A node is unjust
 */
WM_API slim_int
TWMStorage_NodeType(TWMStorage self, TWMStorageNode in_node)
{
	slim_bool bret;
	TNodeFSFolder parent_dir;
	
	SLIM_ASSERT(self);
	
	if (in_node == WM_STORAGE_INVALID_NODE) {
		return WM_STORAGE_NODE_TYPE_INVALID;
	}
	bret = TNodeFSNode_IsApp((TNodeFSNode)in_node);
	if (bret != slim_false) {
		return WM_STORAGE_NODE_TYPE_APP;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_node);
	if (bret != slim_false) {
		parent_dir = TNodeFSNode_Parent((TNodeFSNode)in_node);
		if (parent_dir == NODEFS_NODE_NIL) {
			return WM_STORAGE_NODE_TYPE_ROOT;
		} else {
			return WM_STORAGE_NODE_TYPE_DIR;
		}
	}
	return WM_STORAGE_NODE_TYPE_INVALID;
}

/**
 * @brief Gets the root directory
 *
 * @param[in] self    Instance of TWMStorage
 *
 * @return  node of root directory
 */
WM_API TWMStorageNode
TWMStorage_RootDir(TWMStorage self)
{
	iTWMStorage *iself;
	TNodeFSFolder root;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	root = TNodeFS_RootFolder(iself->fNodeFS);
	TWMStorage_Unlock(self);
	
	return (TWMStorageNode)root;
}

/**
 * @brief Gets the parent directory
 *
 * @param[in] self    Instance of TWMStorage
 * @param[in] in_node Node
 *
 * @return  node of parent directory
 */
WM_API TWMStorageNode
TWMStorage_ParentDir(TWMStorage self, TWMStorageNode in_node)
{
	TNodeFSFolder parent;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node != WM_STORAGE_INVALID_NODE);
	
	parent = TNodeFSNode_Parent((TNodeFSNode)in_node);
	
	return (TWMStorageNode)parent;
}

/**
 * @brief Deletes node
 *
 * @param[in] self     Instance of TWMStorage
 * @param[in] in_node  The node that is deleted
 *
 * @return SLIM_E_OK                      Deletion succeeded
 * @return SLIM_E_WOULDBLOCK              If need to call it once again
 * @return SLIM_E_NOMEM                   Memory shortage
 * @return SLIM_E_INVAL                   Node is incorrect
 * @return SLIM_WM_E_EXIST          Node has a child node
 * @return SLIM_WM_E_ILLEGAL_STATE  Deletion is already started
 * @return SLIM_WM_E_FILEIO         File I/O error
 */
WM_API slim_int
TWMStorage_DeleteNode(TWMStorage self, TWMStorageNode in_node)
{
	iTWMStorage *iself;
	TWMStorageFileStore *file_store;
	TWMNodeCustomClass edit_node_cls;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (in_node == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] Invalid node"));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	
	iself = TWMStorage_Lock(self);
	
	if (iself->fEditingFlag == slim_false) {
		/* edit param initialize */
		ret = TWMStorageEditParam_Initialize(&iself->fEditParam, WM_STORAGE_EDIT_TYPE_DELETE, in_node);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorageEditParam_Initialize Error[%d]", ret));
			goto bailout_1;
		}
		iself->fEditingFlag = slim_true;
	} else {
		/* Is an input node same as last node ? */
		if (TWMStorage_NodeID(self, in_node) !=
			TWMStorage_NodeID(self, iself->fEditParam.fEditNode)) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] Invalid node"));
			ret = SLIM_WM_E_ILLEGAL_STATE;
			goto bailout_3;
		}
	}
	
	file_store = &iself->fEditParam.fFileStore;
	
	switch (iself->fEditParam.fProgressState) {
	case WM_STORAGE_STATE_NEUTRAL:
		/* node delete start */
		edit_node_cls.fProc = TWMStorage_DeleteStartProc;
		edit_node_cls.fContext = slim_nil;
		ret = TWMStorage_EditStart(self, &edit_node_cls);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorage_EditStart Error[%d]", ret));
			goto bailout_2;
		}
		
		/* preparations for checksum loading with external */
		ret = TWMStorageFileStore_PrepareExtChecksumLoading(file_store);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorageFileStore_PrepareExtChecksumLoading Error[%d]", ret));
			goto bailout_3;
		}
		
		iself->fEditParam.fProgressState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		/* load of external checksum */
		ret = TWMStorageFileStore_ExtChecksumLoading(file_store);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorageFileStore_ExtChecksumLoading Error[%d]", ret));
			goto bailout_3;
		}
		
		/* preparations for saving file */
		ret = TWMStorageFileStore_PrepareWriting(file_store);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorageFileStore_PrepareWriting Error[%d]", ret));
			goto bailout_3;
		}
		
		iself->fEditParam.fProgressState = WM_STORAGE_STATE_NODEFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_NODEFILE_SAVING:
		ret = TNodeFS_EditWrite(iself->fNodeFS);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TNodeFS_EditWrite Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_3;
		}
		
		iself->fEditParam.fProgressState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		edit_node_cls.fProc = TWMStorage_DeleteWriteProc;
		edit_node_cls.fContext = slim_nil;
		ret = TWMStorage_EditWrite(self, &edit_node_cls);
		if (ret != SLIM_E_OK) {
			if (ret != SLIM_E_WOULDBLOCK) {
				WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorage_EditWrite Error[%d]", ret));
			}
			goto bailout_3;
		}
		
		iself->fEditParam.fProgressState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		/* save of external checksum */
		ret = TWMStorageFileStore_ExtChecksumSaving(file_store);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNode] TWMStorageFileStore_ExtChecksumSaving Error[%d]", ret));
			goto bailout_3;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	
	ret = SLIM_E_OK;
	
bailout_3:
	if (ret != SLIM_E_WOULDBLOCK) {
		if (ret == SLIM_E_OK) {
			/* node delete end */
			edit_node_cls.fProc = slim_nil;
			edit_node_cls.fContext = slim_nil;
			ret = TWMStorage_EditEnd(self, &edit_node_cls);
		}
		
		if (ret != SLIM_E_OK) {
			/* node delete cancel */
			edit_node_cls.fProc = TWMStorage_DeleteCancelProc;;
			edit_node_cls.fContext = slim_nil;
			TWMStorage_EditCancel(self, &edit_node_cls);
		}
	}
bailout_2:
	if (ret != SLIM_E_WOULDBLOCK) {
		TWMStorageEditParam_Finalize(&iself->fEditParam);
		iself->fEditingFlag = slim_false;
	}
bailout_1:
	TWMStorage_Unlock(self);
bailout_0:
	return ret;
}

static slim_int
TWMStorage_EditStart(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls)
{
	iTWMStorage *iself;
	TWMStorageFileStore *file_store;
	TSpecList *edit_file_list;
	slim_int ret;
	slim_int i;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_edit_cls != slim_nil);
	
	iself = TWMStorage_Lock(self);
	
	file_store = &iself->fEditParam.fFileStore;
	edit_file_list = &file_store->fEditFileList;
	
	file_store->fTr = TWMStorage_CreateTransaction(self, &file_store->fLockF, &file_store->fLockB);
	if (file_store->fTr == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_EditStart] No memory(TWMStorage_CreateTransaction)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	file_store->fExtCS = TWMStorage_CreateExtChecksum(self, file_store->fTr);
	if (file_store->fExtCS == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_EditStart] No memory(TWMStorage_CreateExtChecksum)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	ret = TNodeFS_EditStart(iself->fNodeFS, file_store->fTr);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_EditStart] TNodeFS_EditStart Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_0;
	}
	
	if (in_node_edit_cls->fProc != slim_nil) {
		ret = in_node_edit_cls->fProc(self, in_node_edit_cls->fContext);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_EditStart] fProc Error[%d]", ret));
			goto bailout_1;
		}
	}
	
	for (i = 0; i < iself->fEditParam.fFileListCount; i++) {
		ret = TWMStorage_CreateEditFile(self, &iself->fEditParam.fFileList[i], iself->fEditParam.fEditNode);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_EditStart] TWMStorage_CreateEditFile Error[%d][count = %d]", ret, i));
			goto bailout_1;
		}
	}
	
	file_store->fEditingPix = WMStorageFileStore_NextEditFile(edit_file_list, slim_pix_nil);
	
bailout_1:
	if (ret != SLIM_E_OK) {
		TNodeFS_EditCancel(iself->fNodeFS);
	}
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_EditWrite(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls)
{
	iTWMStorage *iself;
	TWMStorageFileStore *file_store;
	TWMStorageEditFile *edit_file;
	TSpecList *edit_file_list;
	slim_pix current_pix;
	slim_int ret;
	slim_int ret_code;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_edit_cls != slim_nil);
	
	iself = TWMStorage_Lock(self);
	
	file_store = &iself->fEditParam.fFileStore;
	edit_file_list = &file_store->fEditFileList;
	current_pix =  file_store->fEditingPix;
	
	edit_file = TSpecList_LockItem(edit_file_list, current_pix);
	
	if (TWMStorageEditFile_IsOpen(edit_file) == slim_false) {
		/* serialize to buffer */
		if (in_node_edit_cls->fProc != slim_nil) {
			ret = in_node_edit_cls->fProc(self, in_node_edit_cls->fContext);
			if (ret == SLIM_E_NOTFOUND) {
				ret = SLIM_E_OK;
				goto bailout_1;
			}
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMStorage_EditWrite] fProc Error[%d]", ret));
				goto bailout_0;
			}
		}
		/* open edit file */
		ret = TWMStorageEditFile_OpenFile(edit_file, FS_OPENMODE_WRITE);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_EditWrite] TWMStorageEditFile_OpenFile Error[%d]", ret));
			goto bailout_0;
		}
	}
	ret = TWMStorageEditFile_WriteFile(edit_file);
	if (ret != SLIM_E_OK) {
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_0;
		}
	}
bailout_1:
	/* search for next edit file */
	file_store->fEditingPix = WMStorageFileStore_NextEditFile(edit_file_list, current_pix);
	if (file_store->fEditingPix != slim_pix_nil) {
		ret = SLIM_E_WOULDBLOCK;
	}
	if (ret != SLIM_E_OK && ret != SLIM_E_WOULDBLOCK) {
		WM_DP(("[storage] ERR: [TWMStorage_EditWrite] TWMStorageEditFile_WriteFile Error[%d]", ret));
		TWMStorageEditFile_Finalize(edit_file);
	}
	ret_code = TWMStorageEditFile_CloseFile(edit_file);
	if (ret_code != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_EditWrite] TWMStorageEditFile_CloseFile Error[%d]", ret_code));
		ret = ret_code;
	}
bailout_0:
	TSpecList_UnlockItem(edit_file_list, current_pix);
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_EditEnd(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_edit_cls != slim_nil);
	
	iself = TWMStorage_Lock(self);
	
	ret = TFSTransaction_Commit(iself->fEditParam.fFileStore.fTr);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_EditEnd] TFSTransaction_Commit Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_0;
	}
	
	if (in_node_edit_cls->fProc != slim_nil) {
		ret = in_node_edit_cls->fProc(self, in_node_edit_cls->fContext);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_EditEnd] fProc Error[%d]", ret));
			goto bailout_0;
		}
	}
	
	TNodeFS_EditEnd(iself->fNodeFS);
	
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

static void
TWMStorage_EditCancel(TWMStorage self, TWMNodeCustomClass *in_node_edit_cls)
{
	iTWMStorage *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node_edit_cls != slim_nil);
	
	iself = TWMStorage_Lock(self);
	
	(void)TFSTransaction_Rollback(iself->fEditParam.fFileStore.fTr);
	
	if (in_node_edit_cls->fProc != slim_nil) {
		(void)in_node_edit_cls->fProc(self, in_node_edit_cls->fContext);
	}
	
	TNodeFS_EditCancel(iself->fNodeFS);
	
	TWMStorage_Unlock(self);
}

static slim_int
TWMStorage_DeleteStartProc(TWMStorage self, slim_opaque in_context)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMStorage_Lock(self);
	ret = TWMStorage_DeleteNodeFromFS(self, iself->fEditParam.fEditNode);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeleteStartProc] TWMStorage_DeleteNodeFromFS Error[%d]", ret));
	}
	TWMStorage_DeleteApplicationInfo(self, iself->fEditParam.fEditNode, slim_false);
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_DeleteWriteProc(TWMStorage self, slim_opaque in_context)
{
	iTWMStorage *iself;
	TWMStorageFileStore *file_store;
	TWMStorageEditFile *edit_file;
	TWMGlobalData global_data;
	slim_int ret = SLIM_E_OK;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TWMStorage_Lock(self);
	
	file_store = &iself->fEditParam.fFileStore;
	edit_file = TSpecList_LockItem(&file_store->fEditFileList,  file_store->fEditingPix);
	
	switch (edit_file->fFileType) {
	case WM_STORAGE_FILE_TYPE_WDF:
		/* FALLTHROUGH */
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		/* FALLTHROUGH */
	case WM_STORAGE_FILE_TYPE_APPUSR:
		/* FALLTHROUGH */
	case WM_STORAGE_FILE_TYPE_APPMAD:
		/* FALLTHROUGH */
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ret = TFSFile_DeleteFile(edit_file->fFile);
		if (ret != SLIM_E_NOTFOUND) {
			SLIM_ASSERT(ret != SLIM_E_OK);
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] TFSFile_DeleteFile(WDF) Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
		}
		goto bailout_0;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ret = TWMStorage_GlobalData(self, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] TWMStorage_GlobalData:[%d]", ret));
			goto bailout_0;
		}
		ret = WMStorage_CreateGlobalDataStream(global_data, WM_STORAGE_FILE_TYPE_CUSTOM, &edit_file->fBuf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] WMStorage_CreateGlobalDataStream(CUSTOM) Error[%d]", ret));
			goto bailout_0;
		}
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		ret = WMStorage_CreateAppCommonStream(&iself->fAppCommonInfo, &edit_file->fBuf, iself->fNextSerialID);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] WMStorage_CreateAppCommonStream Error[%d]", edit_file->fBufSize));
			goto bailout_0;
		}
		break;
	/*case WM_STORAGE_FILE_TYPE_PUSH:
		ret = TWMStorage_GlobalData(self, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] TWMStorage_GlobalData:[%d]", ret));
			goto bailout_0;
		}
		ret = WMStorage_CreateGlobalDataStream(global_data, WM_STORAGE_FILE_TYPE_PUSH, &edit_file->fBuf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] WMStorage_CreateGlobalDataStream(PUSH) Error[%d]", ret));
			goto bailout_0;
		}
		break;
	*/
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ret = TWMStorage_GlobalData(self, &global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] TWMStorage_GlobalData:[%d]", ret));
			goto bailout_0;
		}
		ret = WMStorage_CreateGlobalDataStream(global_data, WM_STORAGE_FILE_TYPE_PREF_INFO, &edit_file->fBuf);
		if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteWriteProc] WMStorage_CreateGlobalDataStream(Pref) Error[%d]", ret));
			goto bailout_0;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	if (ret == 0) {
		WM_DP(("[storage] INFO: [TWMStorage_DeleteWriteProc] Data not found[%d]", edit_file->fFileType));
		edit_file->fBufSize = 0;
		ret = SLIM_E_NOTFOUND;
	} else {
		SLIM_ASSERT(ret > 0);
		edit_file->fBufSize = ret;
		ret = SLIM_E_OK;
	}
	
bailout_0:
	TSpecList_UnlockItem(&file_store->fEditFileList, file_store->fEditingPix);
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_DeleteCancelProc(TWMStorage self, slim_opaque in_context)
{
	iTWMStorage *iself;
	TWMAppCommonInfo appcom;
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	SLIM_ASSERT(iself->fGlobalData != slim_nil);
	
	TWMGlobalData_Delete(iself->fGlobalData);
	iself->fGlobalData = slim_nil;
	
	while ((pix = TOpaqueList_Nth(&iself->fAppCommonInfo, 0)) != slim_pix_nil) {
		appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
		TWMAppCommonInfo_Delete(appcom);
		TOpaqueList_Remove(&iself->fAppCommonInfo, pix);
	}
	TWMStorage_Unlock(self);
	
	ret = TWMStorage_SetupFromAppCommonInfo(self);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_DeleteCancelProc] TWMStorage_SetupFromAppCommonInfo Error[%d]", ret));
	}
	
	return ret;
}
static slim_int 
TWMStorage_CreateEditFile(TWMStorage self, TWMStorageFileList *in_file, TWMStorageNode in_node)
{
	iTWMStorage *iself;
	TWMFileInstanceParam file_ins_param;
	TWMStorageFileStore *file_store;
	TWMStorageEditFile edit_file;
	slim_int node_id;
	slim_char file_name[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_file != slim_nil);
	SLIM_ASSERT(in_node != WM_STORAGE_INVALID_NODE);
	slim_memset(&file_ins_param, 0, sizeof(TWMFileInstanceParam));
	
	iself = TWMStorage_Lock(self);
	
	file_store = &iself->fEditParam.fFileStore;
	node_id = TWMStorage_NodeID(self, in_node);
	
	switch (in_file->fFileType) {
	case WM_STORAGE_FILE_TYPE_WDF:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_WDF;
		file_ins_param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_WDF);
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_PACKAGE;
		file_ins_param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_PACKAGE);
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_APPUSR;
		file_ins_param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_APPUSR);
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_APPCOM;
		file_ins_param.fFileName = WM_STORAGE_FNAME_APPCOM;
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_APPMAD;
		file_ins_param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_APPMAD);
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_CUSTOM;
		file_ins_param.fFileName = WM_STORAGE_FNAME_CUSTOM;
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_PREF_INFO;
		file_ins_param.fFileName = WM_STORAGE_FNAME_PREF_INFO;
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		file_ins_param.fType = WM_STORAGE_ITYPE_FILE_PREF_DATA;
		file_ins_param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_PREF_DATA);
		file_ins_param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	default:
		SLIM_ASSERT(0);
	}
	file_ins_param.fTran = file_store->fTr;
	file_ins_param.fCsum = file_store->fExtCS;
	
	ret = TWMStorageEditFile_Initialize(&edit_file, in_file->fFileType, in_file->fUpdateFlg);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateEditFile] TWMStorageEditFile_Initialize Error[%d]", ret));
		goto bailout_0;
	}
	
	edit_file.fFile = TWMStorage_CreateFileInstance(self, &file_ins_param);
	if (edit_file.fFile == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateEditFile] No memory(TWMStorage_CreateFileInstance)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	if (TSpecList_Append(&file_store->fEditFileList, &edit_file) == slim_pix_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreateEditFile] No memory(TSpecList_Append)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	ret =  SLIM_E_OK;
	
bailout_1:
	if (ret != SLIM_E_OK) {
		TWMStorageEditFile_Finalize(&edit_file);
	}
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_DeleteNodeFromFS(TWMStorage self, TWMStorageNode in_node)
{
	slim_int node_type;
	slim_int node_id;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node != slim_nil);
	
	node_id = TWMStorage_NodeID(self, in_node);
	if (TWMStorage_FindNodeFromNodeID(self, node_id) == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_DeleteNodeFromFS] Invalid node[%d]", node_id));
		ret = SLIM_E_INVAL;
		goto bailout_0;
	}
	
	node_type = TWMStorage_NodeType(self, in_node);
	if (node_type == WM_STORAGE_NODE_TYPE_APP) {
		ret = TNodeFSNode_DeleteNode((TNodeFSNode)in_node);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNodeFromFS] TNodeFSNode_DeleteNode Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
		}
	} else if (node_type == WM_STORAGE_NODE_TYPE_DIR) {
		ret = TNodeFSFolder_DeleteFolder((TNodeFSFolder)in_node);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_DeleteNodeFromFS] TNodeFSFolder_DeleteFolder Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
		}
	} else {
		WM_DP(("[storage] ERR: [TWMStorage_DeleteNodeFromFS] Invalid node type[%d]", node_type));
		ret = SLIM_E_INVAL;
	}
	
bailout_0:
	return ret;
}

static void
TWMStorage_DeleteAppDataByNode(TWMStorage self, TWMStorageNode in_node)
{
	iTWMStorage *iself;
	TWMAppData app_data;
	TOpaqueList *app_data_list;
	slim_pix pix;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node != WM_STORAGE_INVALID_NODE);
	
	/* delete from appdata list in TWMStorage */
	pix = TWMStorage_FindAppDataByNode(self, in_node);
	if (pix == slim_pix_nil) {
		return;
	}
	
	iself = TWMStorage_Lock(self);
	
	app_data_list = &iself->fAppData;
	app_data = (TWMAppData)TOpaqueList_GetItem(app_data_list, pix);
	SLIM_ASSERT(app_data != slim_nil);
	if (TWMAppData_Disuse(app_data) <= 0) {
		TOpaqueList_Remove(app_data_list, pix);
	}
	
	TWMStorage_Unlock(self);
}

/**
 * @brief Delete AppData from TWMStorage
 *
 * @param[in] self        Instance of TWMStorage
 * @param[in] in_appdata  Instance of TWMAppData
 */
WM_API void
TWMStorage_DeleteAppData(TWMStorage self, TWMAppData in_appdata)
{
	iTWMStorage *iself;
	TOpaqueList *app_data_list;
	slim_pix pix;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_appdata != slim_nil);
	
	/* delete from appdata list in TWMStorage */
	pix = TWMStorage_FindAppData(self, in_appdata);
	if (pix == slim_pix_nil) {
		return;
	}
	
	iself = TWMStorage_Lock(self);

	app_data_list = &iself->fAppData;
	if (TWMAppData_Disuse(in_appdata) <= 0) {
		TOpaqueList_Remove(app_data_list, pix);
	}
	
	TWMStorage_Unlock(self);
}

static slim_pix
TWMStorage_FindAppDataByNode(TWMStorage self, TWMStorageNode in_node)
{
	iTWMStorage *iself;
	TWMAppData app_data;
	TOpaqueList *app_data_list;
	slim_pix pix;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_node != WM_STORAGE_INVALID_NODE);
	
	/* find from appdata list in TWMStorage */
	iself = TWMStorage_Lock(self);
	
	app_data_list = &iself->fAppData;
	pix = TOpaqueList_First(app_data_list);
	while (pix != slim_pix_nil) {
		app_data = (TWMAppData)TOpaqueList_GetItem(app_data_list, pix);
		SLIM_ASSERT(app_data != slim_nil);
		if (TWMAppData_NodeID(app_data) ==
			TWMStorage_NodeID(self, in_node)) {
			break;
		}
		pix = TOpaqueList_Next(app_data_list, pix);
	}
	
	TWMStorage_Unlock(self);
	
	return pix;
}

static slim_pix
TWMStorage_FindAppData(TWMStorage self, TWMAppData in_appdata)
{
	iTWMStorage *iself;
	TWMAppData app_data;
	TOpaqueList *app_data_list;
	slim_pix pix;
	
	SLIM_ASSERT(self != slim_nil);
	
	/* find from appdata list in TWMStorage */
	iself = TWMStorage_Lock(self);
	
	app_data_list = &iself->fAppData;
	pix = TOpaqueList_First(app_data_list);
	while (pix != slim_pix_nil) {
		app_data = (TWMAppData)TOpaqueList_GetItem(app_data_list, pix);
		SLIM_ASSERT(app_data != slim_nil);
		if (app_data == in_appdata) {
			break;
		}
		pix = TOpaqueList_Next(app_data_list, pix);
	}
	
	TWMStorage_Unlock(self);
	
	return pix;
}

static slim_int
TWMStorageEditParam_Initialize(TWMStorageEditParam *self, slim_int in_edit_type, TWMStorageNode in_edit_node)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT((in_edit_type == WM_STORAGE_EDIT_TYPE_DELETE) ||
	            (in_edit_type == WM_STORAGE_EDIT_TYPE_SAVE));
	
	self->fProgressState = WM_STORAGE_STATE_NEUTRAL;
	self->fEditType = in_edit_type;
	self->fEditNode = in_edit_node;
	
	if (in_edit_type == WM_STORAGE_EDIT_TYPE_DELETE) {
		self->fFileList = (TWMStorageFileList *)cDeleteFileList;
		self->fFileListCount = sizeof(cDeleteFileList) / sizeof(TWMStorageFileList);
	} else if (in_edit_type == WM_STORAGE_EDIT_TYPE_SAVE) {
		self->fFileList = (TWMStorageFileList *)cSaveFileList;
		self->fFileListCount = sizeof(cSaveFileList) / sizeof(TWMStorageFileList);
	} else {
		SLIM_ASSERT(0);
	}
	
	ret = TWMStorageFileStore_Initialize(&self->fFileStore);
	
	return ret;
}

static void
TWMStorageEditParam_Finalize(TWMStorageEditParam *self)
{
	SLIM_ASSERT(self != slim_nil);
	
	self->fProgressState = WM_STORAGE_STATE_NEUTRAL;
	TWMStorageFileStore_Finalize(&self->fFileStore);
}

static slim_int
TWMStorageFileStore_Initialize(TWMStorageFileStore *self)
{
	slim_bool result;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	self->fTr = slim_nil;
	self->fLockF = slim_nil;
	self->fLockB = slim_nil;
	self->fExtCS = slim_nil;
	
	result = TSpecList_Initialize(&self->fEditFileList, sizeof(TWMStorageEditFile));
	if (result == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorageFileStore_Initialize] No memory(TSpecList_Initialize)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	ret = SLIM_E_OK;
	
bailout_0:
	return ret;
}

static void
TWMStorageFileStore_Finalize(TWMStorageFileStore *self)
{
	TWMStorageEditFile *edit_file;
	TSpecList *edit_file_list;
	slim_pix pix;
	
	SLIM_ASSERT(self != slim_nil);
	
	edit_file_list = &self->fEditFileList;
	
	if (self->fTr != slim_nil) {
		TFSTransaction_Delete(self->fTr);
		self->fTr = slim_nil;
	}
	
	if (self->fLockF != slim_nil) {
		TFSFile_Delete(self->fLockF);
		self->fLockF = slim_nil;
	}
	
	if (self->fLockB != slim_nil) {
		TFSFile_Delete(self->fLockB);
		self->fLockB = slim_nil;
	}
	
	if (self->fExtCS != slim_nil) {
		TFSExtChecksum_Delete(self->fExtCS);
		self->fExtCS = slim_nil;
	}
	
	pix = TSpecList_First(edit_file_list);
	while (pix != slim_pix_nil) {
		edit_file = TSpecList_LockItem(edit_file_list, pix);
		TWMStorageEditFile_Finalize(edit_file);
		TSpecList_UnlockItem(edit_file_list, pix);
		TSpecList_Remove(edit_file_list, pix);
		pix = TSpecList_First(edit_file_list);
	}
	TSpecList_Finalize(edit_file_list);
}

static slim_pix
WMStorageFileStore_NextEditFile(TSpecList *in_edit_file_list, slim_pix in_current_pix)
{
	TWMStorageEditFile edit_file;
	slim_pix pix;
	
	SLIM_ASSERT(in_edit_file_list != slim_nil);
	
	if (in_current_pix == slim_pix_nil) {
		pix = TSpecList_First(in_edit_file_list);
	} else {
		pix = TSpecList_Next(in_edit_file_list, in_current_pix);
	}
	
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(in_edit_file_list, pix, &edit_file);
		if (edit_file.fUpdateFlag != slim_false) {
			break;
		}
		pix = TSpecList_Next(in_edit_file_list, pix);
	}
	
	return pix;
}

static slim_int
TWMStorageFileStore_PrepareExtChecksumLoading(TWMStorageFileStore *self)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret = TFSTransaction_ReadBegin(self->fTr);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorageFileStore_PrepareExtChecksumLoading] TFSTransaction_ReadBegin Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

static slim_int
TWMStorageFileStore_ExtChecksumLoading(TWMStorageFileStore *self)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret = TFSExtChecksum_Load(self->fExtCS);
	if (ret != SLIM_E_OK) {
		if (ret != SLIM_E_WOULDBLOCK) {
			if (ret == SLIM_E_NOTFOUND) {
				WM_DP(("[storage] INFO: [TWMStorageFileStore_ExtChecksumLoading] TFSExtChecksum_Load returned SLIM_E_NOTFOUND"));
			} else {
				WM_DP(("[storage] ERR: [TWMStorageFileStore_ExtChecksumLoading] TFSExtChecksum_Load Error[%d]", ret));
			}
		}
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

static slim_int
TWMStorageFileStore_PrepareWriting(TWMStorageFileStore *self)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	/* start transaction for file saving */
	ret = TFSTransaction_Begin(self->fTr);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorageFileStore_PrepareWriting] TFSTransaction_Begin Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

static slim_int
TWMStorageFileStore_ExtChecksumSaving(TWMStorageFileStore *self)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret = TFSExtChecksum_Save(self->fExtCS);
	if (ret != SLIM_E_OK) {
		if (ret != SLIM_E_WOULDBLOCK) {
			WM_DP(("[storage] ERR: [TWMStorageFileStore_ExtChecksumSaving] TFSExtChecksum_Save Error[%d]", ret));
		}
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

static slim_int
TWMStorageEditFile_Initialize(TWMStorageEditFile *self, slim_int in_file_type, slim_bool in_update_flag)
{
	SLIM_ASSERT(self != slim_nil);
	
	self->fFileType = in_file_type;
	self->fUpdateFlag = in_update_flag;
	self->fFile = slim_nil;
	self->fStream = slim_nil;
	self->fBuf = slim_nil;
	self->fBufSize = 0;
	self->fOffset = 0;
	
	return SLIM_E_OK;
}

static void
TWMStorageEditFile_Finalize(TWMStorageEditFile *self)
{
	SLIM_ASSERT(self != slim_nil);
	
	if (self->fFile != slim_nil) {
		TFSFile_Delete(self->fFile);
		self->fFile = slim_nil;
	}
	
	if (self->fStream != slim_nil) {
		TFSStream_Delete(self->fStream);
		self->fStream = slim_nil;
	}
	
	if (self->fBuf != slim_nil) {
		wm_memory_free(self->fBuf);
		self->fBuf = slim_nil;
	}
}

static slim_bool
TWMStorageEditFile_IsOpen(TWMStorageEditFile *self)
{
	slim_bool result;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (self->fStream != slim_nil) {
		result = slim_true;
	} else {
		result = slim_false;
	}
	
	return result;
}

static slim_int
TWMStorageEditFile_OpenFile(TWMStorageEditFile *self, slim_int in_open_mode)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_open_mode == FS_OPENMODE_READ || in_open_mode == FS_OPENMODE_WRITE);
	
	ret = TFSFile_Open(self->fFile, in_open_mode, &self->fStream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorageEditFile_OpenFile] TFSFile_Open Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_0;
	}
	
	self->fOffset = 0;
	
bailout_0:
	return ret;
}

static slim_int
TWMStorageEditFile_WriteFile(TWMStorageEditFile *self)
{
	slim_int write_size;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	write_size = self->fBufSize - self->fOffset;
	
	ret = TFSStream_Write(self->fStream, self->fBuf + self->fOffset, write_size);
	if (ret >= 0) {
		self->fOffset += ret;
		SLIM_ASSERT(self->fOffset <= self->fBufSize);
		if (self->fOffset == self->fBufSize) {
			ret = SLIM_E_OK;
		} else {
			ret = SLIM_E_WOULDBLOCK;
		}
	} else {
		WM_DP(("[storage] ERR: [TWMStorageEditFile_WriteFile] TFSStream_Write Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	
	return ret;
}

static slim_int
TWMStorageEditFile_CloseFile(TWMStorageEditFile *self)
{
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	if (self->fStream == slim_nil) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	
	ret = TFSStream_Close(self->fStream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorageEditFile_CloseFile] TFSStream_Close Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	
bailout_0:
	return ret;
}

static slim_int
WMAppCommonInfo_SerializeSize(TOpaqueList *in_app_common_info)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_pix pix;
	slim_int total_data_size;
	
	SLIM_ASSERT(in_app_common_info != slim_nil);
	
	total_data_size = WM_UTIL_32BIT_DATA_SIZE;		/* for next serial ID */
	
	pix = TOpaqueList_First(in_app_common_info);
	while (pix != slim_pix_nil) {
		app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(in_app_common_info, pix);
		SLIM_ASSERT(app_cmn_inf != slim_nil);
		/* fNodeID */
		total_data_size += WM_UTIL_32BIT_DATA_SIZE;
		/* fSerialID */
		total_data_size += WM_UTIL_32BIT_DATA_SIZE;
		
		iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
		/* fAliasName */
		total_data_size += WM_UTIL_32BIT_DATA_SIZE + TString_Length(iapp_cmn_inf->fAliasName);
		/* fAppName */
		total_data_size += WM_UTIL_32BIT_DATA_SIZE + TString_Length(iapp_cmn_inf->fAppName);
		/* fVersion */
		total_data_size += WM_UTIL_32BIT_DATA_SIZE + TString_Length(iapp_cmn_inf->fVersion);
		
		TWMAppCommonInfo_Unlock(app_cmn_inf);
		
		pix = TOpaqueList_Next(in_app_common_info, pix);
	}
	
	return total_data_size;
}

static slim_int
WMAppCommonInfo_Serialize(TOpaqueList *in_app_common_info, slim_byte *out_buf, slim_int in_buf_len, slim_int in_next_serial_id)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_pix pix;
	slim_int offset;
	slim_int len;
	
	SLIM_ASSERT(in_app_common_info != slim_nil);
	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(in_buf_len >= WM_UTIL_32BIT_DATA_SIZE);
	
	offset = 0;
	wmutil_serialized_data(out_buf, &offset, in_next_serial_id);
	
	pix = TOpaqueList_First(in_app_common_info);
	while (pix != slim_pix_nil) {
		app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(in_app_common_info, pix);
		iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
		wmutil_serialized_data(out_buf, &offset, iapp_cmn_inf->fNodeID);
		wmutil_serialized_data(out_buf, &offset, iapp_cmn_inf->fSerialID);

		len = TString_Length(iapp_cmn_inf->fAliasName);
		wmutil_serialized_data(out_buf, &offset, len);
		wmutil_serialized_buffer(out_buf, &offset, (slim_byte *)TString_Lock(iapp_cmn_inf->fAliasName), len);
		TString_Unlock(iapp_cmn_inf->fAliasName);
		
		len = TString_Length(iapp_cmn_inf->fAppName);
		wmutil_serialized_data(out_buf, &offset, len);
		wmutil_serialized_buffer(out_buf, &offset, (slim_byte *)TString_Lock(iapp_cmn_inf->fAppName), len);
		TString_Unlock(iapp_cmn_inf->fAppName);
		
		len = TString_Length(iapp_cmn_inf->fVersion);
		wmutil_serialized_data(out_buf, &offset, len);
		wmutil_serialized_buffer(out_buf, &offset, (slim_byte *)TString_Lock(iapp_cmn_inf->fVersion), len);
		TString_Unlock(iapp_cmn_inf->fVersion);
		TWMAppCommonInfo_Unlock(app_cmn_inf);
		
		pix = TOpaqueList_Next(in_app_common_info, pix);
	}
	SLIM_ASSERT(offset == in_buf_len);
	
	return SLIM_E_OK;
}

static slim_int
WMAppCommonInfo_CreateInfo(TOpaqueList *out_app_common_info, slim_int in_node_id, slim_int in_serial_id, TWMAppData in_app_data)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_int ret;
	
	SLIM_ASSERT(out_app_common_info != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	SLIM_ASSERT(in_app_data != slim_nil);
	
	app_cmn_inf = (TWMAppCommonInfo)wm_handle_alloc(sizeof(iTWMAppCommonInfo));
	if (app_cmn_inf == slim_nil) {
		WM_DP(("[storage] ERR: [WMAppCommonInfo_CreateInfo] No memory(wm_handle_alloc) size[%d]", sizeof(iTWMAppCommonInfo)));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	iapp_cmn_inf = TWMAppCommonInfo_Lock(app_cmn_inf);
	
	iapp_cmn_inf->fNodeID = in_node_id;
	iapp_cmn_inf->fSerialID = in_serial_id;

	iapp_cmn_inf->fAliasName =  String_NewTS(TWMAppData_AliasName(in_app_data));
	if (iapp_cmn_inf->fAliasName == slim_nil) {
		WM_DP(("[storage] ERR: [WMAppCommonInfo_CreateInfo] No memory(String_NewTS(fAliasName))"));
		ret = SLIM_E_NOMEM;
		goto bailout_01;
	}
		
	iapp_cmn_inf->fAppName =  String_NewTS(TWMAppData_IDInternalName(in_app_data));
	if (iapp_cmn_inf->fAppName == slim_nil) {
		WM_DP(("[storage] ERR: [WMAppCommonInfo_CreateInfo] No memory(String_NewTS(fAppName))"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	iapp_cmn_inf->fVersion =  String_NewTS(TWMAppData_Version(in_app_data));
	if (iapp_cmn_inf->fVersion == slim_nil) {
		WM_DP(("[storage] ERR: [WMAppCommonInfo_CreateInfo] No memory(String_NewTS(fVersion))"));
		ret = SLIM_E_NOMEM;
		goto bailout_2;
	}
	
	TWMAppCommonInfo_Unlock(app_cmn_inf);
	
	if (TOpaqueList_Append(out_app_common_info, (slim_opaque)app_cmn_inf) == slim_pix_nil) {
		WM_DP(("[storage] ERR: [WMAppCommonInfo_CreateInfo] No memory(TOpaqueList_Append)"));
		ret = SLIM_E_NOMEM;
		goto bailout_3;
	}
	
	ret = SLIM_E_OK;
	
bailout_3:
	if (ret != SLIM_E_OK) {
		TString_Delete(iapp_cmn_inf->fVersion);
	}
bailout_2:
	if (ret != SLIM_E_OK) {
		TString_Delete(iapp_cmn_inf->fAppName);
	}
bailout_01:
	if (ret != SLIM_E_OK) {
		TString_Delete(iapp_cmn_inf->fAliasName);
	}
bailout_1:
	if (ret != SLIM_E_OK) {
		wm_handle_free((slim_handle)app_cmn_inf);
	}
bailout_0:
	return ret;
}

static void
WMAppCommonInfo_DeleteInfo(TOpaqueList *inout_app_common_info, slim_int in_node_id)
{
	TWMAppCommonInfo app_cmn_inf;
	slim_pix pix;
	
	SLIM_ASSERT(inout_app_common_info != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	
	pix = WMAppCommonInfo_FindInfo(inout_app_common_info, in_node_id);
	if (pix == slim_pix_nil) {
		return;
	}
	
	app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(inout_app_common_info, pix);
	TWMAppCommonInfo_Delete(app_cmn_inf);
	TOpaqueList_Remove(inout_app_common_info, pix);
}

static slim_pix
WMAppCommonInfo_FindInfo(TOpaqueList *in_app_common_info, slim_int in_node_id)
{
	TWMAppCommonInfo app_cmn_inf;
	iTWMAppCommonInfo *iapp_cmn_inf;
	slim_int node_id;
	slim_pix pix;
	
	SLIM_ASSERT(in_app_common_info != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	
	pix = TOpaqueList_First(in_app_common_info);
	while (pix != slim_pix_nil) {
		app_cmn_inf = (TWMAppCommonInfo)TOpaqueList_GetItem(in_app_common_info, pix);
		iapp_cmn_inf = TWMAppCommonInfo_Locate(app_cmn_inf);
		node_id = iapp_cmn_inf->fNodeID;
		TWMAppCommonInfo_Unlocate(app_cmn_inf);
		if (node_id == in_node_id) {
			break;
		}
		pix = TOpaqueList_Next(in_app_common_info, pix);
	}
	
	return pix;
}
static slim_int
WMAppCommonInfo_SerialID(TOpaqueList *in_app_common_info, slim_int in_node_id)
{
	slim_pix pix;
	slim_int serial_id;
	TWMAppCommonInfo appcom;
	iTWMAppCommonInfo *iappcom;
	
	SLIM_ASSERT(in_app_common_info != slim_nil);
	SLIM_ASSERT(in_node_id > 0);
	
	pix = WMAppCommonInfo_FindInfo(in_app_common_info, in_node_id);
	SLIM_ASSERT(pix != slim_pix_nil);
	appcom = (TWMAppCommonInfo)TOpaqueList_GetItem(in_app_common_info, pix);
	
	iappcom = TWMAppCommonInfo_Locate(appcom);
	serial_id = iappcom->fSerialID;
	TWMAppCommonInfo_Unlocate(appcom);
	
	return serial_id;
}
/**
 * @brief Reorder of the nodes
 *
 * @param[in] self        Instance of TWMStorage
 * @param[in] in_parent   Parent directory
 * @param[in] in_order_map An arrangement to appoint order to sort
 * @param[in] in_order_map_len The number of the elements of in_order_map
 *
 * @return SLIM_E_OK               Moved succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_E_INVAL            Argument invalid
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_Reorder(TWMStorage self, TWMStorageNode in_parent, slim_int *in_order_map, slim_int in_order_map_len)
{
	slim_int ret;
	slim_bool bret;
	TWMNodeCustomClass class;
	TWMReorderNodeParam param;
	
	SLIM_ASSERT(self);
	
	if (in_parent == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_Reorder] Parent is not node"));
		return SLIM_E_INVAL;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_parent);
	if (bret == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorage_Reorder] Parent is not folder"));
		return SLIM_E_INVAL;
	}
	
	param.fParent = in_parent;
	param.fOrderMap = in_order_map;
	param.fOrderMapLen = in_order_map_len;
	class.fProc = TWMStorage_ReorderProc;
	class.fContext = (slim_opaque)&param;
	ret = TWMStorage_UpdateNodeInfo(self, &class);
	return ret;
}

static slim_int
TWMStorage_ReorderProc(TWMStorage self, slim_opaque in_context)
{
	slim_int ret;
	TWMReorderNodeParam *param = (TWMReorderNodeParam *)in_context;
	
	SLIM_ASSERT(self);
	
	ret = TNodeFSFolder_Reorder((TNodeFSFolder)param->fParent, param->fOrderMap, param->fOrderMapLen);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_ReorderProc] TNodeFSFolder_Reorder Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	return ret;
}

/**
 * @brief Moves of the nodes
 *
 * @param[in] self        Instance of TWMStorage
 * @param[in] in_parent   Parent directory
 * @param[in] in_nodes    Moved nodes
 * @param[in] in_node_num Number of moved nodes
 * @param[in] in_base_pos An insertion point of moved node
 *
 * @return SLIM_E_OK               Moved succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_E_INVAL            Argument invalid
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_Move(TWMStorage self, TWMStorageNode in_parent, TWMStorageNode *in_nodes, slim_int in_node_num, TWMStorageNode in_base_pos)
{
	TWMNodeCustomClass class;
	TWMMoveNodeParam param;
	slim_bool bret;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if (in_node_num < 0) {
		return SLIM_E_INVAL;
	}
	if (in_parent == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_Reorder] Parent is not node"));
		return SLIM_E_INVAL;
	}
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_parent);
	if (bret == slim_false) {
		WM_DP(("[storage] ERR: [TWMStorage_Move] Parent is not folder"));
		return SLIM_E_INVAL;
	}
	
	param.fNodeNum = in_node_num;
	param.fParent = in_parent;
	param.fNodes = in_nodes;
	param.fBasePos = in_base_pos;
	class.fProc = TWMStorage_MoveProc;
	class.fContext = (slim_opaque)&param;
	ret = TWMStorage_UpdateNodeInfo(self, &class);
	return ret;
}

static slim_int
TWMStorage_MoveProc(TWMStorage self, slim_opaque in_context)
{
	slim_int i;
	slim_int ret;
	TWMMoveNodeParam *param = (TWMMoveNodeParam *)in_context;
	
	SLIM_ASSERT(self);
	
	for (i = 0; i < param->fNodeNum; i++) {
		ret = TNodeFSFolder_Move((TNodeFSFolder)param->fParent, (TNodeFSNode)param->fNodes[i], (TNodeFSNode)param->fBasePos);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_MoveProc] TNodeFSFolder_Move Error[%d]", ret));
			return wmutil_ErrorConvertFromAMSFS(ret);
		}
	}
	return SLIM_E_OK;
}

/**
 * @brief Gets the node name
 *
 * @param[in] self    Instance of TWMStorage
 * @param[in] in_node node
 *
 * @return Node name
 */
WM_API TString
TWMStorage_NodeName(TWMStorage self, TWMStorageNode in_node)
{
	TString name = slim_nil;
	slim_bool bret;
	slim_int node_id;
	slim_pix pix;
	iTWMStorage *iself;
	TWMAppCommonInfo appinf;
	iTWMAppCommonInfo *iappinf;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	
	bret = TNodeFSNode_IsFolder((TNodeFSNode)in_node);
	if (bret != slim_false) {
		name = TNodeFSFolder_Name((TNodeFSFolder)in_node);
	}
	bret = TNodeFSNode_IsApp((TNodeFSNode)in_node);
	if (bret != slim_false) {
		node_id = TNodeFSNode_ID((TNodeFSNode)in_node);
		iself = TWMStorage_Lock(self);
		pix = TOpaqueList_First(&iself->fAppCommonInfo);
		while (pix != slim_pix_nil) {
			appinf = (TWMAppCommonInfo)TOpaqueList_GetItem(&iself->fAppCommonInfo, pix);
			iappinf = TWMAppCommonInfo_Lock(appinf);
			if (iappinf->fNodeID == node_id) {
				name = iappinf->fAliasName;
				TWMAppCommonInfo_Unlock(appinf);
				break;
			}
			TWMAppCommonInfo_Unlock(appinf);
			pix = TOpaqueList_Next(&iself->fAppCommonInfo, pix);
		}
		TWMStorage_Unlock(self);
	}
	return name;
}

/**
 * @brief Gets the TWMGlobalData instance
 *
 * @param[in]  self           Instance of TWMStorage
 * @param[out] out_globaldata Instance of TWMGlobalData
 *
 * @return SLIM_E_OK               Setup succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_API slim_int
TWMStorage_GlobalData(TWMStorage self, TWMGlobalData *out_globaldata)
{
	iTWMStorage *iself;
	slim_int ret;
	slim_int num;
	slim_int i;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_globaldata);
	
	iself = TWMStorage_Locate(self);
	*out_globaldata = iself->fGlobalData;
	TWMStorage_Unlocate(self);
	if (*out_globaldata != slim_nil) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	
	*out_globaldata = WMGlobalData_New(self);
	if (*out_globaldata == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_GlobalData] No memory(WMGlobalData_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	
	num = sizeof(cGlobalDataType) / sizeof(slim_int);
	for (i = 0; i < num; i++) {
		ret = TWMStorage_LoadGlobalData(self, *out_globaldata, cGlobalDataType[i]);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
			WM_DP(("[storage] ERR: [TWMStorage_GlobalData] TWMStorage_LoadGlobalData Error[%d]", ret));
			TWMGlobalData_Delete(*out_globaldata);
			*out_globaldata = slim_nil;
			goto bailout_0;
		}
	}
	iself = TWMStorage_Locate(self);
	iself->fGlobalData = *out_globaldata;
	TWMStorage_Unlocate(self);
	ret = SLIM_E_OK;

bailout_0:
	return ret;
}

/**
 * @brief Gets the TWMGlobalData instance, 
 *If globaldata in TWMStorage is slim_nil, it will create an empty globaldata.
 *
 * @param[in]  self           Instance of TWMStorage
 * @param[out] out_globaldata Instance of TWMGlobalData
 *
 * @return SLIM_E_OK               succeeded
 * @return SLIM_E_NOMEM            Memory shortage
 */
WM_API slim_int
TWMStorage_EmptyGlobalData(TWMStorage self, TWMGlobalData *out_globaldata)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_globaldata);
	
	iself = TWMStorage_Locate(self);
	*out_globaldata = iself->fGlobalData;
	TWMStorage_Unlocate(self);
	if (*out_globaldata != slim_nil) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	
	*out_globaldata = WMGlobalData_New(self);
	if (*out_globaldata == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_EmptyGlobalData] No memory(WMGlobalData_New)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}

	iself = TWMStorage_Locate(self);
	iself->fGlobalData = *out_globaldata;
	TWMStorage_Unlocate(self);
	ret = SLIM_E_OK;

bailout_0:
	return ret;
}

/**
 * @brief Gets the count of all nodes from TWMStorageNode
 *
 * @param[in] self    Instance of TWMStorage
 * @param[in] in_type Type of node
 *
 * @return Number of nodes
 */
WM_API slim_int
TWMStorage_NodeCount(TWMStorage self, slim_int in_type)
{
	iTWMStorage *iself;
	TWMStorageNode root_node;
	TWMStorageNode *node;
	slim_int node_num;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	if ((in_type != WM_STORAGE_NODE_TYPE_DIR) &&
	    (in_type != WM_STORAGE_NODE_TYPE_APP) &&
	    (in_type != WM_STORAGE_NODE_TYPE_ANY)) {
		WM_DP(("[storage] ERR: [TWMStorage_NodeCount] Invalid node type[%d]", in_type));
		return SLIM_E_INVAL;
	}
	root_node = TWMStorage_RootDir(self);
	if (root_node == WM_STORAGE_INVALID_NODE) {
		WM_DP(("[storage] ERR: [TWMStorage_NodeCount] Root node not found"));
		return SLIM_WM_E_ILLEGAL_STATE;
	}
	
	iself = TWMStorage_Lock(self);
	node_num = iself->fMaxAppCount + iself->fMaxFolderCount;
	TWMStorage_Unlock(self);
	
	node = wm_memory_alloc(sizeof(TWMStorageNode)*node_num);
	if (node == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_NodeCount] No memory(wm_memory_alloc) size[%d]", sizeof(TWMStorageNode)));
		return SLIM_E_NOMEM;
	}
	
	ret = TWMStorage_Search(self, (slim_opaque)in_type, slim_nil, TWMStorage_NodeCountProc, root_node, node, node_num);
	wm_memory_free(node);
	if (ret == SLIM_E_NOTFOUND) {
		ret = 0;
	}
	return ret;
}

static slim_int
TWMStorage_NodeCountProc(TWMStorage self, slim_opaque in_context, slim_opaque in_search, TWMStorageNode in_node)
{
	slim_bool bret;
	slim_int node_type;
	slim_int ret = SLIM_E_OK;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	
	node_type = (slim_int)in_search;
	switch (node_type) {
	case WM_STORAGE_NODE_TYPE_ANY:
		ret = SLIM_E_OK;
		break;
	case WM_STORAGE_NODE_TYPE_DIR:
		bret = TNodeFSNode_IsFolder((TNodeFSNode)in_node);
		if (bret == slim_false) {
			ret = SLIM_E_NOTFOUND;
		} else {
			ret = SLIM_E_OK;
		}
		break;
	case WM_STORAGE_NODE_TYPE_APP:
		bret = TNodeFSNode_IsApp((TNodeFSNode)in_node);
		if (bret == slim_false) {
			ret = SLIM_E_NOTFOUND;
		} else {
			ret = SLIM_E_OK;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	return ret;
}

/**
 * @brief Gets the nodeID
 *
 * @param[in] self    Instance of TWMStorage
 * @param[in] in_node node
 *
 * @return nodeID
 */
WM_API slim_int
TWMStorage_NodeID(TWMStorage self, TWMStorageNode in_node)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node);
	
	return TNodeFSNode_ID((TNodeFSNode)in_node);
}

static slim_int
TWMStorage_SerializeAppData(TWMStorage self, slim_int in_file_type, TWMAppData in_app_data)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_app_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_APPMAD));
	
	iself = TWMStorage_Lock(self);
	
	iself->fProgressState.fDataSize = TWMAppData_Serialize(in_app_data, in_file_type, slim_nil, 0);
	if (iself->fProgressState.fDataSize < 0) {
		ret = iself->fProgressState.fDataSize;
		WM_DP(("[storage] ERR: [TWMMMIDPStorage_SerializeAppData] TWMAppData_Serialize Error[%d]", ret));
		goto bailout_0;
	}
	if (iself->fProgressState.fDataSize == 0) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	iself->fProgressState.fDataBuff = wm_memory_alloc(iself->fProgressState.fDataSize);
	if (iself->fProgressState.fDataBuff == slim_nil) {
		WM_DP(("[storage] ERR: [TWMMMIDPStorage_SerializeAppData] No memory(wm_memory_alloc) size[%d]", iself->fProgressState.fDataSize));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TWMAppData_Serialize(in_app_data, in_file_type, iself->fProgressState.fDataBuff, iself->fProgressState.fDataSize);
	if (ret < 0) {
			WM_DP(("[storage] ERR: [TWMMMIDPStorage_SerializeAppData] TWMAppData_Serialize Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(ret == iself->fProgressState.fDataSize);
	ret = SLIM_E_OK;
	goto bailout_0;
bailout_1:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}


static TFSFile
TWMStorage_CreateFileInstanceAppCommon(TWMStorage self)
{
	iTWMStorage *iself;
	TWMFileInstanceParam param;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	
	param.fType = WM_STORAGE_ITYPE_FILE_APPCOM;
	param.fFileName = WM_STORAGE_FNAME_APPCOM;
	param.fTran = iself->fProgressState.fTran;
	param.fCsum = iself->fProgressState.fCsum;	
	param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
	
	TWMStorage_Unlock(self);
	return TWMStorage_CreateFileInstance(self, &param);
	
}
static slim_int
TWMStorage_SerializeAppCommonInfoData(TWMStorage self)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TWMStorage_Lock(self);
	
	iself->fProgressState.fDataSize = WMAppCommonInfo_SerializeSize(&iself->fAppCommonInfo);
	if (iself->fProgressState.fDataSize < 0) {
		ret = iself->fProgressState.fDataSize;
		WM_DP(("[storage] ERR: [TWMStorage_SerializeAppCommonInfoData] WMAppCommonInfo_SerializeSize Error[%d]", ret));
		goto bailout_0;
	}
	if (iself->fProgressState.fDataSize == 0) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	iself->fProgressState.fDataBuff = wm_memory_alloc(iself->fProgressState.fDataSize);
	if (iself->fProgressState.fDataBuff == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_SerializeAppCommonInfoData] No memory(wm_memory_alloc) size[%d]", iself->fProgressState.fDataSize));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = WMAppCommonInfo_Serialize(&iself->fAppCommonInfo, iself->fProgressState.fDataBuff, iself->fProgressState.fDataSize,iself->fNextSerialID);
	if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SerializeAppCommonInfoData] WMAppCommonInfo_Serialize Error[%d]", ret));
		goto bailout_1;
	}
	ret = SLIM_E_OK;
	goto bailout_0;
bailout_1:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}
WM_PROTECTED slim_int
TWMStorage_SaveAppCommonInfoData(TWMStorage self)
{

	iTWMStorage *iself;
	slim_int saved_size;
	slim_int ret = SLIM_E_OK;
	slim_byte *offset;
	
	iself = TWMStorage_Lock(self);
	switch (iself->fProgressState.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		iself->fProgressState.fTran = TWMStorage_CreateTransaction(self, &iself->fProgressState.fLockF, &iself->fProgressState.fLockB);
		if (iself->fProgressState.fTran == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] No memory(TWMStorage_CreateTransaction)"));
			ret = SLIM_E_NOMEM;
			goto bailout_1;
		}
		
		iself->fProgressState.fFile = TWMStorage_CreateFileInstanceAppCommon(self);
		if (iself->fProgressState.fFile == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] No memory(TWMStorage_CreateFileInstanceOfAppData)"));
			ret = SLIM_E_NOMEM;
			goto bailout_2;
		}
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		
		ret = TWMStorage_SerializeAppCommonInfoData(self);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TWMStorage_SerializeAppData Error[%d]", ret));
			goto bailout_3;
		}
		ret = TFSTransaction_Begin(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSTransaction_Begin Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_4;
		}
		if (iself->fProgressState.fDataSize == 0) {
			iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		ret = TFSFile_Open(iself->fProgressState.fFile, FS_OPENMODE_WRITE, &iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSFile_Open Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_5;
		}
		SLIM_ASSERT(iself->fProgressState.fStream);
		iself->fProgressState.fDataOffset = 0;
		iself->fProgressState.fState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		offset = iself->fProgressState.fDataBuff + iself->fProgressState.fDataOffset;
		saved_size = TFSStream_Write(iself->fProgressState.fStream, offset, iself->fProgressState.fDataSize - iself->fProgressState.fDataOffset);
		if (saved_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		if (saved_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSStream_Write Error[%d]", saved_size));
			ret = wmutil_ErrorConvertFromAMSFS(saved_size);
			goto bailout_7;
		}
		iself->fProgressState.fDataOffset += saved_size;
		if (iself->fProgressState.fDataOffset < iself->fProgressState.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		SLIM_ASSERT(iself->fProgressState.fDataOffset == iself->fProgressState.fDataSize);
		ret = TFSStream_Close(iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSStream_Close Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_6;
		}
		TFSStream_Delete(iself->fProgressState.fStream);
		wm_memory_free(iself->fProgressState.fDataBuff);
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		
		ret = TFSTransaction_Commit(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSTransaction_Commit Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_4;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	goto bailout_4;
bailout_7:
	(void)TFSStream_Close(iself->fProgressState.fStream);
bailout_6:
	TFSStream_Delete(iself->fProgressState.fStream);
bailout_5:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_4:
	TFSTransaction_Rollback(iself->fProgressState.fTran);
bailout_3:
	TFSFile_Delete(iself->fProgressState.fFile);

bailout_2:
	TFSTransaction_Delete(iself->fProgressState.fTran);
	TFSFile_Delete(iself->fProgressState.fLockF);
	TFSFile_Delete(iself->fProgressState.fLockB);
	iself->fProgressState.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_1:
	TWMStorage_Unlock(self);
	return ret;
}

/**
 * @brief Save of TWMAppData
 *
 * @param[in] self         Instance of TWMStorage
 * @param[in] in_app_data  Instance of TWMAppData
 * @Param[in] in_node      Node
 * @param[in] in_file_type File type of a save object
 *
 * @return SLIM_E_OK              Save succeeded
 * @return SLIM_E_WOULDBLOCK      If need to call it once again
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_WM_E_FILEIO File I/O error
 */
WM_PROTECTED slim_int
TWMStorage_SaveAppData(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type)
{
	iTWMStorage *iself;
	slim_int saved_size;
	slim_int ret = SLIM_E_OK;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_app_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_APPMAD));
	
	iself = TWMStorage_Lock(self);
	switch (iself->fProgressState.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		iself->fProgressState.fTran = TWMStorage_CreateTransaction(self, &iself->fProgressState.fLockF, &iself->fProgressState.fLockB);
		if (iself->fProgressState.fTran == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] No memory(TWMStorage_CreateTransaction)"));
			ret = SLIM_E_NOMEM;
			goto bailout_1;
		}
		if (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) {
			iself->fProgressState.fCsum = TWMStorage_CreateExtChecksum(self, iself->fProgressState.fTran);
			if (iself->fProgressState.fCsum == slim_nil) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] No memory(TWMStorage_CreateExtChecksum)"));
				ret = SLIM_E_NOMEM;
				goto bailout_2;
			}
		}
		iself->fProgressState.fFile = TWMStorage_CreateFileInstanceOfAppData(self, in_file_type, in_app_data);
		if (iself->fProgressState.fFile == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] No memory(TWMStorage_CreateFileInstanceOfAppData)"));
			ret = SLIM_E_NOMEM;
			goto bailout_3;
		}
		if (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) {
			ret = TFSTransaction_ReadBegin(iself->fProgressState.fTran);
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSTransaction_ReadBegin Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_4;
			}
		}
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		if (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) {
			ret = TFSExtChecksum_Load(iself->fProgressState.fCsum);
			if (ret == SLIM_E_WOULDBLOCK) {
				goto bailout_1;
			}
			if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSExtChecksum_Load Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_4;
			}
		}
		ret = TWMStorage_SerializeAppData(self, in_file_type, in_app_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TWMStorage_SerializeAppData Error[%d]", ret));
			goto bailout_4;
		}
		ret = TFSTransaction_Begin(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSTransaction_Begin Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_6;
		}
		if (iself->fProgressState.fDataSize == 0) {
			iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		ret = TFSFile_Open(iself->fProgressState.fFile, FS_OPENMODE_WRITE, &iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSFile_Open Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_6;
		}
		SLIM_ASSERT(iself->fProgressState.fStream);
		iself->fProgressState.fDataOffset = 0;
		iself->fProgressState.fState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		offset = iself->fProgressState.fDataBuff + iself->fProgressState.fDataOffset;
		saved_size = TFSStream_Write(iself->fProgressState.fStream, offset, iself->fProgressState.fDataSize - iself->fProgressState.fDataOffset);
		if (saved_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		if (saved_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSStream_Write Error[%d]", saved_size));
			ret = wmutil_ErrorConvertFromAMSFS(saved_size);
			goto bailout_8;
		}
		iself->fProgressState.fDataOffset += saved_size;
		if (iself->fProgressState.fDataOffset < iself->fProgressState.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		SLIM_ASSERT(iself->fProgressState.fDataOffset == iself->fProgressState.fDataSize);
		ret = TFSStream_Close(iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSStream_Close Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_7;
		}
		TFSStream_Delete(iself->fProgressState.fStream);
		wm_memory_free(iself->fProgressState.fDataBuff);
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		if (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) {
			ret = TFSExtChecksum_Save(iself->fProgressState.fCsum);
			if (ret == SLIM_E_WOULDBLOCK) {
				goto bailout_1;
			}
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSExtChecksum_Save Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_5;
			}
		}
		ret = TFSTransaction_Commit(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveAppData] TFSTransaction_Commit Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_5;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	goto bailout_4;
bailout_8:
	(void)TFSStream_Close(iself->fProgressState.fStream);
bailout_7:
	TFSStream_Delete(iself->fProgressState.fStream);
bailout_6:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_5:
	TFSTransaction_Rollback(iself->fProgressState.fTran);
bailout_4:
	TFSFile_Delete(iself->fProgressState.fFile);
bailout_3:
	if (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR) {
		TFSExtChecksum_Delete(iself->fProgressState.fCsum);
	}
bailout_2:
	TFSTransaction_Delete(iself->fProgressState.fTran);
	TFSFile_Delete(iself->fProgressState.fLockF);
	TFSFile_Delete(iself->fProgressState.fLockB);
	iself->fProgressState.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_1:
	TWMStorage_Unlock(self);
	return ret;
}

/**
 * @brief Load of MIDlets
 *
 * @param[in]  self           Instance of TWMStorage
 * @param[in]  in_app_data    Instance of TWMAppData
 * @param[in]  in_file_type   File type of a load object
 * @param[out] out_buffer     Storage domain of the data which I loaded
 * @param[in]  in_buffer_size Size of out_buffer
 *
 * @return SLIM_E_OK              Save succeeded
 * @return SLIM_E_WOULDBLOCK      If need to call it once again
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_WM_E_FILEIO File I/O error
 */
WM_PROTECTED slim_int
TWMStorage_LoadAppData(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type, slim_byte *out_buffer, slim_int in_buffer_size)
{
	iTWMStorage *iself;
	slim_int ret;
	slim_int loaded_size;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_app_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_PACKAGE) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_WDF) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_APPUSR));
	SLIM_ASSERT(out_buffer);
	SLIM_ASSERT(in_buffer_size >= 0);
	
	iself = TWMStorage_Lock(self);
	switch (iself->fProgressState.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		iself->fProgressState.fTran = slim_nil;
		iself->fProgressState.fDataBuff = out_buffer;
		iself->fProgressState.fDataOffset = 0;
		iself->fProgressState.fDataSize = in_buffer_size;
		iself->fProgressState.fCsum = TWMStorage_CreateExtChecksum(self, iself->fProgressState.fTran);
		if (iself->fProgressState.fCsum == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadAppData] No memory(TWMStorage_CreateExtChecksum)"));
			ret = SLIM_E_NOMEM;
			goto bailout_1;
		}
		iself->fProgressState.fFile = TWMStorage_CreateFileInstanceOfAppData(self, in_file_type, in_app_data);
		if (iself->fProgressState.fFile == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadAppData] No memory(TWMStorage_CreateFileInstanceOfAppData)"));
			ret = SLIM_E_NOMEM;
			goto bailout_2;
		}
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		ret = TFSExtChecksum_Load(iself->fProgressState.fCsum);
		if (ret == SLIM_E_WOULDBLOCK) {
			goto bailout_1;
		}
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadAppData] TFSExtChecksum_Load Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_3;
		}
		ret = TFSFile_Open(iself->fProgressState.fFile, FS_OPENMODE_READ, &iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadAppData] TFSFile_Open Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_3;
		}
		SLIM_ASSERT(iself->fProgressState.fStream);
		iself->fProgressState.fState = WM_STORAGE_STATE_DATAFILE_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_LOADING:
		offset = iself->fProgressState.fDataBuff + iself->fProgressState.fDataOffset;
		loaded_size = TFSStream_Read(iself->fProgressState.fStream, offset, iself->fProgressState.fDataSize - iself->fProgressState.fDataOffset);
		if (loaded_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		if (loaded_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadAppData] TFSStream_Read Error[%d]", loaded_size));
			ret = wmutil_ErrorConvertFromAMSFS(loaded_size);
			goto bailout_4;
		}
		iself->fProgressState.fDataOffset += loaded_size;
		if (iself->fProgressState.fDataOffset < iself->fProgressState.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		SLIM_ASSERT(iself->fProgressState.fDataOffset == iself->fProgressState.fDataSize);
		break;
	default:
		SLIM_ASSERT(0);
	}
	ret = SLIM_E_OK;
bailout_4:
	(void)TFSStream_Close(iself->fProgressState.fStream);
	TFSStream_Delete(iself->fProgressState.fStream);
bailout_3:
	TFSFile_Delete(iself->fProgressState.fFile);
bailout_2:
	TFSExtChecksum_Delete(iself->fProgressState.fCsum);
	iself->fProgressState.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_1:
	TWMStorage_Unlock(self);
	return ret;
}

static TFSFile
TWMStorage_CreateFileInstanceOfAppData(TWMStorage self, slim_int in_file_type, TWMAppData in_app_data)
{
	iTWMStorage *iself;
	TWMFileInstanceParam param;
	slim_char fname[WM_STORAGE_FNAME_SIZE];
	slim_int node_id;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_app_data);
	slim_memset(&param, 0, sizeof(TWMFileInstanceParam));

	iself = TWMStorage_Lock(self);
	node_id = TWMAppData_NodeID(in_app_data);
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		param.fType = WM_STORAGE_ITYPE_FILE_PACKAGE;
		param.fFileName = WMStorage_NodeID2Name(fname, node_id, WM_STORAGE_EXTENSION_PACKAGE);
		param.fTran = iself->fProgressState.fTran;
		param.fCsum = iself->fProgressState.fCsum;
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		param.fType = WM_STORAGE_ITYPE_FILE_WDF;
		param.fFileName = WMStorage_NodeID2Name(fname, node_id, WM_STORAGE_EXTENSION_WDF);
		param.fTran = iself->fProgressState.fTran;
		param.fCsum = iself->fProgressState.fCsum;
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		param.fType = WM_STORAGE_ITYPE_FILE_APPUSR;
		param.fFileName = WMStorage_NodeID2Name(fname, node_id, WM_STORAGE_EXTENSION_APPUSR);
		param.fTran = iself->fProgressState.fTran;
		param.fCsum = iself->fProgressState.fCsum;
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		param.fType = WM_STORAGE_ITYPE_FILE_APPMAD;
		param.fFileName = WMStorage_NodeID2Name(fname, node_id, WM_STORAGE_EXTENSION_APPMAD);
		param.fTran = iself->fProgressState.fTran;
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	default:
		SLIM_ASSERT(0);
	}
	TWMStorage_Unlock(self);
	return TWMStorage_CreateFileInstance(self, &param);
	
}

/**
 * @brief Size of Files
 *
 * @param[in]  self           Instance of TWMStorage
 * @param[in]  in_app_data    Instance of TWMAppData
 * @param[in]  in_file_type   File type of a load object
 *
 * @return SLIM_E_OK              Save succeeded
 * @return SLIM_E_NOMEM           Memory shortage
 * @return SLIM_WM_E_FILEIO File I/O error
 */
WM_PROTECTED slim_int
TWMStorage_AppDataSize(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type)
{
	iTWMStorage *iself;
	slim_int node_id;
	TWMFileInstanceParam param;
	slim_char file_name[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_app_data != slim_nil);
	slim_memset(&param, 0, sizeof(TWMFileInstanceParam));
	
	iself = TWMStorage_Lock(self);
	
	iself->fProgressState.fTran = slim_nil;
	iself->fProgressState.fCsum = slim_nil;
	
	node_id = TWMAppData_NodeID(in_app_data);
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_PACKAGE);
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_WDF);
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		param.fFileName = WMStorage_NodeID2Name(file_name, node_id, WM_STORAGE_EXTENSION_APPUSR);
		param.fDirType = WM_STORAGE_DIRTYPE_USER;
		break;
	default:
		SLIM_ASSERT(0);
	}
	param.fType = WM_STORAGE_ITYPE_FILE;
	param.fTran = iself->fProgressState.fTran;
	param.fCsum = iself->fProgressState.fCsum;
	
	iself->fProgressState.fFile = TWMStorage_CreateFileInstance(self, &param);
	if (iself->fProgressState.fFile == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_AppDataSize] No memory(TWMStorage_CreateFileInstance)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TFSFile_Size(iself->fProgressState.fFile);
	if (ret < 0) {
		if (ret == SLIM_E_NOTFOUND) {
			WM_DP(("[storage] WRN: [TWMStorage_AppDataSize] file not found"));
		} else {
			WM_DP(("[storage] ERR: [TWMStorage_AppDataSize] TFSFile_Size Error[%d]", ret));
		}
		ret = wmutil_ErrorConvertFromAMSFS(ret);
	}
	TFSFile_Delete(iself->fProgressState.fFile);
	
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

static slim_int
TWMStorage_SerializeGlobalData(TWMStorage self, slim_int in_file_type, TWMGlobalData in_global_data)
{
	iTWMStorage *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_global_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ||
	            
	            (in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO));
	
	iself = TWMStorage_Lock(self);
	
	iself->fProgressState.fDataSize = TWMGlobalData_Serialize(in_global_data, in_file_type, slim_nil, 0);
	if (iself->fProgressState.fDataSize < 0) {
		WM_DP(("[storage] ERR: [TWMStorage_SerializeGlobalData] No memory(TWMGlobalData_Serialize)"));
		ret = iself->fProgressState.fDataSize;
		goto bailout_0;
	}
	if (iself->fProgressState.fDataSize == 0) {
		ret = SLIM_E_OK;
		goto bailout_0;
	}
	iself->fProgressState.fDataBuff = wm_memory_alloc(iself->fProgressState.fDataSize);
	if (iself->fProgressState.fDataBuff == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_SerializeGlobalData] No memory(wm_memory_alloc) size[%d]", iself->fProgressState.fDataSize));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TWMGlobalData_Serialize(in_global_data, in_file_type, iself->fProgressState.fDataBuff, iself->fProgressState.fDataSize);
	if (ret < 0) {
		WM_DP(("[storage] ERR: [TWMStorage_SerializeGlobalData] TWMGlobalData_Serialize Error[%d]", ret));
		goto bailout_1;
	}
	SLIM_ASSERT(ret == iself->fProgressState.fDataSize);
	ret = SLIM_E_OK;
	goto bailout_0;
bailout_1:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}
/**
 * @brief Save of TWMGlobalData
 *
 * @param[in] self           Instance of TWMStorage
 * @param[in] in_global_data Instance of TWMGlobalData
 * @param[in] in_file_type   File type of a save object
 *
 * @return SLIM_E_OK               Save succeeded
 * @return SLIM_E_WOULDBLOCK       If need to call it once again
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_PROTECTED slim_int
TWMStorage_SaveGlobalData(TWMStorage self, TWMGlobalData in_global_data, slim_int in_file_type)
{
	iTWMStorage *iself;
	slim_int ret = SLIM_E_OK;
	slim_int saved_size;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_global_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ||
	            
	            (in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO));
	
	iself = TWMStorage_Lock(self);
	switch (iself->fProgressState.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		iself->fProgressState.fTran = TWMStorage_CreateTransaction(self, &iself->fProgressState.fLockF, &iself->fProgressState.fLockB);
		if (iself->fProgressState.fTran == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] No memory(TWMStorage_CreateTransaction)"));
			ret = SLIM_E_NOMEM;
			goto bailout_1;
		}
		if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
			iself->fProgressState.fCsum = TWMStorage_CreateExtChecksum(self, iself->fProgressState.fTran);
			if (iself->fProgressState.fCsum == slim_nil) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] No memory(TWMStorage_CreateExtChecksum)"));
				ret = SLIM_E_NOMEM;
				goto bailout_2;
			}
		}
		iself->fProgressState.fFile = TWMStorage_CreateFileInstanceOfGlobalData(self, in_file_type);
		if (iself->fProgressState.fFile == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] No memory(TWMStorage_CreateFileInstanceOfGlobalData)"));
			ret = SLIM_E_NOMEM;
			goto bailout_3;
		}
		if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
			ret = TFSTransaction_ReadBegin(iself->fProgressState.fTran);
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSTransaction_ReadBegin Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_4;
			}
		}
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
			ret = TFSExtChecksum_Load(iself->fProgressState.fCsum);
			if (ret == SLIM_E_WOULDBLOCK) {
				goto bailout_1;
			}
			if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSExtChecksum_Load Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_4;
			}
		}
		ret = TWMStorage_SerializeGlobalData(self, in_file_type, in_global_data);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TWMStorage_SerializeGlobalData Error[%d]", ret));
			goto bailout_4;
		}
		ret = TFSTransaction_Begin(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSTransaction_Begin Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_6;
		}
		if (iself->fProgressState.fDataSize == 0) {
			iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		ret = TFSFile_Open(iself->fProgressState.fFile, FS_OPENMODE_WRITE, &iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSFile_Open Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_6;
		}
		SLIM_ASSERT(iself->fProgressState.fStream);
		iself->fProgressState.fDataOffset = 0;
		iself->fProgressState.fState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		offset = iself->fProgressState.fDataBuff + iself->fProgressState.fDataOffset;
		saved_size = TFSStream_Write(iself->fProgressState.fStream, offset, iself->fProgressState.fDataSize - iself->fProgressState.fDataOffset);
		if (saved_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		if (saved_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSStream_Write Error[%d]", saved_size));
			ret = wmutil_ErrorConvertFromAMSFS(saved_size);
			goto bailout_8;
		}
		iself->fProgressState.fDataOffset += saved_size;
		if (iself->fProgressState.fDataOffset < iself->fProgressState.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_1;
		}
		SLIM_ASSERT(iself->fProgressState.fDataOffset == iself->fProgressState.fDataSize);
		ret = TFSStream_Close(iself->fProgressState.fStream);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSStream_Close Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_7;
		}
		TFSStream_Delete(iself->fProgressState.fStream);
		wm_memory_free(iself->fProgressState.fDataBuff);
		iself->fProgressState.fState = WM_STORAGE_STATE_EXTCHECKSUM_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_SAVING:
		if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
			ret = TFSExtChecksum_Save(iself->fProgressState.fCsum);
			if (ret == SLIM_E_WOULDBLOCK) {
				goto bailout_1;
			}
			if (ret != SLIM_E_OK) {
				WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSExtChecksum_Save Error[%d]", ret));
				ret = wmutil_ErrorConvertFromAMSFS(ret);
				goto bailout_5;
			}
		}
		ret = TFSTransaction_Commit(iself->fProgressState.fTran);
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_SaveGlobalData] TFSTransaction_Commit Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_5;
		}
		break;
	default:
		SLIM_ASSERT(0);
	}
	goto bailout_4;
bailout_8:
	(void)TFSStream_Close(iself->fProgressState.fStream);
bailout_7:
	TFSStream_Delete(iself->fProgressState.fStream);
bailout_6:
	wm_memory_free(iself->fProgressState.fDataBuff);
bailout_5:
	TFSTransaction_Rollback(iself->fProgressState.fTran);
bailout_4:
	TFSFile_Delete(iself->fProgressState.fFile);
bailout_3:
	if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
		TFSExtChecksum_Delete(iself->fProgressState.fCsum);
	}
bailout_2:
	TFSTransaction_Delete(iself->fProgressState.fTran);
	TFSFile_Delete(iself->fProgressState.fLockF);
	TFSFile_Delete(iself->fProgressState.fLockB);
	iself->fProgressState.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_1:
	TWMStorage_Unlock(self);
	return ret;
}
/**
 * @brief Load of TWMGlobalData
 *
 * @param[in]  self           Instance of TWMStorage
 * @param[out] in_global_data Instance of TWMGlobalData
 * @param[in]  in_file_type   File type of a save object
 *
 * @return SLIM_E_OK               Save succeeded
 * @return SLIM_E_NOTFOUND         Global data not found
 * @return SLIM_E_NOMEM            Memory shortage
 * @return SLIM_WM_E_FILEIO  File I/O error
 */
WM_PROTECTED slim_int
TWMStorage_LoadGlobalData(TWMStorage self, TWMGlobalData out_global_data, slim_int in_file_type)
{
	iTWMStorage *iself;
	slim_int ret;
	slim_int loaded_size;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_global_data);
	SLIM_ASSERT((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_CUSTOM) ||
	            (in_file_type == WM_STORAGE_FILE_TYPE_PREF_INFO));
	
	iself = TWMStorage_Lock(self);
	iself->fProgressState.fTran = slim_nil;
	
	if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
		iself->fProgressState.fCsum = TWMStorage_CreateExtChecksum(self, iself->fProgressState.fTran);
		if (iself->fProgressState.fCsum == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] No memory(TWMStorage_CreateExtChecksum)"));
			ret = SLIM_E_NOMEM;
			goto bailout_0;
		}
	}
	
	iself->fProgressState.fFile = TWMStorage_CreateFileInstanceOfGlobalData(self, in_file_type);
	if (iself->fProgressState.fFile == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] No memory(TWMStorage_CreateFileInstanceOfGlobalData)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	if (in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR ) {
		do {
			ret = TFSExtChecksum_Load(iself->fProgressState.fCsum);
		} while (ret == SLIM_E_WOULDBLOCK);
		if (ret != SLIM_E_OK) {
			if (ret != SLIM_E_NOTFOUND) {
				WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] TFSExtChecksum_Load Error[%d]", ret));
			}
			ret = wmutil_ErrorConvertFromAMSFS(ret);
			goto bailout_2;
		}
	}
	
	iself->fProgressState.fDataSize = WMStorage_FileBufAlloc(iself->fProgressState.fFile, &iself->fProgressState.fDataBuff);
	if (iself->fProgressState.fDataSize < 0) {
		ret = iself->fProgressState.fDataSize;
		if (ret == SLIM_E_NOTFOUND) {
			WM_DP(("[storage] INFO: [TWMStorage_LoadGlobalData] WMStorage_FileBufAlloc returned SLIM_E_NOTFOUND"));
		} else {
			WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] WMStorage_FileBufAlloc Error[%d]", ret));
		}
		goto bailout_2;
	}
	if (iself->fProgressState.fDataSize == 0) {
		ret = SLIM_E_OK;
		goto bailout_2;
	}
	iself->fProgressState.fDataOffset = 0;
	
	ret = TFSFile_Open(iself->fProgressState.fFile, FS_OPENMODE_READ, &iself->fProgressState.fStream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] TFSFile_Open Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_3;
	}
	SLIM_ASSERT(iself->fProgressState.fStream);
	
	do {
		offset = iself->fProgressState.fDataBuff + iself->fProgressState.fDataOffset;
		loaded_size = TFSStream_Read(iself->fProgressState.fStream, offset, iself->fProgressState.fDataSize - iself->fProgressState.fDataOffset);
		if (loaded_size < 0 && loaded_size != SLIM_E_WOULDBLOCK) {
			WM_DP(("[storage] ERR: [TWMStorage_LoadGlobalData] TFSStream_Read Error[%d]", ret));
			ret = wmutil_ErrorConvertFromAMSFS(loaded_size);
			goto bailout_4;
		}
		if (loaded_size > 0) {
			iself->fProgressState.fDataOffset += loaded_size;
		}
	} while (iself->fProgressState.fDataOffset < iself->fProgressState.fDataSize);
	SLIM_ASSERT(iself->fProgressState.fDataOffset == iself->fProgressState.fDataSize);
	(void)TFSStream_Close(iself->fProgressState.fStream);
	TFSStream_Delete(iself->fProgressState.fStream);
	
	ret = TWMGlobalData_Deserialize(out_global_data, in_file_type, iself->fProgressState.fDataBuff, iself->fProgressState.fDataSize);
	goto bailout_3;
bailout_4:
	(void)TFSStream_Close(iself->fProgressState.fStream);
	TFSStream_Delete(iself->fProgressState.fStream);
bailout_3:
	if (iself->fProgressState.fDataBuff != slim_nil) {
		wm_memory_free(iself->fProgressState.fDataBuff);
	}
bailout_2:
	TFSFile_Delete(iself->fProgressState.fFile);
bailout_1:
	if ((in_file_type == WM_STORAGE_FILE_TYPE_GLOUSR) ) {
		TFSExtChecksum_Delete(iself->fProgressState.fCsum);
	}
bailout_0:
	TWMStorage_Unlock(self);
	return ret;
}

static TFSFile
TWMStorage_CreateFileInstanceOfGlobalData(TWMStorage self, slim_int in_file_type)
{
	iTWMStorage *iself;
	TWMFileInstanceParam param;

	SLIM_ASSERT(self);
	slim_memset(&param, 0, sizeof(TWMFileInstanceParam));

	iself = TWMStorage_Lock(self);
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		param.fType = WM_STORAGE_ITYPE_FILE_GLOUSR;
		param.fFileName = WM_STORAGE_FNAME_GLOUSR;
		param.fTran = iself->fProgressState.fTran;
		param.fCsum = iself->fProgressState.fCsum;
		param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		param.fType = WM_STORAGE_ITYPE_FILE_CUSTOM;
		param.fFileName = WM_STORAGE_FNAME_CUSTOM;
		param.fTran = iself->fProgressState.fTran;
		param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		param.fType = WM_STORAGE_ITYPE_FILE_PREF_INFO;
		param.fFileName = WM_STORAGE_FNAME_PREF_INFO;
		param.fTran = iself->fProgressState.fTran;
		param.fDirType = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	default:
		SLIM_ASSERT(0);
	}
	TWMStorage_Unlock(self);
	return TWMStorage_CreateFileInstance(self, &param);
}


/**
 * @brief Creates Pref cookie
 *
 * @param[in]  self       Instance of TWMStorage
 * @param[in]  in_node_id NodeID
 * @param[out] out_cookie Cookie
 *
 * @return SLIM_E_OK    Processing success
 * @return SLIM_E_INVAL Node is incorrect
 * @return SLIM_E_NOMEM Memory shortage
 */
WM_PROTECTED slim_int
TWMStorage_CreatePreference(TWMStorage self, slim_int in_node_id, TWMStoragePrefCookie **out_cookie)
{
	TWMStoragePrefCookie *rms_cookie;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(out_cookie);
	
	*out_cookie = slim_nil;
	
	if (in_node_id <= 0) {
		return SLIM_E_INVAL;
	}
	
	rms_cookie = wm_memory_alloc(sizeof(TWMStoragePrefCookie));
	if (rms_cookie == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_CreatePreference] No memory(wm_memory_alloc) size[%d]", sizeof(TWMStoragePrefCookie)));
		return SLIM_E_NOMEM;
	}
	
	rms_cookie->fNodeID = in_node_id;
	rms_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;
	rms_cookie->fAccessMode = WM_STORAGE_EDIT_TYPE_NEUTRAL;
	
	*out_cookie = rms_cookie;
	
	return SLIM_E_OK;
}



WM_PROTECTED slim_int
TWMStorage_RopenPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie)
{	
	iTWMStorage *iself;
	TWMFileInstanceParam param;
	slim_char file_name[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	
	iself = TWMStorage_Lock(self);
	if (iself->fPrefNodeID == 0) {
		iself->fPrefNodeID = inout_cookie->fNodeID;
	} else if (inout_cookie->fNodeID != iself->fPrefNodeID) {
		WM_DP(("[storage] ERR: [TWMStorage_RopenPref] Disagreement Pref"));
		TWMStorage_Unlock(self);
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	SLIM_ASSERT(inout_cookie->fNodeID == iself->fPrefNodeID);
	TWMStorage_Unlock(self);

	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE || inout_cookie->fStatus.fState != WM_STORAGE_STATE_NEUTRAL) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] Reading Pref"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}

	inout_cookie->fAccessMode = WM_STORAGE_EDIT_TYPE_LOAD;
	inout_cookie->fStatus.fDataOffset = 0;
	inout_cookie->fStatus.fTran = slim_nil;
	inout_cookie->fStatus.fCsum = TWMStorage_CreateExtChecksum(self, inout_cookie->fStatus.fTran);
	if (inout_cookie->fStatus.fCsum == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_RopenPref] No memory(TWMStorage_CreateExtChecksum)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	param.fType = WM_STORAGE_ITYPE_FILE_PREF_DATA;
	param.fFileName = WMStorage_NodeID2Name(file_name, inout_cookie->fNodeID, WM_STORAGE_EXTENSION_PREF_DATA);
	param.fTran = inout_cookie->fStatus.fTran;
	param.fCsum = inout_cookie->fStatus.fCsum;
	param.fDirType = WM_STORAGE_DIRTYPE_USER;
	inout_cookie->fStatus.fFile = TWMStorage_CreateFileInstance(self, &param);
	if (inout_cookie->fStatus.fFile == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_RopenPref] No memory(TWMStorage_CreateFileInstance)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}

	do {
		ret = TFSExtChecksum_Load(inout_cookie->fStatus.fCsum);
	} while (ret == SLIM_E_WOULDBLOCK);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_RopenPref] TFSExtChecksum_Load Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_2;
	}
	ret = TFSFile_Open(inout_cookie->fStatus.fFile, FS_OPENMODE_READ, &inout_cookie->fStatus.fStream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_RopenPref] TFSFile_Open Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_2;
	}
	SLIM_ASSERT(inout_cookie->fStatus.fStream);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_OPENED;

	return SLIM_E_OK;
		
bailout_2:
	TFSFile_Delete(inout_cookie->fStatus.fFile);
bailout_1:
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_0:
	return ret;
}


WM_PROTECTED slim_int
TWMStorage_WopenPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie)
{
	iTWMStorage *iself;
	TWMFileInstanceParam param;
	slim_char file_name[WM_STORAGE_FNAME_SIZE];
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	
	iself = TWMStorage_Lock(self);
	if (iself->fPrefNodeID == 0) {
		iself->fPrefNodeID = inout_cookie->fNodeID;
	} else if (inout_cookie->fNodeID != iself->fPrefNodeID) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] Disagreement Pref"));
		TWMStorage_Unlock(self);
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	SLIM_ASSERT(inout_cookie->fNodeID == iself->fPrefNodeID);
	TWMStorage_Unlock(self);
	
	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_LOAD || inout_cookie->fStatus.fState != WM_STORAGE_STATE_NEUTRAL) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] Reading Pref"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}

	inout_cookie->fAccessMode = WM_STORAGE_EDIT_TYPE_SAVE;
	inout_cookie->fStatus.fTran = TWMStorage_CreateTransaction(self, &inout_cookie->fStatus.fLockF, &inout_cookie->fStatus.fLockB);
	if (inout_cookie->fStatus.fTran == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] No memory(TWMStorage_CreateTransaction)"));
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	inout_cookie->fStatus.fCsum = TWMStorage_CreateExtChecksum(self, inout_cookie->fStatus.fTran);
	if (inout_cookie->fStatus.fCsum == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] No memory(TWMStorage_CreateExtChecksum)"));
		ret = SLIM_E_NOMEM;
		goto bailout_1;
	}
	param.fType = WM_STORAGE_ITYPE_FILE_PREF_DATA;
	param.fFileName = WMStorage_NodeID2Name(file_name, inout_cookie->fNodeID, WM_STORAGE_EXTENSION_PREF_DATA);
	param.fTran = inout_cookie->fStatus.fTran;
	param.fCsum = inout_cookie->fStatus.fCsum;
	param.fDirType = WM_STORAGE_DIRTYPE_USER;
	inout_cookie->fStatus.fFile = TWMStorage_CreateFileInstance(self, &param);
	if (inout_cookie->fStatus.fFile == slim_nil) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] No memory(TWMStorage_CreateFileInstance)"));
		ret = SLIM_E_NOMEM;
		goto bailout_2;
	}
	ret = TFSTransaction_ReadBegin(inout_cookie->fStatus.fTran);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] TFSTransaction_ReadBegin Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_3;
	}
	ret = TFSFile_Size(inout_cookie->fStatus.fFile);
	if (ret < 0) {
		WM_DP(("[storage] ERR: [TWMStorage_WritePref] TFSFile_Size Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_3;
	}
	inout_cookie->fStatus.fOldDataSize = ret;
	inout_cookie->fStatus.fTotalDataSize = 0;
	inout_cookie->fStatus.fDataOffset = 0;
	
	do {
		ret = TFSExtChecksum_Load(inout_cookie->fStatus.fCsum);
	} while (ret == SLIM_E_WOULDBLOCK);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] TFSExtChecksum_Load Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_4;
	}
	
	ret = TFSTransaction_Begin(inout_cookie->fStatus.fTran);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] TFSTransaction_Begin Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_4;
	}
	ret = TFSFile_Open(inout_cookie->fStatus.fFile, FS_OPENMODE_WRITE, &inout_cookie->fStatus.fStream);
	if (ret != SLIM_E_OK) {
		WM_DP(("[storage] ERR: [TWMStorage_WopenPref] TFSFile_Open Error[%d]", ret));
		ret = wmutil_ErrorConvertFromAMSFS(ret);
		goto bailout_5;
	}
	SLIM_ASSERT(inout_cookie->fStatus.fStream);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_OPENED;

	return SLIM_E_OK;	

bailout_5:
	TFSTransaction_Rollback(inout_cookie->fStatus.fTran);
bailout_4:
bailout_3:
	TFSFile_Delete(inout_cookie->fStatus.fFile);
bailout_2:
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
bailout_1:
	TFSTransaction_Delete(inout_cookie->fStatus.fTran);
	TFSFile_Delete(inout_cookie->fStatus.fLockF);
	TFSFile_Delete(inout_cookie->fStatus.fLockB);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_0:
	return ret;
}

WM_PROTECTED slim_int
TWMStorage_ReadPref(TWMStorage self, slim_byte *out_data, slim_int in_data_size, TWMStoragePrefCookie *inout_cookie)
{
	iTWMStorage *iself;
	slim_int loaded_size;
	slim_int ret;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	SLIM_ASSERT(in_data_size >= 0);
	
	iself = TWMStorage_Lock(self);
	if (iself->fPrefNodeID == 0) {
		iself->fPrefNodeID = inout_cookie->fNodeID;
	} else if (inout_cookie->fNodeID != iself->fPrefNodeID) {
		WM_DP(("[storage] ERR: [TWMStorage_ReadPref] Disagreement Pref"));
		TWMStorage_Unlock(self);
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	SLIM_ASSERT(inout_cookie->fNodeID == iself->fPrefNodeID);
	TWMStorage_Unlock(self);
	
	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE) {
		WM_DP(("[storage] ERR: [TWMStorage_ReadPref] Writing Pref"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	switch (inout_cookie->fStatus.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	case WM_STORAGE_STATE_DATAFILE_OPENED:
		inout_cookie->fStatus.fDataSize = in_data_size;
		inout_cookie->fStatus.fDataBuff = out_data;
		inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_LOADING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_LOADING:
		offset = inout_cookie->fStatus.fDataBuff + inout_cookie->fStatus.fDataOffset;
		loaded_size = TFSStream_Read(inout_cookie->fStatus.fStream, offset, inout_cookie->fStatus.fDataSize - inout_cookie->fStatus.fDataOffset);
		if (loaded_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_0;
		}
		if (loaded_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_ReadPref] TFSStream_Read Error[%d]", loaded_size));
			ret = wmutil_ErrorConvertFromAMSFS(loaded_size);
			goto bailout_1;
		}
		if (loaded_size == 0) {
			ret = SLIM_E_EOF;
			goto bailout_1;
		}
		inout_cookie->fStatus.fDataOffset += loaded_size;
		if (inout_cookie->fStatus.fDataOffset < inout_cookie->fStatus.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_0;
		}
		SLIM_ASSERT(inout_cookie->fStatus.fDataOffset == inout_cookie->fStatus.fDataSize);
		inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_OPENED;
		inout_cookie->fStatus.fDataOffset = 0;
		break;
	default:
		SLIM_ASSERT(0);
	}
	
	return SLIM_E_OK;
	
bailout_1:
	(void)TFSStream_Close(inout_cookie->fStatus.fStream);
	TFSStream_Delete(inout_cookie->fStatus.fStream);
	TFSFile_Delete(inout_cookie->fStatus.fFile);
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_0:
	return ret;
}

WM_PROTECTED slim_int
TWMStorage_WritePref(TWMStorage self, slim_byte *in_data, slim_int in_data_size, TWMStoragePrefCookie *inout_cookie)
{
	iTWMStorage *iself;
	slim_int saved_size;
	slim_int ret;
	slim_byte *offset;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	SLIM_ASSERT(in_data_size >= 0);
	
	iself = TWMStorage_Lock(self);
	if (iself->fPrefNodeID == 0) {
		iself->fPrefNodeID = inout_cookie->fNodeID;
	} else if (inout_cookie->fNodeID != iself->fPrefNodeID) {
		WM_DP(("[storage] ERR: [TWMStorage_WritePref] Disagreement Pref"));
		TWMStorage_Unlock(self);
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	SLIM_ASSERT(inout_cookie->fNodeID == iself->fPrefNodeID);
	TWMStorage_Unlock(self);
	
	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_LOAD) {
		WM_DP(("[storage] ERR: [TWMStorage_WritePref] Reading Pref"));
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	}
	switch (inout_cookie->fStatus.fState) {
	case WM_STORAGE_STATE_NEUTRAL:
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_EXTCHECKSUM_LOADING:
		ret = SLIM_WM_E_ILLEGAL_STATE;
		goto bailout_0;
	case WM_STORAGE_STATE_DATAFILE_OPENED:
		inout_cookie->fStatus.fTotalDataSize += in_data_size;
		inout_cookie->fStatus.fDataSize = in_data_size;
		inout_cookie->fStatus.fDataBuff = wm_memory_zeroalloc(inout_cookie->fStatus.fDataSize);
		if (inout_cookie->fStatus.fDataBuff == slim_nil) {
			WM_DP(("[storage] ERR: [TWMStorage_WritePref] No memory(wm_memory_zeroalloc) size[%d]", inout_cookie->fStatus.fDataSize));
			ret = SLIM_E_NOMEM;
			goto bailout_3;
		}
		slim_memcpy(inout_cookie->fStatus.fDataBuff, in_data, in_data_size);
		inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_SAVING;
		/* FALLTHROUGH */
	case WM_STORAGE_STATE_DATAFILE_SAVING:
		offset = inout_cookie->fStatus.fDataBuff + inout_cookie->fStatus.fDataOffset;
		saved_size = TFSStream_Write(inout_cookie->fStatus.fStream, offset, inout_cookie->fStatus.fDataSize - inout_cookie->fStatus.fDataOffset);
		if (saved_size == SLIM_E_WOULDBLOCK) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_0;
		}
		if (saved_size < 0) {
			WM_DP(("[storage] ERR: [TWMStorage_WritePref] TFSStream_Write Error[%d]", saved_size));
			ret = wmutil_ErrorConvertFromAMSFS(saved_size);
			goto bailout_7;
		}
		inout_cookie->fStatus.fDataOffset += saved_size;
		if (inout_cookie->fStatus.fDataOffset < inout_cookie->fStatus.fDataSize) {
			ret = SLIM_E_WOULDBLOCK;
			goto bailout_0;
		}
		SLIM_ASSERT(inout_cookie->fStatus.fDataOffset == inout_cookie->fStatus.fDataSize);
		inout_cookie->fStatus.fState = WM_STORAGE_STATE_DATAFILE_OPENED;
		inout_cookie->fStatus.fDataOffset = 0;
		wm_memory_free(inout_cookie->fStatus.fDataBuff);
		break;
	default:
		SLIM_ASSERT(0);
	}
	return SLIM_E_OK;
	
bailout_7:
	(void)TFSStream_Close(inout_cookie->fStatus.fStream);
	TFSStream_Delete(inout_cookie->fStatus.fStream);
	TFSTransaction_Rollback(inout_cookie->fStatus.fTran);
	wm_memory_free(inout_cookie->fStatus.fDataBuff);
bailout_3:
	TFSFile_Delete(inout_cookie->fStatus.fFile);
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
	TFSTransaction_Delete(inout_cookie->fStatus.fTran);
	TFSFile_Delete(inout_cookie->fStatus.fLockF);
	TFSFile_Delete(inout_cookie->fStatus.fLockB);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;
bailout_0:
	return ret;
}

WM_PROTECTED slim_int
TWMStorage_ClosePref(TWMStorage self, TWMStoragePrefCookie *inout_cookie)
{
	slim_int ret = SLIM_E_OK;
	slim_int padding_size;
	slim_byte *padding;
	TWMGlobalData global_data;

	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	
	if (inout_cookie->fStatus.fState == WM_STORAGE_STATE_NEUTRAL) {
		return SLIM_E_OK;
	}
	
	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE) {
		padding_size = inout_cookie->fStatus.fOldDataSize - inout_cookie->fStatus.fTotalDataSize;
		if (padding_size > 0) {
			padding = wm_memory_zeroalloc(padding_size);
			do {
				ret = TFSStream_Write(inout_cookie->fStatus.fStream, padding, padding_size);
			} while (ret == SLIM_E_WOULDBLOCK);
			wm_memory_free(padding);
			if (ret < 0) {
				(void)TWMStorage_RollbackPref(self, inout_cookie);
				return ret;
			}
		}
	}
	
	(void)TFSStream_Close(inout_cookie->fStatus.fStream);
	TFSStream_Delete(inout_cookie->fStatus.fStream);

	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE) {
		do {
			ret = TFSExtChecksum_Save(inout_cookie->fStatus.fCsum);
		} while (ret == SLIM_E_WOULDBLOCK);
		if (ret == SLIM_E_OK) {
			ret = TFSTransaction_Commit(inout_cookie->fStatus.fTran);
		}
		if (ret == SLIM_E_OK) {
			do {
				ret = TWMStorage_GlobalData(self, &global_data);
				if (ret != SLIM_E_OK) {
					WM_DP(("[storage] ERR: [TWMStorage_ClosePref] TWMStorage_GlobalData[%d]", ret));
					break;
				}
				ret = TWMStorage_SaveGlobalData(self, global_data, WM_STORAGE_FILE_TYPE_PREF_INFO);
			} while (ret == SLIM_E_WOULDBLOCK);
		}	
		if (ret != SLIM_E_OK) {
			WM_DP(("[storage] ERR: [TWMStorage_ClosePref] TFSExtChecksum_Save, TFSTransaction_Commit or TWMStorage_SaveGlobalDataError[%d]", ret));
			TFSTransaction_Rollback(inout_cookie->fStatus.fTran);
		}
	}

	TFSFile_Delete(inout_cookie->fStatus.fFile);
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE) {	
		TFSTransaction_Delete(inout_cookie->fStatus.fTran);
		TFSFile_Delete(inout_cookie->fStatus.fLockF);
		TFSFile_Delete(inout_cookie->fStatus.fLockB);
	}
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;

	return ret;
}

WM_PROTECTED slim_int
TWMStorage_RollbackPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie)
{
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);

	if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_LOAD || inout_cookie->fStatus.fState == WM_STORAGE_STATE_NEUTRAL) {
		WM_DP(("[storage] ERR: [TWMStorage_RollbackPref] Reading Pref"));
		return SLIM_WM_E_ILLEGAL_STATE;
	}
		
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	
	(void)TFSStream_Close(inout_cookie->fStatus.fStream);
	TFSStream_Delete(inout_cookie->fStatus.fStream);
	ret = TFSTransaction_Rollback(inout_cookie->fStatus.fTran);
	TFSFile_Delete(inout_cookie->fStatus.fFile);
	TFSExtChecksum_Delete(inout_cookie->fStatus.fCsum);
	TFSTransaction_Delete(inout_cookie->fStatus.fTran);
	TFSFile_Delete(inout_cookie->fStatus.fLockF);
	TFSFile_Delete(inout_cookie->fStatus.fLockB);
	inout_cookie->fStatus.fState = WM_STORAGE_STATE_NEUTRAL;

	return ret;
}

WM_PROTECTED void
TWMStorage_DeletePreference(TWMStorage self, TWMStoragePrefCookie *inout_cookie)
{
	iTWMStorage *iself;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_cookie);
	
	if (inout_cookie->fStatus.fState != WM_STORAGE_STATE_NEUTRAL) {
		if (inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_LOAD) {
			TWMStorage_ClosePref(self, inout_cookie);
		} else {
			SLIM_ASSERT(inout_cookie->fAccessMode == WM_STORAGE_EDIT_TYPE_SAVE);
			TWMStorage_RollbackPref(self, inout_cookie);
		}
	}
	iself = TWMStorage_Lock(self);
	iself->fPrefNodeID = 0;
	TWMStorage_Unlock(self);
	wm_memory_free(inout_cookie);
	return;
}

/**
 * @brief A practice right or wrong check of TWMPref_SetBuff
 *
 * @param[in] self      Instance of TWMStorage
 * @param[in] in_cookie Cookie
 *
 * @return slim_false     It is unfeasible
 * @return Not slim_false It is feasible
 */
WM_PROTECTED slim_bool
TWMStorage_IsPrefStateNeutral(TWMStorage self, TWMStoragePrefCookie *in_cookie)
{
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_cookie);
	
	if (in_cookie->fStatus.fState == WM_STORAGE_STATE_NEUTRAL) {
		return slim_true;
	} else {
		return slim_false;
	}
}

static slim_int
TWMStorage_FileSize(TWMStorage self,slim_int in_node_id, slim_int in_file_type)
{
	slim_int ins_type = 0;
	slim_int ret=0;
	slim_int dir_type=0;
	slim_char *file_name = slim_nil;
	slim_char dummy[WM_STORAGE_FNAME_SIZE];
	TFSFile file;
	TWMFileInstanceParam param;
	
	switch (in_file_type) {
	case WM_STORAGE_FILE_TYPE_PACKAGE:
		ins_type = WM_STORAGE_ITYPE_FILE_PACKAGE;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PACKAGE);
		dir_type = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_WDF:
		ins_type = WM_STORAGE_ITYPE_FILE_WDF;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_WDF);
		dir_type = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_INFO:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_INFO;
		file_name = WM_STORAGE_FNAME_PREF_INFO;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_PREF_DATA:
		ins_type = WM_STORAGE_ITYPE_FILE_PREF_DATA;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_PREF_DATA);
		dir_type = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_TREE:
		ins_type = WM_STORAGE_ITYPE_FILE_TREE;
		file_name = WM_STORAGE_FNAME_TREE;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_FOLDER:
		ins_type = WM_STORAGE_ITYPE_FILE_FOLDER;
		file_name = WM_STORAGE_FNAME_NAME;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_APPCOM:
		ins_type = WM_STORAGE_ITYPE_FILE_APPCOM;
		file_name = WM_STORAGE_FNAME_APPCOM;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_APPMAD:
		ins_type = WM_STORAGE_ITYPE_FILE_APPMAD;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPMAD);
		dir_type = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_APPUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_APPUSR;
		file_name = NodeFS_ID2Name(dummy, in_node_id, WM_STORAGE_EXTENSION_APPUSR);
		dir_type = WM_STORAGE_DIRTYPE_USER;
		break;
	case WM_STORAGE_FILE_TYPE_GLOUSR:
		ins_type = WM_STORAGE_ITYPE_FILE_GLOUSR;
		file_name = WM_STORAGE_FNAME_GLOUSR;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_CUSTOM:
		ins_type = WM_STORAGE_ITYPE_FILE_CUSTOM;
		file_name = WM_STORAGE_FNAME_CUSTOM;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	case WM_STORAGE_FILE_TYPE_CHKSUM:
		ins_type = WM_STORAGE_ITYPE_FILE_CHKSUM;
		file_name = WM_STORAGE_FNAME_CSUM;
		dir_type = WM_STORAGE_DIRTYPE_SYSTEM;
		break;
	default:
		SLIM_ASSERT(0);
	}
	param.fCsum = slim_nil;
	param.fTran = slim_nil;
	param.fFileName = file_name;
	param.fType = ins_type;
	param.fDirType = dir_type;
	file = TWMStorage_CreateFileInstance(self, &param);
	if (file != slim_nil) {
		ret = TFSFile_Size(file);
		TFSFile_Delete(file);
	} else  {
		ret = SLIM_E_NOMEM;
	}
	
	return ret;
}
WM_API slim_int 
TWMStorage_FileCount(TWMStorage self)
{
	return SLIM_E_NOMEM;
}
WM_API slim_int 
TWMStorage_FileInfoList(TWMStorage self, TWMStorageFileInfo *out_list, slim_int in_list_len)
{
	return SLIM_E_OK;
}
/**
 * @brief Save of TWMStorage_UsedSize
 *
 * @param[in] self         Instance of TWMStorage
 * @return value > 0              total value of all widget in terminal
 * @return   0                 If there is no widget
 *  comment:  this function don't support folder, which only calculate widget size under root directory
 */
 
WM_API slim_int 
TWMStorage_UsedSize(TWMStorage self)
{
	TWMStorageNode wmstoragenode;
	TWMStorageNode currentnode;
	TWMStorageVisit in_visit;
	slim_int beginvisit_result = -1;
	slim_int file_len=0;
	slim_int total_len=0;
	slim_int node_id;
	
	SLIM_ASSERT(self);

	wmstoragenode=TWMStorage_RootDir(self);
	if (wmstoragenode == WM_STORAGE_INVALID_NODE) {
		goto bailout_0 ;
	}
			
	beginvisit_result = TWMStorage_BeginVisit(self, wmstoragenode, WM_STORAGE_NODE_TYPE_APP, &in_visit);
	if (beginvisit_result != SLIM_E_OK) {
		goto bailout_0 ;
	}

	currentnode = TWMStorage_VisitFirst(self, &in_visit);	
	while (currentnode != WM_STORAGE_INVALID_NODE) {
		node_id = TWMStorage_NodeID(self, currentnode);
		if (node_id < 0) {
			goto bailout_0 ;
		}
		file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_PACKAGE);
		if (file_len > 0) {
			total_len += file_len;
		}
		file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_WDF);
		if (file_len > 0) {
			total_len += file_len;
		}

		file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_PREF_DATA);
		if (file_len > 0) {
			total_len += file_len;
		}
		currentnode = TWMStorage_VisitNext(self, &in_visit);
	}
	
	TWMStorage_EndVisit(self, &in_visit);
	
bailout_0:	
	return total_len;
}

WM_API slim_int 
TWMStorage_PredictUsedSize(TWMStorage self, TWMAppData in_appdata, TWMStorageNode in_updatenode, slim_bool in_inherit_pref)
{
	slim_int file_len=0;
	slim_int old_len=0;
	slim_int app_len=0;
	slim_int total_len=0;
	slim_int node_id;
	slim_int wdf_len=0;
	slim_int package_len=0;
	slim_int used_len=0;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_appdata != slim_nil);
	
	/*used size of current all widget in terminal*/
	used_len = TWMStorage_UsedSize(self);
	
	/*calculate size of current appd data*/

	wdf_len = TWMAppData_WDF(in_appdata, slim_nil);
	if (wdf_len > 0) {
		app_len += wdf_len;
		TWMAppData_AttributeInteger(in_appdata, WM_TAG_WIDGET_PACKAGESIZE, &package_len);
	} else {
		package_len = TWMAppData_Package(in_appdata, slim_nil);
	}
	if (package_len > 0) {
		app_len += package_len;
	}
	app_len += WM_STORAGE_PREFERENCE_SIZE;
	total_len = app_len + used_len;
	
	/*calculate size app data saved according to in_updatenode*/
	if (in_updatenode == slim_nil) {
		goto bailout_0 ;
	}
	node_id = TWMStorage_NodeID(self, in_updatenode);
	if (node_id < 0) {
		goto bailout_0 ;
	}
	file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_PACKAGE);
	if (file_len > 0) {
		old_len += file_len;
	}
	file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_WDF);
	if (file_len > 0) {
		old_len += file_len;
	}
	file_len = TWMStorage_FileSize(self, node_id, WM_STORAGE_FILE_TYPE_PREF_DATA);
	if (file_len > 0) {
		old_len += file_len;
	}
	/*new version widget size reduce old version size*/
	total_len -=  old_len;

bailout_0:
	return total_len;
}


static slim_int
WMStorage_RecoverFile(slim_opaque in_context, TString in_filename, slim_int in_param)
{
	iTWMStorage *iself;
	TFSFile file;
	slim_char *file_name;
	slim_int ret_code;
	slim_int ret;

	SLIM_ASSERT(in_context != slim_nil);
	SLIM_ASSERT(in_filename != slim_nil);

	iself = TWMStorage_Lock((TWMStorage)in_context);
	
	ret_code = SLIM_E_OK;
	
	if (in_param == WM_STORAGE_DIRTYPE_SYSTEM) {
		file = (TFSFile)FSSLIMFile_New(iself->fSystemDir, iself->fBasePrefix);
	} else {
		SLIM_ASSERT(in_param == WM_STORAGE_DIRTYPE_USER);
		file = (TFSFile)FSSLIMFile_New(iself->fBaseDir, iself->fBasePrefix);
	}

	if (file == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	file_name = TString_Lock(in_filename);
	ret = TFSFile_SetFileName(file, file_name);
	TString_Unlock(in_filename);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_1;
	}
	
	ret = TFSFile_DeleteFile(file);
	if ((ret != SLIM_E_OK) &&
	    (ret != SLIM_E_NOTFOUND)) {
		ret_code = ret;
	}
	
exit_1:
	TFSFile_Delete(file);
exit_0:
	TWMStorage_Unlock((TWMStorage)in_context);
	return ret_code;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef WM_TEST
#include <unittest/libwidgetmgrtest/wm_storage_test.c>
#endif /* WM_TEST */
