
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
*  Description	       :  Contains egl adapter module interface implementation
*  File Name           :  egladapter.c
*  Author              :  barathirajab
*  Originated          :
*
******************************************************************************/

/**********************INCLUDES************************************************/

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <eglext.h>
#include <gl2ext.h>
#include <EGL/eglext.h>
#include "xegl.h"


//#include <pthread.h>
//#include <stdbool.h>
#include <stdint.h>
//#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>

#include <surface.h>
#include <common.h>    /*Required for real function*/
#include <errno.h>    /*Required for real function*/

#include <blitter.h>
#include <surface.h>

#include "egladapter.h"

//#include "dv3ddefines.h"
#include "type.h"
#include "davincidebug.h"

/************************MACROS************************************************/

#define INVALID_SURFACE_ID (-1)
#define EGL_USE_MULTI_SAMPLE (1)

//#define ENABLE_IMAGE_KHR

// convenience macro for converting constants to strings
#define CASESTRING(var,x) case x: var = #x; break;
static char * egl_error_string(EGLint rc)
{
    char *retval = "(unknown)";
    switch (rc) {
        CASESTRING(retval, EGL_SUCCESS)
        CASESTRING(retval, EGL_NOT_INITIALIZED)
        CASESTRING(retval, EGL_BAD_ACCESS)
        CASESTRING(retval, EGL_BAD_ALLOC)
        CASESTRING(retval, EGL_BAD_ATTRIBUTE)
        CASESTRING(retval, EGL_BAD_CONFIG)
        CASESTRING(retval, EGL_BAD_CONTEXT)
        CASESTRING(retval, EGL_BAD_CURRENT_SURFACE)
        CASESTRING(retval, EGL_BAD_DISPLAY)
        CASESTRING(retval, EGL_BAD_MATCH)
        CASESTRING(retval, EGL_BAD_NATIVE_PIXMAP)
        CASESTRING(retval, EGL_BAD_NATIVE_WINDOW)
        CASESTRING(retval, EGL_BAD_PARAMETER)
        CASESTRING(retval, EGL_BAD_SURFACE)
        CASESTRING(retval, EGL_CONTEXT_LOST)
    }
    return retval;
}


/* TODO : This code might be required for multi proce model also. In that cse this has to be 
 * move in the common area.
 */

/* Refer xegl.h */
#ifdef ENABLE_DV3_OPENGL_MODE
/* Native pixmap procs */
PFNXEGLGETAREARESTRICTIONSPROC      pfn_GetAreaRestriction = NULL;
PFNXEGLCREATENATIVEPIXMAPPROC       pfn_CreateNativePixmap = NULL;
PFNXEGLQUERYNATIVEPIXMAPPROC        pfn_QueryNativePixmap = NULL;
PFNXEGLFLUSHNATIVEPIXMAPPROC        pfn_FlushNativePixmap = NULL;
PFNXEGLDESTROYNATIVEPIXMAPPROC      pfn_DestroyNativePixmap = NULL;

/* SD surface association */
PFNXEGLCDISURFACEASSOCIATIONPROC   pfn_SurfaceAssociate = NULL;

/* Image KHR - refer gl2ext.h*/
PFNGLEGLIMAGETARGETTEXTURE2DOESPROC pfn_eglEGLImageTargetTexture2DOES = NULL;
PFNEGLCREATEIMAGEKHRPROC            pfn_eglCreateImageKHR = NULL;
PFNEGLDESTROYIMAGEKHRPROC           pfn_eglDestroyImageKHR = NULL;

/* Video texturing - Not used for now */
PFNXEGLGETNUMBERTEXTUREFORMATSPROC  pfn_GetNumberTextureFormats = NULL;
PFNXEGLGETTEXTUREFORMATPROC         pfn_GetTextureFormat = NULL;

PFNXEGLGETVIDEOIMAGESPROC           pfn_GetVideoImages = NULL;
PFNXEGLRELEASEVIDEOIMAGESPROC       pfn_ReleaseVideoImages = NULL;
#endif


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
PFNXEGLSTREAMCONSUMERACQUIREBITMAPPROC   pfn_StreamConsumerAcquireBitmap = NULL;
PFNXEGLQUERYSTREAMPROC                   pfn_QueryStream = NULL;
PFNXEGLFROMCROSSPROCESSIDPROC            pfn_FromCrossProcessID = NULL;
PFNXEGLSTREAMCONSUMERBITMAPPROC          pfn_StreamConsumerBitmap = NULL;
PFNXEGLSTREAMCONSUMERRELEASEBITMAPPROC   pfn_StreamConsumerReleaseBitmap = NULL;
#endif


/********************PROTOTYPES************************************************/
static EGLAD_STATUS Init(DV3_EGL_CTX *ctx);
static EGLAD_STATUS RetrieveXEGLProcs(void);
static void Term(void);

#ifdef ENABLE_DV3_OPENGL_MODE
static EGLAD_STATUS CreateDefEGLCtx( DV3_EGL_CTX *ctx);
static EGLAD_STATUS ChooseConfig(DV3_EGL_CTX *ctx);
#endif /* ENABLE_DV3_OPENGL_MODE */


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#ifdef GRAPHICS_DEBUG
static void printStreamState(EGLint state);
#endif
#endif

DV3_EGL_CTX f_Ctx = {0};


/***************INTERFACE FUNCTIONS********************************************/

