/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "stdio.h"
#include "string.h"

/* project include files */
#include "ehddmgr_task.h"
#include "ehddmgr_int.h"
#include "ehddmgr_utils.h"


XDEBUG_DEFINE_FILE(__FILE__, IMPEXP);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static eHDDMGR_SESSION_PARAMS	sessionMgmtInfo[eHDDMGR_MAX_SESSIONS];

static XCHAR srcFullFilePath [eHDDMGR_MAX_SESSIONS][eHDDMGR_MAX_PATH_SIZE+1];
static XCHAR destFullFilePath[eHDDMGR_MAX_SESSIONS][eHDDMGR_MAX_PATH_SIZE+1];

#if 0
static XULONG                   eHDDMGR_mallocCount = 0;

PUBFUNC void* eHDDMGR_Malloc(XULONG  size)
{
    XDEBUG_DEFINE_FUNC(eHDDMGR_Malloc) 
	void*   retptr = XNULL;
    retptr = calloc(1, size);
    if ( XNULL != retptr) 
	{
        eHDDMGR_mallocCount++;
        XDEBUG_HIGH_REPORT_3(0u, 
                       "eHDDMGR - MALLOC (%lu), size (%lu  bytes), addr (%lu)", 
                       eHDDMGR_mallocCount, 
                       size,
                       (XULONG)retptr);

       }
    return retptr;
}

PUBFUNC void eHDDMGR_Free(void* mem_addr)
{
    XDEBUG_DEFINE_FUNC(eHDDMGR_Free) 
	eHDDMGR_mallocCount--;
    XDEBUG_HIGH_REPORT_2(0u,
                        "eHDDMGR - FREE (%lu), addr (%lu)",
                        eHDDMGR_mallocCount,
                        (XULONG)mem_addr);
    free(mem_addr);
}
#endif

PUBFUNC XSTATUS eHDDMGR_SessionCreate  ( 
						_in_ eHDDMGR_CONTENT_COPY_TYPE txType, 
						_in_out_ eHDDMGR_SESSION_HANDLE *ptxHandle)
{

	XDEBUG_DEFINE_FUNC(eHDDMGR_SessionCreate)
	XSTATUS retStat = XSTATUS_OK;	
	XUSHORT	sessnCounter;

	XERR_CHECK_RAISE_S(
				((ptxHandle != XNULL) ||\
					(txType != E_eHDDMGR_CONTENT_TYPE_COPY_NONE)),
				retStat,
				XSTATUS_INVALID_PARAMS);
	*ptxHandle = eHDDMGR_INVALID_SESSION_HANDLE;
	for ( sessnCounter =0; sessnCounter < eHDDMGR_MAX_SESSIONS ; ++sessnCounter )
	{
		if ( sessionMgmtInfo[sessnCounter].sessionActive == XFALSE )
		{
			break;	
		}		
	}

	
	XERR_CHECK_RAISE_S ( 
			(sessnCounter < eHDDMGR_MAX_SESSIONS),retStat,XSTATUS_ERROR );
	
	sessionMgmtInfo[sessnCounter].sessionHandle = sessnCounter;
	sessionMgmtInfo[sessnCounter].sessionTxType = txType;
	sessionMgmtInfo[sessnCounter].sessionActive = XTRUE;

	sessionMgmtInfo[sessnCounter].srcFilePath =  srcFullFilePath[sessnCounter];
	sessionMgmtInfo[sessnCounter].destFilePath = destFullFilePath[sessnCounter];
	
	*ptxHandle = sessnCounter;

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_2(0u,"eHDDMGR_SessionCreate Handle=%d::retStat=%d",sessnCounter,retStat);
	return retStat;
}

