/* ******************************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_client.h
*  Description     : Graphics Services interface for clients in multi-process environment. 
*  Assumption     :   
*  Author           : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 26-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_CLIENT_H_INCLUDED
#define GFX_IPC_CLIENT_H_INCLUDED

int32_t sendSyncMsgToServer(int32_t clientID, GfxIPCMessageID msgID, uint8_t *inputStructure, int32_t inputSize, uint8_t *outputStructure, int32_t outputSize);
int32_t GFX_initialize(void);

#endif