EGLAD_STATUS EGLAdapter_Init(int cdiHDSurID, int cdiSDSurID, int pixelFormat /* Not used for now */)
{
    EGLAD_STATUS status = EGLAD_STATUS_ERROR;

    DBG((CVR_API, MOD_DAL, "EGLAdapter_Init Entry-->  hdSurFD[%d] sdSurFD[%d]\n", cdiHDSurID, cdiSDSurID));

    if(f_Ctx.isSetupDone == 0 && cdiHDSurID != INVALID_SURFACE_ID)
    {
        status = Init(&f_Ctx);
        if( EGLAD_STATUS_OK != status)
        {
            DBG((CVR_ERR, MOD_DAL, " Init failed status[%d]\n", status));
            return status;
        }
        
#ifdef ENABLE_DV3_OPENGL_MODE
        status = EGLAdapter_CreateWindowSurface(&f_Ctx, cdiHDSurID, pixelFormat);
        if( EGLAD_STATUS_OK != status)
        {
            DBG((CVR_ERR, MOD_DAL, " EGLAdapter_CreateWindowSurface failed status[%d]\n", status));
            return status;
        }

        if(cdiSDSurID != INVALID_SURFACE_ID)
        {
            pfn_SurfaceAssociate(cdiHDSurID/*src*/, cdiSDSurID/*dst*/);
        }

         status = CreateDefEGLCtx(&f_Ctx);
        if( EGLAD_STATUS_OK != status)
        {
            DBG((CVR_ERR, MOD_DAL, " CreateDefEGLCtx failed status[%d]\n", status));
            return status;
        }

        status = EGLAdapter_MakeCurrent(f_Ctx.egl_display, f_Ctx.egl_surface, f_Ctx.egl_surface, f_Ctx.egl_context);
        if( EGLAD_STATUS_OK != status)
        {
            DBG((CVR_ERR, MOD_DAL, " EGLAdapter_MakeCurrent failed status[%d]\n", status));
            return status;
        }

        if(!eglSwapInterval(f_Ctx.egl_display, 1)) /* sync with the next video frame on eglSwapBuffer */
        {
            DBG((CVR_ERR, MOD_DAL, "eglSwapInterval failed [%s] \n", egl_error_string(eglGetError())));
        }
#endif /* ENABLE_DV3_OPENGL_MODE */

        f_Ctx.isSetupDone = 1;
    }
    DBG((CVR_API, MOD_DAL, "EGLAdapter_Init SUCCESS Exit--> \n"));
    return EGLAD_STATUS_OK;
}

EGLAD_STATUS EGLAdapter_Term(void)
{
    DBG((CVR_ERR, MOD_DAL, "EGLAdapter_Term --> \n"));
    if(f_Ctx.egl_config != NULL)
    {
        EGL_FREE(f_Ctx.egl_config);
    }
    
    Term();
    f_Ctx.isSetupDone = 0;
    DBG((CVR_ERR, MOD_DAL, "EGLAdapter_Term SUCCESS Exit--> \n"));
    return EGLAD_STATUS_OK;
}


#ifdef ENABLE_DV3_OPENGL_MODE
EGLAD_STATUS EGLAdapter_CreateCtx( EGLDisplay egl_display, EGLContext *egl_context, EGLConfig egl_config, EGLContext *egl_SharedContext)
{
    /*
         * Create a context.
         * EGL has to create a context for OpenGL ES. Our OpenGL ES resources
         * like textures will only be valid inside this context (or shared contexts)
         */
    EGLint     ctx_attrib_list[3] =
    {
       EGL_CONTEXT_CLIENT_VERSION, 2, /* For ES2 */
       EGL_NONE
    };

    if(egl_context == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "eglCreateContext() null param"));
        return EGLAD_STATUS_ERROR;
    }

    *egl_context = eglCreateContext(egl_display, egl_config, *egl_SharedContext, ctx_attrib_list);
    if (*egl_context == EGL_NO_CONTEXT)
    {
         EGLAPI EGLint EGLAPIENTRY eglGetError(void);

         DBG((CVR_ERR, MOD_DAL, "EGLAdapter_CreateCtx eglCreateContext() failed [%s] \n\n", egl_error_string(eglGetError())));
         return EGLAD_STATUS_ERROR;
    }

    return EGLAD_STATUS_OK;
}


EGLAD_STATUS EGLAdapter_MakeCurrent(EGLDisplay dpy, EGLSurface dr, EGLSurface rd, EGLContext ctx)
{
    EGLAD_STATUS eglStatus = EGLAD_STATUS_ERROR;
    if(eglMakeCurrent(dpy, dr,rd, ctx))
    {
        eglStatus = EGLAD_STATUS_OK;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_MakeCurrent : eglMakeCurrentFailed \n"));
    }
    return eglStatus;
}


EGLAD_STATUS EGLAdapter_SwapBuffers(EGLDisplay eglDisplay, EGLSurface eglSurface)
{
    if ((NULL == eglSurface)|| (NULL == eglDisplay))
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_SwapBuffers Invalid Param eglSurface[0x%x] eglDisplay[0x%x] \n", eglSurface, eglDisplay));
        return EGLAD_STATUS_ERROR;
    }

    if (!eglSwapBuffers(eglDisplay, eglSurface))
    {
        DBG((CVR_ERR, MOD_DAL, "eglSwapBuffers failed (%s) eglSurface[0x%x] eglDisplay[0x%x]  \n",
        egl_error_string(eglGetError()), eglSurface, eglDisplay));
        return EGLAD_STATUS_ERROR;
    }
    
    return EGLAD_STATUS_OK;
}


/* If called, second time, then override it */
EGLAD_STATUS  EGLAdapter_CreateWindowSurface( DV3_EGL_CTX *ctx, int cdiSurID, int pixelformat)
{
    /*
        * Create a surface to draw to.
        * Use the config picked in the previous step and the native window
        * handle to create a window surface.
       */
    DBG((CVR_API, MOD_DAL, "xeglCreateWindowSurface() Enter! cdiSurId[%d] egl_surface[0x%x] egl_display[0x%x] ctx->egl_config[0x%x] egl_configIndexed[0x%x] ctx->configIndex[%d] \n ", cdiSurID, ctx->egl_surface, ctx->egl_display,ctx->egl_config, ctx->egl_config[ctx->configIndex], ctx->configIndex));
    if(EGL_NO_SURFACE != ctx->egl_surface)
    {
        DBG((CVR_API, MOD_DAL, "xeglCreateWindowSurface()  cdiSurId[0x%x] ctx->egl_surface[0x%x] \n Overiding now!\n ", cdiSurID, ctx->egl_surface));
    }

    ctx->egl_surface = (EGLSurface)xeglCreateWindowSurface(ctx->egl_display, ctx->egl_config[ctx->configIndex], cdiSurID /*HD_SurfaceId*/, NULL);

    if(EGL_NO_SURFACE == ctx->egl_surface)
    {
       DBG((CVR_ERR, MOD_DAL, "xeglCreateWindowSurface() failed"));
        return EGLAD_STATUS_ERROR;
    }
    ctx->cdiSurId = cdiSurID;

    /*
         * Create a context.
         * EGL has to create a context for OpenGL ES. Our OpenGL ES resources
         * like textures will only be valid inside this context (or shared contexts)
      */
    EGLint     ctx_attrib_list[3] =
    {
       EGL_CONTEXT_CLIENT_VERSION, 2, /* For ES2 */
       EGL_NONE
    };

    ctx->egl_context = eglCreateContext(ctx->egl_display, ctx->egl_config[ctx->configIndex], EGL_NO_CONTEXT, ctx_attrib_list);
    if (ctx->egl_context == EGL_NO_CONTEXT)
    {
     DBG((CVR_ERR, MOD_DAL, "eglCreateContext() failed"));
     return EGLAD_STATUS_ERROR;
    }   

    return EGLAD_STATUS_OK;
}


