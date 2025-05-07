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
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  DV3D
*  Description	       :  Pixmap Manager
*  File Name           :  davinciPixmapMgr.h
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#include "type.h"
#include "davinciapi.h"
#include "davincidebug.h"
#include "davinciPixmapMgr.h"
#include "shaderutil.h"

static DV3_EGL_SURFACE *f_backBufferPixmap = NULL;
static DV3_EGL_SURFACE *f_stillPlanePixmap = NULL;
static DV3_EGL_SURFACE *f_onScreenPixmap = NULL;
static DV3_EGL_SURFACE *f_offScreenPixmap = NULL;

/* TODO : In the open gl mode there is no need of backbuffer. Since we are directly compositing the output on cdi surface ( which is
 *  already a double bufferedd window surface by EGL). So remove the backbuffer surface and gain memory. 
*/
int32_t daVinciPixmapMgr_Init(void)
{
	int32_t rc = ERR_DAVINCI;
	EGLAD_STATUS eglStatus = EGLAD_STATUS_OK;

	DBG((CVR_API, MOD_DV3D, "daVinciPixmapMgr_Init() : Entry"));



	f_backBufferPixmap =  daVinciPixmapMgr_Allocate(osdresolution_getOutputScreenWidth(), osdresolution_getOutputScreenHeight(), 0);
	if(f_backBufferPixmap == NULL)
	{
		DBG((CVR_FTL, MOD_DV3D, "Error :EGLAdapter_AllocateNativePixmap failed for BACKBUFFER"));
		eglStatus == EGLAD_STATUS_ERROR;
	}

	f_stillPlanePixmap = daVinciPixmapMgr_Allocate(osdresolution_getOutputScreenWidth(), osdresolution_getOutputScreenHeight(), 0);
	if(f_stillPlanePixmap == NULL)
	{
		DBG((CVR_FTL, MOD_DV3D, "Error :EGLAdapter_AllocateNativePixmap failed for STILLPLANE"));
		eglStatus == EGLAD_STATUS_ERROR;
	}

	f_onScreenPixmap = daVinciPixmapMgr_Allocate(osdresolution_getOutputScreenWidth(), osdresolution_getOutputScreenHeight(), 0);
	if(f_onScreenPixmap == NULL)
	{
		DBG((CVR_FTL, MOD_DV3D, "Error :EGLAdapter_AllocateNativePixmap failed for ONSCREEN"));
		eglStatus == EGLAD_STATUS_ERROR;
	}

	f_offScreenPixmap = daVinciPixmapMgr_Allocate(osdresolution_getOutputScreenWidth(), osdresolution_getOutputScreenHeight(), 0);
	if(f_offScreenPixmap == NULL)
	{
		DBG((CVR_FTL, MOD_DV3D, "EGLAdapter_AllocateNativePixmap failed for OFFSCREEN \n"));
		eglStatus == EGLAD_STATUS_ERROR;
	}
	DBG((CVR_API, MOD_DV3D, "daVinciPixmapMgr_Init() : Exit"));
	rc = (eglStatus == EGLAD_STATUS_OK)? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED;
	return rc;
}


void* daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE pixmapId)
{
	void *pixmapAdrs = 0;
	switch(pixmapId)
	{
		case PIXMAP_TYPE_BACKBUFFER:
			pixmapAdrs = (void*) f_backBufferPixmap;
		break;

		case PIXMAP_TYPE_STILLPLANE:
			pixmapAdrs = (void*) f_stillPlanePixmap;
		break;
		case PIXMAP_TYPE_ONSCREEN:
			pixmapAdrs = (void*) f_onScreenPixmap;
		break;

		case PIXMAP_TYPE_OFFSCREEN:
			pixmapAdrs = (void*) f_offScreenPixmap;
		break;
	}
    return pixmapAdrs;
}
void * daVinciPixmapMgr_Allocate(uint16_t width, uint16_t height, uint32_t pixelFormat)
{
	EGLAD_STATUS eglStatus = EGLAD_STATUS_ERROR;
	DV3_EGL_SURFACE *pixmap = NULL;

	DBG((CVR_API, MOD_DV3D, "daVinciPixmapMgr_Allocate() : Entry\n"));
	pixmap = daVinciHEAP_allocate(sizeof(DV3_EGL_SURFACE), 0);

	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());
	if (pixmap)
	{
	    memset(pixmap, 0, sizeof(DV3_EGL_SURFACE));
		pixmap->reqWidth = width;
		pixmap->reqHeight = height;
		eglStatus = EGLAdapter_AllocateNativePixmap(EGLAdapter_GetDefaultDV3Context(), pixmap);
		if (eglStatus != EGLAD_STATUS_OK)
	    {
	        daVinciHEAP_free((void*)pixmap);
    		DBG((CVR_ERR, MOD_DV3D, "daVinciPixmapMgr_Allocate() FAILED, width[%d], height[%d]\n", width, height));
	    }
	    else
	    {
        	GLenum glErr = GL_NO_ERROR;

    		glGenTextures(1, &pixmap->textureId);
    		glBindTexture(GL_TEXTURE_2D, pixmap->textureId);
    		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    	    glActiveTexture(GL_TEXTURE0);

        	if (EGLAD_STATUS_OK != EGLAdapter_NewTargetTexture2DOES(pixmap->textureId, pixmap))
        	{
        		DBG((CVR_ERR, MOD_DV3D, "Creating ImageKHR out of BB pixmap and binding to opengl tex failed \n"));
        	}
			//eglSwapBuffers(EGLAdapter_GetDefaultDisplay(), pixmap->egl_Surface);

        	DBG((CVR_API, MOD_DV3D, "daVinciPixmapMgr_Allocate() pixmap->textureId[%d] \n", pixmap->textureId));
			EGLAdapter_DetachContext();
	    }
	}
	DBG((CVR_API, MOD_DV3D, "daVinciPixmapMgr_Allocate() pixmap imagekhr texid successfully generated \n"));
	return pixmap;
}





