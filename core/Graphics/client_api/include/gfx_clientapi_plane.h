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
*  File Name       : gfx_clientapi_plane.h
*  Description     : Intercomponent header for Plane API under multi-process environment.
*  Assumption    :
*  Author           : Janakiram
*  Module/Component: Graphics
*  Date            : 15-09-2013
*******************************************************************************/
#ifndef GFX_CLIENTAPI_PLANE_H
#define GFX_CLIENTAPI_PLANE_H

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    GFX_IPC_PLANE_TYPE_2D_BUFFER = 1,
    GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE = 2,
    GFX_PLANE_TYPE_CLIENT_MAX = 3,
}GFX_PLANE_TYPE;


typedef enum
{
    VISIBILITY_HIDE = 0,
    VISIBILITY_SHOW = 1,
}VISIBILITY;


typedef struct
{
    GFX_PLANE_TYPE type;
    union
    {
        GFXStreamPlaneParams xeglStreamParams;
    }u;
}GFXPlaneParams;

typedef struct
{
    GFX_PLANE_TYPE type;
    union
    {
        GFXEGLSurfaceInfo eglSurfaceInfo;
        int32_t reserved[10];
    }u;
}GFXPlaneDescription;


int32_t GFX_createPlane(int32_t clientID, GFXPlaneParams *inputPlaneParams, void **planeHandle, GFXPlaneDescription *outputPlaneDescription);
int32_t GFX_destroyPlane(int32_t clientID, void *planeHandle);
int32_t GFX_showPlane(int32_t clientID, void *planeHandle);
int32_t GFX_hidePlane(int32_t clientID, void *planeHandle);

#ifdef __cplusplus
}
#endif

#endif

