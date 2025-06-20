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
*  Task/Module Name    :  xtvsim Stub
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

#ifndef _XTVSIM_SERVER_H_
#define _XTVSIM_SERVER_H_

/******************************************************************************
 *  Function    : ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler_Stub
 *  Description : To register XTV event reminder callback
 *
 *  Parameters  : _in_ register/deregister, callback
 *  Returns     : SYSTEM_STATUS_OK success else failure
*******************************************************************************/
SYSTEM_STATUS ENGAPIXtvSimRegisterXtvEventReminderNotificationHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);


#endif /*_XTVSIM_SERVER_H_*/