EGLContext EGLAdapter_GetDefaultEGLContext(void)
{
    return f_Ctx.egl_context;
}


DV3_EGL_CTX* EGLAdapter_GetDefaultDV3Context(void)
{
    return &f_Ctx;
}


EGLConfig EGLAdapter_GetDefaultConfig(void)
{
    return f_Ctx.egl_config[f_Ctx.configIndex];
}


EGLAD_STATUS EGLAdapter_DetachContext(void)
{
    return EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
}


EGLSurface EGLAdapter_GetPrimaryEGLSurface(void)
{
    return f_Ctx.egl_surface;
}


EGLDisplay EGLAdapter_GetDefaultDisplay(void)
{
    return f_Ctx.egl_display;
}


void EGLAdapter_FlushNativePixmap(DV3_EGL_SURFACE *dv3EGLPixmap )
{
    if(xeglFlushNativePixmap ( f_Ctx.egl_display, dv3EGLPixmap->nativePixmap) != EGL_TRUE)
    {
        DBG((CVR_ERR, MOD_DAL, "Error - xeglFlushNativePixmap \n"));
    }
}



EGLAD_STATUS EGLAdapter_InitImageKHRExplicitUpdateMode(void *pixmap)
#ifdef ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE
{
    if(pixmap != NULL)
    {
        if (EGL_TRUE != eglImageUpdateParameteriBRCM(
                                                EGLAdapter_GetDefaultDisplay(),
                                                ((DV3_EGL_SURFACE*)pixmap)->egl_image, 
                                                EGL_IMAGE_UPDATE_CONTROL_SET_MODE_BRCM, 
                                                EGL_IMAGE_UPDATE_CONTROL_EXPLICIT_BRCM))
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_InitImageKHRExplicitUpdateMode eglImageUpdateParameteriBRCM : failed to init egl_image[%x] \n", 
                                                        ((DV3_EGL_SURFACE*)pixmap)->egl_image));
            return EGLAD_STATUS_ERROR;
        }  
        return EGLAD_STATUS_OK;
    }
    return EGLAD_STATUS_ERROR;
}
#else
{
    return EGLAD_STATUS_OK;
}
#endif /* ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE */


EGLAD_STATUS EGLAdapter_ImageKHRLock(void *pixmap)
#ifdef ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE
{
    if(pixmap != NULL)
    {
        if (EGL_TRUE != eglImageUpdateParameteriBRCM(
                                                    EGLAdapter_GetDefaultDisplay(), 
                                                    ((DV3_EGL_SURFACE*)pixmap)->egl_image,
                                                    EGL_IMAGE_UPDATE_CONTROL_SET_LOCK_STATE_BRCM, 
                                                    EGL_IMAGE_UPDATE_CONTROL_LOCK_BRCM))
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_ImageKHRLock eglImageUpdateParameteriBRCM : failed to lock egl_image[%x] \n", 
                                                                         ((DV3_EGL_SURFACE*)pixmap)->egl_image));
            return EGLAD_STATUS_ERROR;
        }  
        return EGLAD_STATUS_OK;
        
    }
    return EGLAD_STATUS_ERROR;
}
#else
{
    return EGLAD_STATUS_OK;
}
#endif /* ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE */


EGLAD_STATUS EGLAdapter_ImageKHRUnLock(void *pixmap)
#ifdef ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE
{
    if(pixmap != NULL)
    {
        EGLint area[4] = {0};
        area[0] = 0;
        area[1] = 0;
        area[2] = ((DV3_EGL_SURFACE*)pixmap)->correctedWidth;
        area[3] = ((DV3_EGL_SURFACE*)pixmap)->correctedHeight;

        if (EGL_TRUE != eglImageUpdateParameterivBRCM( EGLAdapter_GetDefaultDisplay(), ((DV3_EGL_SURFACE*)pixmap)->egl_image,
                                                       EGL_IMAGE_UPDATE_CONTROL_CHANGED_REGION_BRCM, area))
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_ImageKHRUnLock eglImageUpdateParameterivBRCM : failed to update egl_image[%x] \n", 
                                                                                    ((DV3_EGL_SURFACE*)pixmap)->egl_image));
            return EGLAD_STATUS_ERROR;
        }

        if (EGL_TRUE != eglImageUpdateParameteriBRCM( EGLAdapter_GetDefaultDisplay(), ((DV3_EGL_SURFACE*)pixmap)->egl_image,
                                                      EGL_IMAGE_UPDATE_CONTROL_SET_LOCK_STATE_BRCM, EGL_IMAGE_UPDATE_CONTROL_UNLOCK_BRCM))
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_ImageKHRUnLock eglImageUpdateParameteriBRCM : failed to unlock egl_image[%x] \n", 
                                                                                ((DV3_EGL_SURFACE*)pixmap)->egl_image));
            return EGLAD_STATUS_ERROR;
        }  
        
        return EGLAD_STATUS_OK;        
    }
    
    return EGLAD_STATUS_ERROR;
}
#else
{
    return EGLAD_STATUS_OK;
}
#endif /* ENABLE_BCM_IMAGE_KHR_EXPLICIT_UPDATE_MODE */


EGLAD_STATUS EGLAdapter_NewTargetTexture2DOES(uint32_t texture /*dummy for now*/, DV3_EGL_SURFACE *dv3EGLSurface)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    if(dv3EGLSurface->egl_image == (uint32_t) EGL_NO_IMAGE_KHR)
    {
        if(pfn_eglCreateImageKHR)
        {
            dv3EGLSurface->egl_image = (uint32_t) pfn_eglCreateImageKHR(f_Ctx.egl_display, EGL_NO_CONTEXT,
                                                       EGL_NATIVE_PIXMAP_KHR, (EGLClientBuffer) dv3EGLSurface->nativePixmap, NULL );
            DBG((CVR_API, MOD_DAL, "Creating IMAGEKHR from egl_image \n"));
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL,"EGLAdapter_NewTargetTexture2DOES() => pfn_eglCreateImageKHR NULL \n"));
            return EGLAD_STATUS_ERROR;
        }
    }

    if ( dv3EGLSurface->textureId <= 0)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_NewTargetTexture2DOES : Invalid Texture Id \n"));
        return EGLAD_STATUS_ERROR;
    }
    
    glBindTexture(GL_TEXTURE_2D, dv3EGLSurface->textureId);

    if(pfn_eglEGLImageTargetTexture2DOES)
    {
        (void)pfn_eglEGLImageTargetTexture2DOES(GL_TEXTURE_2D, (EGLImageKHR) dv3EGLSurface->egl_image);
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_NewTargetTexture2DOES() => pfn_eglEGLImageTargetTexture2DOES NULL \n"));
        return EGLAD_STATUS_ERROR;        
    }
    
    return status;
}


