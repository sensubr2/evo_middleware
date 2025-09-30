/*
 * fstransaction.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
*/

#include <slim/private/widget/widgetmanager/libamsfs/fstransaction_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* Private function */
static slim_int
TFSTransaction_Initialize(TFSTransaction self, TFSFile in_lock_file_f, TFSFile in_lock_file_b);

static slim_int
FSTransaction_RecoverWithList(TSpecList *in_recover_list, TFSFile in_base_file, TFSTransactedItemRecoverCallback in_recover_cb,
                              slim_opaque in_recover_cb_context, slim_int in_recover_type,
							  TFSTransactedFileRecoverCallback in_file_recover_cb, slim_opaque in_file_recover_context);

static slim_int
FSTransaction_LockFileWrite(TFSFile in_file, TSpecList *in_objlist);

static slim_int
FSTransaction_LockFileRead(TFSFile in_file, TSpecList  *inout_objlist);

static void
FSTransaction_FinalizeRecoverList(TSpecList *inout_list);

static slim_int
FSTransaction_RecoverFile(TFSFile in_base_file, TString in_filename);


/**
 * @brief Creates Instance of TFSTransaction
 *
 * @param[in] in_lock_file_f Lock File Forward
 *
 * @param[in] in_lock_file_b Lock File Backward
 *
 * @return  Address of Instance (TFSTransaction)
 */
AMSFS_API TFSTransaction
FSTransaction_New(TFSFile in_lock_file_f, TFSFile in_lock_file_b)
{
	TFSTransaction self;
	slim_int ret;
	
	if ((in_lock_file_f == slim_nil) ||
	    (in_lock_file_b == slim_nil)){
		return slim_nil;
	}
	
	self = (TFSTransaction)fs_handle_alloc(sizeof(iTFSTransaction));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	ret = TFSTransaction_Initialize(self, in_lock_file_f, in_lock_file_b);
	if (ret != SLIM_E_OK) {
		fs_handle_free((slim_handle)(self));
		return slim_nil;
	}
	
	return self;
}

static slim_int
TFSTransaction_Initialize(TFSTransaction self, TFSFile in_lock_file_f, TFSFile in_lock_file_b)
{
	iTFSTransaction *iself;
	slim_bool ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_lock_file_f != slim_nil);
	SLIM_ASSERT(in_lock_file_b != slim_nil);
	
	iself = TFSTransaction_Lock(self);
	
	iself->fTranState = FS_TRANSACTION_INITIAL;
	iself->fLockFileF = in_lock_file_f;
	iself->fLockFileB = in_lock_file_b;
	ret = TSpecList_Initialize(&iself->fMemberList, sizeof(TFSTransactionMember));
	if (ret == slim_false) {
		TFSTransaction_Unlock(self);
		return SLIM_E_NOMEM;
	}
	TFSTransaction_Unlock(self);
	
	return SLIM_E_OK;
}

static void
TFSTransaction_Finalize(TFSTransaction self)
{
	iTFSTransaction *iself;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransaction_Lock(self);
	TSpecList_Finalize(&iself->fMemberList);
	TFSTransaction_Unlock(self);
	return;
}

static slim_int
TFSTransaction_DetermineMembersNames(TFSTransaction self)
{
	iTFSTransaction *iself;
	TFSTransactionMember tra;
	slim_pix w_pix;
	slim_int ret_code, ret;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	iself = TFSTransaction_Lock(self);
	
	w_pix = TSpecList_First(&iself->fMemberList);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fMemberList, w_pix, &tra);
		if (tra.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			ret = TFSTransactedFile_DetermineFileName(tra.u.fTransactedFile);
			if (ret != SLIM_E_OK) {
				ret_code = ret;
				goto exit_0;
			}
		} else {
			SLIM_ASSERT(tra.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			ret = TFSTransactedItem_DetermineItemName(tra.u.fTransactedItem);
			if (ret != SLIM_E_OK) {
				ret_code = ret;
				goto exit_0;
			}
		}
		w_pix = TSpecList_Next(&iself->fMemberList, w_pix);
	}
	
exit_0:
	TFSTransaction_Unlock(self);
	
	return ret_code;
}

/**
 * @brief Read Transaction Start
 *
 * @param[in,out] TFSTransaction's instance
 *
 * @return  SLIM_E_OK                Transaction Start
 *          SLIM_FS_E_ILLEGAL_STATE  Not's TFSFile_SetFileName
 *                                   Transaction It has started
 */
