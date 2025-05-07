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
*  File Name       : gfx_ipc_tl_client.c
*  Description     : Graphics functions for clients in multi-process environment. 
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
#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>

#include "system_common.h"

#include "ipc_tl_client.h"
#include "ipc_tl_common.h"

#include "gfx_clientapi.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_tl_client.h"
#include "ipc_tl_server.h"

#define INVALID_FILE_DESCRIPTOR -1

int32_t createClientforBlitter(IPC_TL_Handle *bliterClienthandle, int32_t clientID, uint8_t *name) 
{
    SYSTEM_STATUS ipctlStatus = IPC_TL_STATUS_FAIL;
    int32_t status = CLIENT_ERROR_OK;
    int32_t fd = INVALID_FILE_DESCRIPTOR;

    CLIENT_DBG(("createClientforBlitter:Entry clientID is %d bliterClienthandle is %p name is %p", clientID, bliterClienthandle, name));

    ipctlStatus = IPC_TL_CLIENT_Init();
    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("createClientforBlitter:Init Failed"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
    sprintf((char *)name, "DV3_SERVICE_%d", clientID);
#else	
    sprintf(name, "DV3_SERVICE_%d", clientID);    
#endif
    ipctlStatus = IPC_TL_CLIENT_Open(name,
                                 bliterClienthandle,
                                 IPC_TL_getContext(),
                                &fd);
    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("createClientforBlitter::IPC_TL_CLIENT_Open failed"));  
        status = CLIENT_ERROR_UNKNOWN;
    }

    exit:
    CLIENT_DBG(("createClientforBlitter::handle:%p status is %d name is %s", bliterClienthandle, status ,name));
    return status;
}

int32_t destroyClientforBlitter(IPC_TL_Handle handle)
{
    SYSTEM_STATUS ipctlStatus = IPC_TL_STATUS_FAIL;
    int32_t status = CLIENT_ERROR_OK;

    CLIENT_DBG(("destroyClientforBlitter: handle - %X", handle));
    
    ipctlStatus = IPC_TL_CLIENT_Close(handle);
    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("destroyClientforBlitter:IPC_TL_CLIENT_Close Failed - %d handle - %X", ipctlStatus, handle)); 
        status = CLIENT_ERROR_UNKNOWN;
    }

    ipctlStatus = IPC_TL_CLIENT_Term();
    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("destroyClientforBlitter:IPC_TL_CLIENT_Term Failed %d handle - %X", ipctlStatus, handle)); 
        status = CLIENT_ERROR_UNKNOWN;
    }

    return status;
}

