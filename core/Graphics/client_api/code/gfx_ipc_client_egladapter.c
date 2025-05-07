/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*  File Name       : gfx_ipc_client_eglapter.c
*  Description     :  Contains client side egl adapter module interface implementation
*  Author            :   Ruchi Gupta
*  Module/Component: Graphics
*  Date            : 15-09-2013
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/
#include <stdio.h>
#include <EGL/egl.h>
#include "xegl.h"
#include "gfx_ipc_client_egladapter.h"
#include "gfx_clientapi.h"
#include "gfx_ipc_client_config.h"


static int xeglStreamFnPointersCached = 0;

static PFNXEGLCREATESTREAMPROC                pfn_CreateStream = NULL;
static PFNXEGLDESTROYSTREAMPROC               pfn_DestroyStream = NULL;
static PFNXEGLTOCROSSPROCESSIDPROC            pfn_ToCrossProcessID = NULL;
static PFNXEGLCREATESTREAMPRODUCERSURFACEPROC pfn_CreateStreamProducerSurface = NULL;
static PFNXEGLQUERYSTREAMPROC                 pfn_QueryStream = NULL;

#define CASESTRING(var,x) case x: var = #x; break;

#ifndef GRAPHICS_XEGL_STREAM_FIFO_LENGTH
#define GRAPHICS_XEGL_STREAM_FIFO_LENGTH (0)
#endif

#ifndef GRAPHICS_XEGL_STREAM_BUFFER_TYPE
#define GRAPHICS_XEGL_STREAM_BUFFER_TYPE (2)
#endif

#ifdef GFX_CLIENT_DEBUG
static void printStreamState(EGLint state);
#endif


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

/* Retreive the proc adresess for the functions used in the client side */
int32_t EGLAdapter_CacheXEGLStreamFunctionPointers(void)
{
    CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers"));

    if (xeglStreamFnPointersCached == 0)
    {
        pfn_CreateStream = (PFNXEGLCREATESTREAMPROC)xeglGetProcAddress("xeglCreateStream");
        if(!pfn_CreateStream)
        {
            CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers xeglCreateStream failed \n"));
            return CLIENT_ERROR_UNKNOWN;
        }

        pfn_DestroyStream = (PFNXEGLDESTROYSTREAMPROC)xeglGetProcAddress("xeglDestroyStream");
        if(!pfn_DestroyStream)
        {
            CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers xeglDestroyStream failed \n"));
            return CLIENT_ERROR_UNKNOWN;
        }

        pfn_ToCrossProcessID = (PFNXEGLTOCROSSPROCESSIDPROC)xeglGetProcAddress("xeglToCrossProcessID");
        if(!pfn_ToCrossProcessID)
        {
            CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers xeglCreateStream xeglToCrossProcessID \n"));
            return CLIENT_ERROR_UNKNOWN;
        }

        pfn_CreateStreamProducerSurface = (PFNXEGLCREATESTREAMPRODUCERSURFACEPROC)xeglGetProcAddress("xeglCreateStreamProducerSurface");
        if(!pfn_CreateStreamProducerSurface)
        {
            CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers xeglCreateStreamProducerSurface failed \n"));
            return CLIENT_ERROR_UNKNOWN;
        }

        pfn_QueryStream = (PFNXEGLQUERYSTREAMPROC)xeglGetProcAddress("xeglQueryStream");
        if(!pfn_QueryStream)
        {
            CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers xeglQueryStream failed \n"));
            return CLIENT_ERROR_UNKNOWN;
        }

        xeglStreamFnPointersCached = 1;
    }

    CLIENT_DBG(("EGLAdapter_CacheXEGLStreamFunctionPointers >>> Exit"));
    return CLIENT_ERROR_OK;
}

