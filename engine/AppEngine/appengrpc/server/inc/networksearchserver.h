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
*  Task/Module Name    :  AppEngine RPC Server
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server for Network search
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _NETWORKSEARCH_SERVER_H_
#define _NETWORKSEARCH_SERVER_H_

/******************************************************************************
Function    :  ENGAPINetworkSearchStopSearch_Stub

Description :  Stops the search

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPINetworkSearchStopSearch_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPINetworkSearchStartSearch_Stub

Description :   Start the search

Parameters  :
Returns     :   SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPINetworkSearchStartSearch_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPINetworkSearchRegisterSearchHandler_Stub

Description :   Registers the network search function callback

Parameters  :

Returns     :   SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*****************************************************************************/
SYSTEM_STATUS ENGAPINetworkSearchRegisterSearchHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

#endif /*_NETWORKSEARCH_SERVER_H_*/