int32_t daVinciPixmapMgr_GetWidth(void *pixmap)
{
    if(pixmap != NULL)
    {
        return ((DV3_EGL_SURFACE*)pixmap)->correctedWidth;
    }
}

int32_t daVinciPixmapMgr_GetHeight(void *pixmap)
{
    if(pixmap != NULL)
    {
        return ((DV3_EGL_SURFACE*)pixmap)->correctedHeight;
    }
}

int32_t daVinciPixmapMgr_GetStride(void *pixmap)
{
	if(pixmap != NULL)
	{
		return ((DV3_EGL_SURFACE*)pixmap)->pitchOrStride;
	}
	return 0;
}
int32_t daVinciPixmapMgr_Destroy(void *pixmap)
{
	int32_t rc = ERR_DAVINCI;
	EGLAD_STATUS eglStatus = EGLAD_STATUS_ERROR;
	DV3_EGL_SURFACE *pix = pixmap;

	DBG((CVR_API, MOD_DV3D, "inside daVinciPixmapMgr_Destroy, pixmap = %x, \n", pixmap));
    if(pix!=NULL)
    {
        glDeleteTextures(1, &pix->textureId);
    	EGLAdapter_DestroyImageKHR(pix->egl_image);
		eglStatus = EGLAdapter_DestroyNativePixmap(pix->nativePixmap);
		if (eglStatus != EGLAD_STATUS_OK)
    	{
    		DBG((CVR_ERR, MOD_DV3D, "daVinciPixmapMgr_Destroy() FAILED"));
    	}
    }

	rc = (eglStatus == EGLAD_STATUS_OK)? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED;
	return rc;
}


DV3_EGL_SURFACE* daVinciPixmapMgr_GetDv3EGLSurface(void *handle)
{
	return  (DV3_EGL_SURFACE *)handle;
}

	
void* daVinciPixmapMgr_Lock(void *pixmap)
{
	void *pixmapAdrs = 0;

    DV3_EGL_SURFACE *pix = pixmap;
	pixmapAdrs = (void*)(pix->mappedAddress);
	if(!pixmapAdrs)
	{
		DBG((CVR_ERR, MOD_DV3D, "daVinciPixmapMgr_Lock() : Error !! Empty Pixmap \n"));
	}

	return pixmapAdrs;
}
int32_t daVinciPixmapMgr_Unlock(void)
{
	return ERR_DAVINCI_OK;
}

int32_t daVinciPixmapMgr_Terminate(void)
{
	int32_t rc = ERR_DAVINCI;

	DBG((CVR_API, MOD_DV3D, "called daVinciPixmapMgr_Terminate()\n"));
	rc |= daVinciPixmapMgr_Destroy((void*) &f_backBufferPixmap);
	rc |= daVinciPixmapMgr_Destroy((void*) &f_stillPlanePixmap);
	rc |= daVinciPixmapMgr_Destroy((void*) &f_onScreenPixmap);
	rc |= daVinciPixmapMgr_Destroy((void*) &f_offScreenPixmap);

	if (rc != ERR_DAVINCI_OK)
	{
		DBG((CVR_ERR, MOD_DV3D, "daVinciPixmapMgr_Terminate() : Error !! "));
	}

	return rc;
}