AMSFS_API slim_int
TFSTransaction_ReadBegin(TFSTransaction self)
{
	iTFSTransaction *iself;
	slim_int tran_state, ret, lock_f, lock_b, ret_code;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	iself = TFSTransaction_Locate(self);
	tran_state = iself->fTranState;
	TFSTransaction_Unlocate(self);
	
	if (tran_state != FS_TRANSACTION_INITIAL) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	iself = TFSTransaction_Lock(self);
	
	lock_f = TFSFile_Exist(iself->fLockFileF);
	lock_b = TFSFile_Exist(iself->fLockFileB);
	if ((lock_f != 0) ||
	    (lock_b != 0))  {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_1;
	}
	ret = TFSTransaction_DetermineMembersNames(self);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_1;
	}
	
	iself->fTranState = FS_TRANSACTION_READBEGAN;
	
exit_1:
	TFSTransaction_Unlock(self);
exit_0:
	return ret_code;
}

/**
 * @brief Transaction Start
 *
 * @param[in,out] TFSTransaction's instance
 *
 * @return  SLIM_E_OK                Transaction Start
 *          SLIM_FS_E_ILLEGAL_STATE  Not's TFSFile_SetFileName
 *                                   Transaction It has started
 */
AMSFS_API slim_int
TFSTransaction_Begin(TFSTransaction self)
{
	iTFSTransaction *iself;
	TFSTransactionMember tra;
	slim_int tran_state, ret, lock_f, lock_b, ret_code;
	slim_bool bret;
	TFSTransactionRecover recover;
	slim_pix w_pix, r_pix;
	TSpecList list;
	
	SLIM_ASSERT(self != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	iself = TFSTransaction_Locate(self);
	tran_state = iself->fTranState;
	TFSTransaction_Unlocate(self);
	
	if ((tran_state != FS_TRANSACTION_INITIAL) &&
	    (tran_state != FS_TRANSACTION_READBEGAN)) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	iself = TFSTransaction_Lock(self);
	
	lock_f = TFSFile_Exist(iself->fLockFileF);
	lock_b = TFSFile_Exist(iself->fLockFileB);
	if ((lock_f != 0) ||
	    (lock_b != 0))  {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_1;
	}
	
	if (tran_state == FS_TRANSACTION_INITIAL) {
		ret = TFSTransaction_DetermineMembersNames(self);
		if (ret != SLIM_E_OK) {
			ret_code = ret;
			goto exit_1;
		}
	}
	
	bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
	if (bret == slim_false) {
		ret_code = SLIM_E_NOMEM;
		goto exit_1;
	}
	
	w_pix = TSpecList_First(&iself->fMemberList);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fMemberList, w_pix, &tra);
		if (tra.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = TFSTransactedFile_NewFileName(tra.u.fTransactedFile);
			if (recover.fName == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
			recover.fParam = TFSTransactedFile_Param(tra.u.fTransactedFile);
		} else {
			SLIM_ASSERT(tra.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = TFSTransactedItem_NewItemName(tra.u.fTransactedItem);
			if (recover.fName == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
			recover.fParam = 0;
		}
		r_pix = TSpecList_Append(&list, &recover);
		if (r_pix == slim_pix_nil) {
			ret_code = SLIM_E_NOMEM;
			goto exit_2;
		}
		w_pix = TSpecList_Next(&iself->fMemberList, w_pix);
	}
	
	ret = FSTransaction_LockFileWrite(iself->fLockFileF, &list);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_2;
	}
	
	iself->fTranState = FS_TRANSACTION_BEGAN;
	
exit_2:
	TSpecList_Finalize(&list);
exit_1:
	TFSTransaction_Unlock(self);
exit_0:
	return ret_code;
}

/**
 * @brief Transaction Commit
 *
 * @param[in,out] TFSTransaction's instance
 *
 * @return  SLIM_E_OK                Transaction Start
 *          SLIM_FS_E_ILLEGAL_STATE  Not's TFSFile_SetFileName
 *                                   Transaction It has started
 */
AMSFS_API slim_int
TFSTransaction_Commit(TFSTransaction self)
{
	iTFSTransaction *iself;
	TFSTransactionMember tra;
	slim_int tran_state, ret, ret_code;
	TFSTransactionRecover recover;
	slim_pix w_pix, r_pix;
	slim_bool bret;
	TString name;
	TSpecList list;
	slim_char *f;
	
	ret_code = SLIM_E_OK;
	
	SLIM_ASSERT(self);
	
	iself = TFSTransaction_Locate(self);
	tran_state = iself->fTranState;
	TFSTransaction_Unlocate(self);
	
	if (tran_state != FS_TRANSACTION_BEGAN) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
	if (bret == slim_false) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	iself = TFSTransaction_Lock(self);

	w_pix = TSpecList_First(&iself->fMemberList);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fMemberList, w_pix, &tra);
		if (tra.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = TFSTransactedFile_OldFileName(tra.u.fTransactedFile);
			if (recover.fName == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
		} else {
			SLIM_ASSERT(tra.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			name = TFSTransactedItem_NewItemName(tra.u.fTransactedItem);
			if (name == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
			f = TString_Lock(name);
			ret = TFSTransactedItem_CreateNewItem(tra.u.fTransactedItem, f);
			TString_Unlock(name);
			if (ret != SLIM_E_OK) {
				ret_code = ret;
				goto exit_2;
			}
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = TFSTransactedItem_OldItemName(tra.u.fTransactedItem);
			if (recover.fName == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
		}
		r_pix = TSpecList_Append(&list, &recover);
		if (r_pix == slim_pix_nil) {
			ret_code = SLIM_E_NOMEM;
			goto exit_2;
		}
		w_pix = TSpecList_Next(&iself->fMemberList, w_pix);
	}
	
	ret = FSTransaction_LockFileWrite(iself->fLockFileB, &list);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_2;
	}
	
	ret = TFSFile_DeleteFile(iself->fLockFileF);
	if (ret != SLIM_E_OK) {
		ret_code = SLIM_FS_E_DELETE;
		goto exit_2;
	}
	
	w_pix = TSpecList_First(&iself->fMemberList);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fMemberList, w_pix, &tra);
		if (tra.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			ret = TFSTransactedFile_DeleteOldFile(tra.u.fTransactedFile);
			if ((ret != SLIM_E_OK) &&
			    (ret != SLIM_E_NOTFOUND)) {
				ret_code = SLIM_FS_E_DELETE;
				goto exit_2;
			}
		} else {
			SLIM_ASSERT(tra.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			name = TFSTransactedItem_OldItemName(tra.u.fTransactedItem);
			if (name == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_2;
			}
			f = TString_Lock(name);
			ret = TFSTransactedItem_DeleteOldItem(tra.u.fTransactedItem, f);
			TString_Unlock(name);
			if (ret != SLIM_E_OK) {
				ret_code = SLIM_FS_E_DELETE;
				goto exit_2;
			}
		}
		w_pix = TSpecList_Next(&iself->fMemberList, w_pix);
	}
	
	ret = TFSFile_DeleteFile(iself->fLockFileB);
	if (ret != SLIM_E_OK) {
		ret_code = SLIM_FS_E_DELETE;
		goto exit_2;
	}
	
	iself->fTranState = FS_TRANSACTION_END;
	
exit_2:
	TSpecList_Finalize(&list);
	TFSTransaction_Unlock(self);
exit_0:
	return ret_code;
}

/**
 * @brief Transaction Roolback
 *
 * @param[in,out] TFSTransaction's instance
 *
 * @return  SLIM_E_OK                Transaction Start
 *          SLIM_FS_E_ILLEGAL_STATE  Not's TFSFile_SetFileName
 *                                   Transaction It has End
 */
AMSFS_API slim_int
TFSTransaction_Rollback(TFSTransaction self)
{
	iTFSTransaction *iself;
	TFSTransactionMember tra;
	TString name;
	slim_char *f;
	slim_pix w_pix;
	slim_int ret_code, tran_state, ret;
	
	ret_code = SLIM_E_OK;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransaction_Locate(self);
	tran_state = iself->fTranState;
	TFSTransaction_Unlocate(self);
	
	if (tran_state != FS_TRANSACTION_BEGAN) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	iself = TFSTransaction_Lock(self);
	
	ret = TFSFile_Exist(iself->fLockFileF);
	if (ret <= 0) {
		ret_code = SLIM_E_NOTFOUND;
		goto exit_1;
	}
	
	ret = TFSFile_Exist(iself->fLockFileB);
	if (ret == SLIM_FS_E_ILLEGAL_STATE) {
		ret_code = ret;
		goto exit_1;
	}
	
	if (ret > 0) {
		ret = TFSFile_DeleteFile(iself->fLockFileB);
		if (ret != SLIM_E_OK) {
			ret_code = ret;
			goto exit_1;
		}
	}
	
	w_pix = TSpecList_First(&iself->fMemberList);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fMemberList, w_pix, &tra);
		if (tra.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			ret = TFSTransactedFile_DeleteNewFile(tra.u.fTransactedFile);
			if ((ret != SLIM_E_OK) &&
			    (ret != SLIM_E_NOTFOUND)) {
				ret_code = SLIM_FS_E_DELETE;
				goto exit_1;
			}
		} else {
			SLIM_ASSERT(tra.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			name = TFSTransactedItem_NewItemName(tra.u.fTransactedItem);
			if (name == slim_nil) {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit_1;
			}
			f = TString_Lock(name);
			ret = TFSTransactedItem_Rollback(tra.u.fTransactedItem, f);
			TString_Unlock(name);
			if (ret != SLIM_E_OK) {
				ret_code = SLIM_FS_E_DELETE;
				goto exit_1;
			}
		}
		w_pix = TSpecList_Next(&iself->fMemberList, w_pix);
	}
	
	ret = TFSFile_DeleteFile(iself->fLockFileF);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_1;
	}
	
	iself->fTranState = FS_TRANSACTION_END;
