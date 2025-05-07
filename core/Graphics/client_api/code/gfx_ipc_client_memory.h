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
*  File Name       : gfx_ipc_client_memory.h
*  Description     :  Graphics client CMMmapper Operations Prototype.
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

#ifndef GFX_IPC_CLIENT_MEMORY_H
#define GFX_IPC_CLIENT_MEMORY_H

#include "gfx_ipc_client_mgmt.h"

int32_t GFXClient_createRegion(int32_t clientID, int32_t size, int32_t regionID, int32_t type, DeviceInstance deviceInstance, void **outputPointer, ClientGraphicsContext *clientContext);
int32_t GFXClient_destroyRegion(int32_t clientID, void *pointerStart, uint32_t *regionID /* OUTPUT */);

int32_t openAndConfigureCMMapperDevice(int32_t size, uint32_t regionID, DeviceInstance deviceInstance, int memoryType, void **pointer, int *mapperFD);
#endif