EGLAD_STATUS EGLAdapter_SetImageTargetTexture2DOES(EGLImageKHR image)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    if(image != EGL_NO_IMAGE_KHR)
    {        
        if(pfn_eglEGLImageTargetTexture2DOES)
        {
            (void)pfn_eglEGLImageTargetTexture2DOES(GL_TEXTURE_2D, image);
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL,"EGLAdapter_SetImageTargetTexture2DOES() => pfn_eglEGLImageTargetTexture2DOES NULL \n"));
            return EGLAD_STATUS_ERROR;        
        }        
    }
    else
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    }
    
    return status;
}


EGLAD_STATUS EGLAdapter_DestroyImageKHR(EGLImageKHR image)
{
    if(pfn_eglDestroyImageKHR)
    {
        pfn_eglDestroyImageKHR(EGLAdapter_GetDefaultDisplay(), image);
        return EGLAD_STATUS_OK;
    }

    DBG((CVR_ERR, MOD_DAL,"EGLAdapter_DestroyImageKHR() => pfn_eglDestroyImageKHR NULL \n"));
    return EGLAD_STATUS_ERROR;
}


EGLAD_STATUS EGLAdapter_CreateImageKHR(
                                    EGLDisplay dpy,
                                    EGLContext ctx,
                                    EGLenum target,
                                    EGLClientBuffer buffer,
                                    const EGLint *attrib_list,
                                    EGLImageKHR *eglImage)
{
    if(pfn_eglCreateImageKHR)
    {
        *eglImage = pfn_eglCreateImageKHR(eglGetDisplay(EGL_DEFAULT_DISPLAY),
                                EGL_NO_CONTEXT, EGL_NATIVE_PIXMAP_KHR,
                                (EGLClientBuffer)buffer, attrib_list);
        return EGLAD_STATUS_OK;
    }

    DBG((CVR_API, MOD_DAL,"EGLAdapter_CreateImageKHR() => pfn_eglCreateImageKHR NULL \n"));

    return EGLAD_STATUS_ERROR;
}


EGLAD_STATUS EGLAdapter_CreateNativePixmap(const EGLint *attrib_list, EGLNativePixmapType *pixmap)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;
    
    if(pfn_CreateNativePixmap)
    {    
        *pixmap = pfn_CreateNativePixmap(f_Ctx.egl_display, attrib_list);    
        if (NULL == pixmap)
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_DestroyNativePixmap failed \n"));
            status = EGLAD_STATUS_ERROR;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_CreateNativePixmap() => pfn_CreateNativePixmap NULL \n"));        
        status = EGLAD_STATUS_ERROR;
    }
    
    return status;
}


EGLAD_STATUS EGLAdapter_QueryNativePixmap(EGLNativePixmapType pixmap, EGLint attribute, EGLint *value)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;
    if(pfn_QueryNativePixmap)
    {    
        if (!pfn_QueryNativePixmap(f_Ctx.egl_display, pixmap, attribute, value))
        {
            DBG((CVR_ERR, MOD_DAL,"EGLAdapter_QueryNativePixmap failed \n"));
            status = EGLAD_STATUS_ERROR;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_QueryNativePixmap() => pfn_QueryNativePixmap NULL \n"));        
        status = EGLAD_STATUS_ERROR;
    }
    return status;
}


EGLAD_STATUS EGLAdapter_DestroyNativePixmap(EGLNativePixmapType pixmap)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;
    
    if(pfn_DestroyNativePixmap)
    {
        if (!pfn_DestroyNativePixmap(f_Ctx.egl_display, pixmap))
        {
            DBG((CVR_ERR, MOD_DAL,"EGLAdapter_DestroyNativePixmap failed \n"));    
            status = EGLAD_STATUS_ERROR;
        }
    }    
    else
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_DestroyNativePixmap() => pfn_DestroyNativePixmap NULL \n"));        
        status = EGLAD_STATUS_ERROR;
    }    
    return status;
}


/* 
  * This lock functionality was added as a hack to avoid screen flicker with specific broadcom implementation. 
  * Making this generic to all pixmap may hit performance. 
  */
static void* f_2kAppCanvas[2] = {NULL};

void EGLAdapter_lock2kAppCanvas( void)
{
    if(f_2kAppCanvas[0] != NULL)
    {
        EGLAdapter_ImageKHRLock(f_2kAppCanvas[0]);
    }

    if(f_2kAppCanvas[1] != NULL)
    {
        EGLAdapter_ImageKHRLock(f_2kAppCanvas[1]);
    }
}

void EGLAdapter_unLock2kAppCanvas( void)
{
    if(f_2kAppCanvas[0] != NULL)
    {
        EGLAdapter_ImageKHRUnLock(f_2kAppCanvas[0]);
    }

    if(f_2kAppCanvas[1] != NULL)
    {
        EGLAdapter_ImageKHRUnLock(f_2kAppCanvas[1]);
    }
}


