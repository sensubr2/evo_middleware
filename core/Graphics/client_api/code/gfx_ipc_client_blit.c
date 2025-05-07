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
*  File Name       : gfx_ipc_client_blit.c
*  Description     : Graphics Client blit functions in multi-process environment. 
*  Assumption    :   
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
#include <inttypes.h>
#include <stddef.h>
#include <common.h>
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include <xegl.h>
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_ipc_common_config.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_blit.h"

int32_t populateBlitterOp(int32_t clientID, BlitterOp *blitterOp) 
{
    return addBlitterOp(clientID, blitterOp);
}


