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
*  Task/Module Name    :  AppEngine RPC Listener
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Deals register/deregister handle
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/
#ifndef _APPLISTENER_H_
#define _APPLISTENER_H_

/*******************************************************************************
 *  Function    : APPLISTENER_RegisterCallback
 *  Description : Register/Deregister callback  and inform to Server
 *
 *  Parameters  : _in_ EPGE_EVENT_ID, Handler
 *  Returns     : void
 ******************************************************************************/
void APPLISTENER_RegisterCallback(EPGE_EVENT_ID event, void *handler);


/*******************************************************************************
 *  Function    : APPLISTENER_HandleNotifyEvent
 *  Description : Handling the event notificaiton in client
 *
 *  Parameters  : Default Event Handler values
 *  Returns     : void
 ******************************************************************************/
void APPLISTENER_HandleNotifyEvent(uint32_t req_id,
                                   uint8_t *pl,
                                   uint32_t pl_sz);


/*******************************************************************************
 *  Function    : DVBSIMCLIENT_PATUpdateHandlerStub
 *  Description : Callback function to handle PAT notification from server
 *
 *  Parameters  : Default Handler values
 *  Returns     : void
 ******************************************************************************/
void DVBSIMCLIENT_PATUpdateHandlerStub( void *payload, void* clbk);

/*******************************************************************************
 *  Function    : APPLISTENER_RegisterCallbackWithInfo
 *  Description : Handling the event notificaiton in client with message
 *
 *  Parameters  : Default Event Handler values
 *  Returns     : OK for success or else ERROR
 ******************************************************************************/
STATUS APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID event, void *handler, IPCUtil_Message *msg);
#endif /* _APPLISTENER_H_ */

