/* *************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  cdi_iframesurface.c
*  Description         :  I-frame decoder related functionality in cdi 
*  Author              :  
*  Originated          :  
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:JanakiramR     $$Date: 18 Jun 2011     $
*
***************************************************************************************/
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <blitter.h>
#include <surface.h>
#include "cdi.h"
#include "cdi_blitter.h"
#include <iframedecoder.h>
#include <poll.h>
#include <common.h>
#include <unistd.h>
#include <decoderstreamformat.h> /* Added for STREAM_FORMAT_MPEG_ES for CDI_ISSUE_6 */
#include "apievent.h"
#include "apitype.h" 
#include "davinciconfig.h"
#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#include "davinciheapcache.h"
#include "cdi_iframecache.h"
#endif
#include "dal_init.h"
#include "stillplane.h" /*Asynchronous iframe decoding */
#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"

extern OS_EVENT *APP_EV_QUEUE;

static int32_t iframedecoder_fd = CDI_INVALID_SURFACE;

int32_t iframedecoder_getFD(void)
{
    return iframedecoder_fd;
}

int32_t iframedecoder_close(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (iframedecoder_fd != CDI_INVALID_SURFACE)
    {
        close(iframedecoder_fd);
        iframedecoder_fd = CDI_INVALID_SURFACE;
        DBG((CVR_MJR, MOD_DAL, "close(iframedecoder_fd:%d )\n",iframedecoder_fd));
    }
    else
    {
        rc  = ERR_DAVINCI_FAILED;
        DBG((CVR_ERR, MOD_DAL, "close(iframedecoder_fd:%d ) FAILED\n",iframedecoder_fd));
    }
    return rc;
}


/* ******************************************************************************* */
int32_t iframedecoder_decodeOnSurface(void *buffer, uint32_t len)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    int rc = -1;
    UBYTE *tempBuffer = NULL;

    if (buffer == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "iframedecoder_decodeOnSurface image to be decoded  is NULL\n"));
        return  ERR_DAVINCI_BADPARAM;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "iframedecoder_decodeOnSurface\n"));
        DBG((CVR_MJR, MOD_DAL, "Decode iframe buffer - 0X%x of length - %d\n",buffer, len));

        stillplane_setIframeDecodedStatus(FALSE);

        if (iframedecoder_fd != CDI_INVALID_SURFACE)
        {
            /* Check for valid four byte iframe end code "00 00 01 B7" */
            tempBuffer = (UBYTE *)buffer;
            if((tempBuffer[len-4] != 0x00) || (tempBuffer[len-3] != 0x00)|| (tempBuffer[len-2] != 0x01) || (tempBuffer[len-1] != 0xB7))
            {
                tempBuffer = daVinciHEAP_allocate(len+4, DAVINCI_HEAP_USER_SCRATCH);

                if(tempBuffer != NULL)
                {
                    memcpy(tempBuffer, buffer, len);
                    tempBuffer[len]   = 0x00;
                    tempBuffer[len+1] = 0x00;
                    tempBuffer[len+2] = 0x01;
                    tempBuffer[len+3] = 0xB7;

                    buffer = tempBuffer;
                    len += 4;
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "CdiDecodeIFrameOnSurface:Iframe end code not valid and buffer memory allocation failed\n "));
                    return ERR_DAVINCI_NOMEM;
                }
            }
            else
            {
                tempBuffer = NULL;
            }
            rc = ioctl(iframedecoder_fd, IFRAME_DECODER_SUBSCRIBE_EVENTS, IFRAME_DECODER_EVENT_IFRAME_DECODED | IFRAME_DECODER_EVENT_UNRECOVERABLE_ERROR);
            if (rc == -1)
            {
                DBG((CVR_ERR, MOD_DAL, "failed to subscribe to I-Frame decoder events\n"));
            }
            else
            {
                rc = write(iframedecoder_fd, buffer, len);
                if (rc == len)
                {
                    if (ioctl(iframedecoder_fd, IFRAME_DECODER_START) != -1)
                    {
                        struct pollfd fds[1];
                        int event;
                        fds[0].fd = iframedecoder_fd;
                        fds[0].events = POLLPRI;

                        rc = poll(fds,1,2000/* 2 seconds timeout */);
                        if ((rc == 1) && ((fds[0].revents & POLLPRI) == POLLPRI))
                        {
                            rc = ioctl(iframedecoder_fd, IFRAME_DECODER_GET_EVENTS, &event);
                            if ((rc == 0) && (event == IFRAME_DECODER_EVENT_IFRAME_DECODED))
                            {
                                DBG((CVR_MJR, MOD_DAL, "decoded I-Frame OK\n"));
                                ret = ERR_DAVINCI_OK;
                                stillplane_setIframeDecodedStatus(TRUE);

                             }
                            else if ((rc == 0) && (event == IFRAME_DECODER_EVENT_UNRECOVERABLE_ERROR))
                            {
                                DBG((CVR_ERR, MOD_DAL, "IFRAME_DECODER_EVENT_UNRECOVERABLE_ERROR\n"));
                            }
                            else
                            {
                                DBG((CVR_ERR, MOD_DAL, "failed to get I-Frame decoder events, rc = %d, errno = %d\n", rc, errno));
                            }
                        }
                        else
                        {
                            DBG((CVR_ERR, MOD_DAL, "failed to poll for events from I-Frame decoder, rc = %d, errno = %d\n", rc, errno));
                        }
                    }
                    else
                    {
                        DBG((CVR_ERR, MOD_DAL, "failed to start I-Frame decoder, rc = %d, errno = %d\n", rc, errno));
                    }
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "only wrote %d bytes to I-Frame decoder (shoudl be %d)\n", rc, len));
                }
            }
            if(tempBuffer != NULL)  /* Free the temperary buffer if used */
            {
                daVinciHEAP_free(tempBuffer);
                tempBuffer = NULL;
            }

        if (ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "I-Frame Decode Failed\n"));

            if ((ioctl(iframedecoder_fd,IFRAME_DECODER_ABORT)) != 0)
                DBG((CVR_ERR, MOD_DAL, "Iframe decoder abort failed rc %d len %d\n", rc, len));
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "request to decode I-Frame but decoder is not open\n"));
        }
    }
    return (ret);
}