EGLAD_STATUS EGLAdapter_AllocateNativePixmap(DV3_EGL_CTX *ctx, DV3_EGL_SURFACE *dv3EGLPixmap )
{
    if(ctx == NULL || dv3EGLPixmap == NULL)
    {
        return EGLAD_STATUS_ERROR;
    }



    pfn_GetAreaRestriction(XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE, dv3EGLPixmap->reqWidth, dv3EGLPixmap->reqHeight,
                              &dv3EGLPixmap->correctedWidth, &dv3EGLPixmap->correctedHeight);


    DBG((CVR_API, MOD_DAL,"Area restriction Requested(%d, %d), Corrected (%d, %d)\n", dv3EGLPixmap->reqWidth,
                                                                                    dv3EGLPixmap->reqHeight,
                                                                                    dv3EGLPixmap->correctedWidth,
                                                                                    dv3EGLPixmap->correctedHeight));

#ifndef DISABLE_BCM_POWER_OF_2_WIDTH_CORRECTION  // Temp hack, as bcm rectiction api always returns the floor value, hence correcting to ceil for now.
    if(dv3EGLPixmap->reqWidth > dv3EGLPixmap->correctedWidth)
    {
         dv3EGLPixmap->correctedWidth = dv3EGLPixmap->correctedWidth * 2;

        DBG((CVR_API, MOD_DAL,"Area restriction Requested(%d, %d), EGLAdapter Corrected (%d, %d)", dv3EGLPixmap->reqWidth,
                                                                                                  dv3EGLPixmap->reqHeight,
                                                                                                  dv3EGLPixmap->correctedWidth,
                                                                                                  dv3EGLPixmap->correctedHeight));
    }
#else
    dv3EGLPixmap->correctedWidth = dv3EGLPixmap->reqWidth;
#endif /* DISABLE_BCM_POWER_OF_2_WIDTH_CORRECTION */    

    /* Set the lock mode only for 2k canvas, as those canvases are assumed to be the input for opengl texture mapping */
     if((dv3EGLPixmap->reqWidth == (2*1024)) && (	dv3EGLPixmap->reqHeight == (2*1024)))
        {
            if (EGLAD_STATUS_OK == EGLAdapter_InitImageKHRExplicitUpdateMode(dv3EGLPixmap))
            {
                if (f_2kAppCanvas[0] == NULL)
                {
                    f_2kAppCanvas[0] = dv3EGLPixmap;
                    DBG((CVR_FRQ, MOD_DAL,":: Save the f_2kAppCanvas[0] [%x] ", f_2kAppCanvas[0]));
                }
                else if (f_2kAppCanvas[1] == NULL)
                {
                    f_2kAppCanvas[1] = dv3EGLPixmap;
                    DBG((CVR_FRQ, MOD_DAL," Save the f_2kAppCanvas[1] [%x] ", f_2kAppCanvas[1]));
                }
                else
                {   
                    DBG((CVR_FRQ, MOD_DAL," Increase the f_2kAppCanvas count, it is more than 2!!!"));
                }

                DBG((CVR_FRQ, MOD_DAL," Initialize the 2K image KHR - SUCCESS!!!"));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL,":: Initialize the 2K image KHR - FAILED!!!"));
                return EGLAD_STATUS_ERROR;
            }
    }   

    {
        EGLint nativePixmapAttributes [] =
        {
            EGL_WIDTH, dv3EGLPixmap->correctedWidth,
            EGL_HEIGHT, dv3EGLPixmap->correctedHeight,
            EGL_NATIVE_VISUAL_TYPE, PIXEL_FORMAT_ABGR_8888_PACKED,/* TODO - BRB- pixel format hard coded */
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
            EGL_BIND_TO_TEXTURE_RGBA, EGL_TRUE,
            EGL_NATIVE_RENDERABLE, EGL_TRUE,
            EGL_NONE
        };
        
        dv3EGLPixmap->nativePixmap = (EGLNativePixmapType)pfn_CreateNativePixmap(ctx->egl_display, nativePixmapAttributes);
        if (dv3EGLPixmap->nativePixmap == NULL)
        {
            DBG((CVR_ERR, MOD_DAL,"Failed to create native pixmap \n"));
            return EGLAD_STATUS_ERROR;
        }

        EGLint height;
        if (pfn_QueryNativePixmap ( ctx->egl_display, dv3EGLPixmap->nativePixmap, EGL_BITMAP_POINTER_KHR , &dv3EGLPixmap->mappedAddress))
        {
            DBG((CVR_API, MOD_DAL, "get native pixmap cached address %p.\n", (int*)dv3EGLPixmap->mappedAddress));
        }

        memset(dv3EGLPixmap->mappedAddress,0x00, 4 * dv3EGLPixmap->correctedWidth * dv3EGLPixmap->correctedHeight);

        if (pfn_QueryNativePixmap ( ctx->egl_display, dv3EGLPixmap->nativePixmap, EGL_BITMAP_PITCH_KHR , &dv3EGLPixmap->pitchOrStride))
        {
            DBG((CVR_ERR, MOD_DAL, "get native pixmap pitch %d.\n", dv3EGLPixmap->pitchOrStride));
        }
        
        dv3EGLPixmap->mappedSize = dv3EGLPixmap->pitchOrStride * dv3EGLPixmap->correctedHeight;
        dv3EGLPixmap->egl_image = EGL_NO_IMAGE_KHR;
        dv3EGLPixmap->egl_Surface = EGL_NO_SURFACE;

        xeglFlushNativePixmap(ctx->egl_display, dv3EGLPixmap->nativePixmap);
    }
    return EGLAD_STATUS_OK;
}
#endif /* ENABLE_DV3_OPENGL_MODE */





/**********************STATIC FUNCTIONS START *********************************/
static EGLAD_STATUS Init(DV3_EGL_CTX *ctx)
{
    if(ctx == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter.c : InitEGL() failed, param ctx => NULL \n"));
        return EGLAD_STATUS_ERROR;
    }

#ifdef ENABLE_LP64_SUPPORT
/* Modified the flow to call xeglInitialise() before calling eglGetDisplay() as it was returning the error EGL_BAD_DISPLAY */
    if(!xeglInitialise())
    {
        DBG((CVR_ERR, MOD_DAL, " EGLAdapter.c :  xeglInitialise() failed\n"));
        return EGLAD_STATUS_ERROR;
    }

	/*
         * Step 1 - Get the EGL display.
         */
    ctx->egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (ctx->egl_display == EGL_NO_DISPLAY)
    {
      DBG((CVR_ERR, MOD_DAL, " EGLAdapter.c : eglGetDisplay() failed, did you register any exclusive displays\n"));
      return EGLAD_STATUS_ERROR;
    }
#else
    /*
         * Step 1 - Get the EGL display.
         */
    ctx->egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (ctx->egl_display == EGL_NO_DISPLAY)
    {
      DBG((CVR_ERR, MOD_DAL, " EGLAdapter.c : eglGetDisplay() failed, did you register any exclusive displays\n"));
      return EGLAD_STATUS_ERROR;
    }

    if(!xeglInitialise())
    {
        DBG((CVR_ERR, MOD_DAL, " EGLAdapter.c :  xeglInitialise() failed\n"));
        return EGLAD_STATUS_ERROR;
    }
#endif /* ENABLE_LP64_SUPPORT */

    /*
         * Step 2 - Initialize EGL.
         * EGL has to be initialized with the display obtained in the
         * previous step. We cannot use other EGL functions except
         * eglGetDisplay and eglGetError before eglInitialize has been
         * called.
         */
    if (!eglInitialize(ctx->egl_display, &(ctx->major_version), &(ctx->minor_version)))
    {
      DBG((CVR_ERR, MOD_DAL," EGLAdapter.c : eglInitialize failed [%s] \n", egl_error_string(eglGetError())));
      return EGLAD_STATUS_ERROR;
    }

    /* On successfull xegl init, retrieve the procs */
    if(EGLAD_STATUS_OK !=   RetrieveXEGLProcs())
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter.c : RetrieveXEGLProcs() failed\n"));
        return EGLAD_STATUS_ERROR;
    }

