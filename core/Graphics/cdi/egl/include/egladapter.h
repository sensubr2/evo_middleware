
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
*  File Name           :  egladapter.h
*  Author              :  barathirajab
*  Originated          :
*
******************************************************************************/
#ifndef EGLADAPTER_H_
#define EGLADAPTER_H_

//#include "EGL/eglext.h"
#include "EGL/egl.h"
#include "EGL/eglext.h"
#include "dv3ddefines.h"
#include "xegl.h"

#ifdef __cplusplus
extern "C" {
#endif
/*****************************************INCLUDES************************************************/




/*****************************************MACROS************************************************/


#define DAVINCI_HEAP_USER_EGL   (30) /* TODO: Ideally it should come from davinciheap.h */
#define EGL_ALLOC(SIZE_X)       daVinciHEAP_allocate(SIZE_X,DAVINCI_HEAP_USER_EGL)
#define EGL_FREE(PTR)           daVinciHEAP_free(PTR)


/*****************************************STRUCTURES************************************************/
typedef int EGLAD_STATUS;

#define EGLAD_STATUS_OK       (0)
#define EGLAD_STATUS_ERROR    (1)

typedef struct dv3_egl_ctx_
{
   EGLDisplay egl_display;
   EGLSurface egl_surface;
   EGLContext egl_context;
   EGLConfig *egl_config;
   int        configIndex;
   EGLint     major_version;
   EGLint     minor_version;
   int        cdiSurId;
   int        isSetupDone;
}DV3_EGL_CTX;

typedef enum _PixmapType
{
	PIXMAP_TYPE_BACKBUFFER = 0,
	PIXMAP_TYPE_ONSCREEN,
	PIXMAP_TYPE_OFFSCREEN,
	PIXMAP_TYPE_STILLPLANE
}PIXMAP_TYPE;


typedef struct dv3EGLSurface_
{
  uint32_t                      pixelFormat;
  uint16_t                      reqWidth;              /* Requested Width */
  uint16_t                      reqHeight;             /* Requested Height*/
  uint16_t                      correctedWidth;              /* Corrected upon restriction */
  uint16_t                      correctedHeight;             /* Corrected upon restriction */
  uint16_t                      pitchOrStride;

  uint8_t                       nbBytesPerPixel;

  bool                          isMapped;           /* Indicates whether or not the surface is mapped */
  uint8_t                      *mappedAddress;      /* Address of the mapped surface, valid only if isMapped is true */
  uint32_t                      mappedSize;         /* Memory mapped size, valid only if isMapped is true */

  EGLNativePixmapType           nativePixmap;       /* created out of GFX_EGL_CreateNativePixmap*/
  EGLImageKHR                   egl_image;          /* Egl image */
  EGLSurface					egl_Surface;
  uint32_t                      textureId;
  
}DV3_EGL_SURFACE;

/*****************************************PROTOTYPES************************************************/


extern EGLAD_STATUS EGLAdapter_Init(int cdiHDSurID, int cdiSDSurID, int pixelFormat);
extern EGLAD_STATUS EGLAdapter_Term(void);

extern EGLAD_STATUS EGLAdapter_CreateWindowSurface( DV3_EGL_CTX *ctx, int cdiSurID, int pixelformat);
extern EGLAD_STATUS EGLAdapter_CreateCtx( EGLDisplay egl_display, EGLContext *egl_context, EGLConfig egl_config, EGLContext *egl_SharedContext);
extern EGLAD_STATUS EGLAdapter_DetachContext(void);
extern EGLAD_STATUS EGLAdapter_MakeCurrent(EGLDisplay dpy, EGLSurface dr, EGLSurface rd, EGLContext ctx);
extern EGLAD_STATUS EGLAdapter_SwapBuffers(EGLDisplay eglDisplay, EGLSurface eglSurface);

extern EGLContext EGLAdapter_GetDefaultEGLContext(void);
extern DV3_EGL_CTX* EGLAdapter_GetDefaultDV3Context(void);
extern EGLConfig EGLAdapter_GetDefaultConfig(void);
extern EGLSurface EGLAdapter_GetPrimaryEGLSurface(void);
extern EGLDisplay EGLAdapter_GetDefaultDisplay(void);


extern EGLAD_STATUS EGLAdapter_NewTargetTexture2DOES(uint32_t texture, DV3_EGL_SURFACE *dv3EGLSurface);
extern EGLAD_STATUS EGLAdapter_SetImageTargetTexture2DOES( EGLImageKHR image);

extern EGLAD_STATUS EGLAdapter_CreateNativePixmap(const EGLint *attrib_list, EGLNativePixmapType *pixmap);
extern void EGLAdapter_FlushNativePixmap(DV3_EGL_SURFACE *dv3EGLPixmap );
extern EGLAD_STATUS EGLAdapter_QueryNativePixmap(EGLNativePixmapType pixmap, EGLint attribute, EGLint *value);
extern EGLAD_STATUS EGLAdapter_AllocateNativePixmap(DV3_EGL_CTX *ctx, DV3_EGL_SURFACE *dv3EGLPixmap);
extern EGLAD_STATUS EGLAdapter_DestroyNativePixmap(EGLNativePixmapType pixmap);



extern unsigned int getVideoSurfaceID(void);
extern unsigned int  EGLAdapter_GetVideoTextureID(void);
extern void InitVideoGrabber(void);
extern void TerminateVideoGrabber(void);
extern EGLImageKHR EGLAdapter_GetImageKHRVideoFrame(int videoSurfaceID);

extern EGLAD_STATUS EGLAdapter_DestroyImageKHR(EGLImageKHR image);
extern EGLAD_STATUS EGLAdapter_CreateImageKHR(
                                    EGLDisplay dpy, 
                                    EGLContext ctx, 
                                    EGLenum target, 
                                    EGLClientBuffer buffer, 
                                    const EGLint *attrib_list,
                                    EGLImageKHR *eglImage);
extern EGLAD_STATUS EGLAdapter_InitImageKHRExplicitUpdateMode(void *pixmap);

extern void EGLAdapter_lock2kAppCanvas( void);
extern void EGLAdapter_unLock2kAppCanvas( void);
extern EGLAD_STATUS EGLAdapter_ImageKHRLock(void *pixmap);
extern EGLAD_STATUS EGLAdapter_ImageKHRUnLock(void *pixmap);


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
extern EGLAD_STATUS EGLAdapter_StreamConsumerAcquireBitmap(XEGLStream stream, BlitterBitmapEx **planeBitmapBuffer);
extern EGLAD_STATUS EGLAdapter_QueryStream(XEGLStream stream, EGLint attribute, EGLint *value);
extern EGLAD_STATUS EGLAdapter_GetStreamHandleFromCrossProcessIdentifier(XEGLFromCrossProcess *request);
extern EGLAD_STATUS EGLAdapter_ConnectConsumerToStream(XEGLStream stream);
extern EGLAD_STATUS EGLAdapter_ReleaseBitmapToStream(XEGLStream stream);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */




#ifdef __cplusplus
};
#endif

#endif  /* EGLADAPTER_H_ */