int32_t iframedecoder_decodeOnCanvas(DavinciCanvas *canvas, int32_t x, int32_t y, void *buffer, uint32_t len)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    BlitterOperation    blitterOp = {0};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    OperationArea       opArea = {{{0}}};
    BlitterBufferEx     dynbuffer = {0};
    BlitterBufferEx     *dstPtrbuff = NULL;

    if ((buffer == NULL) || (canvas == NULL) || (len == 0))
    {
        return  ERR_DAVINCI_BADPARAM;
    }
    else
    {
        rc = iframedecoder_decodeOnSurface(buffer, len);

        if (rc == ERR_DAVINCI_OK)
        {
            /* Destination Canvas is a dynamic memory canvas */
            dynbuffer.type                              = BLITTER_BUFFER_TYPE_EX_BITMAP;
            dynbuffer.buffer.bitmap.clut                = 0;
            dynbuffer.buffer.bitmap.clutPixelFormat     = 0;
            canvas->driver->pfGetPointer(canvas, x, y, (void **)&dynbuffer.buffer.bitmap.data, canvas );

            dynbuffer.buffer.bitmap.dimension.width     = canvas->driverData->width;
            dynbuffer.buffer.bitmap.dimension.height    = canvas->driverData->height;
            dynbuffer.buffer.bitmap.numBytesPerLine     = canvas->driverData->width * canvas->driver->pfBytesPerPixel();

            dynbuffer.buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
            dstPtrbuff                          = &dynbuffer;

            opArea.src1Area.dimension.width     = canvas->driverData->width;
            opArea.src1Area.dimension.height    = canvas->driverData->height;
            opArea.src1Area.position.x          = 0;
            opArea.src1Area.position.y          = 0;
            opArea.dstArea.position.x           = x;
            opArea.dstArea.position.y           = y;

            opArea.dstArea.dimension.width      = canvas->driverData->width;
            opArea.dstArea.dimension.height     = canvas->driverData->height;

            blitterOp.parameters = &copyAreaOp ;

            /*Copy the newly decoded Iframe to the canvas*/
            if ((rc = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(),NULL,dstPtrbuff,&opArea,0,ALPHA_MAX,0,
                                         BLITTER_OPERATION_COPY_AREA,&blitterOp)) == ERR_DAVINCI_OK)
            {
                rc = blitter_executeOperationList(&blitterOp, 1);
            }

            DBG((CVR_MJR, MOD_DAL, "Copy the  decoded Iframe to the Canvas rc %d  w %d h %d\n",rc,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
            canvas->driver->pfReleasePointer(canvas);
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "I-Frame Decode On Canvas Failed\n"));
        }
    }
    return (rc);
}

