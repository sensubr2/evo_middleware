/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        CORE
*  Task/Module Name    :   Service Monitor
*  File Name           :          stepscan.h
*  Author              :            L J Edwards
*  Creation Date       :    05/11/2002
*
*  Description         :    Step Scan Class public function header
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:28:22  $
*
******************************************************************************/


#ifndef STEPSCAN_HEADER
#define STEPSCAN_HEADER

#define STEPSCAN_MAX_RETRY          (3)

typedef enum step_scan_start_timer_reason
{
    SCAN_START_TIMER_SIGNAL_FLUCTUATION = 0,
    SCAN_START_TIMER_BER_STABILITY
}STEP_SCAN_START_TIMER_REASON;

BOOLEAN StepScan_GetTuneReqStatus(void);
void StepScan_SetTuneReqStatus(BOOLEAN is_tune_req_sent);
BOOLEAN StepScan_IsSearching(void);
STATUS StepScan_LookupDeliveryDescriptor(SERVICE_REF* transport_ref, DELIVERY_DESC* delivery_desc );
STATUS StepScan_ActionStartSearch(void *payload);
STATUS StepScan_ActionAbortSearch(void* payload);
void StepScan_ProcessNit(void);
void StepScan_AddTransportStream(TRANSPORT_REF* ts_ref);
void StepScan_FrontEndNotLocked(void* payload);
void StepScan_FrontEndLocked(DELIVERY_DESC* descriptor, void *tag);
STATUS StepScan_ActionTsRefTimeout(void* payload);
STATUS StepScan_ActionNITTimeout(void* payload);
STATUS StepScan_ActionNewPat( void* payload );
STATUS StepScan_ActionPATTimeout(void* payload);
STATUS StepScan_ProcessSDTActual(TRANSPORT_REF* ts_ref);
#ifdef ENABLE_ATSC_SUPPORT
STATUS StepScan_ProcessTVCT(TRANSPORT_REF* ts_ref,XCONNECTION xconnection);
#endif
STATUS StepScan_ActionNewBat( void* payload );
STATUS StepScan_ActionBATTimeout(void* payload);
STATUS StepScan_ActionTimerExpired(void* payload);
STATUS StepScan_SearchForHomeTransportStream(void);
STATUS StepScan_SearchAndAddEntriesFromNIT(void);
ULONG GetScheduledTablesFromStepScanObj(void);
XCONNECTION GetXconnectionFromStepScanObj(void);
void  GetTSInfoFromStepScanObj(PL_SEARCH_MODE_TS_STATUS* ts_info);
STATUS SetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config);
void Stepscan_SetHardwareState(HARDWARE_STATE hardware_state);
HARDWARE_STATE Stepscan_GetHardwareState(void);
void Stepscan_ClearTimer(void);
ULONG GetStepScan_tables_to_schedule(void);
STATUS StepScan_ActionBATFinished (void * payload);
void StepScan_ProcessNextTableEntry(void);
void StepScan_FindNextIndexToTune(void);
BOOLEAN Stepscan_CheckToProceedNextEntry(void);
void Stepscan_GetScheduledTableAcquiredList(UBYTE *tables_acquired);
BOOLEAN Stepscan_IsNitScheduled(void);
BOOLEAN Stepscan_IsNitAcquired(void);
BOOLEAN StepScan_IsSearchStarted(void);
STATUS Stepscan_ActionStartTimer(USHORT delay, STEP_SCAN_START_TIMER_REASON reason);
STATUS StepScan_TuneToNextIndex(void *payload);
BOOLEAN Stepscan_CompareDeliveryDescriptor(_in_ DELIVERY_DESC *desc_1, _in_ DELIVERY_DESC *desc_2);
#ifdef ENABLE_LP64_SUPPORT
void StepScan_HandleTuneFailure(void);
#endif /* ENABLE_LP64_SUPPORT */

#endif /*STEPSCAN_HEADER*/