PUBFUNC XSTATUS eHDDMGR_SessionDestroy( _in_ eHDDMGR_SESSION_HANDLE txHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SessionDestroy)
	XSTATUS retStat = XSTATUS_OK;	

	XERR_CHECK_RAISE_S( 
				((txHandle!=eHDDMGR_INVALID_SESSION_HANDLE) ||\
					(txHandle < eHDDMGR_MAX_SESSIONS) ||\
					(sessionMgmtInfo[txHandle].sessionActive == XFALSE) ),
				retStat,
				XSTATUS_INVALID_HANDLE );

	sessionMgmtInfo[txHandle].sessionHandle = eHDDMGR_INVALID_SESSION_HANDLE;
	sessionMgmtInfo[txHandle].sessionTxType = E_eHDDMGR_CONTENT_TYPE_COPY_NONE;
	sessionMgmtInfo[txHandle].sessionActive = XFALSE;
	sessionMgmtInfo[txHandle].xferdfileCount = 0;
	sessionMgmtInfo[txHandle].totalFilesForTx = 0;

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_2(0u,"eHDDMGR_SessionDestroy Handle=%d::retStat=%d",txHandle,retStat);
	return retStat;
}

PUBFUNC XSTATUS eHDDMGR_SetSessionParams (
						_in_ eHDDMGR_SESSION_HANDLE txHandle,
						_in_ XULONG transferRate, 
						_in_ eHDDMGR_TRANSFER_CB	txCallback,
						_in_ eHDDMGR_CALLBACK_TYPE_MASK cbTypeMask)
{

	XDEBUG_DEFINE_FUNC(eHDDMGR_SetSessionParams)
	XSTATUS retStat = XSTATUS_OK;	
	XERR_CHECK_RAISE_S( 
				((txHandle!=eHDDMGR_INVALID_SESSION_HANDLE) ||\
					(txHandle < eHDDMGR_MAX_SESSIONS) ||\
					(sessionMgmtInfo[txHandle].sessionActive != XFALSE)),
				retStat,
				XSTATUS_INVALID_HANDLE );

	sessionMgmtInfo[txHandle].transferRate = transferRate;
	sessionMgmtInfo[txHandle].txCallbackFn = txCallback;
	sessionMgmtInfo[txHandle].txCbMask = cbTypeMask;
	
	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u,"eHDDMGR_SetSessionParams Status = %d",retStat);	
	return retStat;
}

PUBFUNC XSTATUS eHDDMGR_SetTransferParams  ( 
						_in_ eHDDMGR_SESSION_HANDLE txHandle,
						_in_ XCHAR* srcPath,
						_in_ XCHAR* destPath )
{

	XDEBUG_DEFINE_FUNC(eHDDMGR_SetTransferParams)
	XSTATUS retStat = XSTATUS_OK;	

	XERR_CHECK_RAISE_S( 
				((txHandle!=eHDDMGR_INVALID_SESSION_HANDLE) ||\
					(txHandle < eHDDMGR_MAX_SESSIONS) ||\
					(sessionMgmtInfo[txHandle].sessionActive != XFALSE) ),
				retStat,
				XSTATUS_INVALID_HANDLE );

	XERR_CHECK_RAISE_S( 
					((srcPath!=XNULL) ||(destPath != XNULL)),
					retStat,
					XSTATUS_INVALID_PARAMS );

	XERR_CHECK_RAISE_S(
					((sessionMgmtInfo[txHandle].srcFilePath != XNULL)||\
					(sessionMgmtInfo[txHandle].destFilePath != XNULL)),
					retStat,
					XSTATUS_ERROR );

	strcpy ((char*)sessionMgmtInfo[txHandle].srcFilePath,(char*)srcPath );	
	strcpy ((char*)sessionMgmtInfo[txHandle].destFilePath,(char*)destPath );	

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_SetTransferParams Status = %d", retStat);
	return retStat;
}

