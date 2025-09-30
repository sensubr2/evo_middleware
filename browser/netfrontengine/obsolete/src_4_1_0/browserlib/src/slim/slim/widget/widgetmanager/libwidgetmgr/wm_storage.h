
/*
 * wm_storage.h
 * Copyright (C) 2006-2008 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#if !defined WM_STORAGE_H
#define WM_STORAGE_H

#include <slim/libinet.h>

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_appdata.h>
#include <slim/widget/widgetmanager/libamsfs/nodefs.h>
#include <slim/widget/widgetmanager/libamsfs/nodefsfolder.h>

SLIM_BEGIN_C_LINKAGE

/* TWMStorage Class Instance */
typedef struct iTWMStorage_ **TWMStorage;

/* TWMSaver Class Instance */
typedef struct iTWMSaver_ **TWMSaver;

typedef slim_handle TWMStorageNode;

struct TWMStorageVisit_ {
	TWMStorageNode fDir;
	slim_int fType;
	slim_int fVisitNum;
	TNodeFSFolderVisit fVisit;
};
typedef struct TWMStorageVisit_ TWMStorageVisit;

/* User expansion storage functions */
typedef slim_int (*TWMStorageSearchProc)(TWMStorage self, slim_opaque in_context, slim_opaque in_search, TWMStorageNode in_node);

/* TWMStorage configuration table */
typedef struct TWMStorageConfig_ {
	slim_char *fBaseDir;
	slim_char *fSystemDir;
	slim_char *fBasePrefix;
	slim_int   fMaxAppCount;
	slim_int   fMaxFolderCount;
	slim_int   fMaxFolderNameLen;
	slim_int   fMaxAppNameLen;
}TWMStorageConfig;

/* TWMSaver configuration table */
typedef struct TWMStorageSaveParam_ {
	TWMAppData fAppData;
	TWMStorageNode fFolder;
	TWMStorageNode fPosition;
	TWMStorageNode fUpdatingNode;
	slim_bool fInheritPref;

	slim_bool fOverwriteInstall;
}TWMStorageSaveParam;

typedef struct TWMStorageFileInfo_ {
	slim_int fType;
	slim_int fSize;
}TWMStorageFileInfo;

/* Node */
#define WM_STORAGE_INVALID_NODE NODEFS_NODE_NIL

/* Node type */
enum {
	WM_STORAGE_NODE_TYPE_INVALID,
	WM_STORAGE_NODE_TYPE_ROOT,
	WM_STORAGE_NODE_TYPE_DIR,
	WM_STORAGE_NODE_TYPE_APP,
	WM_STORAGE_NODE_TYPE_ANY,
	WM_STORAGE_NODE_TYPES
};

/* File type */
enum {
	WM_STORAGE_FILE_TYPE_PACKAGE,
	WM_STORAGE_FILE_TYPE_WDF,
	WM_STORAGE_FILE_TYPE_TREE,
	WM_STORAGE_FILE_TYPE_FOLDER,
	WM_STORAGE_FILE_TYPE_APPCOM,
	WM_STORAGE_FILE_TYPE_APPMAD,
	WM_STORAGE_FILE_TYPE_APPUSR,
	WM_STORAGE_FILE_TYPE_GLOUSR,
	