/* open and get caps */
int32_t iframedecoder_open(void)
{

    int32_t                 result = ERR_DAVINCI_OK;
    IframeDecoderCaps    decoderCaps;
    char iframe_decodername[NDS_MAX_DEV_LENGTH] = {0};
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    memset(iframe_decodername, 0, NDS_MAX_DEV_LENGTH);

    DBG((CVR_MJR, MOD_DAL, ">> iframedecoder_open\n"));
    sprintf(iframe_decodername, "%s%u", IFRAME_DECODER_PATH_X, 0);

    DBG((CVR_MJR, MOD_DAL, "IFrame decoder is : %s\n",iframe_decodername));
    if((iframedecoder_fd = open(iframe_decodername, flags)) != CDI_INVALID)
    {
        DBG((CVR_MJR, MOD_DAL, "CdiSetupIframeDecoder:: open(%s); IFrame Decoder Opened fd =  %d \n",iframe_decodername, iframedecoder_fd));

        if((result = ioctl(iframedecoder_fd, IFRAME_DECODER_GET_CAPS, &decoderCaps)) != CDI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeDecoder:: ioctl IFRAME_DECODER_GET_CAPS failed, errno = %u\n", errno));
            result = ERR_DAVINCI_FAILED;
        }
        else
        {
            DBG((CVR_MJR, MOD_DAL, "CdiSetupIframeDecoder::Iframe IFRAME_DECODER_GET_CAPS:\n"));
            DBG((CVR_MJR, MOD_DAL, "streamFormats = %#x\n", decoderCaps.streamFormats));
            DBG((CVR_MJR, MOD_DAL, "inputBufferSize = %u\n", decoderCaps.inputBufferSize));
            DBG((CVR_MJR, MOD_DAL, "sharedHardwareDecoder = %u\n", decoderCaps.sharedHardwareDecoder));
            DBG((CVR_MJR, MOD_DAL, "sharedHardwareDecoderIndex = %u\n", decoderCaps.sharedHardwareDecoderIndex));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeDecoder:: Failed to open(%s) Iframe decoder errno = %d \n",iframe_decodername, errno));
        result = ERR_DAVINCI_FAILED;
    }
    
    DBG((CVR_MJR, MOD_DAL, "<< iframedecoder_open(%s): iframedecoder_fd:%d status=%d\n", iframe_decodername, iframedecoder_fd, result));
    return result;
}

int32_t iframedecoder_configure(uint32_t stream_format)
{
    int32_t retval = ERR_DAVINCI_OK;
    IframeDecoderConfiguration config;

    DBG((CVR_MJR, MOD_DAL, "Enter iframedecoder_configure\n"));

    config.streamFormat = stream_format;

    if((retval= ioctl(iframedecoder_fd, IFRAME_DECODER_CONFIGURE, &config)) != 0)
    {
        DBG((CVR_ERR, MOD_DAL, "iframedecoder_configure:: IFRAME_DECODER_CONFIGURE ioctl(%d, %d): streamFormat:STREAM_FORMAT_MPEG_ES failed, rc %d errno = %d\n",iframedecoder_fd, IFRAME_DECODER_CONFIGURE, retval, errno));
        retval = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_MJR, MOD_DAL, "Exit iframedecoder_configure retval=%d\n",retval));
    return retval;
}