exit_1:
	TFSTransaction_Unlock(self);
exit_0:
	return ret_code;
}

static void
FSTransaction_FinalizeRecoverList(TSpecList *inout_list)
{
	slim_pix w_pix;
	TFSTransactionRecover recover;
	
	SLIM_ASSERT(inout_list != slim_nil);
	
	w_pix = TSpecList_First(inout_list);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(inout_list, w_pix, &recover);
		TString_Delete(recover.fName);
		w_pix = TSpecList_Next(inout_list, w_pix);
	}
	TSpecList_Finalize(inout_list);
}

/**
 * @brief Transaction Recover
 *
 * @param[in,out] TFSTransaction's instance
 * @param[in] in_base_file Base instance
 * @param[in] in_recover_cb TFSTransactedItemRecoverCallback Addres
 * @param[in] in_recover_cb_context context
 *
 * @return  SLIM_E_OK                Transaction Start
 *          SLIM_FS_E_ILLEGAL_STATE  Transaction It has Start
 *          SLIM_E_INVAL             The argument is illegal
 */
AMSFS_API slim_int
TFSTransaction_Recover(
	TFSTransaction self,
	TFSFile in_base_file,
	TFSTransactedItemRecoverCallback in_recover_cb,
	slim_opaque in_recover_cb_context,
	TFSTransactedFileRecoverCallback in_file_recover_cb,
	slim_opaque in_file_recover_context)
{
	iTFSTransaction *iself;
	slim_int lock_f, lock_b, ret, ret_code, lock_b_flag;
	TSpecList list;
	slim_bool bret;
	
	ret_code  = SLIM_E_OK;
	lock_b_flag = SLIM_E_OK;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransaction_Lock(self);
	
	lock_b = TFSFile_Exist(iself->fLockFileB);
	if (lock_b < 0) {
		ret_code = lock_b;
		goto err_code1;
	}
	
	lock_f = TFSFile_Exist(iself->fLockFileF);
	if (lock_f < 0) {
		ret_code = lock_f;
		goto err_code1;
	}
	
	if (lock_b > 0) {
		bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
		if (bret == slim_false) {
			ret_code = SLIM_E_NOMEM;
			goto err_code1;
		}
		ret = FSTransaction_LockFileRead(iself->fLockFileB, &list);
		lock_b_flag = ret;
		if ((ret != SLIM_E_OK) &&
		    (ret != SLIM_FS_E_ILLEGAL_STATE)) {
			ret_code = ret;
			goto err_code2;
		}
		if (ret == SLIM_E_OK) {
			ret = FSTransaction_RecoverWithList(&list, in_base_file, in_recover_cb,
												in_recover_cb_context, FS_TRANSACTED_ITEM_ROLLFORWARD,
												in_file_recover_cb, in_file_recover_context);
			if (ret != SLIM_E_OK) {
				ret_code = ret;
				goto err_code2;
			}
		}
		
		FSTransaction_FinalizeRecoverList(&list);
		
		ret = TFSFile_DeleteFile(iself->fLockFileB);
		if (ret != SLIM_E_OK) {
			ret_code = ret;
			goto err_code1;
		}
	}
	
	if (lock_f > 0) {
		if ((lock_b == 0) ||
		    (lock_b_flag == SLIM_FS_E_ILLEGAL_STATE)) {
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			if (bret == slim_false) {
				ret_code = SLIM_E_NOMEM;
				goto err_code1;
			}
			ret = FSTransaction_LockFileRead(iself->fLockFileF, &list);
			if ((ret != SLIM_E_OK) &&
			    (ret != SLIM_FS_E_ILLEGAL_STATE)) {
				ret_code = ret;
				goto err_code2;
			}
			if (ret == SLIM_E_OK) {
				ret = FSTransaction_RecoverWithList(&list, in_base_file, in_recover_cb,
													in_recover_cb_context, FS_TRANSACTED_ITEM_ROLLBACK,
													in_file_recover_cb, in_file_recover_context);
				if (ret != SLIM_E_OK) {
					ret_code = ret;
					goto err_code2;
				}
			}
			FSTransaction_FinalizeRecoverList(&list);
		}
		ret = TFSFile_DeleteFile(iself->fLockFileF);
		if (ret != SLIM_E_OK) {
			ret_code = ret;
			goto err_code1;
		}
	}
	
	TFSTransaction_Unlock(self);
	return ret_code;
	
err_code2:
	FSTransaction_FinalizeRecoverList(&list);
err_code1:
	TFSTransaction_Unlock(self);
	return ret_code;
}