/*Creates  new XEGL stream, returning a handle to the created stream */
int32_t EGLAdapter_CreateStream(EGLDisplay eglDisplay, XEGLStream *xeglStream)
{
    int32_t status = CLIENT_ERROR_OK;
    EGLint streamAttrs[] =
    {
     /* Default value is 0,In this case,XEGl stream operates in mailbox mode.
      * If XEGL_STREAM_FIFO_LENGTH_KHR is greter than zero, then stream operates in fifo mode.
      * In the mailbox mode , when the producer has a new imge frame,it empties the mailbox
      * (discarding the old content) and inserts the new frame.If the consumer requests image frames faster
      * than the proucer, then the consumer gets the most recent frame repeatedly.If the producer inserts fraame faster
      * than the consumer,then extra frame are discarded.
      */
        XEGL_STREAM_FIFO_LENGTH_KHR, GRAPHICS_XEGL_STREAM_FIFO_LENGTH, EGL_NONE
    };

    CLIENT_DBG(( "EGLAdapter_CreateStream() Entry-->"));

    if(NULL == pfn_CreateStream)
    {
        CLIENT_DBG(("EGLAdapter_CreateStream() pfn_CreateStream NULL \n"));
        return CLIENT_ERROR_UNKNOWN;
    }

    CLIENT_DBG((" EGLAdapter_CreateStream[Mode] :: %d \n ",GRAPHICS_XEGL_STREAM_FIFO_LENGTH));

    *xeglStream = pfn_CreateStream(eglDisplay, streamAttrs);
    if(*xeglStream == XEGL_NO_STREAM)
    {
        CLIENT_DBG(("pfn_CreateStream failed  error %s", egl_error_string(xeglGetError())));
        return CLIENT_ERROR_UNKNOWN;
    }

    CLIENT_DBG(("EGLAdapter_CreateStream() stream create is %p ", *xeglStream));

#ifdef GFX_CLIENT_DEBUG
    EGLint streamState;
    if( CLIENT_ERROR_OK == EGLAdapter_QueryStream(eglDisplay, *xeglStream, XEGL_STREAM_STATE, &streamState))
    {
        if(streamState != XEGL_STREAM_STATE_CREATED)
        {
            CLIENT_DBG((" Something went wrong with the stream state it should be XEGL_STREAM_STATE_CONNECTING(0x3215) but it is 0x%x",streamState));
        }
    }
#endif

    CLIENT_DBG(( "EGLAdapter_CreateStream() Exit--> with status[%x]", status));
    return status;
}

/* This function creates an XEGL surface and connect it as the producer of the
 * specified stream.The XEGL producer surface inserts  image frame into the XEGL
 * stream once each time it is passed to the swapBuffers(). The image frame is
 * inserted after the GL has finished previous rendering commands */
EGLSurface EGLAdapter_CreateStreamProducerSurface(EGLDisplay eglDisplay, EGLConfig eglConfig, XEGLStream xeglStream, EGLint width, EGLint height)
{
    EGLSurface eglSurface = EGL_NO_SURFACE;
    EGLint surfaceAttrib[7] = {0};
    surfaceAttrib[0] = EGL_WIDTH;
    surfaceAttrib[1] = width;
    surfaceAttrib[2] = EGL_HEIGHT;
    surfaceAttrib[3] = height;
    surfaceAttrib[4] = XEGL_BACK_BUFFER_COUNT; /* Surface Attribute XEGL_BACK_BUFFER_COUNT(The number of surface buffers )  is optional. */
    surfaceAttrib[5] = GRAPHICS_XEGL_STREAM_BUFFER_TYPE; /* The default value is 2(double buffered) */
    surfaceAttrib[6] = EGL_NONE;

    CLIENT_DBG(("EGLAdapter_CreateStreamProducerSurface::W[%d] H[%d] XEGL_BACK_BUFFER_COUNT[%d] EGLDisplay[%p] EGLConfig[%p] \n ",
           width, height, GRAPHICS_XEGL_STREAM_BUFFER_TYPE, eglDisplay, eglConfig));

    if(NULL == pfn_CreateStreamProducerSurface)
    {
        CLIENT_DBG(("EGLAdapter_CreateStreamProducerSurface() pfn_CreateStreamProducerSurface NULL \n"));
        return EGL_NO_SURFACE;
    }

    eglSurface  = pfn_CreateStreamProducerSurface(eglDisplay, eglConfig, xeglStream, surfaceAttrib);
    if(eglSurface == EGL_NO_SURFACE)
    {
        CLIENT_DBG(("EGLAdapter_CreateStreamProducerSurface failed  error %s", egl_error_string(xeglGetError())));
    }
    else
    {
        CLIENT_DBG(("EGLAdapter_CreateStreamProducerSurface :: Surface Created (%p)", eglSurface));
#ifdef GFX_CLIENT_DEBUG
    EGLint streamState;
    if( CLIENT_ERROR_OK == EGLAdapter_QueryStream(eglDisplay, xeglStream, XEGL_STREAM_STATE, &streamState))
    {
        if(streamState != XEGL_STREAM_STATE_EMPTY)
        {
            CLIENT_DBG((" Something went wrong with the stream state it should be XEGL_STREAM_STATE_CONNECTING(0x3217) but it is 0x%x", streamState));
        }
    }
#endif
    }

    return eglSurface;
}