#ifdef ENABLE_DV3_OPENGL_MODE
    if(EGLAD_STATUS_OK != ChooseConfig(ctx))
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter.c : ChooseConfig() failed\n"));
        return EGLAD_STATUS_ERROR;
    }
    DBG((CVR_ERR, MOD_DAL, "EGLAdapter.c : ChooseConfig success \n"));
#endif /* ENABLE_DV3_OPENGL_MODE */

    return EGLAD_STATUS_OK;
}

static EGLAD_STATUS RetrieveXEGLProcs(void)
{
#ifdef ENABLE_DV3_OPENGL_MODE
    pfn_GetAreaRestriction = (PFNXEGLGETAREARESTRICTIONSPROC)xeglGetProcAddress("xeglGetAreaRestrictions");
    if(!pfn_GetAreaRestriction)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglGetAreaRestrictions failed \n"));
        return EGLAD_STATUS_ERROR;
    }


    pfn_CreateNativePixmap = (PFNXEGLCREATENATIVEPIXMAPPROC)xeglGetProcAddress("xeglCreateNativePixmap");
    if(!pfn_CreateNativePixmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglCreateNativePixmap failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    pfn_QueryNativePixmap = (PFNXEGLQUERYNATIVEPIXMAPPROC)xeglGetProcAddress("xeglQueryNativePixmap");
    if(!pfn_QueryNativePixmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglQueryNativePixmap failed \n"));
        return EGLAD_STATUS_ERROR;
    }


    pfn_FlushNativePixmap = (PFNXEGLFLUSHNATIVEPIXMAPPROC)xeglGetProcAddress("xeglFlushNativePixmap");
    if(!pfn_FlushNativePixmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglFlushNativePixmap failed \n"));
        return EGLAD_STATUS_ERROR;
    }


    pfn_DestroyNativePixmap = (PFNXEGLDESTROYNATIVEPIXMAPPROC)xeglGetProcAddress("xeglDestroyNativePixmap");
    if(!pfn_DestroyNativePixmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglDestroyNativePixmap failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    pfn_eglEGLImageTargetTexture2DOES = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    if(!pfn_eglEGLImageTargetTexture2DOES)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs glEGLImageTargetTexture2DOES failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    pfn_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
    if(!pfn_eglCreateImageKHR)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs eglCreateImageKHR failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    pfn_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");
    if(!pfn_eglDestroyImageKHR)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs eglDestroyImageKHR failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    pfn_SurfaceAssociate = (PFNXEGLCDISURFACEASSOCIATIONPROC)xeglGetProcAddress("xeglCDISurfaceAssociation");
    if(!pfn_SurfaceAssociate)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglCDISurfaceAssociation failed \n"));
        return EGLAD_STATUS_ERROR;
    }
#endif /* ENABLE_DV3_OPENGL_MODE */

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    pfn_StreamConsumerAcquireBitmap = (PFNXEGLSTREAMCONSUMERACQUIREBITMAPPROC)xeglGetProcAddress("xeglStreamConsumerAcquireBitmap");
    if(!pfn_StreamConsumerAcquireBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglStreamConsumerAcquireBitmap failed \n"));
        return EGLAD_STATUS_ERROR;
    } 

    pfn_QueryStream = (PFNXEGLQUERYSTREAMPROC)xeglGetProcAddress("xeglQueryStream");
    if(!pfn_QueryStream)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglQueryStream failed \n"));
        return EGLAD_STATUS_ERROR;
    }

    
    pfn_FromCrossProcessID = (PFNXEGLFROMCROSSPROCESSIDPROC)xeglGetProcAddress("xeglFromCrossProcessID");
    if(!pfn_FromCrossProcessID)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglFromCrossProcessID failed \n"));
        return EGLAD_STATUS_ERROR;
    }
    
    pfn_StreamConsumerBitmap = (PFNXEGLSTREAMCONSUMERBITMAPPROC)xeglGetProcAddress("xeglStreamConsumerBitmap");
    if(!pfn_StreamConsumerBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglStreamConsumerAcquireBitmap failed \n"));
        return EGLAD_STATUS_ERROR;
    } 

    pfn_StreamConsumerReleaseBitmap= (PFNXEGLSTREAMCONSUMERRELEASEBITMAPPROC)xeglGetProcAddress("xeglStreamConsumerReleaseBitmap");
    if(!pfn_StreamConsumerReleaseBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "RetrieveXEGLProcs xeglStreamConsumerReleaseBitmap failed \n"));
        return EGLAD_STATUS_ERROR;
    }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    return EGLAD_STATUS_OK;
}

