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
*  File Name       : gfx_ipc_client_plane_xegl_stream.h
*  Description     : Feature specific funtion prototypes. 
*  Assumption     :   
*  Author           : 
*  Module/Component: Graphics
*  Date            : 25-09-2013
*
*******************************************************************************/
#ifndef GFX_IPC_CLIENT_PLANE_XEGL_STREAM_H
#define GFX_IPC_CLIENT_PLANE_XEGL_STREAM_H

int32_t planeCreate_XEGLStream(GFXPlaneParams *inputPlaneParams, GFXPlaneDescription *outputPlaneDescription, GFX_IPC_FN_TYPE_CREATE_PLANE *input, ClientPlane *plane);
int32_t planeDestroy_XEGLStream(ClientPlane *plane);
int32_t plane_createStreamProducerSurface(GFXStreamPlaneParams *params, ClientStreamInfo *streamInfo);


#endif
