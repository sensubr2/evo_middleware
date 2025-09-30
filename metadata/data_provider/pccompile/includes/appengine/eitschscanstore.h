/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  EIT sch scan/store module                           *
*  File Name           :  eitschscanstore.h									  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EIT sch scanning & storing   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _EIT_SCH_SCAN_STORE_H_
#define _EIT_SCH_SCAN_STORE_H_

typedef enum eng_eitsc_scan_status
{
    ENG_EITSC_SCAN_STATUS_STARTED,
    ENG_EITSC_SCAN_STATUS_COMPLETED,
    ENG_EITSC_SCAN_STATUS_STOPPED,
    ENG_EITSC_SCAN_STATUS_INPROGRESS
} ENG_EITSC_SCAN_STATUS;

typedef enum eng_eitsc_scan_error_code
{
    ENG_EITSC_SCAN_ERR_NO_ERROR,
    ENG_EITSC_SCAN_ERR_STOPPED_BY_APP,
    ENG_EITSC_SCAN_ERR_STOPPED_BY_CORE
} ENG_EITSC_SCAN_ERROR_CODE;

typedef void (*EITscScanStatusClBk)(ENG_EITSC_SCAN_STATUS status,
    ENG_EITSC_SCAN_ERROR_CODE error);

#ifdef FEATURE_EIT_CACHE_IN_FLASH

typedef void (*EITStorageStatusClBk)(USHORT status);

/****************************************************************************************/
/* Function: ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler						*/
/*																						*/
/* Description: Function To register handler for EIT storage status event				*/
/*			   																			*/
/*																						*/
/*																						*/
/* Parameters: _in_ EITStorageStatusClBk clbkFunc										*/
/*			 																			*/
/****************************************************************************************/
void
    ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler(_in_ EITStorageStatusClBk clbkFunc);

/****************************************************************************************/
/* Function: ENGAPIEITSchScanStoreStoreInFlash										    */
/*																						*/
/* Description: Function To Initiate flash storage. This is a wrapper function of		*/
/*				appengine internal function EITSCHSCANSTORE_StoreInFlash				*/
/*			   																			*/
/* Returns: 	OK - if able to initiate storing, ERROR otherwise						*/
/*																						*/
/* Parameters: 																			*/
/*			 																			*/
/****************************************************************************************/
STATUS
    ENGAPIEITSchScanStoreStoreInFlash(void);

#endif /* FEATURE_EIT_CACHE_IN_FLASH */

/******************************************************************************/
/* Function: ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler              */
/*                                                                            */
/* Description: Function To register handler for EITsc Scan status event      */
/*                                                                            */
/* Parameters: _in_ EITScanStorageStatusClBk clbkFunc                         */
/*                                                                            */
/******************************************************************************/
void ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(
    _in_ EITscScanStatusClBk clbkFunc);

/******************************************************************************/
/* Function: ENGAPIEITSchScanStoreStartScan                                   */
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/* Returns:     OK - if able to start EITsc Scan, ERROR otherwise             */
/*                                                                            */
/* Parameters:  void                                                          */
/*                                                                            */
/******************************************************************************/
STATUS ENGAPIEITSchScanStoreStartScan(void);

/******************************************************************************/
/* Function: ENGAPIEITSchScanStoreStopScan                                    */
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/* Returns:     OK - if able to stop EITsc Scan, ERROR otherwise              */
/*                                                                            */
/* Parameters:  void                                                          */
/*                                                                            */
/******************************************************************************/
STATUS ENGAPIEITSchScanStoreStopScan(void);

/******************************************************************************/
/* Function: ENGAPIEITSchScanStoreGetLastStorageTime                          */
/*                                                                            */
/* Description: Returns Last EIT Scanned Time                                 */
/*                                                                            */
/* Returns:     OK - If Scan Performed before, ERROR otherwise                */
/*                                                                            */
/* Parameters:  _out_ scan_time: Last Scanned Time                            */
/*                                                                            */
/******************************************************************************/
STATUS ENGAPIEITSchScanStoreGetLastStorageTime(_out_ ULONG *scan_time);

#ifdef FEATURE_EIT_CACHE_IN_FLASH
/****************************************************************************************/
/* Function: EITSCHSCANSTORE_StoreInFlash											    */
/*																						*/
/* Description: Function To Initiate flash storage					 					*/
/*			   																			*/
/* Returns: 	OK - if able to initiate storing, ERROR otherwise						*/
/*																						*/
/* Parameters: 																			*/
/*			 																			*/
/****************************************************************************************/
STATUS
    EITSCHSCANSTORE_StoreInFlash(void);

/****************************************************************************************/
/* Function: EITSCHSCANSTORE_DeleteFromFlash										    */
/*																						*/
/* Description: Function To Delete previously stored EIT data 							*/
/*			   																			*/
/* Returns: 	OK - if able to initiate deletion, ERROR otherwise						*/
/*																						*/
/* Parameters: 																			*/
/*			 																			*/
/****************************************************************************************/
STATUS
    EITSCHSCANSTORE_DeleteFromFlash(void);

/****************************************************************************************/
/* Function: EITSCHSCANSTORE_LoadFromFlash											    */
/*																						*/
/* Description: Function To load the previously stored EIT data, this is to optimize 	*/
/*				the EIT loading. This API maintains the state so that loading should 	*/
/*				happen once, though force load can happen.								*/
/*			   																			*/
/* Returns: 	OK - if able to initiate EIT loading from flash, ERROR otherwise		*/
/*																						*/
/* Parameters: 	_in_ BOOLEAN force_load													*/
/*			 																			*/
/****************************************************************************************/
STATUS
    EITSCHSCANSTORE_LoadFromFlash(_in_ BOOLEAN force_load);

/****************************************************************************************/
/* Function: EITSCHSCANSTORE_GetLastStorageTime									        */
/*																						*/
/* Description: Function To get the last storage date & time		 					*/
/*			   																			*/
/* Returns: 	OK - if able to get the last storage date & time, ERROR otherwise		*/
/*																						*/
/* Parameters: _out_ NDS_TIME *time														*/
/*			 																			*/
/****************************************************************************************/
STATUS
    EITSCHSCANSTORE_GetLastStorageTime(_out_ NDS_TIME *nds_time);

/****************************************************************************************/
/* Function: EITSCHSCANSTORE_IsEITAccessAllowed									        */
/*																						*/
/* Description: Function To get EIT loading/storing status 								*/
/*			   																			*/
/* Returns: 	TRUE - if EIT storing in progress										*/
/*																						*/
/* Parameters: 																			*/
/*			 																			*/
/****************************************************************************************/
BOOLEAN
    EITSCHSCANSTORE_IsEITAccessAllowed(void);

#endif /* FEATURE_EIT_CACHE_IN_FLASH */

/******************************************************************************/
/* Function: EITSCHSCANSTORE_StatusHandler                                    */
/*                                                                            */
/* Description: Function To receive event EV_CDB_EITSC_FLASH_OPERATION_STATUS */
/*              and EV_EITSC_SCAN_STATE event.                                */
/* Returns:     OK after processing                                           */
/*                                                                            */
/* Parameters:  _in_ ULONG event, _in_ void *payload                          */
/*                                                                            */
/******************************************************************************/
STATUS EITSCHSCANSTORE_StatusHandler(_in_ ULONG event, _in_ void *payload);

#endif /* _EIT_SCH_SCAN_STORE_H_ */

