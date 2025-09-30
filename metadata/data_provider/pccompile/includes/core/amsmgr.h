/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV Core
*  Task/Module Name    :  AMS logging manager
*  File Name           :  AMSMGR.H
*  Author              :  John Pocock
*  Originated          :  18/10/2005
*
*  Description         :  AMS logging Manager functionality
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef AMSMGR_HEADER
#define AMSMGR_HEADER

/*******************************************************************************
 *
 *  Function Name : AMSMGR_Start
 *  Description   : Calls AMS engine initialise API to attempt to reqister the
 *                  AMS engine task queue with Core.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to register AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_Start(void);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateStreamStatus
 *  Description   : Create and Post a system event for stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : USHORT scid
 *                  PL_COMPONENT_STATUS *payload
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateStreamStatus (USHORT scid, PL_COMPONENT_STATUS * payload);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_StandbyModeChanged
 *  Description   : Create and Post a system event for standby mode to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : OPERATING_MODES standby
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_StandbyModeChanged(OPERATING_MODES standby);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_Post
 *  Description   : Post system event and payload to registered AMS engine task
 *                  task queue.
 *
 *  Parameters    : void *payload
 *                  UBYTE payload_size
 *                  ULONG msg_ev
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_Post (void *payload, UBYTE payload_size, ULONG msg_ev);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateNewXCStatus
 *  Description   : Create and Post a xconnection new status event to AMS
 *
 *  Parameters    : PL_XCONNECTION_NEW_STATUS   payload
 *                  AMS_TUNER_ID                tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_GenerateNewXCStatus(PL_XCONNECTION_NEW_STATUS *payload, ULONG tuner_id);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateServiceStatus
 *  Description   : Create and Post a system event for stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : PL_SERVICE_STATUS   *payload
 *                  AMS_ULONG           tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateServiceStatus(PL_SERVICE_STATUS *payload, ULONG tuner_id);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_NotifyTimeAvailable
 *  Description   : Post an event for tdt status
 *
 *
 *  Parameters    :
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to post to AMS engine.
 *                      OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_NotifyTDTAvailable(void);
/* For version number diagnostics, dependent on apisvm.h, svmdiags.h */
DIAG_HANDLER_STATUS AMSMGR_DiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateVODStreamStatus
 *  Description   : Create and Post a system event for VOD stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : 
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateVODStreamStatus (USHORT stream_mode, ULONG asset_program_id, ULONG content_type, ULONG xconn);

#endif /* AMSMGR_HEADER */


