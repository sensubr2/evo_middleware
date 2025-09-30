/*
 * wm_storage_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#if !defined WM_STORAGE_P_H
#define WM_STORAGE_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>

#include <slim/widget/widgetmanager/libwidgetmgr/wm_appdata.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_globaldata.h>

#include <slim/widget/widgetmanager/libamsfs/fsfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsslimfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksummedfile.h>
#include <slim/widget/widgetmanager/libamsfs/fschecksummedfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsmirroredfile.h>
#include <slim/widget/widgetmanager/libamsfs/fstransaction.h>
#include <slim/widget/widgetmanager/libamsfs/fstransactedfile.h>
#include <slim/widget/widgetmanager/libamsfs/fstransacteditem.h>
#include <slim/widget/widgetmanager/libamsfs/nodefsnode.h>

SLIM_BEGIN_C_LINKAGE

#define TWMStorage_Lock(h) ((iTWMStorage *)wm_handle_lock((slim_handle)(h)))
#define TWMStorage_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMStorage_Locate(h) ((iTWMStorage *)wm_handle_locate((slim_handle)(h)))
#define TWMStorage_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

#define TWMSaver_Lock(h) ((iTWMSaver *)wm_handle_lock((slim_handle)(h)))
#define TWMSaver_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMSaver_Locate(h) ((iTWMSaver *)wm_handle_locate((slim_handle)(h)))
#define TWMSaver_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

#define TWMAppCommonInfo_Lock(h) ((iTWMAppCommonInfo *)wm_handle_lock((slim_handle)(h)))
#define TWMAppCommonInfo_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMAppCommonInfo_Locate(h) ((iTWMAppCommonInfo *)wm_handle_locate((slim_handle)(h)))
#define TWMAppCommonInfo_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

/* File name */
#define WM_STORAGE_FNAME_TREE     SLIM_T("ctre.uni")
#define WM_STORAGE_FNAME_NAME     SLIM_T("cnam.uni")
#define WM_STORAGE_FNAME_APPCOM   SLIM_T("capi.uni")
#define WM_STORAGE_FNAME_GLOUSR   SLIM_T("mgbl.usr")

#define WM_STORAGE_FNAME_CUSTOM   SLIM_T("ccst.uni")
#define WM_STORAGE_FNAME_CSUM     SLIM_T("csum.uni")
#define WM_STORAGE_FNAME_LOCKF    SLIM_T("clcf.lck")
#define WM_STORAGE_FNAME_LOCKB    SLIM_T("clcb.lck")
#define WM_STORAGE_FNAME_PREF_INFO SLIM_T("pref.uni")

#define WM_STORAGE_EXTENSION_PACKAGE      SLIM_T(".wgt")
#define WM_STORAGE_EXTENSION_WDF      SLIM_T(".wdf")
#define WM_STORAGE_EXTENSION_PREF_DATA SLIM_T(".pre")
#define WM_STORAGE_EXTENSION_APPMAD   SLIM_T(".mad")
#define WM_STORAGE_EXTENSION_APPUSR   SLIM_T(".usr")

/* File name size defined (filename + Extension + '\0') */
#define WM_STORAGE_FNAME_SIZE   4 + 4 + 1

/* File instance type */
#define WM_STORAGE_ITYPE_FILE   0x00
#define WM_STORAGE_ITYPE_MIRROR 0x01
#define WM_STORAGE_ITYPE_CHKSUM 0x02
#define WM_STORAGE_ITYPE_EXTSUM 0x04

#define WM_STORAGE_DIRTYPE_USER		0x00
#define WM_STORAGE_DIRTYPE_SYSTEM	0x01

/* Instance type according to file type */
#define WM_STORAGE_ITYPE_FILE_PACKAGE      WM_STORAGE_ITYPE_EXTSUM
#define WM_STORAGE_ITYPE_FILE_WDF      WM_STORAGE_ITYPE_EXTSUM
#define WM_STORAGE_ITYPE_FILE_PREF_INFO WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_PREF_DATA WM_STORAGE_ITYPE_EXTSUM
#define WM_STORAGE_ITYPE_FILE_TREE     WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_FOLDER   WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_APPCOM   WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_APPMAD   WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_APPUSR   WM_STORAGE_ITYPE_EXTSUM
#define WM_STORAGE_ITYPE_FILE_GLOUSR   WM_STORAGE_ITYPE_EXTSUM

#define WM_STORAGE_ITYPE_FILE_CUSTOM   WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM
#define WM_STORAGE_ITYPE_FILE_CHKSUM   WM_STORAGE_ITYPE_MIRROR | WM_STORAGE_ITYPE_CHKSUM