/*Obtain the cross process identifier from a stream handle*/
int32_t EGLAdapter_GetCrossProcessIDFromStream(XEGLCrossProcessID *xeglCrossProcessID, XEGLStream xeglStream )
{
    XEGLToCrossProcess request = {0};
    XEGLCrossProcessID crossProcessId = -1;
    /* A cross process stream handle request */
    request.requestType = XEGL_CROSS_PROCESS_STREAM;
    request.u.stream    = xeglStream;

    CLIENT_DBG(("EGLAdapter_GetCrossProcessIDFromStream"));

    if((xeglCrossProcessID == NULL) || (xeglStream == XEGL_NO_STREAM))
    {
        CLIENT_DBG(("EGLAdapter_GetCrossProcessIDFromStream - CLIENT_ERROR_BAD_PARAM"));
        return CLIENT_ERROR_BAD_PARAM;
    }

    if(NULL == pfn_ToCrossProcessID)
    {
        CLIENT_DBG(("EGLAdapter_CreateStreamProducerSurface() pfn_ToCrossProcessID NULL \n"));
        return CLIENT_ERROR_UNKNOWN;
    }

    crossProcessId = pfn_ToCrossProcessID(&request); // TODO: How to find an error?  Spec Correction Requried??

    *xeglCrossProcessID = crossProcessId;

    CLIENT_DBG(( "EGLAdapter_GetCrossProcessIDFromStream() xeglCrossProcessID[%d] %d", *xeglCrossProcessID,crossProcessId));

    return CLIENT_ERROR_OK;
}

/* Destroys an XEGL Surface. After the call returns */
int32_t EGLAdapter_DestroySurface(EGLDisplay eglDisplay, EGLSurface eglSurface)
{
    int32_t retVal = CLIENT_ERROR_OK;

    CLIENT_DBG(("EGLAdapter_DestroySurface ENTRY eglDisplay[0x%X] eglSurface[0x%X]",
                                        eglDisplay, eglSurface));

    if (eglSurface != EGL_NO_SURFACE)
    {
       if (xeglDestroyWindowSurface(eglDisplay, eglSurface) != EGL_TRUE)
       {
           CLIENT_DBG(("xeglDestroyWindowSurface - FAILED error %s", egl_error_string(xeglGetError())));
           retVal = CLIENT_ERROR_UNKNOWN;
       }
    }
    else
    {
        CLIENT_DBG(("EGLAdapter_DestroySurface - CLIENT_ERROR_BAD_PARAM"));
        retVal = CLIENT_ERROR_BAD_PARAM;
    }

    CLIENT_DBG(("EGLAdapter_DestroySurface - status:%d\n", retVal));
    return retVal;
}

/* Destroys an XEGL stream. After the call returns, stream will no longer be a
 * valid XEGLStream handle.
 */
