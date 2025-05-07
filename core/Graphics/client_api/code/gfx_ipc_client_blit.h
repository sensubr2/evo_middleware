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
*  File Name       : blit_ipc_client.h
*  Description     : Graphics Services interface for clients in multi-process environment. 
*  Assumption     :   
*  Author           : 
*  Module/Component: Graphics
*  Date            : 27-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef BLIT_IPC_CLIENT_H_INCLUDED
#define BLIT_IPC_CLIENT_H_INCLUDED 

int32_t validateClient(int32_t clientID);
int32_t populateBlitterOp(int32_t clientID, BlitterOp *blitterOp); 

#endif

