/* ******************************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies India Private Limited.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Private Limited, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_server_interface.h
*  Description     : Graphics interface of server functions.
*  Assumption      :   
*  Author           : Toshiba R
*  Module/Component: Graphics
*  Date            : 22-04-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_SERVER_INTERFACE_H_INCLUDED
#define GFX_IPC_SERVER_INTERFACE_H_INCLUDED

STATUS DavinciService_setClientVisibility(int32_t clientID, BOOLEAN visibility);
STATUS APIDavinci_RegisterInterfaceWithMWIPCServer(void);

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
SYSTEM_STATUS DavinciService_createPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
SYSTEM_STATUS DavinciService_destroyPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
SYSTEM_STATUS DavinciService_setPlaneVisibility(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#endif

