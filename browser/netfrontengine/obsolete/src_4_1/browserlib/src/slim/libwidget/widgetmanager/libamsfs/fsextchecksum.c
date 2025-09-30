/*
 * fsextchecksum.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fsextchecksum_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define FSExtChecksum_HashFind(i, k, v) (slim_pix)(THash_Find1((i), (slim_opaque)(k), (v)))

static slim_int
TFSExtChecksum_Initialize(TFSExtChecksum self, TFSFile in_file);
static void
TFSExtChecksum_HashClear(TFSExtChecksum self);
static slim_int
TFSExtChecksum_HashAddItem(TFSExtChecksum self);
static slim_int
TFSExtChecksum_HashGetItem(TFSExtChecksum self, slim_byte *checksum_buf);

static slim_opaque
FSExtChecksum_GetHashKeyProc(void *in_located_item);
static slim_int
FSExtChecksum_ItemHashProc(slim_opaque in_key_coll, slim_opaque in_item_key);
static slim_int
FSExtChecksum_ExtHashProc(slim_opaque in_ext_key);
static slim_bool
FSExtChecksum_EqualProc(slim_opaque in_key_coll, slim_opaque in_item_key,
                     slim_opaque in_ext_key,  slim_int in_full_hash);
static void*
FSChecksum_LockItemProc(slim_opaque in_item_coll, slim_opaque in_item);
static void
FSChecksum_UnlockItemProc(slim_opaque in_item_coll, slim_opaque in_item);

/**
 * @brief Creates an instance of TFSExtChecksum
 *
 * @param[in] in_checksum_file TFSFile instance of external file that maintains checksum.
 *
 * @return  Address of TFSChecksummedFile
 */
AMSFS_API TFSExtChecksum
FSExtChecksum_New(TFSFile in_checksum_file)
{
	TFSExtChecksum self;
	
	self = (TFSExtChecksum)fs_handle_alloc(sizeof(iTFSExtChecksum));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	if (TFSExtChecksum_Initialize(self, in_checksum_file) != SLIM_E_OK) {
		fs_handle_free((slim_handle)self);
		return slim_nil;
	}
	
	return self;
}

/**
 * @brief Checksum information is read from the specified file, and it stores it in the memory
 *
 * @param[in] self instance of TFSExtChecksum
 *
 * @return SLIM_E_OK               Load succeeded
 * @return SLIM_E_WOULDBLOCK       Necessary to call this function
 * @return SLIM_FS_E_ILLEGAL_STATE Status illegal
 * @return SLIM_E_NOMEM            Memory shortage
 * @return etc...                  Internal processing error
 */
