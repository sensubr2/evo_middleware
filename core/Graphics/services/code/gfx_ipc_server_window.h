/* *****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name       : gfx_ipc_server_window.h
*  Description     : Graphics window manager server side implementation. This
*                    module is just to encapsulate GFX plane into a container
*                    called window, so that we can associate event (key,
*                    mouse, etc) to that window.
*  Author          :
*  Module/Component: Graphics
*  Date            : 18-03-2014
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/
#ifndef GFX_IPC_SERVER_WINDOW_H_INCLUDED
#define GFX_IPC_SERVER_WINDOW_H_INCLUDED


typedef enum {
    DV3_WINDOW_CLIENT_TYPE_INVALID,
    DV3_WINDOW_CLIENT_TYPE_IPC,
    DV3_WINDOW_CLIENT_TYPE_LOCAL
}DV3_WINDOW_CLIENT_TYPE;


int32_t GFXIPCServer_createWindow(int32_t clientID, DV3_WINDOW_CLIENT_TYPE clientType, void *planeHandle);
int32_t GFXIPCServer_DestroyWindow(int32_t clientID);
int32_t GFXIPCServer_setWindowVisibility(int32_t clientID, WINDOW_VISIBILITY visibility);
#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT)
extern void GFXIPCServer_populateAdvanceKeyList(void);
#endif
#endif