static slim_int
FSTransaction_RecoverWithList(
	TSpecList *in_recover_list,
	TFSFile in_base_file,
	TFSTransactedItemRecoverCallback in_recover_cb,
	slim_opaque in_recover_cb_context,
	slim_int in_recover_type,
	TFSTransactedFileRecoverCallback in_file_recover_cb,
	slim_opaque in_file_recover_context)
{
	TFSTransactionRecover recover;
	slim_pix w_pix;
	slim_int ret, ret_code;
	slim_char *name;
	
	ret_code = SLIM_E_OK;
	
	SLIM_ASSERT(in_recover_list != slim_nil);
	
	w_pix = TSpecList_First(in_recover_list);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(in_recover_list, w_pix, &recover);
		if (recover.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			if (in_base_file == slim_nil) {
				ret_code = SLIM_E_INVAL;
				goto exit_0;
			}
			if (in_file_recover_cb == slim_nil) {
				ret = FSTransaction_RecoverFile(in_base_file, recover.fName);
			} else {
				ret = in_file_recover_cb(in_file_recover_context, recover.fName, recover.fParam);
			}
			if (ret != SLIM_E_OK) {
				ret_code =  ret;
				goto exit_0;
			}
		} else {
			SLIM_ASSERT(recover.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			if (in_recover_cb  == slim_nil) {
				ret_code = SLIM_E_INVAL;
				goto exit_0;
			}
			name = TString_Lock(recover.fName);
			ret = in_recover_cb(in_recover_cb_context, name, in_recover_type);
			TString_Unlock(recover.fName);
			if (ret != SLIM_E_OK) {
				ret_code = ret;
				goto exit_0;
			}
		}
		w_pix = TSpecList_Next(in_recover_list, w_pix);
	}
exit_0:
	return ret_code;
}

