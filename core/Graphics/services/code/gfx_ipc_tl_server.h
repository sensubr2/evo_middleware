/* ******************************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies India Private Limited.
*
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Private Limited, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_tl_server.h
*  Description     : Graphics IPC TL management functions for clients in multi-process environment. 
*  Assumption      :   
*  Author          : Toshiba T R
*  Module/Component: Graphics
*  Date            : 17-09-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_TL_SERVER_H
#define GFX_IPC_TL_SERVER_H
STATUS createIPCConnectionForThisClient(int32_t key, GFXIPCServerConnectionNode *connection);
void destroyTLServer(GFXIPCServerConnectionNode *connection);


#endif

