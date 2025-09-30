/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : CORE
*  Task/Module Name     : RAL
*  File Name            : ref_client_statemachine.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          : 
*
******************************************************************************/

#ifndef _REF_STATEMACHINE_H_
#define _REF_STATEMACHINE_H_

#define REF_SM_STATUS_OK      (0)
#define REF_SM_STATUS_NOT_OK  (1)

 /*STATES*/
 typedef enum _REF_STATEMACHINE_States
 {
     REF_STATE_READY                 = 0,
     REF_STATE_REQUEST_IN_PROGRESS   = 1,
     REF_STATE_CAPTURE_DATA          = 2,
     REF_STATE_PROCESS_DATA          = 3,
     REF_STATE_NOTIFY_CLIENT         = 4,
     REF_STATE_PENDING_DESTROY       = 5,
     REF_STATE_INVALID               = 6,
     REF_STATE_LAST                  = 7

 }REF_STATE;

 typedef enum _REF_STATEMACHINE_Events
 {
     REF_EVENT_CREATE                        = 0,
     REF_EVENT_PERFORM_REQUEST               = 1,
     REF_EVENT_RECV_DATA                     = 2,
     REF_EVENT_PARSE_DATA                    = 3,
     REF_EVENT_NOTIFY_RESPONSE               = 4,
     REF_EVENT_RESPONSE_NOTIFIED             = 5,
     REF_EVENT_CANCEL                        = 6,
     REF_EVENT_INITIATE_DESTROY              = 7,
     REF_EVENT_DESTROY_COMPLETE              = 8,
     REF_EVENT_LAST                          = 9
 }REF_EVENT;


 typedef REF_STATE (*stateHandler)(REF_EVENT event);

 typedef struct
 {
     REF_STATE stateVariable;
  }REF_STATEMACHINE;


 int REF_SM_LOCK(void);
 int REF_SM_UNLOCK(void);

 SYSTEM_STATUS attempt_to_state_Change(REF_API_Request_Handle request_handle,
                                        HTTP_API_Handle_t *httpSession_Handle,
                                        REF_EVENT event,
                                        REF_STATE *previous_state);

#endif