int32_t decodeIframeOnClientBuffer(DavinciImageData *imageParams)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    BlitterOperation    blitterOp = {0};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    OperationArea       opArea = {{{0}}};
    BlitterBufferEx     dynbuffer = {0};
    BlitterBufferEx     *dstPtrbuff = NULL;
	IframeParameters iframeparameters = {0};
    DBG((CVR_API, MOD_DAL," decodeIframeOnClientBuffer Enter"));
    cdi_refreshLock(0);
    rc = iframedecoder_decodeOnSurface(imageParams->imageData, imageParams->imageDataLen);
    if ( rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "I-Frame Decode On surface Failed rc = %d \n",rc));
		cdi_refreshUnLock();
		return rc;
    }
	opArea.src1Area.position.x = 0;
	opArea.src1Area.position.y = 0;
	opArea.dstArea.position.x = 0;
	opArea.dstArea.position.y = 0;
	if (CDI_OK == ioctl(iframedecoder_getFD(), IFRAME_DECODER_GET_PARAMETERS, &iframeparameters))
	{
		DBG((CVR_MJR, MOD_DAL, "IFRAME_DECODER_GET_PARAMETERS:: width %d height %d ",iframeparameters.videoResolution.width,iframeparameters.videoResolution.height));
		if(imageParams->buff.bitmap->width < iframeparameters.videoResolution.width)
		{
		    opArea.src1Area.dimension.width = imageParams->buff.bitmap->width;
			opArea.dstArea.dimension.width = imageParams->buff.bitmap->width;
		}
		else
		{
		    opArea.src1Area.dimension.width = iframeparameters.videoResolution.width;
			opArea.dstArea.dimension.width = iframeparameters.videoResolution.width;
		}
		if (imageParams->buff.bitmap->height < iframeparameters.videoResolution.height)
		{
		    opArea.src1Area.dimension.height = imageParams->buff.bitmap->height;
			opArea.dstArea.dimension.height = imageParams->buff.bitmap->height;
		}
		else
		{
		    opArea.src1Area.dimension.height = iframeparameters.videoResolution.height;
			opArea.dstArea.dimension.height = iframeparameters.videoResolution.height;
		}
	}
	else
	{
		DBG((CVR_MJR, MOD_DAL, "IFRAME_DECODER_GET_PARAMETERS failed:: Defaulting the width and height in this case\n"));
		opArea.src1Area.dimension.width = imageParams->buff.bitmap->width;
		opArea.src1Area.dimension.height = imageParams->buff.bitmap->height;
		opArea.dstArea.dimension.width = imageParams->buff.bitmap->width;
		opArea.dstArea.dimension.height = imageParams->buff.bitmap->height;
	}
	cdi_refreshUnLock();
    dynbuffer.type                              = BLITTER_BUFFER_TYPE_EX_BITMAP;
    dynbuffer.buffer.bitmap.clut                = 0;
    dynbuffer.buffer.bitmap.clutPixelFormat     = 0;
    dynbuffer.buffer.bitmap.data = imageParams->buff.bitmap->buffer;
    dynbuffer.buffer.bitmap.dimension.width     = imageParams->buff.bitmap->width;
    dynbuffer.buffer.bitmap.dimension.height    = imageParams->buff.bitmap->height;
    dynbuffer.buffer.bitmap.numBytesPerLine     = imageParams->buff.bitmap->bytes_per_scanline;
    dynbuffer.buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    dstPtrbuff                          = &dynbuffer;
    blitterOp.parameters = &copyAreaOp ;
    if ((rc = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(),NULL,dstPtrbuff,&opArea,0,ALPHA_MAX,0,
                                 BLITTER_OPERATION_COPY_AREA,&blitterOp)) == ERR_DAVINCI_OK)
    {
        rc = blitter_executeOperationList(&blitterOp, 1);
    }
    DBG((CVR_MJR, MOD_DAL, "Copy the  decoded Iframe to client buffer rc %d  w %d h %d\n",rc,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
    return (rc);
}