static void Term(void)
{
   EGLDisplay    eglDisplay;
   /* Terminate EGL */
   eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
   eglMakeCurrent(eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
   eglTerminate(eglDisplay);
   /* Terminate xegl*/
   xeglTerminate();
}


#ifdef ENABLE_DV3_OPENGL_MODE
/*PIXEL_FORMAT_ABGR32_PACKED;*/
static EGLAD_STATUS ChooseConfig(DV3_EGL_CTX *ctx)
{
    int        configIndex    = 0;
    int        configs;

    /*
         * Specifies the required configuration attributes.
         * An EGL "configuration" describes the pixel format and type of
         * surfaces that can be used for drawing.
         * For now we just want to use a 16 bit RGB surface that is a
         * Window surface, i.e. it will be visible on screen. The list
         * has to contain key/value pairs, terminated with EGL_NONE.
       */
    int   want_red   = 8;
    int   want_green = 8;
    int   want_blue  = 8;
    int   want_alpha = 8;

    if (!eglGetConfigs(ctx->egl_display, NULL, 0, &configs))
    {
      DBG((CVR_ERR, MOD_DAL, "eglGetConfigs failed [%s] \n", egl_error_string(eglGetError())));
      return EGLAD_STATUS_ERROR;
    }


    ctx->egl_config = (EGLConfig *)EGL_ALLOC(configs * sizeof(EGLConfig));
    DBG((CVR_ERR, MOD_DAL,"eglGetConfigs ctx->egl_config [0x%x] size[%d] \n", ctx->egl_config, (configs * sizeof(EGLConfig))));

    /*
         * Step 4 - Find a config that matches all requirements.
         * eglChooseConfig provides a list of all available configurations
         * that meet or exceed the requirements given as the second
         * argument.
         */
    {
        const int   NUM_ATTRIBS = 21;
        EGLint      *attr = (EGLint *)EGL_ALLOC(NUM_ATTRIBS * sizeof(EGLint));
        int         i = 0;

        attr[i++] = EGL_RED_SIZE;        attr[i++] = want_red;
        attr[i++] = EGL_GREEN_SIZE;      attr[i++] = want_green;
        attr[i++] = EGL_BLUE_SIZE;       attr[i++] = want_blue;
        attr[i++] = EGL_ALPHA_SIZE;      attr[i++] = want_alpha;
        attr[i++] = EGL_DEPTH_SIZE;      attr[i++] = 24;
        attr[i++] = EGL_STENCIL_SIZE;    attr[i++] = 0;
        attr[i++] = EGL_SURFACE_TYPE;    attr[i++] = EGL_WINDOW_BIT;
        attr[i++] = EGL_RENDERABLE_TYPE; attr[i++] = EGL_OPENGL_ES2_BIT;

        if (EGL_USE_MULTI_SAMPLE)
        {
            attr[i++] = EGL_SAMPLE_BUFFERS; attr[i++] = 1;
            attr[i++] = EGL_SAMPLES;        attr[i++] = 4;
        }

        attr[i++] = EGL_NONE;

        assert(i <= NUM_ATTRIBS);/* BRB - Check this, whether required or not */

        if (!eglChooseConfig(ctx->egl_display, attr, ctx->egl_config, configs, &configs) || (configs == 0))
        {
            DBG((CVR_ERR, MOD_DAL, "eglChooseConfig failed [%s] \n", egl_error_string(eglGetError())));
            return EGLAD_STATUS_ERROR;
        }

        EGL_FREE(attr);
    }

    for (configIndex = 0; configIndex < configs; configIndex++)
    {
        /*
                * Configs with deeper color buffers get returned first by eglChooseConfig.
                * Applications may find this counterintuitive, and need to perform additional processing on the list of
                * configs to find one best matching their requirements. For example, specifying RGBA depths of 565
                * could return a list whose first config has a depth of 888.
                */

        /* Check that config is an exact match */
        EGLint red_size, green_size, blue_size, alpha_size, depth_size;

        DBG((CVR_API, MOD_DAL, "eglGetConfigs ctx->egl_config [0x%x] configIndex[%d] \n", ctx->egl_config[configIndex], configIndex));

        eglGetConfigAttrib(ctx->egl_display, ctx->egl_config[configIndex], EGL_RED_SIZE,   &red_size);
        eglGetConfigAttrib(ctx->egl_display, ctx->egl_config[configIndex], EGL_GREEN_SIZE, &green_size);
        eglGetConfigAttrib(ctx->egl_display, ctx->egl_config[configIndex], EGL_BLUE_SIZE,  &blue_size);
        eglGetConfigAttrib(ctx->egl_display, ctx->egl_config[configIndex], EGL_ALPHA_SIZE, &alpha_size);
        eglGetConfigAttrib(ctx->egl_display, ctx->egl_config[configIndex], EGL_DEPTH_SIZE, &depth_size);

        if ((red_size == want_red) &&
            (green_size == want_green) &&
            (blue_size == want_blue) &&
            (alpha_size == want_alpha))
        {
             DBG((CVR_API, MOD_DAL, "Selected config #%d: R=%d G=%d B=%d A=%d Depth=%d\n",
               configIndex, red_size, green_size, blue_size, alpha_size, depth_size));
             break;
        }
    }

    if (configIndex == configs)
    {
        DBG((CVR_ERR, MOD_DAL, "No suitable configs found\n"));
        return EGLAD_STATUS_ERROR;
    }

    DBG((CVR_API, MOD_DAL, "choose config success \n"));
    ctx->configIndex = configIndex;
    return EGLAD_STATUS_OK;
}

static EGLAD_STATUS CreateDefEGLCtx( DV3_EGL_CTX *ctx)
{
    if(ctx->egl_context == EGL_NO_CONTEXT)
    {
        if( EGLAD_STATUS_OK != EGLAdapter_CreateCtx(ctx->egl_display, &(ctx->egl_context), ctx->egl_config[ctx->configIndex], EGL_NO_CONTEXT))
        {
            DBG((CVR_ERR, MOD_DAL, "EGLAdapter_CreateContext failed \n"));
            return EGLAD_STATUS_ERROR;
        }
    }
    return EGLAD_STATUS_OK;
}
#endif /* ENABLE_DV3_OPENGL_MODE */




#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
EGLAD_STATUS EGLAdapter_StreamConsumerAcquireBitmap(XEGLStream stream, BlitterBitmapEx **planeBitmapBuffer)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    DBG((CVR_API, MOD_DAL, "EGLAdapter_StreamConsumerAcquireBitmap:  Entry-->"));
    
    if(stream == XEGL_NO_STREAM)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_StreamConsumerAcquireBitmap:: input stream is null "));
        return EGLAD_STATUS_ERROR;
    }    

    if(NULL == pfn_StreamConsumerAcquireBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_StreamConsumerAcquireBitmap:: pfn_StreamConsumerAcquireBitmap is null "));
        return EGLAD_STATUS_ERROR;
    }    
        
    *planeBitmapBuffer = pfn_StreamConsumerAcquireBitmap(f_Ctx.egl_display, stream);
    if (*planeBitmapBuffer == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_StreamConsumerAcquireBitmap failed "));
        status = EGLAD_STATUS_ERROR;
    }
    
    
#if GRAPHICS_DEBUG
    EGLint value;
    if( EGLAD_STATUS_OK == EGLAdapter_QueryStream(stream, XEGL_CONSUMER_FRAME, &value))
    {
        DBG((CVR_FRQ, MOD_DAL, "the frame number that the consumer has most recently put is  %d \n",value));
    }

    value = 0;
    if( EGLAD_STATUS_OK == EGLAdapter_QueryStream(stream, XEGL_PRODUCER_FRAME, &value))
    {
        DBG((CVR_FRQ, MOD_DAL, "the frame number that the producer has most recently recived is  %d \n",value));
    }
#endif

    DBG((CVR_API, MOD_DAL, "EGLAdapter_StreamConsumerAcquireBitmap() Exit--> with status[%x]", status));
    return status;
}

