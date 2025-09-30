/*
 * amsfs.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined AMSFS_H
#define AMSFS_H

#include <slim/libcore.h>
#include <slim/private/version.h>
#ifdef FS_TEST
#include <unittest/jltunittest.h>
#endif /* FS_TEST */

#if 1  /* For Widget Manager */
#include <slim/widget/widgetmanager/libwidgetmgr/widgetmgr_lib_peer.h>
#endif

SLIM_BEGIN_C_LINKAGE

/* File class ID */
enum {
	AMSFS_FILE_ID_FSFILE,
	AMSFS_FILE_ID_FSSLIMFILE,
	AMSFS_FILE_ID_FSCHECKSUMMEDFILE,
	AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE,
	AMSFS_FILE_ID_FSMIRROREDFILE,
	AMSFS_FILE_ID_FSTRANSACTEDFILE,
	AMSFS_FILE_ID_FSTRANSACTION,
	AMSFS_FILE_ID_FSTRANSACTEDITEM
};

/* Stream class ID */
enum {
	AMSFS_STREAM_ID_FSSTREAM,
	AMSFS_STREAM_ID_FSSLIMSTREAM,
	AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM,
	AMSFS_STREAM_ID_FSEXTCHECKSUMMEDSTREAM,
	AMSFS_STREAM_ID_FSMIRROREDSTREAM,
	AMSFS_STREAM_ID_FSSERIALIZEDSTREAM
};

/* Error code for file system */
enum {
	SLIM_FS_E_ILLEGAL_STATE = SLIM_E_enum_tail - 1,
	SLIM_FS_E_OPEN          = SLIM_E_enum_tail - 2,
	SLIM_FS_E_DELETE        = SLIM_E_enum_tail - 3,
	SLIM_FS_E_READ          = SLIM_E_enum_tail - 4,
	SLIM_FS_E_WRITE         = SLIM_E_enum_tail - 5,
	SLIM_FS_E_SEEK          = SLIM_E_enum_tail - 6,
	SLIM_FS_E_EXIST         = SLIM_E_enum_tail - 7,
	SLIM_FS_E_TOOMANY       = SLIM_E_enum_tail - 8
};

/* File Open Mode */
enum {
	FS_OPENMODE_READ,
	FS_OPENMODE_WRITE
};

/* Function Type */
#define AMSFS_API
#define AMSFS_OVERRIDING
#define AMSFS_PROTECTED

/* Memory Control */
#ifdef FS_TEST
#define fs_handle_alloc(size)        (TJltUnitTest_HandleAlloc(JltUnitTest_GetInstance(), (size)))
#define fs_handle_lock(h)            (TJltUnitTest_HandleLock(JltUnitTest_GetInstance(), (h)))
#define fs_handle_unlock(h)          (TJltUnitTest_HandleUnlock(JltUnitTest_GetInstance(), (h)))
#define fs_handle_locate(h)          (TJltUnitTest_HandleLocate(JltUnitTest_GetInstance(), (h)))
#define fs_handle_unlocate(h)        (TJltUnitTest_HandleUnlocate(JltUnitTest_GetInstance(), (h)))
#define fs_handle_free(h)            (TJltUnitTest_HandleFree(JltUnitTest_GetInstance(), (h)))
#define fs_memory_alloc(size)        (TJltUnitTest_Malloc(JltUnitTest_GetInstance(), (size)))
#define fs_memory_realloc(ptr, size) (TJltUnitTest_Realloc(JltUnitTest_GetInstance(), (ptr), (size)))
#define fs_memory_free(ptr)          (TJltUnitTest_Free(JltUnitTest_GetInstance(), (ptr)))
#else  /* !defined FS_TEST */
#define fs_handle_alloc(size)        (slim_handle_alloc((size)))
#define fs_handle_lock(h)            (slim_handle_lock((h)))
#define fs_handle_unlock(h)          (slim_handle_unlock((h)))
#define fs_handle_locate(h)          (slim_handle_locate((h)))
#define fs_handle_unlocate(h)        (slim_handle_unlocate((h)))
#define fs_handle_free(h)            (slim_handle_free((h)))
#define fs_memory_alloc(size)        (slim_memory_alloc((size)))
#define fs_memory_realloc(ptr, size) (slim_memory_realloc((ptr), (size)))
#define fs_memory_free(ptr)          (slim_memory_free((ptr)))
#endif /* !defined FS_TEST */

/* File Control */
#ifdef FS_TEST
typedef struct TAMSFSPeerFuncTbl_ {
	slim_int (*fFileOpenPeer)(slim_char *in_filename,slim_int in_flag);
	void     (*fFileClosePeer)(slim_int in_desc);
	slim_int (*fFileDeletePeer)(slim_char *in_filename);
	slim_int (*fFileReadPeer)(slim_int in_desc, void *out_buf, slim_int in_len);
	slim_int (*fFileSeekPeer)(slim_int in_desc,slim_int in_offset,slim_int in_origin);
	slim_int (*fFileWritePeer)(slim_int in_desc, void *in_buf, slim_int in_len);
	slim_int (*fFileExtGetSizePeer)(slim_char *in_filename);
} TAMSFSPeerFuncTbl;

TAMSFSPeerFuncTbl *AMSFS_GetPeerFuncTbl(void);
void AMSFS_InitializePeerFuncTbl(void);

#define FS_slimFileOpenPeer(f,flg)    (AMSFS_GetPeerFuncTbl()->fFileOpenPeer((f),(flg)))
#define FS_slimFileClosePeer(d)       (AMSFS_GetPeerFuncTbl()->fFileClosePeer((d)))
#define FS_slimFileDeletePeer(f)      (AMSFS_GetPeerFuncTbl()->fFileDeletePeer((f)))
#define FS_slimFileReadPeer(d, b, l)  (AMSFS_GetPeerFuncTbl()->fFileReadPeer((d), (b), (l)))
#define FS_slimFileSeekPeer(d, f, r)  (AMSFS_GetPeerFuncTbl()->fFileSeekPeer((d), (f), (r)))
#define FS_slimFileWritePeer(d, b, l) (AMSFS_GetPeerFuncTbl()->fFileWritePeer((d), (b), (l)))
#define FS_slimFileExtGetSizePeer(f)  (AMSFS_GetPeerFuncTbl()->fFileExtGetSizePeer((f)))
#else  /* !defined FS_TEST */
#define FS_slimFileOpenPeer(f,flg)    (slimFileOpenPeer((f), (flg)))
#define FS_slimFileClosePeer(d)       (slimFileClosePeer((d)))
#define FS_slimFileDeletePeer(d)      (slimFileDeletePeer((d)))
#define FS_slimFileReadPeer(d, b, l)  (slimFileReadPeer((d), (b), (l)))
#define FS_slimFileSeekPeer(d, f, r)  (slimFileSeekPeer((d), (f), (r)))
#define FS_slimFileWritePeer(d, b, l) (slimFileWritePeer((d), (b), (l)))
#define FS_slimFileExtGetSizePeer(f)  (slimFileExtGetSizePeer((f)))
#endif /* !defined FS_TEST */

/* Utility Function */
slim_int AMSFSUtil_CreateFileNamePair(const slim_char *in_filename,
									  slim_char in_pairname1, slim_char in_pairname2,
									  TString *out_filename1, TString *out_filename2);

SLIM_END_C_LINKAGE

#endif /* !AMSFS_H */
