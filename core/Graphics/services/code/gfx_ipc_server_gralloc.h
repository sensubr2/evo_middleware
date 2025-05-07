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
*  File Name       : gfx_ipc_server_gralloc.h
*  Description     : Graphics memory services to clients in multiprocess environment.
*  Assumption      :   
*  Author           : Toshiba R
*  Module/Component: Graphics
*  Date            : 26-02-2013
*************************************************************
********************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_SERVER_GRALLOC_H_INCLUDED
#define GFX_IPC_SERVER_GRALLOC_H_INCLUDED

int32_t GFXIPCServer_allocate(int32_t clientID, int32_t size, uint32_t *regionID, DeviceInstance *deviceInstance /*output*/);
int32_t GFXIPCServer_free(int32_t clientID, uint32_t regionID); /* Context can not be freeed */
int32_t GFXIPCServer_createContext(int32_t clientID, ServerGraphicsContextParams *params, GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN *output);
int32_t GFXIPCServer_destroyContext(int32_t clientID, uint32_t regionID); 

#endif