EGLAD_STATUS EGLAdapter_QueryStream(XEGLStream stream, EGLint attribute, EGLint *value)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;
    
    DBG((CVR_API, MOD_DAL, "EGLAdapter_QueryStream()  Entry-->"));

    if((stream == XEGL_NO_STREAM) || (NULL == value))
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_QueryStream:: input stream is null "));
        return EGLAD_STATUS_ERROR;
    }

    if(NULL == pfn_QueryStream)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_QueryStream:: pfn_QueryStream is null "));
        return EGLAD_STATUS_ERROR;
    }

    if( EGL_FALSE == pfn_QueryStream(f_Ctx.egl_display, stream, attribute, value))
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_QueryStream failed"));
        status = EGLAD_STATUS_ERROR;
    }
    else
    {
        DBG((CVR_FRQ, MOD_DAL, "EGLAdapter_QueryStream:: State is 0x%0x ", *value));

#ifdef GRAPHICS_DEBUG   
     printStreamState(*value);
#endif
    }
    
    DBG((CVR_API, MOD_DAL, "EGLAdapter_QueryStream() Exit--> with status[%x]", status));    
    return status;
}

EGLAD_STATUS EGLAdapter_GetStreamHandleFromCrossProcessIdentifier(XEGLFromCrossProcess *request)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    DBG((CVR_API, MOD_DAL, "EGLAdapter_GetStreamHandleFromCrossProcessIdentifier()  Entry-->"));

    if(NULL == request)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_GetStreamHandleFromCrossProcessIdentifier:: request is null "));
        return EGLAD_STATUS_ERROR;
    }

    if(NULL == pfn_FromCrossProcessID)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_GetStreamHandleFromCrossProcessIdentifier:: pfn_FromCrossProcessID is null "));
        return EGLAD_STATUS_ERROR;
    }

    if( EGL_FALSE == pfn_FromCrossProcessID(request))
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_GetStreamHandleFromCrossProcessIdentifier failed "));
        status = EGLAD_STATUS_ERROR;
    }

    DBG((CVR_API, MOD_DAL, "EGLAdapter_GetStreamHandleFromCrossProcessIdentifier() Exit--> with status[%x]", status));
    return status;
}

EGLAD_STATUS EGLAdapter_ConnectConsumerToStream(XEGLStream stream)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    DBG((CVR_API, MOD_DAL, "EGLAdapter_ConnectConsumerToStream() Entry-->"));

    if(NULL == pfn_StreamConsumerBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_ConnectConsumerToStream:: pfn_StreamConsumerBitmap is null "));
        return EGLAD_STATUS_ERROR;
    }

    if( EGL_FALSE == pfn_StreamConsumerBitmap(f_Ctx.egl_display, stream))
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_ConnectConsumerToStream failed \n"));
        status = EGLAD_STATUS_ERROR;
    }
    
#ifdef GRAPHICS_DEBUG
    EGLint streamState;
    if( EGLAD_STATUS_OK == EGLAdapter_QueryStream(stream, XEGL_STREAM_STATE, &streamState))
    {
        if(streamState != XEGL_STREAM_STATE_CONNECTING)
        {
            DBG((CVR_ERR, MOD_DAL, " Something went wrong with the strem state it should be XEGL_STREAM_STATE_CONNECTING(0x3216) but it is 0x%x",streamState));
        }    
    }
#endif

    DBG((CVR_API, MOD_DAL, "EGLAdapter_ConnectConsumerToStream() Exit--> with status[%x]", status));
    return status;
}


EGLAD_STATUS EGLAdapter_ReleaseBitmapToStream(XEGLStream stream)
{
    EGLAD_STATUS status = EGLAD_STATUS_OK;

    DBG((CVR_API, MOD_DAL, " EGLAdapter_ReleaseBitmapToStream() Entry-->"));
    
    if(NULL == pfn_StreamConsumerReleaseBitmap)
    {
        DBG((CVR_ERR, MOD_DAL, "EGLAdapter_ReleaseBitmapToStream:: pfn_StreamConsumerReleaseBitmap is null "));
        return EGLAD_STATUS_ERROR;
    }

    if( EGL_FALSE == pfn_StreamConsumerReleaseBitmap(f_Ctx.egl_display, stream))
    {
        DBG((CVR_ERR, MOD_DAL,"EGLAdapter_ReleaseBitmapToStream failed \n"));
        status = EGLAD_STATUS_ERROR;
    }
    
#ifdef GRAPHICS_DEBUG
    EGLint streamState;
    if( EGLAD_STATUS_OK == EGLAdapter_QueryStream(stream, XEGL_STREAM_STATE, &streamState))
    {
        if(streamState != XEGL_STREAM_STATE_OLD_FRAME_AVAILABLE)
        {
            DBG((CVR_ERR, MOD_DAL, " Something went wrong with the stream state it should be XEGL_STREAM_STATE_OLD_FRAME_AVAILABLE(0x3219) but it is 0x%x",streamState));
        }    
    }
#endif    

    DBG((CVR_API, MOD_DAL, "EGLAdapter_ReleaseBitmapToStream() Exit--> with status[%x]", status));    
    return status;
}


#ifdef GRAPHICS_DEBUG
static void printStreamState(EGLint state)
{
    switch(state)
    {   
        /* The state indicates the stream has been connected to a consumer but not 
                *  yet connected to the producer 
               */
        case XEGL_STREAM_STATE_CONNECTING:
        DBG((CVR_FRQ, MOD_DAL,"\n\n\n STREAM STATE :: XEGL_STREAM_STATE_CONNECTING \n\n\n "));
        break;

        /* The state indicates that the producer has inserted at least one image
         * frame that the consumer has not yet recieved 
         */
        case XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE:
        DBG((CVR_FRQ, MOD_DAL,"\n\n STREAM STATE :: XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE \n "));
        break;

        /* The state indicates that the producer has inserted at least one image
         * frame, and the consumer has alreay received the most recently inserted
         * image frame
         */
        case XEGL_STREAM_STATE_OLD_FRAME_AVAILABLE:
        DBG((CVR_FRQ, MOD_DAL, "STREAM STATE :: XEGL_STREAM_STATE_OLD_FRAME_AVAILABLE "));
        break;

        /* The state indicates that the XEGLStream hs been onnected to a consumer
         * and a producer, but the proucer has not yet inserted any image frames 
         */
        case XEGL_STREAM_STATE_EMPTY:
        DBG((CVR_FRQ, MOD_DAL, "\n\n\nSTREAM STATE :: XEGL_STREAM_STATE_EMPTY \n\n\n"));
        break;

        /* The state indicates that either the producer or consumer or both are
         * no longer connecte to the stream.
         */
        case XEGL_STREAM_STATE_DISCONNECTED:
        DBG((CVR_FRQ, MOD_DAL, "\n\n\nSTREAM STATE :: XEGL_STREAM_STATE_DISCONNECTED \n\n\n "));
        break;
        
        default:
        break;        
    }              
}
#endif
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


/********************************TEST CODE************************************/
unsigned int getVideoSurfaceID()
{
    return 1; //surface1 hardcoded for poc, read from surface proc
}