	WM_STORAGE_FILE_TYPE_CUSTOM,
	WM_STORAGE_FILE_TYPE_CHKSUM,
	WM_STORAGE_FILE_TYPE_PREF_INFO,
	WM_STORAGE_FILE_TYPE_PREF_DATA,
	WM_STORAGE_FILE_TYPES
};
/* API */
WM_API TWMStorage WMStorage_New(void);
WM_API void TWMStorage_Delete(TWMStorage self);
WM_API slim_int TWMStorage_Setup(TWMStorage self);
WM_API slim_int TWMStorage_SetupWithConfig(TWMStorage self, TWMStorageConfig *in_config);
WM_API slim_int TWMStorage_Recover(TWMStorage self);
WM_API slim_int TWMStorage_AppData(TWMStorage self, TWMStorageNode in_node, TWMAppData *out_appdata);
WM_API TWMStorageNode TWMStorage_FindNodeFromNodeID(TWMStorage self, slim_int in_node_id);
WM_API TWMStorageNode TWMStorage_FindNodeFromSerialID(TWMStorage self, slim_int in_serial_id);
WM_API TWMStorageNode TWMStorage_Find(TWMStorage self, slim_char *in_name, slim_char *in_version);
WM_API slim_int TWMStorage_Search(TWMStorage self, slim_opaque in_search, slim_opaque in_context, TWMStorageSearchProc in_proc, TWMStorageNode in_parent, TWMStorageNode *out_nodes, slim_int in_node_num);
WM_API slim_int TWMStorage_PrepareSave(TWMStorage self, TWMStorageSaveParam *in_param, TWMSaver *out_saver);
WM_API slim_int TWMSaver_Save(TWMSaver self);
WM_API slim_int TWMSaver_AbortSave(TWMSaver self);
WM_API TWMStorageNode TWMSaver_Node(TWMSaver self);
WM_API void TWMSaver_TidySave(TWMSaver self);
WM_API slim_int TWMStorage_CreateDir(TWMStorage self, TWMStorageNode in_parent, slim_char *in_dir_name, slim_int in_type, TWMStorageNode in_base_pos, TWMStorageNode *out_node);
WM_API slim_int TWMStorage_Rename(TWMStorage self, TWMStorageNode in_node, slim_char *in_name, slim_int in_name_len);
WM_API slim_int TWMStorage_BeginVisit(TWMStorage self, TWMStorageNode in_dir, slim_int in_type, TWMStorageVisit *out_visit);
WM_API void TWMStorage_EndVisit(TWMStorage self, TWMStorageVisit *inout_visit);
WM_API TWMStorageNode TWMStorage_VisitFirst(TWMStorage self, TWMStorageVisit *inout_visit);
WM_API TWMStorageNode TWMStorage_VisitNext(TWMStorage self, TWMStorageVisit *inout_visit);
WM_API slim_int TWMStorage_VisitCount(TWMStorage self, TWMStorageVisit *in_visit);
WM_API slim_int TWMStorage_NodeType(TWMStorage self, TWMStorageNode in_node);
WM_API TWMStorageNode TWMStorage_RootDir(TWMStorage self);
WM_API TWMStorageNode TWMStorage_ParentDir(TWMStorage self, TWMStorageNode in_node);
WM_API slim_int TWMStorage_DeleteNode(TWMStorage self, TWMStorageNode in_node);
WM_API slim_int TWMStorage_Reorder(TWMStorage self, TWMStorageNode in_parent, slim_int *in_order_map, slim_int in_order_map_len);
WM_API slim_int TWMStorage_Move(TWMStorage self, TWMStorageNode in_parent, TWMStorageNode *in_nodes, slim_int in_node_num, TWMStorageNode in_base_pos);
WM_API TString TWMStorage_NodeName(TWMStorage self, TWMStorageNode in_node);
WM_API slim_int TWMStorage_GlobalData(TWMStorage self, TWMGlobalData *out_globaldata);
WM_API slim_int TWMStorage_EmptyGlobalData(TWMStorage self, TWMGlobalData *out_globaldata);
WM_API slim_int TWMStorage_NodeCount(TWMStorage self, slim_int in_type);
WM_API slim_int TWMStorage_NodeID(TWMStorage self, TWMStorageNode in_node);
WM_API slim_int TWMStorage_AppDataFromNodeIDWithoutCache(TWMStorage self, slim_int in_node_id,TWMAppData *out_appdata);
WM_API slim_int  TWMStorage_AppDataFromNodeID(TWMStorage self, slim_int in_node_id,TWMAppData *out_appdata);
WM_API slim_int TWMStorage_ContentExists(TWMStorage self, slim_int in_node_id);
WM_API slim_int TWMStorage_Load(TWMStorage self);
WM_API slim_int TWMSaver_SavedSize(TWMSaver self, slim_int *out_total_size, slim_int *out_saved_size);
WM_API slim_int TWMStorage_FileCount(TWMStorage self);
WM_API slim_int TWMStorage_FileInfoList(TWMStorage self, TWMStorageFileInfo *out_list, slim_int in_list_len);
WM_API slim_int TWMStorage_UsedSize(TWMStorage self);
WM_API slim_int TWMStorage_PredictUsedSize(TWMStorage self, TWMAppData in_appdata, TWMStorageNode in_updatenode, slim_bool in_inherit_pref);
WM_API void TWMStorage_DeleteAppData(TWMStorage self, TWMAppData in_appdata);

SLIM_END_C_LINKAGE

#endif /* !WM_STORAGE_H */


	
