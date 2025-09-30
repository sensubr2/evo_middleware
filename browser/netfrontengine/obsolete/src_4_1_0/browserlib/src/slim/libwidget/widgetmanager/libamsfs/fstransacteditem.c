/*
 * fstransacteditem.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
*/


#include <slim/private/widget/widgetmanager/libamsfs/fstransacteditem_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static slim_int
TFSTransactedItem_Initialize(TFSTransactedItem self, TFSTransaction inout_transaction, 
                             const slim_char *in_itemname, slim_opaque in_context);

static void
TFSTransactedItem_Finalize(TFSTransactedItem self);


/**
 * @brief Creates  Instance of TFSTransactedItem
 *
 * @param[in,out] inout_transaction Transaction
 *
 * @param[in] in_itemname Item Name
 *
 * @param[in] in_context Context
 *
 * @return  Address of Instance (TFSTransactedItem)
 */
AMSFS_API TFSTransactedItem
FSTransactedItem_New(TFSTransaction inout_transaction,
                     const slim_char *in_itemname,
                     slim_opaque in_context)
{
	TFSTransactedItem ins;
	slim_int ret;
	
	if (inout_transaction == slim_nil) {
		return slim_nil;
	}

	ret = TFSTransaction_State(inout_transaction);
	if (ret != FS_TRANSACTION_INITIAL) {
		return slim_nil;
	}
	
	ins = (TFSTransactedItem)fs_handle_alloc(sizeof(iTFSTransactedItem));
	if (ins == slim_nil) {
		return slim_nil;
	}
	
	ret = TFSTransactedItem_Initialize(ins, inout_transaction, in_itemname, in_context);
	if (ret != SLIM_E_OK) {
		fs_handle_free((slim_handle)(ins));
		return slim_nil;
	}
	
	return ins;
}

