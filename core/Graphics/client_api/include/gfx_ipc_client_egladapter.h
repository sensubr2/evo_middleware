/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Dv3
*  Task/Module Name    :  EglAdapter
*  Description	       :  Contains egl adapter module interface
*  File Name           :  gfx_ipc_client_egladapter.h
*  Author              :  ruchig
*  Originated          :
*
******************************************************************************/
#ifndef EGLADAPTER_H_
#define EGLADAPTER_H_

#ifdef __cplusplus
extern "C" {
#endif

int32_t EGLAdapter_CreateStream(EGLDisplay eglDisplay, XEGLStream *xeglStream);
EGLSurface EGLAdapter_CreateStreamProducerSurface(EGLDisplay eglDisplay, EGLConfig eglConfig, XEGLStream xeglStream, EGLint width, EGLint height);
int32_t EGLAdapter_GetCrossProcessIDFromStream(XEGLCrossProcessID *xeglCrossProcessID, XEGLStream xeglStream);
int32_t EGLAdapter_DestroySurface(EGLDisplay eglDisplay, EGLSurface eglSurface);
int32_t EGLAdapter_DestroyStream(EGLDisplay eglDisplay, XEGLStream stream);
int32_t EGLAdapter_QueryStream(EGLDisplay eglDisplay, XEGLStream stream, EGLint attribute, EGLint *value);
int32_t EGLAdapter_CacheXEGLStreamFunctionPointers(void);


#ifdef __cplusplus
};
#endif

#endif  /* EGLADAPTER_H_ */



