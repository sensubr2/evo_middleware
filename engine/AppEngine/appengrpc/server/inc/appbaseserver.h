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
*  Task/Module Name    :  Appbase Stub
*  File Name           :
*  Author              :  Rajendrak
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

#ifndef _APPBASE_SERVER_H_
#define _APPBASE_SERVER_H_

/******************************************************************************
Function    :  ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub

Description :  Get service reference from the URI

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg);

#endif /*_APPBASE_SERVER_H_*/

