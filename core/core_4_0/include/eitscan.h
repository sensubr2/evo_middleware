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
*  Task/Module Name    :        Service Monitor
*  File Name           :        eitscan.h
*  Author              :        Ramesh Arsam
*  Creation Date       :        01/09/2009
*
*  Description         :        EITSC Scan Class public function header
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:     $$Date:   $
*
******************************************************************************/


#ifndef EITSCSCAN_HEADER
#define EITSCSCAN_HEADER

/* Extending to support scanning upto 64 TS */
#define EITSCAN_NUM_OF_SLOTS    (64)

#ifdef EITSC_SCAN_SUPPORT
#ifndef NUM_OF_EITSC_SCAN_SUBTABLES
#define NUM_OF_EITSC_SCAN_SUBTABLES     (2)
#endif /*NUM_OF_EITSC_SCAN_SUBTABLES*/
#endif /*EITSC_SCAN_SUPPORT*/

typedef enum core_eitsc_scan_status
{
    CORE_EITSC_SCAN_IDLE,
    CORE_EITSC_SCAN_STARTED,
    CORE_EITSC_SCAN_STOPPED,
    CORE_EITSC_SCAN_INPROGRESS,
    CORE_EITSC_SCAN_COMPLETED
}EITSC_SCAN_STATE;

typedef struct eit_scan_table_entry
{
    TRANSPORT_REF ts_ref;
    DELIVERY_DESC descriptor;
} EITSC_SCAN_TABLE_ENTRY;

STATUS EitscScan_ActionStartScan(void *pld);
STATUS EitscScan_ActionStopScan(void *pld);
STATUS EitscScan_ActionTuneToTS(void *pld);
STATUS EitscScan_TuneToNextTS(void);
STATUS EitscScan_Start(void);
STATUS EitscScan_Stop(void);
STATUS EitscScan_FrontEndLocked(void);
STATUS EitscScan_FrontEndNotLocked(void);
BOOLEAN EitscScan_IsRunning(void);
XCONNECTION EitscScan_GetXConnection(void);

#endif /*EITSCSCAN_HEADER*/


