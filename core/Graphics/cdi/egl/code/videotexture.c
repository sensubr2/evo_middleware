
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
*  Description	       :  Contains interface and implementation for generating video texture
*  File Name           :  videotexture.c
*  Author              :  barathirajab
*  Originated          :
*
******************************************************************************/

/*****************************************INCLUDES************************************************/

/* This is tried as a POC, actual implemention requires proper design and analysis */
#ifdef ENABLE_VIDEO_TEXTURE
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include <eglext.h>
#include <gl2ext.h>
#include <EGL/eglext.h>
#include "xegl.h"



#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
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

#define DV3EGL_DBG(__XXX__) printf __XXX__



#define USE_IMAGE_KHR                               (1)

#define INVALID_TEX_ID                              (0xFFFFFFFE)
#define VIDEO_TEXTURE_WIDTH		(512 )
#define VIDEO_TEXTURE_HEIGHT	(512 )

static EGLNativePixmapType nativePixmap             = NULL;
static uint8_t              *cachedNativePixmapAddr = NULL;
static uint32_t             nativePixmapStride      = 0;
static bool                 blit_video_needed       = false;
static GLuint               videoTexID              = INVALID_TEX_ID;
EGLImageKHR       			m_eglImage              = EGL_NO_IMAGE_KHR;

unsigned int  EGLAdapter_GetVideoTextureID()
{
    return videoTexID;
}

void EGLAdapter_CreateVideoTexture()
{
	DV3EGL_DBG(("BRB: EGLAdapter_CreateVideoTexture() START => videoTexID[0x%x]\n", videoTexID));
	if(videoTexID == INVALID_TEX_ID)
	{
    	glGenTextures(1, &videoTexID);
    	glBindTexture(GL_TEXTURE_2D, videoTexID);

    	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    	DV3EGL_DBG(("BRB: EGLAdapter_CreateVideoTexture() => videoTexID[0x%x]\n", videoTexID));
	}

		DV3EGL_DBG(("BRB: EGLAdapter_CreateVideoTexture() END => videoTexID[0x%x]\n", videoTexID));

}

void EGLAdapter_DeleteVideoTexture()
{
	if(videoTexID != INVALID_TEX_ID)
	{
	    glDeleteTextures(1, &videoTexID);
	    videoTexID = INVALID_TEX_ID;
	    EGLAdapter_DestroyImageKHR(m_eglImage);
	    m_eglImage = EGL_NO_IMAGE_KHR;

	}
}

void EGLAdapter_FlushVideoTexturePixmap()
{
	if (nativePixmap == NULL)
	{
		DV3EGL_DBG(("\n BRB: EGLAdapter_FlushVideoTexturePixmap()Video Pixmap not yet created \n"));
		return;
	}

	if (xeglFlushNativePixmap ( eglGetDisplay(EGL_DEFAULT_DISPLAY), nativePixmap ) != EGL_TRUE)
	{
		//printf("\nError: EGLAdapter_FlushVideoTexturePixmap() xeglFlushNativePixmap() %p.\n", nativePixmap);
	}
	else
	{
		DV3EGL_DBG(("\n SUCCESS: EGLAdapter_FlushVideoTexturePixmap() xeglFlushNativePixmap() %p.\n", nativePixmap));
	}
}
void EGLAdapter_CreateImageKHRVideoFrame(int videoSurfaceID)
{
	EGLDisplay egl_display      = 0;


   DV3EGL_DBG(("\n BRB: [3DLoop] EGLAdapter_CreateImageKHRVideoFrame() VideoTextureSize(%d x %d) to native pixmap.\n", VIDEO_TEXTURE_WIDTH, VIDEO_TEXTURE_HEIGHT));

	EGLint nativePixmapAttributes [] =
	{
		EGL_WIDTH, VIDEO_TEXTURE_WIDTH,
		EGL_HEIGHT, VIDEO_TEXTURE_HEIGHT,
		EGL_NATIVE_VISUAL_TYPE, PIXEL_FORMAT_ABGR_8888_PACKED,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_BIND_TO_TEXTURE_RGBA, EGL_TRUE,
		EGL_NATIVE_RENDERABLE, EGL_TRUE,
		EGL_NONE
	};

	egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);

	if ( cachedNativePixmapAddr == NULL && nativePixmap == NULL )
	{
		DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => Calling to xeglGetAreaRestrictions(), (%d x %d).\n", nativePixmapAttributes[1], nativePixmapAttributes[3]));
		xeglGetAreaRestrictions(XEGL_AREA_RESTRICTIONS_EGL_KHR_IMAGE, nativePixmapAttributes[1], nativePixmapAttributes[3],
							   &nativePixmapAttributes[1], &nativePixmapAttributes[3]);

		DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => Calling to xeglCreateNativePixmap(), (%d x %d).\n", nativePixmapAttributes[1], nativePixmapAttributes[3]));
		EGLAdapter_CreateNativePixmap(nativePixmapAttributes, &nativePixmap);
		if (nativePixmap == NULL)
		{
			DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => Failed to create native pixmap"));
		}

		DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => Calling xeglQueryNativePixmap() %p.\n", nativePixmap));
		EGLint height;
		if (xeglQueryNativePixmap ( egl_display, nativePixmap, EGL_BITMAP_POINTER_KHR , &cachedNativePixmapAddr))
		{
			DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => get native pixmap cached address %p.\n", (int*)cachedNativePixmapAddr));
		}

		if (xeglQueryNativePixmap ( egl_display, nativePixmap, EGL_BITMAP_PITCH_KHR , &nativePixmapStride))
		{
			DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => get native pixmap pitch %d.\n", nativePixmapStride));
		}
	}

	if (nativePixmap && m_eglImage == EGL_NO_IMAGE_KHR)
	{
		EGLint attr_list[] = { EGL_NONE};



		m_eglImage = NULL;

		EGLAdapter_CreateImageKHR(eglGetDisplay(EGL_DEFAULT_DISPLAY),
										 EGL_NO_CONTEXT, EGL_NATIVE_PIXMAP_KHR,
										 (EGLClientBuffer)nativePixmap, attr_list, &m_eglImage);

		if (m_eglImage == EGL_NO_IMAGE_KHR)
		{
			DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => Failed to create EGLImage\n"));
        }

		if (m_eglImage != NULL)
		{
			EGLAdapter_SetImageTargetTexture2DOES(m_eglImage);
		}
	}
    xeglFlushNativePixmap ( egl_display, nativePixmap );
    DV3EGL_DBG(("\n BRB: EGLAdapter_CreateImageKHRVideoFrame() => EGLImage creation Success \n"));

}

