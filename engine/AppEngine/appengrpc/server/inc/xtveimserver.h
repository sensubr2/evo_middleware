/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  xtveim Stub
*  File Name           :
*  Author              :  Leon Mu
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _XTVEIM_SERVER_H_
#define _XTVEIM_SERVER_H_

/******************************************************************************
Function    :  ENGAPIXtvEimGetXTVEventSchedulerEventLocator_Stub

Description :  Get scheduler event locator

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimGetXTVEventSchedulerEventLocator_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvEimBookEvent_Stub

Description :  Book event

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimBookEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvEimCommitBookedEvent_Stub

Description :  Commit booked event

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimCommitBookedEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvEimCancelXTVEvent_Stub

Description :  Cancel booked XTV event

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimCancelXTVEvent_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXTVEIMIsEventBooked_Stub

Description :  Check if event is booked

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXTVEIMIsEventBooked_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvEimGetEventListEx_Stub

Description :  Get booked event list

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimGetEventListEx_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIXtvEimBookedEventAccepted_Stub

Description :  Accept booked event reminder notification

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvEimBookedEventAccepted_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

#endif /*_XTVEIM_SERVER_H_*/