static slim_int
TFSTransactedItem_Initialize(TFSTransactedItem self,
                             TFSTransaction inout_transaction,
                             const slim_char *in_itemname,
                             slim_opaque in_context)
{
	iTFSTransactedItem *iself;
	slim_int ret, ret_code;

	SLIM_ASSERT(self != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	if (in_itemname == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	if (in_itemname[0] == '\0') {
		return SLIM_E_INVAL;
	}
	
	iself = TFSTransactedItem_Lock(self);
	
	iself->fItemTbl.fExistProc         = slim_nil;
	iself->fItemTbl.fCreateNewItemProc = slim_nil;
	iself->fItemTbl.fDeleteOldItemProc = slim_nil;
	iself->fItemTbl.fRollbackProc      = slim_nil;
	iself->fItemName                   = String_NewCS((slim_char *)(in_itemname));
	if (iself->fItemName == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	iself->fOldItemName                = slim_nil;
	iself->fNewItemName                = slim_nil;
	iself->fConText                    = in_context;
	iself->fTransaction                = inout_transaction;
	
	ret = TFSTransaction_AddItem(inout_transaction, self);
	if (ret != SLIM_E_OK) {
		TString_Delete(iself->fItemName);
		ret_code = ret;
	}

exit_0:
	TFSTransactedItem_Unlock(self);
	
	return ret_code;
}

/**
 * @brief Delete Instance of TFSTransactedItem
 *
 * @param[in,out] self TFSTransactedItem's instance
 */
AMSFS_API void
TFSTransactedItem_Delete(TFSTransactedItem self)
{
	SLIM_ASSERT(self != slim_nil);
	
	TFSTransactedItem_Finalize(self);
	
	fs_handle_free((slim_handle)(self));
}

static void
TFSTransactedItem_Finalize(TFSTransactedItem self)
{
	iTFSTransactedItem *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransactedItem_Lock(self);
	
	if (iself->fItemName != slim_nil) {
		TString_Delete(iself->fItemName);
	}
	
	if (iself->fOldItemName != slim_nil) {
		TString_Delete(iself->fOldItemName);
	}
	
	if (iself->fNewItemName != slim_nil) {
		TString_Delete(iself->fNewItemName);
	}
	
	TFSTransactedItem_Unlock(self);
}

/**
 * @brief Sets exist function
 *
 * @param[in,out] self TFSTransactedItem's instance
 *
 * @param[in] in_proc New item Or Old item check Call back
 */
AMSFS_API void
TFSTransactedItem_SetExistProc(TFSTransactedItem self,
                               TFSTransactedItem_ExistProc in_proc)
{
	iTFSTransactedItem *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	iself->fItemTbl.fExistProc = in_proc;
	TFSTransactedItem_Unlocate(self);
}


/**
 * @brief Sets create new item function
 *
 * @param[in,out] self TFSTransactedItem's instance
 *
 * @param[in] New item generation Call back
 */
AMSFS_API void
TFSTransactedItem_SetCreateNewItemProc(TFSTransactedItem self,
                                       TFSTransactedItem_CreateNewItemProc in_proc)
{
	iTFSTransactedItem *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	iself->fItemTbl.fCreateNewItemProc = in_proc;
	TFSTransactedItem_Unlocate(self);
}

/**
 * @brief Sets delete old item function
 *
 * @param[in,out] self TFSTransactedItem's instance
 *
 * @param[in] Old item delete Call back
 */
AMSFS_API void
TFSTransactedItem_SetDeleteOldItemProc(TFSTransactedItem self,
                                       TFSTransactedItem_DeleteOldItemProc in_proc)
{
	iTFSTransactedItem *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	iself->fItemTbl.fDeleteOldItemProc = in_proc;
	TFSTransactedItem_Unlocate(self);
}

/**
 * @brief Sets rollback function
 *
 * @param[in,out] self TFSTransactedItem's instance
 *
 * @param[in] Rollback Call back
 */
AMSFS_API void
TFSTransactedItem_SetRollbackProc(TFSTransactedItem self, TFSTransactedItem_RollbackProc in_proc)
{
	iTFSTransactedItem *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_proc != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	iself->fItemTbl.fRollbackProc = in_proc;
	TFSTransactedItem_Unlocate(self);
}

AMSFS_PROTECTED  slim_int
TFSTransactedItem_Exist(TFSTransactedItem self,
                        const slim_char *in_itemname)
{
	iTFSTransactedItem *iself;
	TFSTransactedItem_ExistProc exist_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_itemname != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	exist_proc = iself->fItemTbl.fExistProc;
	TFSTransactedItem_Unlocate(self);
	
	if (exist_proc == slim_nil) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	ret = exist_proc(iself->fConText, in_itemname);

exit_0:
	return ret;
}

AMSFS_PROTECTED  slim_int
TFSTransactedItem_CreateNewItem(TFSTransactedItem self,
                                const slim_char *in_itemname)
{
	iTFSTransactedItem *iself;
	TFSTransactedItem_CreateNewItemProc create_new_item_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_itemname != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	create_new_item_proc = iself->fItemTbl.fCreateNewItemProc;
	TFSTransactedItem_Unlocate(self);
	
	if (create_new_item_proc == slim_nil) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	ret = create_new_item_proc(iself->fConText, in_itemname);
	
exit_0:
	return ret;
}

AMSFS_PROTECTED  slim_int
TFSTransactedItem_DeleteOldItem(TFSTransactedItem self,
                                const slim_char *in_itemname)
{
	iTFSTransactedItem *iself;
	TFSTransactedItem_DeleteOldItemProc delete_old_item_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_itemname != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	delete_old_item_proc = iself->fItemTbl.fDeleteOldItemProc;
	TFSTransactedItem_Unlocate(self);
	
	if (delete_old_item_proc == slim_nil) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	ret = delete_old_item_proc(iself->fConText, in_itemname);
	
exit_0:
	return ret;
}

AMSFS_PROTECTED slim_int
TFSTransactedItem_Rollback(TFSTransactedItem self,
                           const slim_char *in_itemname)
{
	iTFSTransactedItem *iself;
	TFSTransactedItem_RollbackProc rollback_proc;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_itemname != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	rollback_proc = iself->fItemTbl.fRollbackProc;
	TFSTransactedItem_Unlocate(self);
	
	if (rollback_proc == slim_nil) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	ret = rollback_proc(iself->fConText, in_itemname);
	
exit_0:
	return ret;
}

AMSFS_PROTECTED slim_int
TFSTransactedItem_DetermineItemName(TFSTransactedItem self)
{
	iTFSTransactedItem *iself;
	TString itemname_1, itemname_2;
	slim_char *itemname;
	slim_int ret, ret1, ret2, err_code;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransactedItem_Lock(self);
	
	if ((iself->fNewItemName != slim_nil) ||
	    (iself->fOldItemName != slim_nil)) {
		err_code = SLIM_FS_E_ILLEGAL_STATE;
		goto err_exit0;
	}
	
	itemname = TString_Lock(iself->fItemName);
	ret = AMSFSUtil_CreateFileNamePair(itemname,
								 SLIM_C('1'), SLIM_C('2'),
								 &itemname_1, &itemname_2);
	TString_Unlock(iself->fItemName);
	
	if (ret != SLIM_E_OK) {
		err_code = ret;
		goto err_exit0;
	}
	
	itemname = TString_Lock(itemname_1);
	ret1 = TFSTransactedItem_Exist(self, itemname);
	TString_Unlock(itemname_1);
	if (ret1 < 0) {
		err_code = ret1;
		goto err_exit1;
	}
	
	itemname = TString_Lock(itemname_2);
	ret2 = TFSTransactedItem_Exist(self, itemname);
	TString_Unlock(itemname_2);
	if (ret2 < 0) {
		err_code = ret2;
		goto err_exit1;
	}

	if (ret1 == 0) {
		SLIM_ASSERT(ret2 >= 0);
		iself->fNewItemName = itemname_1;
		iself->fOldItemName = itemname_2;
	} else if (ret2 == 0) {
		SLIM_ASSERT(ret1 > 0);
		iself->fOldItemName = itemname_1;
		iself->fNewItemName = itemname_2;
	} else {
		SLIM_ASSERT((ret1 > 0) && (ret2 > 0));
		err_code = SLIM_FS_E_EXIST;
		goto err_exit1;
	}
	
	TFSTransactedItem_Unlock(self);
	return SLIM_E_OK;
	
err_exit1:
	TString_Delete(itemname_2);
	TString_Delete(itemname_1);
err_exit0:
	TFSTransactedItem_Unlock(self);
	return err_code;
}

AMSFS_PROTECTED TString
TFSTransactedItem_NewItemName(TFSTransactedItem self)
{
	iTFSTransactedItem *iself;
	TString itemname;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	itemname = iself->fNewItemName;
	TFSTransactedItem_Unlocate(self);
	return itemname;
}

AMSFS_PROTECTED TString
TFSTransactedItem_OldItemName(TFSTransactedItem self)
{
	iTFSTransactedItem *iself;
	TString itemname;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransactedItem_Locate(self);
	itemname = iself->fOldItemName;
	TFSTransactedItem_Unlocate(self);
	return itemname;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include "unittest/amsfstest/fstransacteditem_test.c"
#endif /* FS_TEST */