/* Progress block size(TNodeFS) */
#define WM_STORAGE_PROGRESS_SIZE 102400

/* Checksum block size(TFSExtChecksum) */
#define WM_STORAGE_CHECKSUM_SIZE 102400

/*fixed preference file size*/
#define WM_STORAGE_PREFERENCE_SIZE SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE

/* Enum of progress state */
enum {
	WM_STORAGE_STATE_NEUTRAL,
	WM_STORAGE_STATE_EXTCHECKSUM_LOADING,
	WM_STORAGE_STATE_DATAFILE_OPENED,
	WM_STORAGE_STATE_DATAFILE_SAVING,
	WM_STORAGE_STATE_DATAFILE_LOADING,
	WM_STORAGE_STATE_PREFDATA_CREATING,
	WM_STORAGE_STATE_NODEFILE_SAVING,
	WM_STORAGE_STATE_NODEFILE_LOADING,
	WM_STORAGE_STATE_EXTCHECKSUM_SAVING,
	WM_STORAGE_STATE_SAVE_END,
	WM_STORAGE_STATE_LOAD_END,
	WM_STORAGE_STATE_TYPES
};

enum {
	WM_STORAGE_EDIT_TYPE_NEUTRAL,
	WM_STORAGE_EDIT_TYPE_DELETE,
	WM_STORAGE_EDIT_TYPE_SAVE,
	WM_STORAGE_EDIT_TYPE_LOAD
};

typedef struct TWMStorageFileList_ {
	slim_int fFileType;
	slim_bool fUpdateFlg;
} TWMStorageFileList;

/* Status of Progress */
typedef struct TWMStorageProgressState_ {
	slim_int fState;
	TFSTransaction fTran;
	TFSFile fLockF;
	TFSFile fLockB;
	TFSExtChecksum fCsum;
	TFSFile fFile;
	TFSStream fStream;
	slim_byte *fDataBuff;
	slim_int fDataOffset;
	slim_int fDataSize;
	slim_int fOldDataSize;
	slim_int fTotalDataSize;
} TWMStorageProgressState;

/* Parameter table for instance generation */
typedef struct iTWMFileInstanceParam_ {
	slim_int fType;
	slim_char *fFileName;
	TFSTransaction fTran;
	TFSExtChecksum fCsum;
	slim_int fDirType;
} TWMFileInstanceParam;

/* Application common infomation instance */
typedef struct iTWMAppCommonInfo_ {
	slim_int fNodeID;
	slim_int fSerialID;
	TString  fAliasName;
	TString  fAppName;
	TString  fVersion;
} iTWMAppCommonInfo;
typedef iTWMAppCommonInfo **TWMAppCommonInfo;

typedef struct TWMStorageEditFile_ {
	slim_int fFileType;
	slim_bool fUpdateFlag;
	TFSFile fFile;
	TFSStream fStream;
	slim_byte *fBuf;
	slim_int  fBufSize;
	slim_int fOffset;
} TWMStorageEditFile;

typedef struct TWMStorageFileStore_ {
	TFSTransaction fTr;
	TFSFile fLockF;
	TFSFile fLockB;
	TFSExtChecksum fExtCS;
	slim_pix fEditingPix;
	TSpecList fEditFileList;
} TWMStorageFileStore;

typedef struct TWMStorageEditParam_ {
	slim_int fProgressState;
	slim_int fEditType;
	TWMStorageNode fEditNode;
	TWMStorageFileStore fFileStore;
	TWMStorageFileList *fFileList;
	slim_int fFileListCount;
} TWMStorageEditParam;

typedef struct TWMStoragePrefParam_ {
	slim_pix fPrefFilePix;
	slim_int fPrefSize;
} TWMStoragePrefParam;
	
/* TWMStorage class instance */
typedef struct iTWMStorage_ {
	TNodeFS fNodeFS;
	slim_char *fBaseDir;
	slim_char *fSystemDir;
	slim_char *fBasePrefix;
	slim_int fMaxAppCount;
	slim_int fMaxFolderCount;
	slim_int fMaxAppNameLen;
	TOpaqueList fAppCommonInfo;
	slim_int fNextSerialID;
	TOpaqueList fAppData;
	TWMGlobalData fGlobalData;
	
	TWMStorageProgressState fProgressState;
	slim_bool fEditingFlag;
	TWMStorageEditParam fEditParam;
	slim_int fPrefNodeID;
	slim_int   fMaxPreferenceSize;
} iTWMStorage;

/* TWMSaver instance */
typedef struct iTWMSaver_ {
	TWMStorage fStorage;
	slim_int   fTotalSize;
	TWMStorageSaveParam fParam;
	TWMStoragePrefParam fPrefParam;
} iTWMSaver;