static slim_int
FSTransaction_RecoverFile(TFSFile in_base_file, TString in_filename)
{
	TFSFile clone;
	slim_int ret, ret_code;
	slim_char *file_name;
	
	SLIM_ASSERT(in_base_file != slim_nil);
	SLIM_ASSERT(in_filename != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	clone = TFSFile_Clone(in_base_file);
	if (clone == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	file_name = TString_Lock(in_filename);
	ret = TFSFile_SetFileName(clone, file_name);
	TString_Unlock(in_filename);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit_1;
	}
	
	ret = TFSFile_DeleteFile(clone);
	if ((ret != SLIM_E_OK) &&
	    (ret != SLIM_E_NOTFOUND)) {
		ret_code = ret;
	}
	
exit_1:
	TFSFile_Delete(clone);
exit_0:
	return ret_code;
}

/**
 * @brief Delete Instance of TFSTransaction
 * 
 * @param[in,out] self TFSTransaction's instance.
 */
AMSFS_API void
TFSTransaction_Delete(TFSTransaction self)
{
	SLIM_ASSERT(self != slim_nil);
	
	TFSTransaction_Finalize(self);
	fs_handle_free((slim_handle)(self));
}

#define FS_32BIT_DATA_SIZE (4)

static slim_int
FSTransaction_LockFileWrite(TFSFile in_file, TSpecList *in_objlist)
{
	TFSStream stream;
	TFSTransactionRecover irecov;
	slim_int ret;
	slim_int size;
	slim_pix w_pix;
	slim_char *buf, *w_buf, *name;
	slim_int write_size;
	
	ret = TFSFile_Open(in_file, FS_OPENMODE_WRITE, &stream);
	if (ret != SLIM_E_OK) {
		goto err_exit0;
	}
	w_pix = TSpecList_First(in_objlist);
	while (w_pix != slim_pix_nil) {
		TSpecList_GetItem(in_objlist, w_pix, &irecov);
		size = TString_Length(irecov.fName);
		buf = fs_memory_alloc(size + 2 + FS_32BIT_DATA_SIZE);
		if (buf == slim_nil) {
			ret = SLIM_E_NOMEM;
			goto err_exit1;
		}
		slim_memset(buf, 0x00, size + 2 + FS_32BIT_DATA_SIZE);
		w_buf = buf;
		
		if (irecov.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
			slim_strcpy(w_buf, FSTRANSACTION_IDENTIFIER_FILE);
		} else {
			SLIM_ASSERT(irecov.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			slim_strcpy(w_buf, FSTRANSACTION_IDENTIFIER_ITEM);
		}
		w_buf += 1;

		SLIM_POKE_32_BE_UA(w_buf, irecov.fParam);
		w_buf += FS_32BIT_DATA_SIZE;
		
		name = TString_Lock(irecov.fName);
		slim_strncpy(w_buf, name, size);
		TString_Unlock(irecov.fName);
		w_buf[size] = FSTRANSACTION_DELIMITER;
		
		w_buf = buf;
		write_size = size + 2 + FS_32BIT_DATA_SIZE;
		while (write_size > 0) {
			ret = TFSStream_Write(stream, w_buf, write_size);
			if (ret < 0) {
				SLIM_ASSERT((ret == SLIM_E_INVAL) ||
				            (ret == SLIM_FS_E_WRITE));
				fs_memory_free(buf);
				goto err_exit1;
			}
			w_buf += ret;
			write_size -= ret;
		}
		fs_memory_free(buf);
		w_pix = TSpecList_Next(in_objlist, w_pix);
	}
	
	size = slim_strlen(FSTRANSACTION_END);
	w_buf = FSTRANSACTION_END;

	write_size = size;
	while (write_size > 0) {
		ret = TFSStream_Write(stream, w_buf, size);
		if (ret < 0) {
			SLIM_ASSERT((ret == SLIM_E_INVAL) ||
			            (ret == SLIM_FS_E_WRITE));
			goto err_exit1;
		}
		w_buf += ret;
		write_size -= ret;
	}
	
	ret = TFSStream_Close(stream);
	TFSStream_Delete(stream);
	if (ret != SLIM_E_OK) {
		goto err_exit0;
	}
	
	return SLIM_E_OK;
	
err_exit1:
	(void)TFSStream_Close(stream);
	TFSStream_Delete(stream);
err_exit0:
	return ret;
}

static slim_int
FSTransaction_LockFileRead(TFSFile in_file, TSpecList  *inout_objlist)
{
	TFSStream stream;
	TFSTransactionRecover recover;
	slim_int ret, ret_code, w_size, file_size;
	slim_char *buf, *w_buf;
	slim_split_ss ss[2];
	slim_pix r_pix;
	slim_bool bret;
	
	SLIM_ASSERT(in_file != slim_nil);
	SLIM_ASSERT(inout_objlist != slim_nil);
	
	ret_code = SLIM_E_OK;
	
	ret = TFSFile_Size(in_file);
	if (ret  < 0) {
		ret_code = ret;
		goto exit0;
	}
	file_size = ret;
	
	w_size = slim_strlen(FSTRANSACTION_DELIMITER_END);
	
	if (file_size < w_size) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit0;
	}
	
	
	ret = TFSFile_Open(in_file, FS_OPENMODE_READ, &stream);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit0;
	}
	
	buf = fs_memory_alloc(file_size);
	if (buf == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		(void)TFSStream_Close(stream);
		TFSStream_Delete(stream);
		goto exit0;
	}
	w_buf = buf;
	
	while ((ret = TFSStream_Read(stream, w_buf, file_size)) > 0 ||
			ret == SLIM_E_WOULDBLOCK) {
		if (ret > 0) {
			w_buf += ret;
		}
	}
	
	if (ret < 0) {
		(void)TFSStream_Close(stream);
		TFSStream_Delete(stream);
		ret_code = ret;
		goto exit1;
	}
	
	ret = TFSStream_Close(stream);
	TFSStream_Delete(stream);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto exit1;
	}
	w_buf -= w_size;
	
	bret = slim_ss_streq_ss(w_buf, w_size, FSTRANSACTION_DELIMITER_END, w_size);
	if (bret == slim_false ) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit1;
	}
	
	SLIM_SPLIT_SS_SET(ss[0], buf, file_size);
	
	while (slim_splboth_char(ss, FSTRANSACTION_DELIMITER)) {
		bret = slim_ss_streq_cs(ss[1].s, ss[1].len, FSTRANSACTION_END);
		if (bret != slim_false) {
			break;
		}
		
		w_buf = ss[1].s;
		bret = slim_ss_streq_cs(w_buf, 1, FSTRANSACTION_IDENTIFIER_FILE);
		if (bret != slim_false) {
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
		} else {
			bret = slim_ss_streq_cs(w_buf, 1, FSTRANSACTION_IDENTIFIER_ITEM);
			if (bret != slim_false) {
				recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			} else {
				ret_code = SLIM_FS_E_ILLEGAL_STATE;
				goto exit1;
			}
		}
		w_buf += 1;
		recover.fParam = SLIM_PEEK_32_BE_UA(w_buf);
		
		w_buf += FS_32BIT_DATA_SIZE;
		recover.fName = String_NewSS(w_buf, ss[1].len - 1 - FS_32BIT_DATA_SIZE);
		if (recover.fName == slim_nil) {
			ret_code = SLIM_E_NOMEM;
			goto exit1;
		}
		
		r_pix = TSpecList_Append(inout_objlist, &recover);
		if (r_pix == slim_pix_nil) {
			ret_code = SLIM_E_NOMEM;
			goto exit1;
		}
	}

