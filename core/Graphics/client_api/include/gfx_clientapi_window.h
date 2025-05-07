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
*  File Name       : gfx_ipc_client_window.h
*  Description     : Graphics window manager client side implementation. This
*                    module is just to encapsulate GFX plane into a container
*                    called window, so that we can associate event (key,
*                    mouse, etc) to that window.
*  Assumption      :
*  Author          :
*  Module/Component:
*  Date            : 18-03-2016
*******************************************************************************/
#ifndef GFX_CLIENTAPI_WINDOW_H
#define GFX_CLIENTAPI_WINDOW_H

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    GFX_KEY_EVENT_PRESS,
    GFX_KEY_EVENT_RELEASE,
    GFX_KEY_EVENT_REPEAT,
    GFX_KEY_EVENT_MAX
}GFX_KEY_EVENT_TYPE;

typedef enum
{
    GFX_EVENT_FP_KEY,
    GFX_EVENT_IR_KEY,
    GFX_EVENT_MAX,
}GFX_EVENT_TYPE;

typedef struct
{
    GFX_KEY_EVENT_TYPE type;
    uint32_t key_code;
}GFX_KEY_EVENT;

typedef struct
{
    GFX_EVENT_TYPE type;
    union {
        GFX_KEY_EVENT key;
    }e;
}GFX_WINDOW_EVENT;

typedef void (*GFX_EventCallback)(GFX_WINDOW_EVENT *event);

typedef struct
{
    void *plane_handle;
    GFX_EventCallback event_callback;
}GFXWindowCreateParam;

void    GFX_WindowHandleEvent(GFX_WINDOW_EVENT *event);
int32_t GFX_createWindow(int32_t clientID, GFXWindowCreateParam *param);
int32_t GFX_destroyWindow(int32_t clientID);
int32_t GFX_showWindow(int32_t clientID);
int32_t GFX_hideWindow(int32_t clientID);
int32_t GFX_CreateOTTWindow(int32_t clientID, GFXWindowCreateParam *param);

#ifdef __cplusplus
}
#endif

#endif