int32_t EGLAdapter_DestroyStream(EGLDisplay eglDisplay, XEGLStream stream)
{
    EGLBoolean status;
    int32_t retVal = CLIENT_ERROR_OK;

    if (stream == XEGL_NO_STREAM)
    {
        CLIENT_DBG(("EGLAdapter_DestroyStream - CLIENT_ERROR_BAD_PARAM"));
        return CLIENT_ERROR_BAD_PARAM;
    }

#if 0 /*  To check whether the surface has to be destroyed or no */
    /*  First Surface has to be destroyed */
    status = eglDestroySurface(eglDisplay, eglSurface);
    if(EGL_TRUE != status)
    {
        CLIENT_DBG(("eglDestroySurface - FAILED \n"));
        retVal = CLIENT_ERROR_UNKNOWN;
    }
#endif

    if(NULL == pfn_DestroyStream)
    {
        CLIENT_DBG(("EGLAdapter_DestroyStream() pfn_DestroyStream NULL \n"));
        return CLIENT_ERROR_UNKNOWN;
    }

    status = pfn_DestroyStream(eglDisplay, stream);
    if(EGL_TRUE != status)
    {
        CLIENT_DBG(("pfn_DestroyStream - FAILED error %s", egl_error_string(xeglGetError())));
        retVal = CLIENT_ERROR_UNKNOWN;
    }

    /* Can not query the stream state after destroying the stream since the tye stream is invalid
     * and queryState needs the stream
     */

    CLIENT_DBG(("EGLAdapter_DestroyStream - status:%d\n", retVal));
    return retVal;
}

/* Query the value of an XEGLStrem attribute */
int32_t EGLAdapter_QueryStream(EGLDisplay eglDisplay, XEGLStream stream, EGLint attribute, EGLint *value)
{
    int32_t status = CLIENT_ERROR_OK;

    CLIENT_DBG(( "EGLAdapter_QueryStream()  Entry-->"));

    if((stream == XEGL_NO_STREAM) || (NULL == value))
        return CLIENT_ERROR_BAD_PARAM;

    if(NULL == pfn_QueryStream)
    {
        CLIENT_DBG(("EGLAdapter_QueryStream() pfn_QueryStream NULL \n"));
        return CLIENT_ERROR_UNKNOWN;
    }

    if( EGL_FALSE == pfn_QueryStream(eglDisplay, stream, attribute, value))
    {
        CLIENT_DBG(("EGLAdapter_QueryStream failed error %s", egl_error_string(xeglGetError())));
        status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        CLIENT_DBG(( "EGLAdapter_QueryStream:: State is 0x%0x ", *value));

#ifdef GFX_CLIENT_DEBUG
     printStreamState(*value);
#endif
    }

    CLIENT_DBG(( "EGLAdapter_QueryStream() Exit--> with status[%x]", status));
    return status;
}



#ifdef GFX_CLIENT_DEBUG
static void printStreamState(EGLint state)
{
    switch(state)
    {
        /* The state indicates the stream has been created  but not  yet connected
         * to the producer or consumer.
         */
        case XEGL_STREAM_STATE_CREATED:
        CLIENT_DBG(("\n\n\nSTREAM STATE :: XEGL_STREAM_STATE_CREATED \n\n\n"));
        break;

        /* The state indicates that the the XEGL stream hs been connected to a
         * and a producer , but the producer has not yet inserted any image frame.
         */
        case XEGL_STREAM_STATE_EMPTY:
        CLIENT_DBG(("\n\n\nSTREAM STATE :: XEGL_STREAM_STATE_EMPTY \n\n\n"));
        break;

        /* The state indicates that either the producer or consumer or both are
         * no longer connecte to the stream.
         */
        case XEGL_STREAM_STATE_DISCONNECTED:
        CLIENT_DBG(( "\n\n\nSTREAM STATE :: XEGL_STREAM_STATE_DISCONNECTED \n\n\n"));
        break;

        default:
        break;
    }
}
#endif