int isVideoPresented = 0;

int videotexture_videoPresented()
{
	isVideoPresented = 1;
	DV3EGL_DBG(("BRB: videotexture_videoPresented()  isVideoPresented [%d]\n ", isVideoPresented ));

}

int videotexture_PollVideoPresented()
{

	while(1)
	{
		if (isVideoPresented == 1)
		{
			DV3EGL_DBG(("BRB: videotexture_PollVideoPresented()  Success isVideoPresented [%d]\n ", isVideoPresented ));
			return 1;

		}
		 usleep(20000);
	}

}

int videotexture_ResetVideoPresented()
{

	isVideoPresented = 0;
	DV3EGL_DBG(("BRB: videotexture_ResetVideoPresented()  isVideoPresented [%d]\n ", isVideoPresented ));

}

static void *dv3_VideoFrameGrabberLoop(void * videoSurfaceID)
{
    uint32_t h,w;
        BlitterFillAreaOperation fillOp = {0};

    BlitterResizeAreaOperation ResizeOP = {0};
    BlitterOperationList operationList = { 0 };
    BlitterOperation operation = { 0 };

     DV3EGL_DBG(("BRB: dv3_VideoFrameGrabberLoop => START \n"));
    for (;;)
    {
       w = temp_getVideoSurfaceWidth((int)videoSurfaceID);

        h = temp_getVideoSurfaceHeight((int)videoSurfaceID);

        /* TODO: callback rather than poll */
        if (w != 0 && h != 0)
        {
            break;
        }
        else
        {
            DV3EGL_DBG(("\n BRB: dv3_VideoFrameGrabberLoop() Invalid VideoSize(%d x %d)\n", w, h));
        }

        usleep(100000);
    }

   DV3EGL_DBG(("\n BRB: VideoLoop dv3_VideoFrameGrabberLoop() VideoSize(%d x %d) to native pixmap cachedNativePixmapAddr[0x%x] blit_video_needed[%d].\n",
            w,
            h,
            cachedNativePixmapAddr,
            blit_video_needed));

   while (blit_video_needed && cachedNativePixmapAddr)
   {
      static uint32_t index = 0;

#if 1
      /* blit from video surface ... */
      ResizeOP.src.type = BLITTER_BUFFER_TYPE_EX_SURFACE;
      ResizeOP.src.buffer.surface.surfaceId = getVideoSurfaceID();
      ResizeOP.srcArea.position.x = 0;
      ResizeOP.srcArea.position.y = 0;
      ResizeOP.srcArea.dimension.width = w;
      ResizeOP.srcArea.dimension.height = h;


      /* blit to native pixmap */
      ResizeOP.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
      ResizeOP.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ABGR_8888_PACKED; // when used as source, there is no blending rule to match
      ResizeOP.dst.buffer.bitmap.clut = NULL;
      ResizeOP.dst.buffer.bitmap.clutPixelFormat = 0;
      ResizeOP.dst.buffer.bitmap.data = cachedNativePixmapAddr;
      ResizeOP.dst.buffer.bitmap.numBytesPerLine = nativePixmapStride;
	  ResizeOP.dst.buffer.bitmap.dimension.width = VIDEO_TEXTURE_WIDTH;
      ResizeOP.dst.buffer.bitmap.dimension.height = VIDEO_TEXTURE_HEIGHT;
      ResizeOP.dstArea.position.x = 0;
      ResizeOP.dstArea.position.y = 0;
      ResizeOP.dstArea.dimension.width = VIDEO_TEXTURE_WIDTH;
      ResizeOP.dstArea.dimension.height = VIDEO_TEXTURE_HEIGHT;
	  ResizeOP.globalBlendingFactor = 0xFF;

    operation.operation = BLITTER_OPERATION_RESIZE_AREA;
    operation.parameters = &ResizeOP;

#else

	fillOp.dst.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
      fillOp.dst.buffer.bitmap.pixelFormat = PIXEL_FORMAT_ABGR_8888_PACKED; // when used as source, there is no blending rule to match
      fillOp.dst.buffer.bitmap.clut = NULL;
      fillOp.dst.buffer.bitmap.clutPixelFormat = 0;
      fillOp.dst.buffer.bitmap.data = cachedNativePixmapAddr;
      fillOp.dst.buffer.bitmap.numBytesPerLine = nativePixmapStride;
	  fillOp.dst.buffer.bitmap.dimension.width = VIDEO_TEXTURE_WIDTH;
      fillOp.dst.buffer.bitmap.dimension.height = VIDEO_TEXTURE_HEIGHT;

      fillOp.area.position.x = 0;
      fillOp.area.position.y = 0;
      fillOp.area.dimension.width = VIDEO_TEXTURE_WIDTH;
      fillOp.area.dimension.height = VIDEO_TEXTURE_HEIGHT;

		fillOp.solidColourPixel = 0xFFFFFFFF;

		operation.operation = BLITTER_OPERATION_FILL_AREA;
		operation.parameters = &fillOp;
#endif
    operationList.operationList = &operation;
    operationList.operationListLength = 1UL;

	cdi_refreshLock(0);
    Blitter_Lock(0);

	//videotexture_ResetVideoPresented();
	//if(videotexture_PollVideoPresented() == 1)
	{
	    if (ioctl (Blitter_GetBlitterDeviceFD(), BLITTER_EXECUTE_OPERATION_LIST, &operationList) < 0)
	    {
	        DV3EGL_DBG(("BRB=> [VideoLoop] dv3_VideoFrameGrabberLoop() ResizeArea failed: errno = %d \n", errno));
	    }
	    else
	    {
	        DV3EGL_DBG(("BRB=> [VideoLoop] dv3_VideoFrameGrabberLoop() ResizeArea/Fill SUCCESS\n"));
	    }
	}

    Blitter_UnLock();
    cdi_refreshUnLock();
	usleep(20000);

      //TODO: pending to DECODER_FRAME_PRESENTED_EVENTs instead.


   }
   return NULL;
}

