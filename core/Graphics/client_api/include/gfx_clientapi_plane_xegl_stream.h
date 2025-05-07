/*******************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name       : gfx_clientapi_plane_xegl_stream.h
*  Description     : Intercomponent header for Plane API under multi-process environment. 
*  Assumption    :   
*  Author           : Janakiram
*  Module/Component: Graphics
*  Date            : 15-09-2013
*******************************************************************************/


#ifndef __GFX_CLIENTAPI_PLANE_XEGL_STREAM_H__
#define __GFX_CLIENTAPI_PLANE_XEGL_STREAM_H__

#include "EGL/egl.h"

/* This structure is pupulated by application to specify the properties of the surface and also the display properties */
typedef struct 
{
    GFXArea area;
    int32_t zOrder; 
    EGLDisplay eglDisplay;
    EGLConfig eglConfig;
    const EGLint *eglSurfaceAttrib; /* List of surface attribs terminated by EGL_NONE or can be NULL or BLANK (ie., first value EGL_NONE) */
}GFXStreamPlaneParams;

typedef struct 
{
    EGLSurface eglSurface; /* Also used as handle to the plane */
    int32_t actualWidth;
    int32_t actualHeight;
    /* Add EGLSurface Params as required */ 
}GFXEGLSurfaceInfo;

#endif
