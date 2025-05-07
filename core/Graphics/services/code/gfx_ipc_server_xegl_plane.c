/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name     : 
*  Description   : Graphics memory services to clients in multiprocess environment.
*  Assumption  :   
*  Author         : 
*  Module/Component: Graphics
*  Date            : 
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/

#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include "type.h"
#include "apitype.h" 
#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"
#include "davinciapi_type.h"
#include "gfx_ipc_server_xegl_plane.h"
#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

 
int32_t GFXIPCServer_createPlane(GFX_IPC_FN_TYPE_CREATE_PLANE input, GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN *output)
{
    int32_t status = ERR_DAVINCI_OK;
    DavinciPlaneParams planeParams = {0};
    void *planeID = NULL;
    int32_t rc = CLIENT_ERROR_OK;
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;
    
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_createPlane Entry"));

    status = server_authorizeClient(input.clientID); 
    if (status != CLIENT_ERROR_OK)
    {
        output->status = CLIENT_ERROR_DOES_NOT_EXIST;
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }
    
    serverConnectionNode = GFXIPCServer_getClientNode(input.clientID);
    if (serverConnectionNode == NULL)
    {
        output->status = CLIENT_ERROR_DOES_NOT_EXIST;
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

    DBG((CVR_FRQ, MOD_PLN, "GFXIPCServer_createPlane type[%d]",input.planeType));
    switch (input.planeType)
    {        
        case GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE:
        {
            planeParams.appID = (void *)DAVINCI_APP_ID_IPC_CLIENT;
            planeParams.globalAlpha = ALPHA_MAX;

            planeParams.inputWindow.x       = 0;
            planeParams.inputWindow.y       = 0;
            planeParams.inputWindow.width   = input.u.xeglStream.area.width;
            planeParams.inputWindow.height  = input.u.xeglStream.area.height;

            planeParams.outputWindow.x      = input.u.xeglStream.area.x;
            planeParams.outputWindow.y      = input.u.xeglStream.area.y;
            planeParams.outputWindow.width  = input.u.xeglStream.area.width;
            planeParams.outputWindow.height = input.u.xeglStream.area.height;

            planeParams.size.width          =  input.u.xeglStream.area.width;
            planeParams.size.height         = input.u.xeglStream.area.height;
            
            planeParams.type    = PLANE_TYPE_XEGL_STREAM;//input.planeType;
            planeParams.visible = serverConnectionNode->maximized;   
            planeParams.zOrder  = input.u.xeglStream.zOrder;
            planeParams.name    = (UBYTE *)"IPC_CLIENT_EGL_STREAM_PLANE";   

            planeParams.u.xeglStream.streamCrossProcessID = input.u.xeglStream.xeglStreamCrossProcessID;
            
            DBG((CVR_FRQ, MOD_PLN, "GFXIPCServer_createPlane::  I/P WIN [%d %d %d %d] O/P WIN [%d %d %d %d] ZORDER[%d]", 
                            planeParams.inputWindow.x, planeParams.inputWindow.y,  planeParams.inputWindow.width,  planeParams.inputWindow.height,
                            planeParams.outputWindow.x, planeParams.outputWindow.y, planeParams.outputWindow.width,planeParams.outputWindow.height,
                            planeParams.zOrder));
            break;
        }
        
        case GFX_IPC_PLANE_TYPE_2D_BUFFER: 
        {
            rc =  CLIENT_ERROR_BAD_PARAM;
            DBG((CVR_ERR, MOD_PLN, "GFXIPCServer_createPlane GFX_IPC_PLANE_TYPE_2D_BUFFER not supported"));
	    goto exit;
        }
        
        default:
        {
            rc =  CLIENT_ERROR_BAD_PARAM;
            DBG((CVR_ERR, MOD_PLN, "GFXIPCServer_createPlane unknown plane type "));
            goto exit;
        }    
    }    

    status = DavinciPlane_Create(&planeParams, &planeID); 
    if (status != ERR_DAVINCI_OK)
    {
		 rc = CLIENT_ERROR_UNKNOWN;
         DBG((CVR_ERR, MOD_SRV, "Error creating plane - size (%d x %d) at location (%d, %d)",
               input.u.xeglStream.area.width, input.u.xeglStream.area.height, input.u.xeglStream.area.x, input.u.xeglStream.area.y));
    }
    else
    {
        output->status = CLIENT_ERROR_OK;
        output->planeHandle = planeID;
    }        
     
    exit:   
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_createPlane Exit: status =%d \n", rc));
    return rc;
 }


int32_t GFXIPCServer_destroyPlane(int32_t clientID, void *planeHandle) 
{
    int32_t status = CLIENT_ERROR_OK;  
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;
    
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_destroyPlane Entry"));
    
    status = server_authorizeClient(clientID);     
    if (status != CLIENT_ERROR_OK)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }
    
    serverConnectionNode = GFXIPCServer_getClientNode(clientID);
    if (serverConnectionNode == NULL)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }
     
     status = DavinciPlane_Destroy(planeHandle);
     if (status != ERR_DAVINCI_OK)
     {
         DBG((CVR_FTL, MOD_SRV,"GFXIPCServer_destroyPlane:Plane Destroy Failed status is %d",status));
         goto exit;
     }
     
     exit:
     DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_destroyPlane Exit: status %d", status));
     return status;
 
}
  
  
int32_t GFXIPCServer_setPlaneVisibility(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY inputParams) 
{
    int32_t status = CLIENT_ERROR_OK;  
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;
    
    status = server_authorizeClient(inputParams.clientID);     
    if (status != CLIENT_ERROR_OK)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }
    
    serverConnectionNode = GFXIPCServer_getClientNode(inputParams.clientID);
    if (serverConnectionNode == NULL)
    {
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

     status = DavinciPlane_SetVisibility(inputParams.planeHandle, inputParams.visibility);
#if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "GFX server DavinciPlane_SetVisibility status:0x%X planeHandle 0x:%X visibility :%d ", status, inputParams.planeHandle, inputParams.visibility);
#endif /* ENABLE_CMAF_LOGS */

     if (status != ERR_DAVINCI_OK)
     {
         DBG((CVR_FTL, MOD_SRV,"GFXIPCServer_setPlaneVisibility: Set Visibility Failed status is %d",status));
         goto exit;
     }
     
     exit:
     DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_setPlaneVisibility Exit: status %d \n", status));
     return status;
 
}
  

