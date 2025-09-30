/*
 * FS_test.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST
#include <slim/package/libamsfs/fsfile.h>
#include <slim/package/libamsfs/fsslimfile.h>
#include <slim/package/libamsfs/fschecksummedfile.h>
#include <slim/package/libamsfs/fsextchecksummedfile.h>
#include <slim/package/libamsfs/fsmirroredfile.h>
#include <slim/package/libamsfs/fstransaction.h>
#include <slim/package/libamsfs/fstransactedfile.h>
#include <slim/package/libamsfs/fstransacteditem.h>
#include <slim/package/libamsfs/fsextchecksum.h>
#include <slim/package/libamsfs/fsserializedstream.h>
#include <slim/package/libamsfs/nodefs.h>
#include <slim/package/libamsfs/nodefsnode.h>
#include <slim/package/libamsfs/nodefsfolder.h>
#include <unittest/amsfstest/amsfstest.h>

#include <slim/private/libamsfs/fsextchecksum_p.h>
#include <slim/private/libamsfs/fsextchecksummedfile_p.h>
#include <slim/private/libamsfs/fschecksummedfile_p.h>
#include <slim/private/libamsfs/fsmirroredfile_p.h>

#define AMSFS_WORK_FILE_NAME "test.dat"
#define AMSFS_WORK_PREFIX "AMSFS"
#define AMSFS_WORK_FILE_PATH AMSFS_WORK_DIR_PATH AMSFS_WORK_PREFIX AMSFS_WORK_FILE_NAME
#define AMSFS_WORK_BUF1 "1234567890"
#define AMSFS_WORK_BUF2 "ABCDEFG"
#define AMSFS_COMB_CASE1 "Operation check by a combination of FSExtChecksummed and FSTransaction"
#define AMSFS_COMB_CASE2 "Operation check by a combination of FSChecksummed and FSTransaction"
#define AMSFS_COMB_CASE3 "Operation check by a combination of FSMirrored and FSChecksummed and FSTransaction"
#define AMSFS_WORK_CHECKSUM_BLOCK 8
#define AMSFS_TR_PREFIX             "FSTransaction"
#define AMSFS_TR_LOCK_F             "LockFile.F"
#define AMSFS_TR_LOCK_B             "LockFile.B"
#define AMSFS_NODE_PREFIX           "NodeFS"
#define AMSFS_NODE_TREE_FILE_NAME   "tree"
#define AMSFS_NODE_NAME_FILE_NAME   "name"
#define AMSFS_NODE_TYPE 0x00000001

#define TAMSFSAppData_Lock(h)     ((iTAMSFSAppData *)fs_handle_lock((slim_handle)(h)))
#define TAMSFSAppData_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TAMSFSAppData_Locate(h)   ((iTAMSFSAppData *)fs_handle_locate((slim_handle)(h)))
#define TAMSFSAppData_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

static void JUTStub_AMSFS_Node_FinalizeProc(slim_opaque in_context, TNodeFSNode in_node);

/* class */
typedef struct iTAMSFSAppData_ {
	slim_char *fMessage;
} iTAMSFSAppData;
typedef struct iTAMSFSAppData_ **TAMSFSAppData;

/* Transaction */
typedef struct TAMSFSTransaction_ {
	TFSFile fLockF;
	TFSFile fLockB;
	TFSTransaction fTran;
} TAMSFSTransaction;

/* Write files */
typedef struct TAMSFSWritesFiles_ {
	TFSFile fMsg;
	TFSFile fAdf;
	TFSFile fJar;
} TAMSFSWritesFiles;

/* RecoverNodeProc Function */
typedef slim_int (RecoverNodeProc)(slim_opaque in_context, TNodeFSNode in_node);

/* Test Utility Functions */
static TAMSFSAppData
JUTUtil_AppData_New(void)
{
	TAMSFSAppData  self;
	iTAMSFSAppData *iself;
	slim_char      *msg;
	
	msg = fs_memory_alloc(12 + 1);
	if (msg == slim_nil) {
		return slim_nil;
	}
	slim_memcpy(msg, SLIM_T("hello, world"), 12 + 1);
	
	self = (TAMSFSAppData)fs_handle_alloc(sizeof(iTAMSFSAppData));
	iself = TAMSFSAppData_Lock(self);
	iself->fMessage = msg;
	TAMSFSAppData_Unlock(self);
	
	return self;
}

static slim_int
JUTUtil_AppData_NewFileForWriteWithExtension(slim_int in_node_id, TFSTransaction in_tr, slim_char *in_extension, TFSFile *out_file)
{
	TFSFile   tmpf;
	TFSFile   file;
	slim_char buf[NODEFS_ID2NAME_BUFSIZE];
	slim_int  ret;
	
	tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	if (tmpf == slim_nil) {
		goto bailout_0;
	}
	file = tmpf;
	tmpf = (TFSFile)FSTransactedFile_New(file, in_tr);
	if (tmpf == slim_nil) {
		goto bailout_1;
	}
	file = tmpf;
	
	ret = TFSFile_SetFileName(file, NodeFS_ID2Name(buf, in_node_id, in_extension));
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	*out_file = file;
	
	return SLIM_E_OK;
	
bailout_1:
	TFSFile_Delete(file);
bailout_0:
	return ret;
}

static slim_int
JUTUtil_AppData_NewFileForWrite(slim_int in_node_id, TFSTransaction in_tr, TAMSFSWritesFiles *out_file)
{
	slim_int  ret;
	
	ret = JUTUtil_AppData_NewFileForWriteWithExtension(in_node_id, in_tr, SLIM_T(".msg"), &out_file->fMsg);
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	
	ret = JUTUtil_AppData_NewFileForWriteWithExtension(in_node_id, in_tr, SLIM_T(".adf"), &out_file->fAdf);
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	
	ret = JUTUtil_AppData_NewFileForWriteWithExtension(in_node_id, in_tr, SLIM_T(".jar"), &out_file->fJar);
	if (ret != SLIM_E_OK) {
		goto bailout_2;
	}
	
	return SLIM_E_OK;
	
bailout_2:
	TFSFile_Delete(out_file->fAdf);
bailout_1:
	TFSFile_Delete(out_file->fMsg);
bailout_0:
	return ret;
}

static slim_int
TJUTUtil_AppData_Write(TAMSFSAppData self, TFSFile in_file)
{
	iTAMSFSAppData *iself;
	TFSStream   strm;
	slim_char   *p;
	slim_int    ret;
	slim_int    len;
	
	iself = TAMSFSAppData_Lock(self);
	ret = TFSFile_Open(in_file, FS_OPENMODE_WRITE, &strm);
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	
	len = slim_strlen(iself->fMessage);
	p = iself->fMessage;
	while (len > 0) {
		ret = TFSStream_Write(strm, p, len);
		if (ret < 0) {
			(void)TFSStream_Close(strm);
			goto bailout_1;
		}
		p += ret;
		len -= ret;
	}
	ret = TFSStream_Close(strm);
	
bailout_1:
	TFSStream_Delete(strm);
bailout_0:
	TAMSFSAppData_Unlock(self);
	return ret;
}

static slim_int
TJUTUtil_AppData_WriteToFile(TAMSFSAppData self, TAMSFSWritesFiles in_file)
{
	slim_int    ret;
	
	
	ret = TJUTUtil_AppData_Write(self, in_file.fMsg);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	
	ret = TJUTUtil_AppData_Write(self, in_file.fAdf);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	
	ret = TJUTUtil_AppData_Write(self, in_file.fJar);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	
	return ret;
}

static void
TJUTUtil_AppData_Delete(TAMSFSAppData self)
{
	iTAMSFSAppData *iself;
	
	if (!self) {
		return;
	}
	
	iself = TAMSFSAppData_Lock(self);
	fs_memory_free(iself->fMessage);
	TAMSFSAppData_Unlock(self);
	
	fs_handle_free((slim_handle)self);
}

slim_int
JUTUtil_CreateStateFile(void)
{
	TFSFile   file;
	TFSStream strm;
	slim_int  ret;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	if (file == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TFSFile_SetFileName(file, SLIM_T("deleting.stt"));
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &strm);
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	(void)TFSStream_Close(strm);
	
bailout_1:
	TFSStream_Delete(strm);
	TFSFile_Delete(file);
bailout_0:
	return ret;
}

slim_int
JUTUtil_DeleteStateFile(void)
{
	TFSFile  file;
	slim_int ret;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	if (file == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout_0;
	}
	ret = TFSFile_SetFileName(file, SLIM_T("deleting.stt"));
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	
	ret = TFSFile_DeleteFile(file);
	if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
		goto bailout_1;
	}
	ret = SLIM_E_OK;
	
bailout_1:
	TFSFile_Delete(file);
bailout_0:
	return ret;
}


