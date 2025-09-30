/*
 * fstransaction_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSTRANSACTION_P_H
#define FSTRANSACTION_P_H

#include <slim/widget/widgetmanager/libamsfs/fstransaction.h>
#include <slim/widget/widgetmanager/libamsfs/fstransacteditem.h>
#include <slim/widget/widgetmanager/libamsfs/fstransactedfile.h>
#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>

#define TFSTransaction_Lock(h) ((iTFSTransaction *)(fs_handle_lock((slim_handle)(h))))
#define TFSTransaction_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSTransaction_Locate(h) ((iTFSTransaction *)(fs_handle_locate((slim_handle)(h))))
#define TFSTransaction_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))
#define FSTRANSACTION_DELIMITER SLIM_C('\n')
#define FSTRANSACTION_END SLIM_T("END!")
#define FSTRANSACTION_DELIMITER_END  SLIM_T("\nEND!")
#define FSTRANSACTION_IDENTIFIER_FILE SLIM_T("F")
#define FSTRANSACTION_IDENTIFIER_ITEM SLIM_T("I")


/* enum */
enum {
	FS_TRANSACTION_TRANSACTEDFILE,
	FS_TRANSACTION_TRANSACTEDITEM
};

/* Transacation List */
typedef struct TFSTransactionMember_ {
	slim_int  fMembrType;
	union {
		TFSTransactedFile fTransactedFile;
		TFSTransactedItem fTransactedItem;
	} u;
} TFSTransactionMember;

/* TFSTransaction Class Instance */
typedef struct iTFSTransaction_ {
	slim_int fTranState;
	TFSFile fLockFileF;
	TFSFile fLockFileB;
	TSpecList fMemberList;
} iTFSTransaction;

/* Recover Structure */
typedef struct TFSTransactionRecover_ {
	slim_int fMembrType;
	TString fName;
	slim_int fParam;
} TFSTransactionRecover;


#endif /* !FSTRANSACTION_P_H */