exit1:
	fs_memory_free(buf);
exit0:
	return ret_code;
}

AMSFS_PROTECTED slim_int
TFSTransaction_AddFile(TFSTransaction self, TFSTransactedFile in_tr_file)
{
	iTFSTransaction *iself;
	TFSTransactionMember tran_list;
	slim_pix r_pix;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_tr_file != slim_nil);
	
	tran_list.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
	tran_list.u.fTransactedFile = in_tr_file;
	
	iself = TFSTransaction_Lock(self);
	r_pix = TSpecList_Append(&iself->fMemberList, &tran_list);
	TFSTransaction_Unlock(self);
	if (r_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

AMSFS_PROTECTED slim_int
TFSTransaction_AddItem(TFSTransaction self, TFSTransactedItem in_tr_item)
{
	iTFSTransaction *iself;
	TFSTransactionMember tran_list;
	slim_pix r_pix;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_tr_item != slim_nil);
	
	tran_list.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
	tran_list.u.fTransactedItem = in_tr_item;
	
	iself = TFSTransaction_Lock(self);
	r_pix = TSpecList_Append(&iself->fMemberList, &tran_list);
	TFSTransaction_Unlock(self);
	if (r_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

AMSFS_PROTECTED slim_int
TFSTransaction_State(TFSTransaction self)
{
	iTFSTransaction *iself;
	slim_int transate;
	
	SLIM_ASSERT(self != slim_nil);
	
	iself = TFSTransaction_Locate(self);
	transate = iself->fTranState;
	TFSTransaction_Unlocate(self);
	
	return transate;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include "unittest/amsfstest/fstransaction_test.c"
#endif /* FS_TEST */