slim_bool
JUTUtil_IsStateFileExist(void)
{
	TFSFile file;
	slim_int ret;

	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	if (file == slim_nil) {
	 goto bailout_0;
	}
	ret = TFSFile_SetFileName(file, SLIM_T("deleting.stt"));
	if (ret != SLIM_E_OK) {
	 goto bailout_1;
	}

	ret = TFSFile_Exist(file);
	if (ret < 0) {
		goto bailout_1;
	}

bailout_1:
	TFSFile_Delete(file);
bailout_0:
	if (ret > 0) {
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_int
JUTUtil_CollectTargetApps(TNodeFSFolder in_folder, TOpaqueList* inout_list)
{
	TNodeFSFolderVisit visit;
	TNodeFSFolder      folder;
	TNodeFSNode        node;
	TOpaqueList        folder_queue;
	slim_int           ret_int;
	slim_pix           pix;
	
	ret_int = SLIM_E_OK;
	
	if (!TOpaqueList_Initialize(&folder_queue)) {
		ret_int = SLIM_E_NOMEM;
		goto bailout_0;
	}
	if (TOpaqueList_Append(&folder_queue, (slim_opaque)in_folder) == slim_pix_nil) {
		ret_int = SLIM_E_NOMEM;
		goto bailout_1;
	}
	
	pix = TOpaqueList_First(&folder_queue);
	while(pix != slim_pix_nil) {
		folder = (TNodeFSFolder)TOpaqueList_GetItem(&folder_queue, pix);
		if (TNodeFSFolder_ChildrenCount(folder) > 0) {
			if (!TNodeFSFolder_BeginVisit(folder, &visit)) {
				ret_int = SLIM_E_NOMEM;
				goto bailout_1;
			}
			node = TNodeFSFolder_VisitFirst(folder, &visit);
			while (node) {
				if (TNodeFSNode_IsApp(node)) {
					if (TOpaqueList_Append(inout_list, (slim_opaque)node) == slim_pix_nil) {
						ret_int = SLIM_E_NOMEM;
						break;
					}
				}
				else {
					SLIM_ASSERT(TNodeFSNode_IsFolder(node));
					if (TOpaqueList_Append(&folder_queue, (slim_opaque)node) == slim_pix_nil) {
						ret_int = SLIM_E_NOMEM;
						break;
					}
				}
				node = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			if (ret_int != SLIM_E_OK) {
				goto bailout_1;
			}
		}
		pix = TOpaqueList_Next(&folder_queue, pix);
	}
	
bailout_1:
	TOpaqueList_Finalize(&folder_queue);
bailout_0:
	return ret_int;
}

slim_int
JUTUtil_DeleteNodeFile(slim_int in_node_id, const slim_char *in_ext)
{
	TFSFile   tmpf;
	TFSFile   file;
	slim_char buf[NODEFS_ID2NAME_BUFSIZE];
	slim_int  ret;
	
	tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	if (tmpf == slim_nil) {
		goto bailout_0;
	}
	file = tmpf;
	tmpf = (TFSFile)FSTransactedFile_New(tmpf, slim_nil);
	if (tmpf == slim_nil) {
		goto bailout_1;
	}
	file = tmpf;
	ret = TFSFile_SetFileName(file, NodeFS_ID2Name(buf, in_node_id, in_ext));
	if (ret != SLIM_E_OK) {
		goto bailout_1;
	}
	ret = TFSFile_DeleteFile(file);
	if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
		goto bailout_1;
	}
	ret = SLIM_E_OK;
	
bailout_1:
	TFSFile_Delete(file);
bailout_0:
	return ret;
}

/* Deletes node and node files */
slim_int
JUTUtil_DeleteAppNode(TNodeFSNode in_node)
{
	slim_int ret;
	slim_int node_id;
	
	/* deletes node files */
	node_id = TNodeFSNode_ID(in_node);
	ret = JUTUtil_DeleteNodeFile(node_id, SLIM_T(".msg"));
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	ret = JUTUtil_DeleteNodeFile(node_id, SLIM_T(".adf"));
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	ret = JUTUtil_DeleteNodeFile(node_id, SLIM_T(".jar"));
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	
	/* deletes node */
	ret = TNodeFSNode_DeleteNode(in_node);
	if (ret != SLIM_E_OK) {
		goto bailout_0;
	}
	ret = SLIM_E_OK;
	
bailout_0:
	return ret;
}

slim_int
JUTUtil_ExistNodeFile(slim_int in_node_id, const slim_char *in_ext)
{
    TFSFile tmpf, file;
    slim_char buf[NODEFS_ID2NAME_BUFSIZE];
    slim_int ret;

    tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
    if (tmpf == slim_nil) {
        goto bailout_0;
    }
    file = tmpf;
    tmpf = (TFSFile)FSTransactedFile_New(file, slim_nil);
    if (tmpf == slim_nil) {
	 goto bailout_1;
    }
    file = tmpf;
    ret = TFSFile_SetFileName(file, NodeFS_ID2Name(buf, in_node_id, in_ext));
    if (ret != SLIM_E_OK) {
	 goto bailout_1;
    }
    ret = TFSFile_Exist(file);

bailout_1:
    TFSFile_Delete(file);
bailout_0:
    return ret;
}

slim_int
JUTUtil_RecoverNodeProc(slim_opaque in_context, TNodeFSNode in_node)
{
    slim_int node_id;

	if (TNodeFSNode_IsFolder(in_node) != slim_false) {
		return SLIM_E_OK;
	}
	
    node_id = TNodeFSNode_ID(in_node);
    if (JUTUtil_ExistNodeFile(node_id, SLIM_T(".adf")) <= 0 ||
        JUTUtil_ExistNodeFile(node_id, SLIM_T(".jar")) <= 0) {
        return JUTUtil_DeleteAppNode(in_node);
    } else {
        return SLIM_E_OK;
    }
}

slim_int
JUTUtil_ForEach(TNodeFSFolder in_root, RecoverNodeProc in_proc, slim_opaque in_context)
{
	TNodeFSFolderVisit visit, child_visit;
	TNodeFSNode        tmp_node;
	TNodeFSNode        node[4];
	slim_int           i, j, ret;
	slim_bool          bool_flg;
	
	/* Visits in the route */
	bool_flg = TNodeFSFolder_BeginVisit(in_root, &visit);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	tmp_node = TNodeFSFolder_VisitFirst(in_root, &visit);
	i = 0;
	
	while (tmp_node) {
		node[i] = tmp_node;
		i++;
		if (TNodeFSNode_IsFolder(node[0])) {
			bool_flg = TNodeFSFolder_BeginVisit((TNodeFSFolder)node[0], &child_visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst((TNodeFSFolder)node[0], &child_visit);
			while (tmp_node != NODEFS_NODE_NIL) {
				node[i] = tmp_node;
				i++;
				tmp_node = TNodeFSFolder_VisitNext((TNodeFSFolder)node[0], &child_visit);
			}
			TNodeFSFolder_EndVisit((TNodeFSFolder)node[0], &child_visit);
		}
		tmp_node = TNodeFSFolder_VisitNext(in_root, &visit);
	}
	TNodeFSFolder_EndVisit(in_root, &visit);
	
	for (j = 0; j < i; j++) {
		ret = in_proc(in_context, node[j]);
		JLTUNIT_ASSERT((ret == SLIM_E_OK) ||
		               (ret == SLIM_E_NOTFOUND));
	}
	
	return SLIM_E_OK;
}

static void
JUTUtil_TAMSFSTransaction_Finalize(TAMSFSTransaction *self)
{
	if(self->fTran != slim_nil) {
		TFSTransaction_Delete(self->fTran);
	}
	if(self->fLockB != slim_nil) {
		TFSFile_Delete(self->fLockB);
	}
	if(self->fLockF != slim_nil) {
		TFSFile_Delete(self->fLockF);
	}
}
static void
JUTUtil_DeleteChecksumFile(TFSExtChecksum csum)
{
	iTFSExtChecksum *icsum;
	slim_int ret;
	
	icsum = TFSExtChecksum_Lock(csum);
	SLIM_ASSERT(icsum != slim_nil);
	ret = TFSFile_DeleteFile(icsum->fTransfer);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSExtChecksum_Unlock(csum);
}

static void
JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(TAMSFSWritesFiles out_file)
{
	TFSFile_Delete(out_file.fMsg);
	TFSFile_Delete(out_file.fAdf);
	TFSFile_Delete(out_file.fJar);
}

static void
JUTUtil_AMSFS_Node_SetDefaultConfig(TNodeFSConfig *out_config)
{
	out_config->fBaseDir = fs_memory_alloc(256);
	SLIM_ASSERT(out_config->fBaseDir);
	
	out_config->fBasePrefix = fs_memory_alloc(256);
	SLIM_ASSERT(out_config->fBasePrefix);
	
	out_config->fTreeFileName = fs_memory_alloc(256);
	SLIM_ASSERT(out_config->fTreeFileName);
	
	out_config->fNameFileName = fs_memory_alloc(256);
	SLIM_ASSERT(out_config->fNameFileName);
	
	slim_memset(out_config->fBaseDir, 0x00, 256);
	slim_memset(out_config->fBasePrefix, 0x00, 256);
	slim_memset(out_config->fTreeFileName, 0x00, 256);
	slim_memset(out_config->fNameFileName, 0x00, 256);
	
	slim_strcpy(out_config->fBaseDir, AMSFS_WORK_DIR_PATH);
	slim_strcpy(out_config->fBasePrefix, AMSFS_NODE_PREFIX);
	slim_strcpy(out_config->fTreeFileName, AMSFS_NODE_TREE_FILE_NAME);
	slim_strcpy(out_config->fNameFileName, AMSFS_NODE_NAME_FILE_NAME);
	
	out_config->fMaxAppCount             = 100;
	out_config->fMaxFolderCount          = 100;
	out_config->fMaxFolderNameLen        = 16;
	out_config->fProgressBlockSize       = 16;
	out_config->fNodeFinalizeProc        = JUTStub_AMSFS_Node_FinalizeProc;
	out_config->fNodeFinalizeProcContext = slim_nil;
}

static void
JUTUtil_AMSFS_Node_ClearConfig(TNodeFSConfig *out_config)
{
	fs_memory_free(out_config->fBaseDir);
	fs_memory_free(out_config->fBasePrefix);
	fs_memory_free(out_config->fTreeFileName);
	fs_memory_free(out_config->fNameFileName);
}

static TFSTransaction
JUTUtil_AMSFS_CreateTransaction(TFSFile *in_lockfile_f, TFSFile *in_lockfile_b)
{
	TFSTransaction tr;
	slim_int       ret;
	
	*in_lockfile_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_TR_PREFIX);
	SLIM_ASSERT(in_lockfile_f);
	
	ret = TFSFile_SetFileName(*in_lockfile_f, AMSFS_TR_LOCK_F);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	*in_lockfile_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_TR_PREFIX);
	SLIM_ASSERT(in_lockfile_b);
	
	ret = TFSFile_SetFileName(*in_lockfile_b, AMSFS_TR_LOCK_B);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	tr = FSTransaction_New(*in_lockfile_f, *in_lockfile_b);
	SLIM_ASSERT(tr);
	
	return tr;
}

static void
JUTUtil_AMSFS_CreateDefaultNodeTree(TNodeFS inout_fs)
{
	TNodeFSFolder      root;
	TFSTransaction     tr;
	TFSFile            lockfile_f;
	TFSFile            lockfile_b;
	TAMSFSWritesFiles     file[8];
	TNodeFSFolder      folder[6];
	TNodeFSNode        node[8];
	TNodeFSFolder      parent;
	slim_int           user_type;
	slim_bool          bool_flg;
	slim_int           ret;
	slim_int           i;
	TAMSFSAppData      appdata[8];

	
	/* Creates the transaction */
	tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
	SLIM_ASSERT(tr);
			
	/* Starts the editing of node */
	ret = TNodeFS_EditStart(inout_fs, tr);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Creates root folder */
	ret = TNodeFS_CreateRootFolder(inout_fs);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Gets the root */
	root = TNodeFS_RootFolder(inout_fs);
	JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
	
	/* Create folder */
	TNodeFSFolder_CreateFolder(root, "MyFolder", 8, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[0]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[0]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	TNodeFSFolder_CreateFolder(folder[0], "MyFolder2", 9, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[1]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[1]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	TNodeFSFolder_CreateFolder(folder[1], "MyFolder3", 9, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[2]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[2]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	TNodeFSFolder_CreateFolder(root, "MyDoc", 5, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[3]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[3]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	TNodeFSFolder_CreateFolder(folder[3], "MyDoc2", 6, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[4]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[4]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	TNodeFSFolder_CreateFolder(folder[4], "MyDoc3", 6, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &folder[5]);
	
	bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)folder[5]);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	
	/* Create node */
	for (i = 0; i < 8; i++) {
		if (i < 6) {
			ret = TNodeFSFolder_CreateAppNode(folder[i],
				AMSFS_NODE_TYPE, NODEFS_NODE_NIL , &node[i]);
		} else {
			ret = TNodeFSFolder_CreateAppNode(folder[5],
				AMSFS_NODE_TYPE, NODEFS_NODE_NIL , &node[i]);
		}
		JLTUNIT_ASSERT(ret == SLIM_E_OK);
		
		/* Gets the user type */
		user_type = TNodeFSNode_UserType(node[i]);
		JLTUNIT_ASSERT(user_type == AMSFS_NODE_TYPE);
		
		appdata[i] = JUTUtil_AppData_New();
		SLIM_ASSERT(appdata[i]);
	
		/* Creates the node file */
		ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[i]);
		SLIM_ASSERT(ret == SLIM_E_OK);
		
		/* Gets the Parent */
		parent = TNodeFSNode_Parent(node[i]);
		if (i < 6) {
			JLTUNIT_ASSERT(parent == folder[i]);
		} else {
			JLTUNIT_ASSERT(parent == folder[5]);
		}
	}
	
	/* Transaction begin */
	ret = TFSTransaction_Begin(tr);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	/* Writes user data to the node file */
	for (i = 0; i < 8; i++) {
		ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
		SLIM_ASSERT(ret == SLIM_E_OK);
	}
	
	do {
		ret = TNodeFS_EditWrite(inout_fs);
	} while (ret == SLIM_E_WOULDBLOCK);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Transaction commit */
	ret = TFSTransaction_Commit(tr);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	/* Ends the editing of node */
	TNodeFS_EditEnd(inout_fs);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	for (i = 0; i < 8; i++) {
		TJUTUtil_AppData_Delete(appdata[i]);
		JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
	}
	
	/* Deletes the transaction */
	TFSTransaction_Delete(tr);
	TFSFile_Delete(lockfile_f);
	TFSFile_Delete(lockfile_b);
}

static void
JUTUtil_AMSFS_ChangeProcessinge(TNodeFS inout_fs, slim_int inout_node_id[])
{
	TNodeFSFolder      root;
	TAMSFSAppData      appdata[8];
	TAMSFSAppData      tmp_appdata;
	TNodeFSFolder      folder[6];
	TNodeFSNode        node[8];
	TString            str;
	slim_int           ret;
	slim_int           order[3];
	slim_int           i;
	slim_bool          bool_flg;
	TNodeFSFolderVisit visit;
	TNodeFSNode        tmp_node;
	slim_int           idx;
	
	/* Gets the root */
	root = TNodeFS_RootFolder(inout_fs);
	JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
	
	/* Visits in the route */
	bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
	idx = 0;
	while (tmp_node) {
		if (TNodeFSNode_IsFolder(tmp_node)) {
			folder[idx] = (TNodeFSFolder)tmp_node;
		}
		idx = 3;
		tmp_node = TNodeFSFolder_VisitNext(root, &visit);
	}
	TNodeFSFolder_EndVisit(root, &visit);
	
	for (i = 0, idx = 0; i < 6; i++) {
		bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
		JLTUNIT_ASSERT(bool_flg != slim_false);
		tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
		while (tmp_node) {
			if (TNodeFSNode_IsFolder(tmp_node)) {
				folder[i + 1] = (TNodeFSFolder)tmp_node;
			}
			else if (TNodeFSNode_IsApp(tmp_node)) {
				node[idx] = (TNodeFSNode)tmp_node;
				idx += 1;
			}
			tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
		}
		TNodeFSFolder_EndVisit(folder[i], &visit);
	}
	
	/* Changes the folder name */
	ret = TNodeFSFolder_Rename(folder[2], "MyAlbum", 7);		/* MyFolder3ÅÀMyAlbum */
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Gets the folder name */
	str = TNodeFSFolder_Name(folder[2]);
	JLTUNIT_ASSERT(TString_EqualCS(str, "MyAlbum") != slim_false);
	
	/* Changes the folder name */
	ret = TNodeFSFolder_Rename(folder[3], "MyDirectory", 11);		/* MyDocÅÀMyDirectory */
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Gets the folder name */
	str = TNodeFSFolder_Name(folder[3]);
	JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);
	
	/* Creates the three app nodes in the new_folder1 */
	for (i = 0; i < 8; i++) {
		/* Creates the user data */
		appdata[i] = JUTUtil_AppData_New();
		SLIM_ASSERT(appdata[i]);
	
		/* Sets user data to the created node */
		TNodeFSNode_SetUserData(node[i], (slim_opaque)appdata[i]);

		/* Gets the user data */
		tmp_appdata = (TAMSFSAppData)TNodeFSNode_UserData(node[i]);
		JLTUNIT_ASSERT(tmp_appdata == appdata[i]);
		inout_node_id[i] = TNodeFSNode_ID(node[i]);
	}
	
	/* Changes the order of node in the new_folder1 */
	order[0] = 2;
	order[1] = 1;
	order[2] = 0;
	inout_node_id[0] = TNodeFSNode_ID(node[7]);
	inout_node_id[1] = TNodeFSNode_ID(node[6]);
	inout_node_id[2] = TNodeFSNode_ID(node[5]);
	TNodeFSFolder_Reorder(folder[5], order, 3);

	/* Moves node to the root */
	TNodeFSFolder_Move(folder[0], node[1], NODEFS_NODE_NIL);
	TNodeFSFolder_Move(folder[0], (TNodeFSNode)folder[2], NODEFS_NODE_NIL);
	
	/* Visits in the route */
	bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
	JLTUNIT_ASSERT(bool_flg != slim_false);
	tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
	idx = 0;
	while (tmp_node != NODEFS_NODE_NIL) {
		if (TNodeFSNode_IsApp(tmp_node)) {
			JLTUNIT_ASSERT(inout_node_id[idx] == TNodeFSNode_ID(tmp_node));
			idx++;
		}
		tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
	}
	TNodeFSFolder_EndVisit(folder[5], &visit);
	
	/* Gets the number of child nodes in the parent folder */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and onw nodes */
	JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */

}

static void
JUTUtil_AMSFS_ChangeProcessinge2(TNodeFS inout_fs, TNodeFSFolder root,TNodeFSFolder out_folder[], TNodeFSNode out_node[])
{
	TString            str;
	slim_int           ret;

	/* Changes the folder name */
	ret = TNodeFSFolder_Rename(out_folder[7], "MyAddAlbum", 10);		/* AddFolder2ÅÀMyAddAlbum */
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Gets the folder name */
	str = TNodeFSFolder_Name(out_folder[7]);
	JLTUNIT_ASSERT(TString_EqualCS(str, "MyAddAlbum") != slim_false);

}
static slim_bool
JUTUtil_AMSFS_ExistChecksum(TFSFile file)
{
	iTFSExtChecksummedFile *ifile;
	slim_int ret;
	
	ifile = TFSExtChecksummedFile_Lock(file);
	ret = TFSExtChecksum_FindChecksum(ifile->fChecksum, ifile->fFileName, slim_nil, slim_nil);
	TFSExtChecksummedFile_Unlock(file);
	if (ret == SLIM_E_OK) {
		return slim_true;
	} else {
		SLIM_ASSERT(ret == SLIM_E_NOTFOUND);
		return slim_false;
	}
}
static void
JUTUtil_AMSFS_CareteTempFileOfExtChecksummed()
{
	TAMSFSTransaction tran;
	TFSExtChecksum csum;
	TFSFile work;
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	
	/* Creates transaction */
	tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
	SLIM_ASSERT(tran.fTran != slim_nil);
	
	/* creates checksum instance */
	work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
	JLTUNIT_ASSERT(work != slim_nil);
	file = work;
	
	ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	csum = FSExtChecksum_New(file);
	SLIM_ASSERT(csum != slim_nil);
	
	work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
	JLTUNIT_ASSERT(work != slim_nil);
	file = work;
	
	work = (TFSFile)FSExtChecksummedFile_New(file, csum);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	ret = TFSFile_SetFileName(file, SLIM_T("ExtChecksummedTemp.dat"));
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	/* Start Transaction */
	ret = TFSTransaction_ReadBegin(tran.fTran);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	/* Load Checksum */
	ret = TFSExtChecksum_Load(csum);
	SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_E_NOTFOUND);
	
	/* Start Transaction */
	ret = TFSTransaction_Begin(tran.fTran);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSStream_Write(stream, "ABCDEFGHIJKLMNOPQRSTUVWXYZ", 26);
	SLIM_ASSERT(ret > 0);
	
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	TFSStream_Delete(stream);
	
	ret = TFSExtChecksum_Save(csum);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	/* Commit Transaction */
	ret = TFSTransaction_Commit(tran.fTran);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	TFSFile_Delete(file);
	TFSExtChecksum_Delete(csum);
	JUTUtil_TAMSFSTransaction_Finalize(&tran);
}
static void
JUTUtil_AMSFS_DeleteTempFileOfExtChecksummed()
{
	TFSFile file;
	TFSFile work;
	slim_int ret;
	
	work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	work = (TFSFile)FSTransactedFile_New(file, slim_nil);
	JLTUNIT_ASSERT(work != slim_nil);
	file = work;
	
	ret = TFSFile_SetFileName(file, SLIM_T("ExtChecksummedTemp.dat"));
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSFile_DeleteFile(file);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	TFSFile_Delete(file);
}
static void
JUTUtil_DestroyOutsideChecksum(slim_char *csumfname, slim_char *filename)
{
	TFSExtChecksum csum;
	TFSFile file;
	TFSFile work;
	TString str_fname;
	slim_int ret;
	
	/* creates checksum instance */
	work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	work = (TFSFile)FSTransactedFile_New(file, slim_nil);
	SLIM_ASSERT(work != slim_nil);
	file = work;
	
	ret = TFSFile_SetFileName(file, csumfname);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	csum = FSExtChecksum_New(file);
	SLIM_ASSERT(csum != slim_nil);
	
	/* Load Checksum */
	ret = TFSExtChecksum_Load(csum);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	str_fname = String_NewCS(filename);
	SLIM_ASSERT(str_fname != slim_nil);
	
	/* Update checksum value */
	ret = TFSExtChecksum_InsertChecksum(csum, str_fname, 0x77BF9396, FSEXTCHECKSUM_CHECKSUM_FIX);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TString_Delete(str_fname);
	
	do {
		ret = TFSExtChecksum_Save(csum);
	} while (ret == SLIM_E_WOULDBLOCK);
	JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
	TFSExtChecksum_Delete(csum);
}
/* Stub Functions */
static void
JUTStub_AMSFS_Node_FinalizeProc(slim_opaque in_context, TNodeFSNode in_node)
{
	TJUTUtil_AppData_Delete((TAMSFSAppData)TNodeFSNode_UserData(in_node));
}

/* Callback Functions */
static slim_int
JUTCallback_AMSFS_TransactedItem_ExistProc(slim_opaque in_context, const slim_char *in_itemname)
{
	return SLIM_E_OK;
}
static slim_int
JUTCallback_AMSFS_TransactedItem_CreateNewItemProc(slim_opaque in_context, const slim_char *in_itemname)
{
	return SLIM_E_OK;
}
static slim_int
JUTCallback_AMSFS_TransactedItem_DeleteOldItemProcError(slim_opaque in_context, const slim_char *in_itemname)
{
	return SLIM_E_INVAL;
}
static slim_int
JUTCallback_AMSFS_Transaction_Recover(slim_opaque in_context, const slim_char *in_itemname, slim_int in_recover_type)
{
	return SLIM_E_OK;
}

/* Test Suite Functions */
void
JUTSuite_AMSFSCombinationTest(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("Examination that passes all functions for FSSLIM Class");
		{
			TFSFile file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			TFSFile clone;
			TFSStream stream;
			slim_int ret;
			slim_char out_buf[3];
			
			JLTUNIT_ASSERT(file != slim_nil);
			
			clone = TFSFile_Clone(file);
			JLTUNIT_ASSERT(clone != slim_nil);
			TFSFile_Delete(clone);
			
			TFSFile_SetFileName(file, SLIM_T(AMSFS_WORK_FILE_NAME));
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_WORK_BUF1, sizeof(AMSFS_WORK_BUF1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : ret = %d, (%d)(TFSStream_Write)", ret, sizeof(AMSFS_WORK_BUF1)));
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : file size = %d, (TFSFile_Size)", ret));
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_WORK_BUF2, sizeof(AMSFS_WORK_BUF2));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : ret = %d, (%d)(TFSStream_Write)", ret, sizeof(AMSFS_WORK_BUF2)));
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : file size = %d, (TFSFile_Size)", ret));
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			ret = TFSStream_Read(stream, out_buf, sizeof(out_buf));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(out_buf, SLIM_T("CDEFG"), ret) == 0);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("Operation check by a combination of FSExtChecksummed and FSTransaction");
		{
			TAMSFSTransaction tran;
			TFSExtChecksum csum;
			TFSFile file;
			TFSFile work;
			TFSStream temp;
			TFSStream stream;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_int total_len;
			slim_byte byte_val[128];
			
			/*                                     */
			/* New making and commitment of a file */
			/*                                     */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, 1280);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == 1280);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE1, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                   */
			/* Overwrite and rollback of protectionism of a file */
			/*                                                   */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, -2048);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and rollback this file"));
			str = String_NewCS(SLIM_T("Overwrite and rollback this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Rollback Transaction */
			ret = TFSTransaction_Rollback(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == 1280);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE1, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                 */
			/* Overwrite and commit of protectionism of a file */
			/*                                                 */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, -2048);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and commit this file"));
			str = String_NewCS(SLIM_T("Overwrite and commit this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == -2048);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite and commit this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                        */
			/* Read AMSFStest.dat(checkaum is broken) */
			/*                                        */
			/* destroy csum.sum */
			JUTUtil_DestroyOutsideChecksum("csum.sum", AMSFS_WORK_FILE_NAME);
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == -2048);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite and commit this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
			JUTUtil_DeleteChecksumFile(csum);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("Operation check by a combination of FSChecksummed and FSTransaction");
		{
			TAMSFSTransaction tran;
			TFSFile file;
			TFSFile work;
			TFSStream temp;
			TFSStream stream;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_int total_len;
			slim_byte byte_val[128];
			
			/*                                     */
			/* New making and commitment of a file */
			/*                                     */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE2, slim_strlen(AMSFS_COMB_CASE2));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == -1);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE2));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE2, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                   */
			/* Overwrite and rollback of protectionism of a file */
			/*                                                   */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, 112);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and rollback this file"));
			str = String_NewCS(SLIM_T("Overwrite and rollback this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Rollback Transaction */
			ret = TFSTransaction_Rollback(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == -1);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE2));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE2, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                 */
			/* Overwrite and commit of protectionism of a file */
			/*                                                 */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, 112);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and commit this file"));
			str = String_NewCS(SLIM_T("Overwrite and commit this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == 112);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite and commit this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("Operation check by a combination of FSMirrored and FSChecksummed and FSTransaction");
		{
			TAMSFSTransaction tran;
			TFSFile file;
			TFSFile work;
			TFSStream temp;
			TFSStream stream;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_int total_len;
			slim_byte byte_val[128];
			
			/*                                     */
			/* New making and commitment of a file */
			/*                                     */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, 0);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE3, slim_strlen(AMSFS_COMB_CASE3));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == 0);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE3));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE3, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                   */
			/* Overwrite and rollback of protectionism of a file */
			/*                                                   */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, -2635);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and rollback this file"));
			str = String_NewCS(SLIM_T("Overwrite and rollback this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Rollback Transaction */
			ret = TFSTransaction_Rollback(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == 0);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE3));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE3, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                 */
			/* Overwrite and commit of protectionism of a file */
			/*                                                 */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			total_len = 0;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, -2799);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += 4;
			
			len = slim_strlen(SLIM_T("Overwrite and commit this file"));
			str = String_NewCS(SLIM_T("Overwrite and commit this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			total_len += (4 + len);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			total_len += ret;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == total_len);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                    */
			/* Read AMSFStest.dat */
			/*                    */
			
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == -2799);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite and commit this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                        */
			/* Read AMSFStest.dat(checksum is broken) */
			/*                                        */
			/* creates my transaction */
			tran.fLockF = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockF != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockF, SLIM_T("lockf.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fLockB = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(tran.fLockB != slim_nil);
			
			ret = TFSFile_SetFileName(tran.fLockB, SLIM_T("lockb.lck"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tran.fTran = FSTransaction_New(tran.fLockF, tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, 1);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[FILE I/O Recover_01 (combination of FSExtChecksummed and FSTransaction)] ");
		{
			TAMSFSTransaction tran;
			TFSExtChecksum csum;
			TFSFile file;
			TFSFile work;
			TFSFile base_file;
			TFSStream temp;
			TFSStream stream;
			TFSTransactedItem item;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_byte byte_val[128];
			slim_bool bool_ret;
			slim_char context;
			
			/*                                       */
			/* After filing new is made, it recovers */
			/*                                       */
			
			/* Creates checksum file */
			JUTUtil_AMSFS_CareteTempFileOfExtChecksummed();
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Confirm that it is not registered with a checksum file */
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			bool_ret = JUTUtil_AMSFS_ExistChecksum(file);
			JLTUNIT_ASSERT(bool_ret == slim_false);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			/*                                                               */
			/* After the superscription of the file, it executes it recovery */
			/*                                                               */
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE1, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                    */
			/* Recovery execution after committing makes an error */
			/*                                                    */
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran != slim_nil);
			
			/* Creates TransactedItem */
			item = FSTransactedItem_New(tran.fTran, "ItemName", (slim_opaque)&context);
			JLTUNIT_ASSERT(item != slim_nil);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Set TransactedItem callback */
			TFSTransactedItem_SetExistProc(item, JUTCallback_AMSFS_TransactedItem_ExistProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallback_AMSFS_TransactedItem_CreateNewItemProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallback_AMSFS_TransactedItem_DeleteOldItemProcError);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			do {
				ret = TFSExtChecksum_Save(csum);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Commit transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, JUTCallback_AMSFS_Transaction_Recover, (slim_opaque)&context);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates checksum instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, SLIM_T("csum.sum"));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			csum = FSExtChecksum_New(file);
			JLTUNIT_ASSERT(csum != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSExtChecksummedFile_New(file, csum);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Load Checksum */
			ret = TFSExtChecksum_Load(csum);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			JUTUtil_AMSFS_DeleteTempFileOfExtChecksummed();
			JUTUtil_DeleteChecksumFile(csum);
			TFSExtChecksum_Delete(csum);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[FILE I/O Recover_02 (combination of FSChecksummed and FSTransaction)] ");
		{
			TAMSFSTransaction tran;
			TFSFile file;
			TFSFile work;
			TFSFile base_file;
			TFSStream temp;
			TFSStream stream;
			TFSTransactedItem item;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_byte byte_val[128];
			slim_char context;
			
			/*                                       */
			/* After filing new is made, it recovers */
			/*                                       */
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			/*                                                               */
			/* After the superscription of the file, it executes it recovery */
			/*                                                               */
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE1, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                    */
			/* Recovery execution after committing makes an error */
			/*                                                    */
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran != slim_nil);
			
			/* Creates TransactedItem */
			item = FSTransactedItem_New(tran.fTran, "ItemName", (slim_opaque)&context);
			JLTUNIT_ASSERT(item != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Set TransactedItem callback */
			TFSTransactedItem_SetExistProc(item, JUTCallback_AMSFS_TransactedItem_ExistProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallback_AMSFS_TransactedItem_CreateNewItemProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallback_AMSFS_TransactedItem_DeleteOldItemProcError);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			/* Commit transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, JUTCallback_AMSFS_Transaction_Recover, (slim_opaque)&context);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[FILE I/O Recover_03 (combination of FSMirrored and FSChecksummed and FSTransaction)] ");
		{
			TAMSFSTransaction tran;
			TFSFile file;
			TFSFile work;
			TFSFile base_file;
			TFSStream temp;
			TFSStream stream;
			TFSTransactedItem item;
			TString str;
			slim_int ret;
			slim_int len;
			slim_int int_val;
			slim_byte byte_val[128];
			slim_char context;
			
			/*                                       */
			/* After filing new is made, it recovers */
			/*                                       */
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			/*                                                               */
			/* After the superscription of the file, it executes it recovery */
			/*                                                               */
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Wellcome to AMSFS!"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, AMSFS_COMB_CASE1, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret != 0);
			
			/* Commit Transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, slim_nil, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Wellcome to AMSFS!"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Wellcome to AMSFS!")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(AMSFS_COMB_CASE1));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, AMSFS_COMB_CASE1, ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/*                                                    */
			/* Recovery execution after committing makes an error */
			/*                                                    */
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran != slim_nil);
			
			/* Creates TransactedItem */
			item = FSTransactedItem_New(tran.fTran, "ItemName", (slim_opaque)&context);
			JLTUNIT_ASSERT(item != slim_nil);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Set TransactedItem callback */
			TFSTransactedItem_SetExistProc(item, JUTCallback_AMSFS_TransactedItem_ExistProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallback_AMSFS_TransactedItem_CreateNewItemProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallback_AMSFS_TransactedItem_DeleteOldItemProcError);
			
			/* Start Transaction */
			ret = TFSTransaction_Begin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_WriteInt32((TFSSerializedStream)stream, len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			str = String_NewCS(SLIM_T("Overwrite this file"));
			SLIM_ASSERT(str != slim_nil);
			
			ret = TFSSerializedStream_WriteTS((TFSSerializedStream)stream, str);
			TString_Delete(str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("Do you know AMSFS?"), slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			/* Commit transaction */
			ret = TFSTransaction_Commit(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			/* Delete Instance */
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Creates transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			JLTUNIT_ASSERT(tran.fTran != slim_nil);
			
			/* Creates the base_file */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			base_file = work;
			
			/* Recover Transaction */
			ret = TFSTransaction_Recover(tran.fTran, base_file, JUTCallback_AMSFS_Transaction_Recover, (slim_opaque)&context);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Delete(base_file);
			
			/* creates file instance */
			work = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, AMSFS_WORK_PREFIX);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSTransactedFile_New(file, tran.fTran);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSChecksummedFile_New(file, AMSFS_WORK_CHECKSUM_BLOCK);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			work = (TFSFile)FSMirroredFile_New(file);
			JLTUNIT_ASSERT(work != slim_nil);
			file = work;
			
			ret = TFSFile_SetFileName(file, AMSFS_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Start Transaction */
			ret = TFSTransaction_ReadBegin(tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &temp);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			temp = (TFSStream)FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(temp != slim_nil);
			stream = temp;
			
			len = slim_strlen(SLIM_T("Overwrite this file"));
			ret = TFSSerializedStream_ReadInt32((TFSSerializedStream)stream, &int_val);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(int_val == len);
			
			ret = TFSSerializedStream_ReadNewTS((TFSSerializedStream)stream, &str);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(str, SLIM_T("Overwrite this file")) != slim_false);
			TString_Delete(str);
			
			ret = TFSStream_Read(stream, byte_val, slim_strlen(SLIM_T("Do you know AMSFS?")));
			JLTUNIT_ASSERT(ret >= 0);
			JLTUNIT_ASSERT(slim_memcmp(byte_val, SLIM_T("Do you know AMSFS?"), ret) == 0);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node01] All functions of the node filesystem are called");
		{
			TNodeFSConfig      config;
			TNodeFS            fs;
			TAMSFSAppData         appdata[3];
			TAMSFSAppData         tmp_appdata;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TNodeFSFolder      root;
			TNodeFSFolder      new_folder1;
			TNodeFSFolder      parent;
			TNodeFSNode        new_node[3];
			TNodeFSNode        tmp_node;
			TNodeFSFolderVisit visit;
			TOpaqueList        del_list;
			TString            str;
			slim_bool          bool_flg;
			slim_int           user_type;
			slim_int           i;
			slim_int           idx;
			slim_int           order[3];
			slim_int           node_id[3];
			slim_int           ret;
			slim_pix           pix;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node01]");
			slim_strcat(config.fNameFileName, "[node01]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the root */
			ret = TNodeFS_CreateRootFolder(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Creates the one folder */
			TNodeFSFolder_CreateFolder(root, "MyDoc", 5, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &new_folder1);
			
			/* Judges the folder */
			bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)new_folder1);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			
			/* Changes the folder name */
			ret = TNodeFSFolder_Rename(new_folder1, "MyAlbum", 7);		/* MyDocÅÀMyAlbum */
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(new_folder1);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyAlbum") != slim_false);
			
			/* Creates the three app nodes in the new_folder1 */
			for (i = 0; i < 3; i++) {
				ret = TNodeFSFolder_CreateAppNode(new_folder1,
					AMSFS_NODE_TYPE, NODEFS_NODE_NIL , &new_node[i]);
				JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
				/* Creates the user data */
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				/* Sets user data to the created node */
				TNodeFSNode_SetUserData(new_node[i], (slim_opaque)appdata[i]);
				
				/* Judges the app */
				bool_flg = TNodeFSNode_IsApp(new_node[i]);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				
				/* Gets the user type */
				user_type = TNodeFSNode_UserType(new_node[i]);
				JLTUNIT_ASSERT(user_type == AMSFS_NODE_TYPE);
				
				/* Gets the Parent */
				parent = TNodeFSNode_Parent(new_node[i]);
				JLTUNIT_ASSERT(parent == new_folder1);
				
				/* Gets the user data */
				tmp_appdata = (TAMSFSAppData)TNodeFSNode_UserData(new_node[i]);
				JLTUNIT_ASSERT(tmp_appdata == appdata[i]);
			}
			
			/* Changes the order of node in the new_folder1 */
			order[0] = 2;
			order[1] = 0;
			order[2] = 1;
			TNodeFSFolder_Reorder(new_folder1, order, 3);
			node_id[0] = TNodeFSNode_ID(new_node[2]);
			node_id[1] = TNodeFSNode_ID(new_node[0]);
			node_id[2] = TNodeFSNode_ID(new_node[1]);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes node data to the tree file and name file */
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					new_folder1 = (TNodeFSFolder)tmp_node;
					break;
				}
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			JLTUNIT_ASSERT(tmp_node != NODEFS_NODE_NIL);
			
			/* Visits in the new_folder1 */
			idx = 2;
			bool_flg = TNodeFSFolder_BeginVisit(new_folder1, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitLast(new_folder1, &visit);
			while (tmp_node) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					/* It is checked that the order is correct */
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					new_node[idx] = tmp_node;
					idx--;
				}
				tmp_node = TNodeFSFolder_VisitPrev(new_folder1, &visit);
			}
			TNodeFSFolder_EndVisit(new_folder1, &visit);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);			/* child is one folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(new_folder1) == 3);	/* child is three nodes */
			
			/* Moves node to the root */
			for (i = 0; i < 3; i++) {
				TNodeFSFolder_Move(root, new_node[i], NODEFS_NODE_NIL);
			}
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is one folder and three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(new_folder1) == 0);	/* no child because of having been moved */
			
			/* Deletes the app and folder in the root */
			bool_flg = TOpaqueList_Initialize(&del_list);
			SLIM_ASSERT(bool_flg != slim_false);
			
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			while (tmp_node) {
				pix = TOpaqueList_Append(&del_list, (slim_opaque)tmp_node);
				SLIM_ASSERT(pix != slim_pix_nil);
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			pix = TOpaqueList_First(&del_list);
			while (pix != slim_pix_nil) {
				tmp_node = (TNodeFSNode)TOpaqueList_GetItem(&del_list, pix);
				if (TNodeFSNode_IsFolder(tmp_node)) {
					ret = TNodeFSFolder_DeleteFolder((TNodeFSFolder)tmp_node);
					JLTUNIT_ASSERT(ret == SLIM_E_OK);
				}
				else if (TNodeFSNode_IsApp(tmp_node)) {
					ret = TNodeFSNode_DeleteNode(tmp_node);
					JLTUNIT_ASSERT(ret == SLIM_E_OK);
				}
				pix = TOpaqueList_Next(&del_list, pix);
			}
			TOpaqueList_Finalize(&del_list);
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 0);
			
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Cancels the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);			/* child is one folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(new_folder1) == 3);	/* child is three nodes */
			
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Deletes the node file system */
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node02] The appli node is made with the node file : commit");
		{
			TNodeFSConfig      config;
			TNodeFS            fs;
			TAMSFSAppData      appdata[3];
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[3];
			TNodeFSFolder      root;
			TNodeFSNode        new_node[3];
			slim_int           i;
			slim_int           ret;
			
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node02]");
			slim_strcat(config.fNameFileName, "[node02]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			for (i = 0; i < 3; i++) {
				ret =
					TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL ,
						&new_node[i]);
				JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				/* Creates the node file */
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(new_node[i]), tr, &file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				TNodeFSNode_SetUserData(new_node[i], (slim_opaque)appdata[i]);
			}
			
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes user data to the node file */
			for (i = 0; i < 3; i++) {
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the node files */
			for (i = 0; i < 3; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
				ret = JUTUtil_DeleteNodeFile(TNodeFSNode_ID(new_node[i]), SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				ret = JUTUtil_DeleteNodeFile(TNodeFSNode_ID(new_node[i]), SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				ret = JUTUtil_DeleteNodeFile(TNodeFSNode_ID(new_node[i]), SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node03] The appli node is made with the node file : rollback");
		{
			TNodeFSConfig      config;
			TNodeFS            fs;
			TAMSFSAppData      appdata[3];
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[3];
			TNodeFSFolder      root;
			TNodeFSNode        new_node[3];
			slim_int           i;
			slim_int           ret;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node03]");
			slim_strcat(config.fNameFileName, "[node03]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the root */
			ret = TNodeFS_CreateRootFolder(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Creates the three app nodes in the root */
			for (i = 0; i < 3; i++) {
				ret =
					TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL ,
						&new_node[i]);
				JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
				/* Creates the user data */
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				/* Creates the node file */
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(new_node[i]), tr, &file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				/* Sets user data to the created node */
				TNodeFSNode_SetUserData(new_node[i], (slim_opaque)appdata[i]);
			}
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes user data to the node file */
			for (i = 0; i < 3; i++) {
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			/* Writes node data to the tree file and name file */
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Cancels the editing of node */
			TNodeFS_EditCancel(fs);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Deletes the node files and node file system */
			for (i = 0; i < 3; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("[node04] The edit is fixed");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TNodeFSFolder      folder[6];
			TNodeFSNode        node[8];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node04]");
			slim_strcat(config.fNameFileName, "[node04]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);

			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);

			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyAlbum") != slim_false);
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);

			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 0;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 8; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			/* Deletes the node files and node file system */
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("[node05] The edit is canceled.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TNodeFSFolder      folder[6];
			TNodeFSNode        node[8];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node05]");
			slim_strcat(config.fNameFileName, "[node05]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);

			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0; i < 6; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[i + 1] = (TNodeFSFolder)tmp_node;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyFolder3") != slim_false);
			
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDoc") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 6;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(idx == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 8; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			/* Deletes the node files and node file system */
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node06] The directory making post-editing is done and it fixes it");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TAMSFSAppData      appdata[3];
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node06]");
			slim_strcat(config.fNameFileName, "[node06]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[2], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[2], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j =0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			for (i = 0; i < 4; i++) {
				/* Creates the node file */
				
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			for (i = 0; i < 4; i++) {
				TJUTUtil_AppData_Delete(appdata[i]);
			}
	
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					if (idx == 0) {
						folder[0] = (TNodeFSFolder)tmp_node;
					} else if (idx == 1) {
						folder[4] = (TNodeFSFolder)tmp_node;
					} else {
						SLIM_ASSERT(idx == 2);
						folder[8] = (TNodeFSFolder)tmp_node;
					}
				}
				if (TNodeFSNode_IsApp(tmp_node)) {
					node[8] = (TNodeFSNode)tmp_node;
				}
				idx++;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 4; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			for (fdx++; i < 8; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyAlbum") != slim_false);

			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyAddAlbum") != slim_false);
			
			str = TNodeFSFolder_Name(folder[4]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[6], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[6], &visit);
			idx = 0;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[6], &visit);
			}
			TNodeFSFolder_EndVisit(folder[6], &visit);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 0);	/* Not child */
	
			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node07] The directory making post-editing is done and it cancels.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TAMSFSAppData      appdata[3];
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node07]");
			slim_strcat(config.fNameFileName, "[node07]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[2], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[2], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j = 0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			for (i = 0; i < 4; i++) {
				/* Creates the node file */
				
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
	
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			for (i = 0; i < 4; i++) {
				TJUTUtil_AppData_Delete(appdata[i]);
			}
	
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0; i < 6; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[i + 1] = (TNodeFSFolder)tmp_node;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyFolder3") != slim_false);
			
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDoc") != slim_false);
			

			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 6;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(idx == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */

	
			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;

		
		JLTUNIT_TESTCASE_START("[node08] The directory deletion after it edits it is fixed.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node08]");
			slim_strcat(config.fNameFileName, "[node08]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
				
				
			}

			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 2);	/* child is own folder and own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);

			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 1;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);

			for (i=0, idx=0, fdx = 1; i < 1; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			for (fdx++; i < 3; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[1]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[3], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[3], &visit);
			idx = 0;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[3], &visit);
			}
			TNodeFSFolder_EndVisit(folder[3], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */

			/* Unnecessary file deletion */
			for (i = 1; i <= 8; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}

			/* Deletes the node files and node file system */
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node09] The directory deletion after it edits it is canceled.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node09]");
			slim_strcat(config.fNameFileName, "[node09]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
				
				
			}

			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 2);	/* child is own folder and own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0; i < 6; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[i + 1] = (TNodeFSFolder)tmp_node;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyFolder3") != slim_false);
			
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDoc") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 6;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(idx == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */

			/* Unnecessary file deletion */
			for (i = 1; i <= 8; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}

			/* Deletes the node files and node file system */
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node10] The directory making post-editing is done and the directory deletion is fixed.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TAMSFSAppData      appdata[3];
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node10]");
			slim_strcat(config.fNameFileName, "[node10]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Create transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[2], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[2], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j = 0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			for (i = 0; i < 4; i++) {
				/* Creates the node file */
				
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[j]);
				
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[9]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[10]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			for (i = 0; i < 4; i++) {
				TJUTUtil_AppData_Delete(appdata[i]);
			}
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					if (idx == 0) {
						folder[0] = (TNodeFSFolder)tmp_node;
					} else if (idx == 1) {
						folder[1] = (TNodeFSFolder)tmp_node;
					} else {
						SLIM_ASSERT(idx == 2);
						folder[5] = (TNodeFSFolder)tmp_node;
					}
				}
				if (TNodeFSNode_IsApp(tmp_node)) {
					node[7] = (TNodeFSNode)tmp_node;
				}
				idx++;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 1; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			for (fdx++; i < 5; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[1]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[3], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[3], &visit);
			idx = 0;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[3], &visit);
			}
			TNodeFSFolder_EndVisit(folder[3], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 3);	/* child is three nodes */

			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node11] The directory making post-editing is done and the directory deletion is canceled.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TAMSFSAppData      appdata[3];
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node11]");
			slim_strcat(config.fNameFileName, "[node11]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[2], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[2], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j = 0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			for (i = 0; i < 4; i++) {
				/* Creates the node file */
				
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				ret = TJUTUtil_AppData_WriteToFile(appdata[i], file[i]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[9]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[10]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */

			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			for (i = 0; i < 4; i++) {
				TJUTUtil_AppData_Delete(appdata[i]);
			}
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0; i < 6; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[i + 1] = (TNodeFSFolder)tmp_node;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyFolder3") != slim_false);
			
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDoc") != slim_false);
			

			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 6;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(idx == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;

		
		JLTUNIT_TESTCASE_START("[node12] The directory after it edits it is deleted, the directory is fixed, and making is fixed.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node12]");
			slim_strcat(config.fNameFileName, "[node12]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
				
				
			}

			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 2);	/* child is two nodes */

			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[0], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[0], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j = 0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[8]) == 0);	/* Not child */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);

			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					if (idx == 0) {
						folder[0] = (TNodeFSFolder)tmp_node;
					} else if (idx == 1) {
						folder[2] = (TNodeFSFolder)tmp_node;
					} else {
						SLIM_ASSERT(idx == 2);
						folder[6] = (TNodeFSFolder)tmp_node;
					}
				}
				if (TNodeFSNode_IsApp(tmp_node)) {
					node[11] = (TNodeFSNode)tmp_node;
				}
				idx++;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);

			for (i=0, idx=0, fdx = 1; i < 2; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			for (fdx++; i < 7; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}

			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDirectory") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[4], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[4], &visit);
			idx = 0;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(node_id[idx] == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[4], &visit);
			}
			TNodeFSFolder_EndVisit(folder[4], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */

			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node13] The directory after it edits it is deleted, the directory is canceled, and making is canceled.");
		{
			TNodeFSFolder      root;
			TNodeFSConfig      config;
			TNodeFS            fs;
			TFSTransaction     tr;
			TFSFile            lockfile_f;
			TFSFile            lockfile_b;
			TAMSFSWritesFiles  file[4];
			TNodeFSFolder      folder[9];
			TNodeFSNode        node[12];
			TNodeFSFolderVisit visit;
			TNodeFSNode        tmp_node;
			TString            str;
			slim_int           ret;
			slim_int           idx;
			slim_int           fdx;
			slim_int           i, j;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node13]");
			slim_strcat(config.fNameFileName, "[node13]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			ret = TNodeFS_EditStart(fs, tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge(fs, node_id);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0, fdx = 1; i < 6; i++) {
				if (TNodeFSFolder_ChildrenCount(folder[i]) == 0) {
					fdx += 1;
					continue;
				}
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[fdx] = (TNodeFSFolder)tmp_node;
						fdx += 1;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
				
				
			}

			/* Deletes the node */
			ret = TNodeFSNode_DeleteNode(node[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSNode_DeleteNode(node[7]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the folder */
			ret = TNodeFSFolder_DeleteFolder(folder[1]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFSFolder_DeleteFolder(folder[2]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and onw nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and onw nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and onw nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 2);	/* child is twn nodes */
			
			/* Create folder */
			TNodeFSFolder_CreateFolder(root, "AddFolder1", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[6]);

			TNodeFSFolder_CreateFolder(folder[0], "AddFolder2", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[7]);

			TNodeFSFolder_CreateFolder(folder[5], "AddFolder3", 10, AMSFS_NODE_TYPE,
			                           NODEFS_NODE_NIL, &folder[8]);
			
			/* Create node */
			TNodeFSFolder_CreateAppNode(root, AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[8]);
			TNodeFSFolder_CreateAppNode(folder[0], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[9]);
			TNodeFSFolder_CreateAppNode(folder[7], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[10]);
			TNodeFSFolder_CreateAppNode(folder[4], AMSFS_NODE_TYPE, NODEFS_NODE_NIL, &node[11]);
			
			/* ID of made folder and node is confirmed. */
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[6]) == -8);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[7]) == -9);
			JLTUNIT_ASSERT(TNodeFSNode_ID((TNodeFSNode)folder[8]) == -10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[8]) == 9);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[9]) == 10);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[10]) == 11);
			JLTUNIT_ASSERT(TNodeFSNode_ID(node[11]) == 12);
			
			for (i = 8, j = 0; i < 12; i++, j++) {
				ret = JUTUtil_AppData_NewFileForWrite(TNodeFSNode_ID(node[i]), tr, &file[j]);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			/* The content of the node is changed */
			JUTUtil_AMSFS_ChangeProcessinge2(fs, root, folder, node);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 4);			/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 4);	/* child is two folder and two nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[6]) == 0);	/* Not child */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[7]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[8]) == 0);	/* Not child */
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
	
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);

			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			idx = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder[idx] = (TNodeFSFolder)tmp_node;
				}
				idx = 3;
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			for (i=0, idx=0; i < 6; i++) {
				bool_flg = TNodeFSFolder_BeginVisit(folder[i], &visit);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				tmp_node = TNodeFSFolder_VisitFirst(folder[i], &visit);
				while (tmp_node) {
					if (TNodeFSNode_IsFolder(tmp_node)) {
						folder[i + 1] = (TNodeFSFolder)tmp_node;
					}
					else if (TNodeFSNode_IsApp(tmp_node)) {
						node[idx] = (TNodeFSNode)tmp_node;
						idx += 1;
					}
					tmp_node = TNodeFSFolder_VisitNext(folder[i], &visit);
				}
				TNodeFSFolder_EndVisit(folder[i], &visit);
			}
			
			/* Gets the folder name */
			str = TNodeFSFolder_Name(folder[2]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyFolder3") != slim_false);
			
			str = TNodeFSFolder_Name(folder[3]);
			JLTUNIT_ASSERT(TString_EqualCS(str, "MyDoc") != slim_false);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(folder[5], &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder[5], &visit);
			idx = 6;
			while (tmp_node != NODEFS_NODE_NIL) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					JLTUNIT_ASSERT(idx == TNodeFSNode_ID(tmp_node));
					idx++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder[5], &visit);
			}
			TNodeFSFolder_EndVisit(folder[5], &visit);

			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 2);			/* child is two folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[0]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[1]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[2]) == 1);	/* child is own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[3]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[4]) == 2);	/* child is own folder and own nodes */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder[5]) == 3);	/* child is three nodes */

			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				JUTUtil_AMSFS_TAMSFSWritesFiles_Delete(file[i]);
			}
			
			/* Unnecessary file deletion */
			for (i = 1; i <= 12; i++) {
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".msg"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".adf"));
				SLIM_ASSERT(ret == SLIM_E_OK);
				
				ret = JUTUtil_DeleteNodeFile(i, SLIM_T(".jar"));
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			TNodeFS_Delete(fs);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node14] Delete app nodes : commit");
		{
			TNodeFSConfig  config;
			TNodeFSFolder  root;
			TNodeFSNode    *visit_node;
    		TNodeFS        fs;
			TFSTransaction tr;
			TFSFile        lockfile_f;
			TFSFile        lockfile_b;
			TOpaqueList    target_list;
			TListVisit     visit;
			slim_int       ret;
			slim_bool      ret_bool;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node14]");
			slim_strcat(config.fNameFileName, "[node14]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the state file */
			ret = JUTUtil_CreateStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes app nodes */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			ret_bool = TOpaqueList_Initialize(&target_list);
			SLIM_ASSERT(ret_bool == slim_true);
			
			ret = JUTUtil_CollectTargetApps(root, &target_list);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TOpaqueList_Length(&target_list);
			SLIM_ASSERT(ret == 8);
			
			ret_bool = TOpaqueList_BeginVisit(&target_list, slim_pix_nil, &visit);
			SLIM_ASSERT(ret_bool == slim_true);
			visit_node = (TNodeFSNode *)TOpaqueList_VisitFirst(&target_list, &visit);
			while (visit_node) {
				/* Deletes the node and node files */
				ret = JUTUtil_DeleteAppNode(*visit_node);
				SLIM_ASSERT(ret == SLIM_E_OK);
				visit_node = (TNodeFSNode *)TOpaqueList_VisitNext(&target_list, &visit);
			}
			TOpaqueList_EndVisit(&target_list, &visit);
			
			TOpaqueList_Finalize(&target_list);
			
			/* It is checked that all app nodes have been deleted */
			ret_bool = TOpaqueList_Initialize(&target_list);
			SLIM_ASSERT(ret_bool == slim_true);
			ret = JUTUtil_CollectTargetApps(root, &target_list);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TOpaqueList_Length(&target_list);
			SLIM_ASSERT(ret == 0);
			TOpaqueList_Finalize(&target_list);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes node data to the tree file and name file */
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction commit */
			ret = TFSTransaction_Commit(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			ret = JUTUtil_DeleteStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_Delete(fs);
			
			/* It is checked that the state file exists */
			ret_bool = JUTUtil_IsStateFileExist();
			SLIM_ASSERT(ret_bool == slim_false);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node15] Delete app nodes : rollback");
		{
			TNodeFSConfig  config;
			TNodeFSFolder  root;
			TNodeFSNode    *visit_node;
    		TNodeFS        fs;
			TFSTransaction tr;
			TFSFile        lockfile_f;
			TFSFile        lockfile_b;
			TOpaqueList    target_list;
			TListVisit     visit;
			slim_int       ret;
			slim_bool      ret_bool;
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node15]");
			slim_strcat(config.fNameFileName, "[node15]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the node */
			JUTUtil_AMSFS_CreateDefaultNodeTree(fs);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the state file */
			ret = JUTUtil_CreateStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the transaction */
			tr = JUTUtil_AMSFS_CreateTransaction(&lockfile_f, &lockfile_b);
			SLIM_ASSERT(tr);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tr);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes app nodes */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			ret_bool = TOpaqueList_Initialize(&target_list);
			SLIM_ASSERT(ret_bool == slim_true);
			
			ret = JUTUtil_CollectTargetApps(root, &target_list);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TOpaqueList_Length(&target_list);
			SLIM_ASSERT(ret == 8);
			
			ret_bool = TOpaqueList_BeginVisit(&target_list, slim_pix_nil, &visit);
			SLIM_ASSERT(ret_bool == slim_true);
			visit_node = (TNodeFSNode *)TOpaqueList_VisitFirst(&target_list, &visit);
			while (visit_node) {
				/* Deletes the node and node files */
				ret = JUTUtil_DeleteAppNode(*visit_node);
				SLIM_ASSERT(ret == SLIM_E_OK);
				visit_node = (TNodeFSNode *)TOpaqueList_VisitNext(&target_list, &visit);
			}
			TOpaqueList_EndVisit(&target_list, &visit);
			
			TOpaqueList_Finalize(&target_list);
			
			/* It is checked that all app nodes have been deleted */
			ret_bool = TOpaqueList_Initialize(&target_list);
			SLIM_ASSERT(ret_bool == slim_true);
			ret = JUTUtil_CollectTargetApps(root, &target_list);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TOpaqueList_Length(&target_list);
			SLIM_ASSERT(ret == 0);
			TOpaqueList_Finalize(&target_list);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes node data to the tree file and name file */
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			/* Transaction rollback */
			ret = TFSTransaction_Rollback(tr);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Cancels the editing of node */
			TNodeFS_EditCancel(fs);
			
			/* Deletes the transaction */
			TFSTransaction_Delete(tr);
			TFSFile_Delete(lockfile_f);
			TFSFile_Delete(lockfile_b);
			
			TNodeFS_Delete(fs);
			
			/* It is checked that the state file exists */
			ret_bool = JUTUtil_IsStateFileExist();
			SLIM_ASSERT(ret_bool == slim_true);
			ret = JUTUtil_DeleteStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node16] Node recovery and management file writing success");
		{
			TNodeFS            fs;
			TNodeFSConfig      config;
			TNodeFSFolder      root;
			TNodeFSFolder      new_folder1;
			TNodeFSFolder      parent;
			TNodeFSFolder      folder;
			TNodeFSNode        new_node[3];
			TNodeFSNode        tmp_node;
			TNodeFSNode        node[3];
			TNodeFSFolderVisit visit;
			TAMSFSTransaction  tran;
			TFSFile            file[4];
			TAMSFSAppData      appdata[3];
			TAMSFSAppData      tmp_appdata;
			slim_int           user_type;
			slim_int           ret;
			slim_int           idx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Create State File */
			ret = JUTUtil_CreateStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node16]");
			slim_strcat(config.fNameFileName, "[node16]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the root */
			ret = TNodeFS_CreateRootFolder(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Creates the one folder */
			TNodeFSFolder_CreateFolder(root, "MyFolder", 8, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &new_folder1);
			
			/* Judges the folder */
			bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)new_folder1);
			JLTUNIT_ASSERT(bool_flg != slim_false);

			/* Creates the three app nodes in the new_folder1 */
			for (i = 0, idx = 0; i < 3; i++) {
				ret = TNodeFSFolder_CreateAppNode(new_folder1,
					AMSFS_NODE_TYPE, NODEFS_NODE_NIL , &new_node[i]);
				JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
				/* Creates the user data */
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				/* Sets user data to the created node */
				TNodeFSNode_SetUserData(new_node[i], (slim_opaque)appdata[i]);
				
				/* Judges the app */
				bool_flg = TNodeFSNode_IsApp(new_node[i]);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				
				/* Gets the user type */
				user_type = TNodeFSNode_UserType(new_node[i]);
				JLTUNIT_ASSERT(user_type == AMSFS_NODE_TYPE);
				
				/* Gets the Parent */
				parent = TNodeFSNode_Parent(new_node[i]);
				JLTUNIT_ASSERT(parent == new_folder1);
				
				/* Gets the user data */
				tmp_appdata = (TAMSFSAppData)TNodeFSNode_UserData(new_node[i]);
				JLTUNIT_ASSERT(tmp_appdata == appdata[i]);
				
				/* Gets the node id */
				node_id[i] = TNodeFSNode_ID(new_node[i]);
				
				/* Creates the node file */
				if (i != 2) {
					ret = JUTUtil_AppData_NewFileForWriteWithExtension(TNodeFSNode_ID(new_node[i]), tran.fTran, SLIM_T(".adf"), &file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
				
				/* Creates the node file */
				if (i != 1) {
					ret = JUTUtil_AppData_NewFileForWriteWithExtension(TNodeFSNode_ID(new_node[i]), tran.fTran, SLIM_T(".jar"), &file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
			}
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);

			/* Writes user data to the node file */
			for (i = 0, idx = 0; i < 3; i++) {
				if (i != 2) {
					ret = TJUTUtil_AppData_Write(appdata[i], file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
				
				if (i != 1) {
					ret = TJUTUtil_AppData_Write(appdata[i], file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
			}
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);			/* child is own folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(new_folder1) == 3);	/* child is three nodes */
			
			/* Writes node data to the tree file and name file */
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction commit */
			ret = TFSTransaction_Commit(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Whether the state file exists is confirmed */
			bool_flg = JUTUtil_IsStateFileExist();
			SLIM_ASSERT(bool_flg != slim_false);
			
			/* Creates the transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Node deleteion that there is lack in node file */
			JUTUtil_ForEach(root, JUTUtil_RecoverNodeProc, slim_nil);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes node data to the tree file and name file */
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction commit */
			ret = TFSTransaction_Commit(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder = (TNodeFSFolder)tmp_node;
				}
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			bool_flg = TNodeFSFolder_BeginVisit(folder, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder, &visit);
			i = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					node[i] = tmp_node;
					i++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);		/* child is own folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder) == 1);	/* child is own nodes */
			
			/* Node id check */
			JLTUNIT_ASSERT(node_id[0] == TNodeFSNode_ID(node[0]));
			
			/* file exist */
			JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[0], SLIM_T(".adf")) > 0);
			JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[0], SLIM_T(".jar")) > 0);
			
			for (i = 1; i < 3; i++) {
				JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[i], SLIM_T(".adf")) <= 0);
				JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[i], SLIM_T(".jar")) <= 0);
			}

			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				TFSFile_Delete(file[i]);
			}
			
			ret = JUTUtil_DeleteNodeFile(node_id[0], SLIM_T(".adf"));
			SLIM_ASSERT(ret == SLIM_E_OK);
				
			ret = JUTUtil_DeleteNodeFile(node_id[0], SLIM_T(".jar"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_Delete(fs);
			ret = JUTUtil_DeleteStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("[node17] Node recovery and management file writing cancell");
		{
			TNodeFS            fs;
			TNodeFSConfig      config;
			TNodeFSFolder      root;
			TNodeFSFolder      new_folder1;
			TNodeFSFolder      parent;
			TNodeFSFolder      folder;
			TNodeFSNode        new_node[3];
			TNodeFSNode        tmp_node;
			TNodeFSNode        node[3];
			TNodeFSFolderVisit visit;
			TAMSFSTransaction  tran;
			TFSFile            file[4];
			TAMSFSAppData      appdata[3];
			TAMSFSAppData      tmp_appdata;
			slim_int           user_type;
			slim_int           ret;
			slim_int           idx;
			slim_int           i;
			slim_int           node_id[3];
			slim_bool          bool_flg;
			
			/* Create State File */
			ret = JUTUtil_CreateStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the node file system */
			JUTUtil_AMSFS_Node_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "[node17]");
			slim_strcat(config.fNameFileName, "[node17]");
			fs = NodeFS_New(&config);
			JLTUNIT_ASSERT(fs != slim_nil);
			JUTUtil_AMSFS_Node_ClearConfig(&config);
			
			/* Creates the transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Creates the root */
			ret = TNodeFS_CreateRootFolder(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Creates the one folder */
			TNodeFSFolder_CreateFolder(root, "MyFolder", 8, AMSFS_NODE_TYPE,
				NODEFS_NODE_NIL, &new_folder1);
			
			/* Judges the folder */
			bool_flg = TNodeFSNode_IsFolder((TNodeFSNode)new_folder1);
			JLTUNIT_ASSERT(bool_flg != slim_false);

			/* Creates the three app nodes in the new_folder1 */
			for (i = 0, idx = 0; i < 3; i++) {
				ret = TNodeFSFolder_CreateAppNode(new_folder1,
					AMSFS_NODE_TYPE, NODEFS_NODE_NIL , &new_node[i]);
				JLTUNIT_ASSERT(ret == SLIM_E_OK);
				
				/* Creates the user data */
				appdata[i] = JUTUtil_AppData_New();
				SLIM_ASSERT(appdata[i]);
				
				/* Sets user data to the created node */
				TNodeFSNode_SetUserData(new_node[i], (slim_opaque)appdata[i]);
				
				/* Judges the app */
				bool_flg = TNodeFSNode_IsApp(new_node[i]);
				JLTUNIT_ASSERT(bool_flg != slim_false);
				
				/* Gets the user type */
				user_type = TNodeFSNode_UserType(new_node[i]);
				JLTUNIT_ASSERT(user_type == AMSFS_NODE_TYPE);
				
				/* Gets the Parent */
				parent = TNodeFSNode_Parent(new_node[i]);
				JLTUNIT_ASSERT(parent == new_folder1);
				
				/* Gets the user data */
				tmp_appdata = (TAMSFSAppData)TNodeFSNode_UserData(new_node[i]);
				JLTUNIT_ASSERT(tmp_appdata == appdata[i]);
				
				/* Gets the node id */
				node_id[i] = TNodeFSNode_ID(new_node[i]);
				
				/* Creates the node file */
				if (i != 2) {
					ret = JUTUtil_AppData_NewFileForWriteWithExtension(TNodeFSNode_ID(new_node[i]), tran.fTran, SLIM_T(".adf"), &file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
				
				/* Creates the node file */
				if (i != 1) {
					ret = JUTUtil_AppData_NewFileForWriteWithExtension(TNodeFSNode_ID(new_node[i]), tran.fTran, SLIM_T(".jar"), &file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
			}
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);

			/* Writes user data to the node file */
			for (i = 0, idx = 0; i < 3; i++) {
				if (i != 2) {
					ret = TJUTUtil_AppData_Write(appdata[i], file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
				
				if (i != 1) {
					ret = TJUTUtil_AppData_Write(appdata[i], file[idx]);
					SLIM_ASSERT(ret == SLIM_E_OK);
					idx++;
				}
			}
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);			/* child is own folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(new_folder1) == 3);	/* child is three nodes */
			
			/* Writes node data to the tree file and name file */
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Transaction commit */
			ret = TFSTransaction_Commit(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditEnd(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Whether the state file exists is confirmed */
			bool_flg = JUTUtil_IsStateFileExist();
			SLIM_ASSERT(bool_flg != slim_false);
			
			/* Creates the transaction */
			tran.fTran = JUTUtil_AMSFS_CreateTransaction(&tran.fLockF, &tran.fLockB);
			SLIM_ASSERT(tran.fTran);
			
			/* Loads the node from the tree file and name file */
			do {
				ret = TNodeFS_Load(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Starts the editing of node */
			ret = TNodeFS_EditStart(fs, tran.fTran);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Node deleteion that there is lack in node file */
			JUTUtil_ForEach(root, JUTUtil_RecoverNodeProc, slim_nil);
			
			/* Transaction begin */
			ret = TFSTransaction_Begin(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Writes node data to the tree file and name file */
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			do {
				ret = TNodeFS_EditWrite(fs);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			/* Transaction commit */
			ret = TFSTransaction_Rollback(tran.fTran);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			/* Ends the editing of node */
			TNodeFS_EditCancel(fs);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* Deletes the transaction */
			JUTUtil_TAMSFSTransaction_Finalize(&tran);
			
			/* Gets the root */
			root = TNodeFS_RootFolder(fs);
			JLTUNIT_ASSERT(root != NODEFS_NODE_NIL);
			
			/* Visits in the route */
			bool_flg = TNodeFSFolder_BeginVisit(root, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(root, &visit);
			while (tmp_node) {
				if (TNodeFSNode_IsFolder(tmp_node)) {
					folder = (TNodeFSFolder)tmp_node;
				}
				tmp_node = TNodeFSFolder_VisitNext(root, &visit);
			}
			TNodeFSFolder_EndVisit(root, &visit);
			
			bool_flg = TNodeFSFolder_BeginVisit(folder, &visit);
			JLTUNIT_ASSERT(bool_flg != slim_false);
			tmp_node = TNodeFSFolder_VisitFirst(folder, &visit);
			i = 0;
			while (tmp_node) {
				if (TNodeFSNode_IsApp(tmp_node)) {
					node[i] = tmp_node;
					i++;
				}
				tmp_node = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			/* Gets the number of child nodes in the parent folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(root) == 1);		/* child is own folder */
			JLTUNIT_ASSERT(TNodeFSFolder_ChildrenCount(folder) == 3);	/* child is three nodes */
			
			/* Node id check */
			JLTUNIT_ASSERT(node_id[0] == TNodeFSNode_ID(node[0]));
			
			/* file exist */
			JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[0], SLIM_T(".adf")) > 0);
			JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[0], SLIM_T(".jar")) > 0);
			
			for (i = 1; i < 3; i++) {
				JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[i], SLIM_T(".adf")) <= 0);
				JLTUNIT_ASSERT(JUTUtil_ExistNodeFile(node_id[i], SLIM_T(".jar")) <= 0);
			}

			/* Deletes the node files and node file system */
			for (i = 0; i < 4; i++) {
				TFSFile_Delete(file[i]);
			}
			
			ret = JUTUtil_DeleteNodeFile(node_id[0], SLIM_T(".adf"));
			SLIM_ASSERT(ret == SLIM_E_OK);
				
			ret = JUTUtil_DeleteNodeFile(node_id[0], SLIM_T(".jar"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_Delete(fs);
			ret = JUTUtil_DeleteStateFile();
			SLIM_ASSERT(ret == SLIM_E_OK);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of all FS class */
void
amsfs_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* AMSFS Combination test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "AMSFS", "AMSFS",
										JLTUNIT_TEST_EXECUTION_TYPE_DAILY, JUTSuite_AMSFSCombinationTest );
	SLIM_ASSERT(ret);
}
#endif /* FS_TEST */