AMSFS_API slim_int
TFSExtChecksum_Load(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	if (iself->fState == FSEXTCHECKSUM_FILE_SAVE_OPEN) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	if (iself->fState == FSEXTCHECKSUM_FILE_NOT_OPEN) {
		TFSExtChecksum_HashClear(self);
		iself->fFileSize = TFSFile_Size(iself->fTransfer);
		if (iself->fFileSize < 0) {
			ret = iself->fFileSize;
			goto exit_0;
		}
		iself->fBuffOffset = 0;
		iself->fChecksumBuff = fs_memory_alloc(iself->fFileSize);
		if (iself->fChecksumBuff == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
		ret = TFSFile_Open(iself->fTransfer, FS_OPENMODE_READ, &iself->fStream);
		if (ret != SLIM_E_OK) {
			goto exit_1;
		}
		iself->fState = FSEXTCHECKSUM_FILE_LOAD_OPEN;
	}
	SLIM_ASSERT(iself->fState == FSEXTCHECKSUM_FILE_LOAD_OPEN);
	
	ret = TFSStream_Read(iself->fStream, &iself->fChecksumBuff[iself->fBuffOffset],
	                     iself->fFileSize - iself->fBuffOffset);
	if (ret < 0 && ret != SLIM_E_WOULDBLOCK) {
		(void)TFSStream_Close(iself->fStream);
		TFSStream_Delete(iself->fStream);
		iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
		goto exit_1;
	}
	if (ret == SLIM_E_WOULDBLOCK) {
		goto exit_0;
	}
	iself->fBuffOffset += ret;
	if (ret == 0 && iself->fBuffOffset < iself->fFileSize) {
		(void)TFSStream_Close(iself->fStream);
		TFSStream_Delete(iself->fStream);
		iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
		ret = SLIM_FS_E_READ;
		goto exit_1;
	}
	if (ret > 0 && iself->fBuffOffset < iself->fFileSize) {
		ret = SLIM_E_WOULDBLOCK;
		goto exit_0;
	}
	
	ret = TFSStream_Close(iself->fStream);
	TFSStream_Delete(iself->fStream);
	iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
	if (ret != SLIM_E_OK) {
		goto  exit_1;
	}
	
	ret = TFSExtChecksum_HashAddItem(self);
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	
exit_1:
	fs_memory_free(iself->fChecksumBuff);
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

/**
 * @brief Checksum information stored in the memory is written
 *
 * @param[in] self instance of TFSExtChecksum
 *
 * @return SLIM_E_OK               Save succeeded
 * @return SLIM_E_WOULDBLOCK       Necessary to call this function
 * @return SLIM_FS_E_ILLEGAL_STATE Status illegal
 * @return etc...                  Internal processing error
 */
AMSFS_API slim_int
TFSExtChecksum_Save(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	if (iself->fState == FSEXTCHECKSUM_FILE_LOAD_OPEN) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	if (iself->fState == FSEXTCHECKSUM_FILE_NOT_OPEN) {
		iself->fFileSize = TFSExtChecksum_HashGetItem(self, slim_nil);
		if (iself->fFileSize < 0) {
			ret = iself->fFileSize;
			goto exit_0;
		}
		iself->fChecksumBuff = fs_memory_alloc(iself->fFileSize);
		if (iself->fChecksumBuff == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
		ret = TFSExtChecksum_HashGetItem(self, iself->fChecksumBuff);
		SLIM_ASSERT(ret == iself->fFileSize);
		
		ret = TFSFile_Open(iself->fTransfer, FS_OPENMODE_WRITE, &iself->fStream);
		if (ret != SLIM_E_OK) {
			goto exit_1;
		}
		iself->fBuffOffset = 0;
		iself->fState = FSEXTCHECKSUM_FILE_SAVE_OPEN;
	}
	SLIM_ASSERT(iself->fState == FSEXTCHECKSUM_FILE_SAVE_OPEN);
	
	ret = TFSStream_Write(iself->fStream, &iself->fChecksumBuff[iself->fBuffOffset],
	                      iself->fFileSize - iself->fBuffOffset);
	if (ret < 0) {
		TFSStream_Close(iself->fStream);
		TFSStream_Delete(iself->fStream);
		iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
		goto exit_1;
	}
	iself->fBuffOffset += ret;
	if (iself->fBuffOffset < iself->fFileSize) {
		ret = SLIM_E_WOULDBLOCK;
		goto exit_0;
	}
	
	ret = TFSStream_Close(iself->fStream);
	TFSStream_Delete(iself->fStream);
	iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	
exit_1:
	fs_memory_free(iself->fChecksumBuff);
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

/**
 * @brief The instance of TFSExtChecksum is liberated
 *
 * @param[in] self instance of TFSExtChecksum
 *
 * @return NONE
 */
AMSFS_API void
TFSExtChecksum_Delete(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_pix pix;
	TString filename;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	if (iself->fState != FSEXTCHECKSUM_FILE_NOT_OPEN) {
		fs_memory_free(iself->fChecksumBuff);
		TFSStream_Close(iself->fStream);
		TFSStream_Delete(iself->fStream);
	}
	pix = TSpecList_First(&iself->fKeyList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fKeyList, pix, &filename);
		TString_Delete(filename);
		pix = TSpecList_Next(&iself->fKeyList, pix);
	}
	TSpecList_Finalize(&iself->fKeyList);
	TVarBag_Finalize(&iself->fHash.fBag);
	THash_Finalize(&iself->fHash.fHashIns);
	
	TFSFile_Delete(iself->fTransfer);
	TFSExtChecksum_Unlock(self);
	fs_handle_free((slim_handle)self);
	return;
}
/**
 * @brief Checksum is acquired
 *
 * @param[in]  self               instance of TFSExtChecksum
 * @param[in]  in_filename        File name to be retrieved
 * @param[out] out_checksum_val   At the destination of the storage of the acquired checksum
 * @param[out] out_checksum_state At the destination of the storage of the acquired checksum status
 *
 * @return SLIM_E_OK       Acquisition success
 * @return SLIM_E_NOTFOUND The pertinent file name is unregistered in the hash
 */
AMSFS_PROTECTED slim_int
TFSExtChecksum_FindChecksum(
	TFSExtChecksum self,
	TString in_filename,
	slim_word *out_checksum_val,
	slim_int *out_checksum_state)
{
	iTFSExtChecksum *iself;
	slim_int ret;
	slim_int hash_val;
	slim_pix pix;
	TFSExtChecksumHashEntry *checksum_item;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	pix = FSExtChecksum_HashFind(&iself->fHash.fHashIns, in_filename, &hash_val);
	if (pix == slim_pix_nil) {
		ret = SLIM_E_NOTFOUND;
		goto exit_0;
	}
	checksum_item = TVarBag_LockItem(&iself->fHash.fBag, pix);
	if (out_checksum_val) {
		*out_checksum_val = checksum_item->fChecksumVal;
	}
	if (out_checksum_state) {
		*out_checksum_state = checksum_item->fChecksumState;
	}
	TVarBag_UnlockItem(&iself->fHash.fBag, pix);
	ret = SLIM_E_OK;
	
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

/**
 * @brief Checksum is registered
 *
 * @param[in] self              instance of TFSExtChecksum
 * @param[in] in_filename       File name registered in hash
 * @param[in] in_checksum_val   Checksum registered in hash
 * @param[in] in_checksum_state State of checksum
 *              FSEXTCHECKSUM_CHECKSUM_FIX     : A value of in_checksum_val is effective as check sum
 *              FSEXTCHECKSUM_CHECKSUM_NOT_FIX : A value of in_checksum_val is invalid as check sum
 *
 * @return SLIM_E_OK    Acquisition success
 * @return SLIM_E_INVAL in_filename is slim_nil
 * @return SLIM_E_NOMEM Memory shortage
 */
AMSFS_PROTECTED slim_int
TFSExtChecksum_InsertChecksum(
	TFSExtChecksum self,
	TString in_filename,
	slim_word in_checksum_val,
	slim_int in_checksum_state)
{
	iTFSExtChecksum *iself;
	slim_int ret;
	slim_int hash_val;
	slim_pix pix;
	TFSExtChecksumHashEntry *checksum_item;
	
	SLIM_ASSERT(self);
	
	if (in_filename == slim_nil) {
		return SLIM_E_INVAL;
	}
	iself = TFSExtChecksum_Lock(self);
	
	pix = FSExtChecksum_HashFind(&iself->fHash.fHashIns, in_filename, &hash_val);
	if (pix != slim_pix_nil) {
		checksum_item = TVarBag_LockItem(&iself->fHash.fBag, pix);
		checksum_item->fChecksumVal = in_checksum_val;
		checksum_item->fChecksumState = in_checksum_state;
		TVarBag_UnlockItem(&iself->fHash.fBag, pix);
		ret = SLIM_E_OK;
		goto exit_0;
	}
	
	pix = TVarBag_NewItem(&iself->fHash.fBag, sizeof(TFSExtChecksumHashEntry));
	if (pix == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	checksum_item = TVarBag_LockItem(&iself->fHash.fBag, pix);
	checksum_item->fFileName = String_NewTS(in_filename);
	if (checksum_item->fFileName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	checksum_item->fChecksumVal = in_checksum_val;
	checksum_item->fChecksumState = in_checksum_state;
	
	checksum_item->fListPix = TSpecList_Append(&iself->fKeyList, &checksum_item->fFileName);
	if (checksum_item->fListPix == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_2;
	}
	
	THash_Insert1(&iself->fHash.fHashIns, (slim_opaque)pix, checksum_item, hash_val);
	TVarBag_UnlockItem(&iself->fHash.fBag, pix);
	
	ret = SLIM_E_OK;
	goto exit_0;
	
exit_2:
	TString_Delete(checksum_item->fFileName);
exit_1:
	TVarBag_UnlockItem(&iself->fHash.fBag, pix);
	TVarBag_Remove(&iself->fHash.fBag, pix);
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

/**
 * @brief Checksum deleted
 *
 * @param[in] self        instance of TFSExtChecksum
 * @param[in] in_filename File name to be deleted
 *
 * @return SLIM_E_OK       Acquisition success
 * @return SLIM_E_NOTFOUND The pertinent file name is unregistered in the hash
 */
AMSFS_PROTECTED slim_int
TFSExtChecksum_RemoveChecksum(
	TFSExtChecksum self,
	TString in_filename)
{
	iTFSExtChecksum *iself;
	slim_int ret;
	slim_int hash_val;
	slim_pix pix;
	TFSExtChecksumHashEntry *checksum_item;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	pix = FSExtChecksum_HashFind(&iself->fHash.fHashIns, in_filename, &hash_val);
	if (pix == slim_pix_nil) {
		ret = SLIM_E_NOTFOUND;
		goto exit_0;
	}
	
	checksum_item = TVarBag_LockItem(&iself->fHash.fBag, pix);
	TSpecList_Remove(&iself->fKeyList, checksum_item->fListPix);
	(void)THash_Remove1(&iself->fHash.fHashIns, (slim_opaque)pix);
	TString_Delete(checksum_item->fFileName);
	TVarBag_UnlockItem(&iself->fHash.fBag, pix);
	TVarBag_Remove(&iself->fHash.fBag, pix);
	
	ret = SLIM_E_OK;
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

static slim_int
TFSExtChecksum_Initialize(TFSExtChecksum self, TFSFile in_file)
{
	iTFSExtChecksum *iself;
	slim_bool ret;
	slim_int ret_code;
	
	SLIM_ASSERT(self);
	
	if (in_file == slim_nil) {
		 ret_code = SLIM_E_INVAL;
		 goto exit_0;
	}
	
	iself = TFSExtChecksum_Lock(self);
	
	iself->fTransfer = in_file;
	ret = TVarBag_Initialize(&iself->fHash.fBag);
	if (ret == slim_false) {
		ret_code = SLIM_E_NOMEM;
		goto exit_1;
	}
	THash_Initialize(&iself->fHash.fHashIns, FSEXTCHECKSUM_HASHSIZE,
			SLIM_OFFSETOF(TFSExtChecksumHashEntry, fNext), (slim_opaque)&iself->fHash.fBag, slim_nil, 
			FSExtChecksum_GetHashKeyProc, FSExtChecksum_ItemHashProc, FSExtChecksum_ExtHashProc, 
			FSExtChecksum_EqualProc, FSChecksum_LockItemProc, FSChecksum_UnlockItemProc, &iself->fHash.fTable[0]);
	ret = TSpecList_Initialize(&iself->fKeyList, sizeof(TString));
	if (ret == slim_false) {
		ret_code = SLIM_E_NOMEM;
		goto exit_2;
	}
	iself->fState = FSEXTCHECKSUM_FILE_NOT_OPEN;
	ret_code = SLIM_E_OK;
	goto exit_1;
	
exit_2:
	THash_Finalize(&iself->fHash.fHashIns);
	TVarBag_Finalize(&iself->fHash.fBag);
exit_1:
	TFSExtChecksum_Unlock(self);
exit_0:
	return ret_code;
}

static void
TFSExtChecksum_HashClear(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_pix pix;
	TString filename;
	slim_int ret;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	pix = TSpecList_First(&iself->fKeyList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fKeyList, pix, &filename);
		ret = TFSExtChecksum_RemoveChecksum(self, filename);
		SLIM_ASSERT(ret == SLIM_E_OK);
		pix = TSpecList_First(&iself->fKeyList);
	}
	TFSExtChecksum_Unlock(self);
	return;
}

static slim_int
TFSExtChecksum_HashAddItem(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_int entry_size;
	slim_int name_size;
	TString filename;
	slim_word checksum_val;
	slim_int ret;
	slim_byte *buf_offset;
	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	for (entry_size = 0; entry_size < iself->fFileSize; ) {
		if ((entry_size + 4) > iself->fFileSize) {
			ret = SLIM_FS_E_READ;
			goto exit_0;
		}
		buf_offset = &iself->fChecksumBuff[entry_size];
		name_size = FSExtChecksum_Byte2Word(buf_offset);
		buf_offset += FSEXTCHECKSUM_NAME_BUFF_SIZE;
		entry_size = entry_size + FSEXTCHECKSUM_NAME_BUFF_SIZE + name_size + AMSFS_CRC32_CHECKSUM_SIZE;
		if (entry_size > iself->fFileSize) {
			ret = SLIM_FS_E_READ;
			goto exit_0;
		}
		
		filename = String_NewSS((slim_char *)buf_offset, name_size);
		if (filename == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
		buf_offset += name_size;
		
		checksum_val = FSExtChecksum_Byte2Word(buf_offset);
		
		ret = TFSExtChecksum_InsertChecksum(self, filename, checksum_val, FSEXTCHECKSUM_CHECKSUM_FIX);
		TString_Delete(filename);
		if (ret != SLIM_E_OK) {
			goto exit_0;
		}
	}
	ret = SLIM_E_OK;
	
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

static slim_int
TFSExtChecksum_HashGetItem(TFSExtChecksum self, slim_byte *checksum_buf)
{
	iTFSExtChecksum *iself;
	slim_int name_size;
	slim_int file_size = 0;
	slim_int ret;
	slim_pix pix;
	TString filename;
	slim_word checksum_val;
	slim_int  checksum_state;
	slim_byte *buf_offset;

	
	SLIM_ASSERT(self);
	iself = TFSExtChecksum_Lock(self);
	
	buf_offset = checksum_buf;
	pix = TSpecList_First(&iself->fKeyList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fKeyList, pix, &filename);
		ret = TFSExtChecksum_FindChecksum(self, filename, &checksum_val, &checksum_state);
		SLIM_ASSERT(ret == SLIM_E_OK);
		if (checksum_state == FSEXTCHECKSUM_CHECKSUM_NOT_FIX) {
			ret = SLIM_FS_E_ILLEGAL_STATE;
			goto exit_0;
		}
		
		name_size = TString_Length(filename);
		file_size = file_size + (FSEXTCHECKSUM_NAME_BUFF_SIZE + name_size + AMSFS_CRC32_CHECKSUM_SIZE);
		
		if (buf_offset != slim_nil) {
			FSExtChecksum_Word2Byte(buf_offset, name_size);
			buf_offset += FSEXTCHECKSUM_NAME_BUFF_SIZE;
			
			slim_memcpy(buf_offset, TString_Lock(filename), name_size);
			TString_Unlock(filename);
			buf_offset += name_size;
			
			FSExtChecksum_Word2Byte(buf_offset, checksum_val);
			buf_offset += AMSFS_CRC32_CHECKSUM_SIZE;
		}
		pix = TSpecList_Next(&iself->fKeyList, pix);
	}
	ret = file_size;
exit_0:
	TFSExtChecksum_Unlock(self);
	return ret;
}

static slim_opaque
FSExtChecksum_GetHashKeyProc(void *in_located_item)
{
	return in_located_item;
}

static slim_int
FSExtChecksum_ItemHashProc(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	slim_int hash;
	TFSExtChecksumHashEntry *checksum_item;
	
	SLIM_ASSERT(in_item_key);
	checksum_item = (TFSExtChecksumHashEntry *)in_item_key;
	hash = slim_ss_hash(TString_Lock(checksum_item->fFileName), TString_Length(checksum_item->fFileName));
	TString_Unlock(checksum_item->fFileName);
	return hash;
}

static slim_int
FSExtChecksum_ExtHashProc(slim_opaque in_ext_key)
{
	slim_int hash;
	
	SLIM_ASSERT(in_ext_key);
	hash = slim_ss_hash(TString_Lock((TString)in_ext_key), TString_Length((TString)in_ext_key));
	TString_Unlock((TString)in_ext_key);
	return hash;
}

static slim_bool
FSExtChecksum_EqualProc(slim_opaque in_key_coll, slim_opaque in_item_key,
                     slim_opaque in_ext_key,  slim_int in_full_hash)
{
	TFSExtChecksumHashEntry *checksum_item;
	
	SLIM_ASSERT(in_item_key);
	checksum_item = (TFSExtChecksumHashEntry *)in_item_key;
	return TString_EqualTS(checksum_item->fFileName, (TString)in_ext_key);
}

static void*
FSChecksum_LockItemProc(slim_opaque in_item_coll, slim_opaque in_item)
{
	TVarBag *bag;
	
	SLIM_ASSERT(in_item_coll);
	SLIM_ASSERT((slim_pix)in_item != slim_pix_nil);
	
	bag = (TVarBag *)in_item_coll;
	return TVarBag_LockItem(bag, (slim_pix)in_item);
}

static void
FSChecksum_UnlockItemProc(slim_opaque in_item_coll, slim_opaque in_item)
{
	TVarBag *bag;
	
	SLIM_ASSERT(in_item_coll);
	SLIM_ASSERT((slim_pix)in_item != slim_pix_nil);
	
	bag = (TVarBag*)in_item_coll;
	TVarBag_UnlockItem(bag, (slim_pix)in_item);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsextchecksum_test.c>
#endif /* FS_TEST */