struct TWMStoragePrefCookie_ {
	slim_int fNodeID;
	slim_int fAccessMode;
	TWMStorageProgressState fStatus;
};
typedef struct TWMStoragePrefCookie_ TWMStoragePrefCookie;

typedef struct TWMFindCondition_ {
	slim_char *fAppName;
	slim_char *fVersion;
} TWMFindCondition;

typedef slim_int (*WMDeserializeProc)(TWMStorage self, slim_opaque in_context, slim_opaque *out_ins, slim_byte *in_data, slim_int in_data_len);

typedef struct TWMCreateInstanceClass_ {
	WMDeserializeProc fProc;
	TWMFileInstanceParam fParam;
	slim_opaque fContext;
} TWMCreateInstanceClass;

typedef slim_int (*TWMNodeCostomProc)(TWMStorage self, slim_opaque in_context);

typedef struct TWMNodeCustomClass_ {
	TWMNodeCostomProc fProc;
	slim_opaque fContext;
} TWMNodeCustomClass;

typedef slim_int (*TWMNodeSaveProc)(TWMSaver self, slim_opaque in_context);

typedef struct TWMNodeSaveClass_ {
	TWMNodeSaveProc fProc;
	slim_opaque fContext;
} TWMNodeSaveClass;

typedef struct TWMCreateDirParam_ {
	TWMStorageNode fNode;
	slim_char *fName;
	slim_int fNameLen;
	slim_int fType;
	TWMStorageNode fBasePos;
	TWMStorageNode *fDir;
} TWMCreateDirParam;

typedef struct TWMRenameDirParam_ {
	TWMStorageNode fNode;
	slim_char *fName;
	slim_int fNameLen;
} TWMRenameDirParam;

typedef struct TWMReorderNodeParam_ {
	TWMStorageNode fParent;
	slim_int *fOrderMap;
	slim_int fOrderMapLen;
} TWMReorderNodeParam;

typedef struct TWMMoveNodeParam_ {
	slim_int fNodeNum;
	TWMStorageNode fParent;
	TWMStorageNode *fNodes;
	TWMStorageNode fBasePos;
} TWMMoveNodeParam;

SLIM_END_C_LINKAGE

WM_PROTECTED slim_int TWMStorage_SaveAppData(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type);
WM_PROTECTED slim_int TWMStorage_LoadAppData(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type, slim_byte *out_buffer, slim_int in_buffer_size);
WM_PROTECTED slim_int TWMStorage_AppDataSize(TWMStorage self, TWMAppData in_app_data, slim_int in_file_type);
WM_PROTECTED slim_int TWMStorage_SaveGlobalData(TWMStorage self, TWMGlobalData in_global_data, slim_int in_file_type);
WM_PROTECTED slim_int TWMStorage_LoadGlobalData(TWMStorage self, TWMGlobalData in_global_data, slim_int in_file_type);
WM_PROTECTED slim_int TWMStorage_SaveAppCommonInfoData(TWMStorage self);
WM_PROTECTED slim_int TWMStorage_RenameDir(TWMStorage self, TWMStorageNode in_node, slim_char *in_dir_name, slim_int in_name_len);
WM_PROTECTED slim_int TWMStorage_RenameApp(TWMStorage self, TWMStorageNode in_node, slim_char *in_app_name, slim_int in_name_len);

WM_PROTECTED slim_int TWMStorage_CreatePreference(TWMStorage self, slim_int in_node_id, TWMStoragePrefCookie **out_cookie);
WM_PROTECTED void TWMStorage_DeletePreference(TWMStorage self, TWMStoragePrefCookie *in_cookie);
WM_PROTECTED slim_bool TWMStorage_IsPrefStateNeutral(TWMStorage self, TWMStoragePrefCookie *in_cookie);
WM_PROTECTED slim_int TWMStorage_ReadPref(TWMStorage self, slim_byte *out_data, slim_int in_data_size, TWMStoragePrefCookie *inout_cookie);
WM_PROTECTED slim_int TWMStorage_WritePref(TWMStorage self, slim_byte *in_data, slim_int in_data_size, TWMStoragePrefCookie *inout_cookie);
WM_PROTECTED slim_int TWMStorage_RopenPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie);
WM_PROTECTED slim_int TWMStorage_WopenPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie);
WM_PROTECTED slim_int TWMStorage_ClosePref(TWMStorage self, TWMStoragePrefCookie *inout_cookie);
WM_PROTECTED slim_int TWMStorage_RollbackPref(TWMStorage self, TWMStoragePrefCookie *inout_cookie);

#endif /* !WM_STORAGE_P_H */
