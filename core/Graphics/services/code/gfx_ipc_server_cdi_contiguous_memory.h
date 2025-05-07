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
*  File Name       : gfx_ipc_server_cdi_contiguous_memory.h
*  Description     : Graphics Contiguous memory Device controls.
*  Assumption      :   
*  Author           : Toshiba R
*  Module/Component: Graphics
*  Date            : 5-04-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef GFX_IPC_SERVER_CDI_CONTIGUOUS_MEMORY_H_INCLUDED
#define GFX_IPC_SERVER_CDI_CONTIGUOUS_MEMORY_H_INCLUDED

uint32_t CMD_createRegion(int size, off_t offset ,int fd_cmd);
uint32_t getUniqueRegionID(void);
int32_t CMD_getCMDDeviceInstance(int cmd_fd, DeviceInstance *deviceInstance);
int32_t CMD_destroyRegion(int fd_cmd, uint32_t regionID);


#endif

