/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name:        AppEngine                                             *
*  Task/Module Name    :                                                      *
*  File Name           :  frontpanel.h                                        *
*  Author              :  Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with front panel display          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _SWDOWNLOAD_H_
#define _SWDOWNLOAD_H_

typedef enum _ENG_HOMETP_TUNE_STATE
{
    HOMETP_TUNE_STATE_NONE,
    HOMETP_TUNE_STATE_STOP_PVR,
    HOMETP_TUNE_STATE_FIRST_TUNE,
    HOMETP_TUNE_STATE_SECOND_TUNE
}ENG_HOMETP_TUNE_STATE;

typedef enum _ENG_SW_DWLD_STATE
{
    SW_DWLD_IDLE,           /* 00 */
    SW_DWLD_IMMEDIATE,      /* 01 */
    SW_DWLD_LATER,          /* 02 */
    SW_DWLD_REJECT,         /* 03 */
    SW_DWLD_ACTION_PENDING,  /* 04 */
    SW_DWLD_EVT_NOTIFIED,    /* 05 */
    SW_DWLD_INITIATED,       /* 06 */
    SW_DWLD_EVT_BLOCKED     /* 07 */

}ENG_SW_DWLD_STATE;

/*async activities that block swdownload initiation till they are completed*/
typedef enum _SW_DWLD_BLOCK_ACTIVITY_MASK
{
    INVALID_ASYNC_ACTIVITY = 0x00,
    EIT_STORAGE = 0x01
}SW_DWLD_BLOCK_ACTIVITY_MASK;

typedef STATUS (*SoftwareDownloadNotifyHandler)(USHORT) ;
STATUS ENGAPISWDownloadSetSoftwareDownloadState(_in_ ENG_SW_DWLD_STATE download_state);

STATUS ENGAPISWDownloadGetPendingEventInfo(_out_  SW_DWLD_MODE *download_type);

BOOLEAN ENGAPISWDownloadIsAnyPendingEventInfo(void);

void ENGAPISWDownloadRegisterSoftwareDownloadHandler(_in_ SoftwareDownloadNotifyHandler handler);

STATUS SWDOWNLOAD_EventHandler(_in_ ULONG event, _in_ void* payload);

STATUS SWDOWNLOAD_DefaultEventHandler(_in_ ULONG event, _in_ void* payload);

STATUS SWDOWNLOAD_StandbyModeHanlder(OPERATING_MODES mode);

STATUS SWDOWNLOAD_GetSoftwareDownloadScheduleInfo(_out_ ULONG *start_time,
        _out_ BOOLEAN *is_scheduled);

STATUS SWDOWNLOAD_PropagateEvent(_in_ ULONG event, _in_ void* payload);

void SWDOWNLOAD_TriggerLastSoftwareDownloadStatus(void);

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
ENG_HOMETP_TUNE_STATE SWDOWNLOAD_GetHomeTpTuneState(void);

void SWDOWNLOAD_SoftwareDownLoadPreProcessing(void);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
/*******************************************************************************
 *  Function Name : SWDOWNLOAD_BlockDwld
 *
 *  Description   : API to block any further s/w download until unblocked. API takes
 *  parameter an identification of which activity has blocked the s/w download.
 *
 *  Arguments In  : SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask- activity which
 *                      blocks the download
 *
 *  Returns       : void
 *
 *******************************************************************************/
void SWDOWNLOAD_BlockDwld(_in_ SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask);

/*******************************************************************************
 *  Function Name : SWDOWNLOAD_UnBlockDwld
 *
 *  Description   : API to unblock s/w download by a particular activity which
 *  earlier has blocked the s/w download. On unblocking, we will check if there is
 *  any s/w download EMM pending and if so, then the download will be initiated.
 *
 *
 *  Arguments In  : SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask - activity which
 *                      unblocks the download
 *
 *  Returns       : void
 *
 *******************************************************************************/
void SWDOWNLOAD_UnBlockDwld(_in_ SW_DWLD_BLOCK_ACTIVITY_MASK activity_mask);

#endif /* _SWDOWNLOAD_H_*/