static pthread_t blit_video_thread;

static void dv3_InvokeVideoFrameGrabber(void *params)
{
    DV3EGL_DBG(("BRB: dv3_InvokeVideoFrameGrabber Enter>> Create video blit thread \n"));
    if (pthread_create(&blit_video_thread, NULL, dv3_VideoFrameGrabberLoop, (void*)getVideoSurfaceID()) != 0)
    {
        DV3EGL_DBG(("Could not create a thread.\n"));
        return;
    }

    DV3EGL_DBG(("BRB: dv3_InvokeVideoFrameGrabber Exit>> Video blit thread created successfully \n"));

    blit_video_needed = true;
}

static void dv3_StopVideoFrameGrabber(void)
{
   if (blit_video_needed)
   {
      blit_video_needed = false;
      pthread_join(blit_video_thread,NULL);
   }
}

EGLImageKHR EGLAdapter_GetImageKHRVideoFrame(int videoSurfaceID)
{
    return m_eglImage;
}

void InitVideoGrabber()
{
    DV3EGL_DBG(("\n BRB: InitVideoGrabber START \n"));
    	cdi_refreshLock(0);


	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());

    EGLAdapter_CreateVideoTexture();
    EGLAdapter_CreateImageKHRVideoFrame(getVideoSurfaceID());
	EGLAdapter_DetachContext();
	cdi_refreshUnLock();

    dv3_InvokeVideoFrameGrabber(0);
    DV3EGL_DBG(("\n BRB: InitVideoGrabber END \n"));
}


void TerminateVideoGrabber()
{
    DV3EGL_DBG(("\n BRB: TerminateVideoGrabber START \n"));

    dv3_StopVideoFrameGrabber();
    EGLAdapter_DeleteVideoTexture();

    DV3EGL_DBG(("\n BRB: TerminateVideoGrabber END \n"));
}
#endif/* ENABLE_VIDEO_TEXTURE */

