/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Droid test which triggers QTest framework.
*  Task/Module Name       :
*  File Name              : droidqtestserver.h
*  Author                 :
*  Originated             :
*  Description            : IPC Implementation details for Droid Qt test framework
*
********************************************************************************/


#ifndef _DROIDQTESTSERVER_H_
#define _DROIDQTESTSERVER_H_

/******************************************************************************
 *  Function    : ENGAPIDroidQTestRegisterTestHandler_Stub
 *
 *  Description : Register Droid QTest Callback
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDroidQTestRegisterTestHandler_Stub( BOOLEAN reg,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg);

/******************************************************************************
 *  Function    : DroidQTestNotifyTestStartEvent
 *
 *  Description : Notify EPGE_EVENT_ID_START_DROID_TEST event
 *
 *  Parameters  : none
 *
 *  Returns     : none
 *****************************************************************************/
void DroidQTestNotifyTestStartEvent(void);

/******************************************************************************
 *  Function    : ENGAPIDroidQTestStatus_Stub
 *
 *  Description : Receive test result status
 *
 *  Parameters  : Handler arguments
 *
 *  Returns     : SERIALIZE_OK if successful, SERIALIZE_FAILURE otherwise
 *****************************************************************************/
SYSTEM_STATUS ENGAPIDroidQTestStatus_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

#endif /* _DROIDQTESTSERVER_H_ */