PRVFUNC void eHDDMGR_IntimateTxStatus ( eHDDMGR_FILE_TX_CB_MSG recvMsg, XULONG recvData, XULONG kbytesTxed )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_IntimateTxStatus);

	eHDDMGR_SESSION_HANDLE txHandle = recvData;
	static XULONG KbytesTransferred;

	
	XDEBUG_EAPIENTER_2(0u,"eHDDMGR_IntimateTxStatus:Msg=%d::Hndl=%d",recvMsg,recvData);
	if((txHandle==eHDDMGR_INVALID_SESSION_HANDLE) ||(txHandle >= eHDDMGR_MAX_SESSIONS) ||\
						(sessionMgmtInfo[txHandle].sessionActive == XFALSE))
	{
		return;
	}
	else
	{
		switch ( recvMsg )
		{
			case E_eHDDMGR_FILE_TX_PROGRESS:
			{
				KbytesTransferred += ((kbytesTxed>>10)?(kbytesTxed>>10):kbytesTxed);	
				if ( sessionMgmtInfo[txHandle].txCbMask & E_eHDDMGR_CALLBACK_TRANSFER_PROGRESS )
				{
					if ( sessionMgmtInfo[txHandle].txCallbackFn != XNULL )
					{
						sessionMgmtInfo[txHandle].txCallbackFn ( 
													txHandle,
													E_eHDDMGR_FILE_TRANSFER_IN_PROGRESS,
													KbytesTransferred );
					}	
				}
			}		
			break;

			case E_eHDDMGR_FILE_TX_STARTED:
			case E_eHDDMGR_FILE_TX_COMPLETED:
			case E_eHDDMGR_FILE_TX_ERROR:
			case E_eHDDMGR_FILE_TX_ABRUPTED: 
			{
				if ( sessionMgmtInfo[txHandle].txCbMask & E_eHDDMGR_CALLBACK_TRANSFER_STATE )
				{
					if ( sessionMgmtInfo[txHandle].txCallbackFn != XNULL )
					{
						sessionMgmtInfo[txHandle].txCallbackFn ( 
													txHandle,
													recvMsg,
													KbytesTransferred );
					}	
				}
				/*Reset the value*/
				KbytesTransferred = 0;
			}
			break;	
		
			default:
			break;
		}
		XDEBUG_EAPIEXIT_0(0u, "Return from eHDDMGR_IntimateTxStatus");
	}	
}

PUBFUNC XSTATUS eHDDMGR_StartTransfer ( eHDDMGR_SESSION_HANDLE txHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_StartTransfer)
	XSTATUS retStat = XSTATUS_OK;	
	XMSG msg = { 0 };	

	XERR_CHECK_RAISE_S( 
				((txHandle!=eHDDMGR_INVALID_SESSION_HANDLE) ||\
					(txHandle < eHDDMGR_MAX_SESSIONS) ||\
					(sessionMgmtInfo[txHandle].sessionActive != XFALSE) ),
				retStat,
				XSTATUS_INVALID_HANDLE );
	XDEBUG_LOW_REPORT_1(0u,"eHDDMGR_StartTransfer txHandle=%d",txHandle);
	eHDDMGR_Tx_RegisterCallback ( eHDDMGR_IntimateTxStatus,(XUSHORT)txHandle );
	
	msg.msg_class = E_eHDDMGR_MESSAGE_CLASS_TASK; 
	msg.type = E_eHDDMGR_TASK_MESSAGE_TX_START;
	msg.info.vfp[0] = sessionMgmtInfo[txHandle].srcFilePath;
	msg.info.vfp[1] = sessionMgmtInfo[txHandle].destFilePath;
	retStat = eHDDMGR_Tx_TriggerTransfer(&msg, XTRUE );
		
	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_StartTransfer Status = %d", retStat);
	return retStat;
}

PUBFUNC XSTATUS eHDDMGR_StopTransfer  ( eHDDMGR_SESSION_HANDLE txHandle )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_StopTransfer)
	XSTATUS retStat = XSTATUS_OK;	
	XMSG msg = { 0 };	

	XERR_CHECK_RAISE_S( 
				((txHandle!=eHDDMGR_INVALID_SESSION_HANDLE) ||\
					(txHandle < eHDDMGR_MAX_SESSIONS) ||\
					(sessionMgmtInfo[txHandle].sessionActive != XFALSE) ),
				retStat,
				XSTATUS_INVALID_HANDLE );
	msg.msg_class = E_eHDDMGR_MESSAGE_CLASS_TASK; 
	msg.type = E_eHDDMGR_TASK_MESSAGE_TX_STOP;
	eHDDMGR_Tx_TriggerTransfer(&msg, XFALSE );
		
	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_StopTransfer Status = %d", retStat);
	return retStat;
}


