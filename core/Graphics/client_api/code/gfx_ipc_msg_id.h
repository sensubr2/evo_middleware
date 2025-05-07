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
*  File Name       : gfx_ipc_msg_id.h
*  Description     : Defines the function id shared by client and server.
*  Assumption     :
*  Author           : Shailesh Alva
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
#ifndef GFX_IPC_MSG_ID_H_INCLUDED
#define GFX_IPC_MSG_ID_H_INCLUDED

typedef enum _GfxIPCMessageID_
{
    GFX_IPC_MSG_ID_GET_UNIQUE_CLIENT_ID,
    GFX_IPC_MSG_ID_DESTROY_CLIENT,
    GFX_IPC_MSG_ID_CREATE_CONTEXT,
    GFX_IPC_MSG_ID_DESTROY_CONTEXT,
    GFX_IPC_MSG_ID_FREEZE_OSD,
    GFX_IPC_MSG_ID_UNFREEZE_OSD,
    GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY,
    GFX_IPC_MSG_ID_FREE_CONTIGUE_MEMORY,
    GFX_IPC_MSG_ID_INVALIDATE,
    GFX_IPC_MSG_ID_REFRESH_LOCK,
    GFX_IPC_MSG_ID_REFRESH_UNLOCK,
    GFX_IPC_MSG_ID_UPDATE_VIDEO_PLANE_STATUS,
    GFX_IPC_MSG_ID_UPDATE_IO_VIDEO_WINDOWS,
    GFX_IPC_MSG_ID_TRIGGER_REFRESH,
    GFX_IPC_MSG_ID_HDOSD_FLIP,
    GFX_IPC_MSG_ID_GET_INPUT_RESOLUTION,
    GFX_IPC_MSG_ID_SET_INPUT_RESOLUTION,
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    GFX_IPC_MSG_ID_CREATE_PLANE,
    GFX_IPC_MSG_ID_DESTROY_PLANE,
    GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY,
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    GFX_IPC_MSG_ID_CLOSE_GFX_CDI_DEVICES,
    GFX_IPC_MSG_ID_OPEN_GFX_CDI_DEVICES,
#endif
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
    GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE,     /*Message ID to send IPC_CONNECTED_CLIENT from server to client, same ID is used to send back to server*/
    GFX_IPC_MSG_ID_CREATE_WINDOW,
    GFX_IPC_MSG_ID_DESTROY_WINDOW,
    GFX_IPC_MSG_ID_SET_WINDOW_VISIBILITY,
    GFX_IPC_MSG_ID_SEND_WINDOW_EVENT,
    GFX_IPC_MSG_ID_MAX
}GfxIPCMessageID;

typedef enum _GfxIPCTLEventID_
{
    GFX_IPC_TL_EVENT_ID_BLIT = 20,
    GFX_IPC_TL_EVENT_ID_BLIT_DONE,
    GFX_IPC_TL_EVENT_ID_THREAD_EXIT

}GfxIPCTLEventID;

#endif

