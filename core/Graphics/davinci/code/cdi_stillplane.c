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
*  Description         :  I-frame related functionality in cdi 
*  Author              :  
*  Originated          :  
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author: JanakiramR    $$Date:     $
*
***************************************************************************************/
#include <fcntl.h>
#include <errno.h>
#include <blitter.h>
#include <surface.h>
#include "cdi.h"
#include "dal_init.h"
#include "cdi_blitter.h"
#include <iframedecoder.h>
#include <poll.h>
#include <common.h>

#include "davinciconfig.h"
#include "apitype.h"
#include "hditype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h" 

#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#include "davinciheapcache.h"
#endif

#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"
#include "davinci_surface.h"
#include "cdi_stillplane.h"
#include "genutil.h"
#include "cdi_surface.h"
#include "cdi_blender.h"
#include "davinci_profiling.h"

static BlitterBufferEx f_stillPlnbuffEx = {0};
static uint8_t Iframedecoded = FALSE;

void stillplane_setIframeDecodedStatus(BOOLEAN decoded)
{
    Iframedecoded = decoded;
}

BOOLEAN stillplane_getIframeDecodedStatus(void)
{
    return Iframedecoded;
}

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
BlitterBufferEx *stillplane_getPlaneBlitterBufferEx(void)
{
    return &f_stillPlnbuffEx;
}

uint8_t* stillplane_getPointer(int32_t dx, int32_t dy)
{
    BlitterBufferEx *destBuffer = stillplane_getPlaneBlitterBufferEx();
    uint8_t* bufferptr = NULL;
    if(destBuffer != NULL)
    {
        int32_t bufferWidth = ((((*destBuffer).buffer).bitmap).dimension).width;        
        int32_t bufferheight = ((((*destBuffer).buffer).bitmap).dimension).height;
        int32_t bytesPerPixel = stillplane_getBytesPerPixel();
        if( (dy >= 0) && (dy <  bufferheight) && (dx >= 0) && (dx < bufferWidth))
            bufferptr = ((uint8_t *)&destBuffer->buffer.bitmap.data[((dy * bufferWidth)+dx)*bytesPerPixel]);
        else
            DBG((CVR_ERR, MOD_DAL ,"ENTRY:stillplane_getPointer() with dx = %d , dy = %d are invalid!!!!", dx, dy));    
            
        DBG((CVR_API, MOD_DAL ,"ENTRY:stillplane_getPointer() with dx = %d , dy = %d bufferptr %X", dx, dy, bufferptr));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL ,"ENTRY:stillplane_getPointer() destBuffer is NULL !!!!!"));
    }
    return bufferptr;
}


uint32_t stillplane_getBytesPerPixel()
{
    DBG((CVR_API, MOD_DAL ,"ENTRY:stillplane_getBytesPerPixel()"));
    return DAL_GetBytesPerPixelFromCDIPixelformat(surface_GetCDIPixelFormat(stillplane_getPlaneBlitterBufferEx()));
}


#endif
int32_t stillplane_decodeIFrame(CDISurface *THIS, int32_t x, int32_t y, void *buffer, uint32_t len)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    OS_STATUS osStatus = 0;
    PL_DRAW_STILL_PICT_STATUS pict_status = {0};
    BlitterOperation blitterOp = {0};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    OperationArea opArea = {{{0}}};
    DavinciRect rectUpdate_iframe = {0,0,0,0};
    IframeParameters iframeparameters = {0};

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    pict_status.event_qualifier = len >> 24; /* length can not be zero here. */
    len &= 0xffffff;

    if ((x < 0) || (y < 0) || (buffer == NULL) || (x >= osdresolution_getInputScreenWidth()) || (y >= osdresolution_getInputScreenHeight()) || (len == 0))
    {
        rc = ERR_DAVINCI_BADPARAM;
        pict_status.status = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        cdi_refreshLock(0);
#ifdef GRAPHICS_IFRAME_CACHE_USED
        /*Open the Iframe Surface if not opened*/
         if  (iframesurface_getSurfaceFD() == -1)
        {
             iframesurface_open();
        }
        /*Open and configure the  Iframe Decoder*/
        if (iframedecoder_getFD() == -1)
        {
            //open_and_configure_iframe_decoder();
            rc = iframedecoder_open();
            rc |= iframedecoder_configure(STREAM_FORMAT_MPEG_ES);
            rc |= iframesurface_attach(osdresolution_getInputScreenWidth(), osdresolution_getInputScreenHeight());
            
        }
#endif
        
        rc = iframedecoder_decodeOnSurface(buffer, len);

        if (rc == ERR_DAVINCI_OK)
        {
            pict_status.status = ERR_DAVINCI_OK;
            if (CDI_OK == ioctl(iframedecoder_getFD(), IFRAME_DECODER_GET_PARAMETERS, &iframeparameters))
            {
                DBG((CVR_MJR, MOD_DAL, "stillplane_decodeIFrame IFRAME_DECODER_GET_PARAMETERS:: [WHXY] %d %d %d %d",
                    iframeparameters.videoResolution.width,iframeparameters.videoResolution.height,x,y));
                DBG((CVR_MJR, MOD_DAL, "stillplane_decodeIFrame Screen WH %d %d",
                    osdresolution_getInputScreenWidth(),osdresolution_getInputScreenHeight()));
                if (osdresolution_getInputScreenWidth() < (iframeparameters.videoResolution.width + x))
                {
                    opArea.src1Area.dimension.width     = osdresolution_getInputScreenWidth() - x;
                }
                else
                {
                    opArea.src1Area.dimension.width     = iframeparameters.videoResolution.width;
                }

                if (osdresolution_getInputScreenHeight() < (iframeparameters.videoResolution.height + y))
                {
                    opArea.src1Area.dimension.height     = osdresolution_getInputScreenHeight() - y;
                }
                else
                {
                    opArea.src1Area.dimension.height     = iframeparameters.videoResolution.height;
                }

                opArea.src1Area.position.x     = 0;
                opArea.src1Area.position.y     = 0;
                opArea.dstArea.position.x      = x;
                opArea.dstArea.position.y      = y;
            }
            else
            {
                /*Default it in case if IFRAME_DECODER_GET_PARAMETERS ioctl fails*/
                DBG((CVR_MJR, MOD_DAL, "IFRAME_DECODER_GET_PARAMETERS failed:: Defaulting the width and height in this case\n"));
                opArea.src1Area.dimension.width     = osdresolution_getInputScreenWidth();
                opArea.src1Area.dimension.height    = osdresolution_getInputScreenHeight();
                opArea.src1Area.position.x          = 0;
                opArea.src1Area.position.y          = 0;
                opArea.dstArea.position.x           = 0;
                opArea.dstArea.position.y           = 0;
            }

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER 
            blitterOp.parameters = &copyAreaOp ;

            /*Copy the newly decoded Iframe to the stillplanebuffer*/
            if ((rc = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(), NULL, 
                            stillplane_getPlaneBlitterBufferEx(), &opArea, 0, ALPHA_MAX, 0,
                            BLITTER_OPERATION_COPY_AREA,&blitterOp)) == ERR_DAVINCI_OK)
            {
                rc = blitter_executeOperationList(&blitterOp, 1);
				DBG((CVR_MJR, MOD_DAL, "Copy the newly decoded Iframe to the stillplane_buffer rc %d x %d y %d w %d h %d\n",rc,x,y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
            }

#else  
            DBG((CVR_MJR, MOD_DAL, "stillplane_decodeIFrame GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER is enabled given  x y  will be discarded and iframe will be positioned at 0,0"));              
			opArea.dstArea.position.x = 0;
			opArea.dstArea.position.y = 0;
#endif         
			if (ERR_DAVINCI_OK == rc)
			{
				rectUpdate_iframe.x = opArea.dstArea.position.x;
				rectUpdate_iframe.y = opArea.dstArea.position.y;
				rectUpdate_iframe.width = opArea.src1Area.dimension.width;
				rectUpdate_iframe.height = opArea.src1Area.dimension.height;
			}

                /*If  still plane is already enabled, refresh is done*/                      
			if (cdi_isStillPlaneEnabled() && (rectUpdate_iframe.width > 0 && rectUpdate_iframe.height > 0))
			{
				DBG((CVR_MJR, MOD_DAL, " CDI_Update_DirtyRect from stillplane_decodeIFrame [XYWH] %d %d %d %d \n ",
				   rectUpdate_iframe.x,rectUpdate_iframe.y,rectUpdate_iframe.width,rectUpdate_iframe.height));
				CDI_Update_DirtyRect(rectUpdate_iframe);
				cdi_triggerRefresh();
			}

		}
        else
        {
            pict_status.status = ERR_DAVINCI_FAILED;
            DBG((CVR_ERR, MOD_DAL, "I-Frame Decode on surface Failed\n"));
        }

        cdi_refreshUnLock();
#ifdef GRAPHICS_IFRAME_CACHE_USED
        iframecache_updateIframeLocationProperties(&rectUpdate_iframe);
        /*Close the Iframe decoder device*/
         if (iframedecoder_getFD() != -1)
        {
            iframedecoder_close();
        }
         if  (iframesurface_getSurfaceFD() != -1)
        {
            iframesurface_close();
        }

#endif
    }

    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    
    /*Sending Iframe event to the application*/
    DBG((CVR_MJR, MOD_DAL, " AFter decoding of iframe Sending Iframe event to the application"));
    if ((osStatus = OSQPostPayload(APP_EV_QUEUE, EV_DRAW_STILL_PICT_STATUS,
                                &pict_status, sizeof(pict_status))) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISurface_generic_decodeIFrame:: EV_DRAW_STILL_PICT_STATUS posting failed OS_Status - %d\n",osStatus));
    }   

    PROFILING_UPDATE_DECODE_NODE(OPERATION_IFRAME_DECODING, OSGetTaskID(), diff_time, IMAGE_TYPE_MPEG2_IFRAME,(opArea.src1Area.dimension.width),
                                (opArea.src1Area.dimension.height),((opArea.src1Area.dimension.width)*(opArea.src1Area.dimension.height)*4), rc);
    DBG((CVR_API, MOD_DAL ,"EXIT << with status 0X%0X", rc));
    return (rc);
}


/* Function: stillplane_blitIFrameOnPrimarySurface
 ******************************************************************************/
 /*
 *
 * \brief      .        This routine blits the IFrame data on Primary HD & SD
 *                      surface and stillplane
 *
 * \param[in]  .        width             - Width of the IFrame
 *                      height            - Height of the IFrame
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 ******************************************************************************/
int32_t stillplane_blitIFrameOnPrimarySurface(USHORT width, USHORT height)
{
    int32_t status = ERR_DAVINCI_FAILED;
    BlitterOperation blitterOp = {0};
    OperationArea opArea = {{{0}}};
    BlitterResizeAreaOperation resizeAreaOperation = { {0} };
    BlitterBufferEx *dstPtrBuff = NULL;  

    DBG((CVR_API, MOD_DAL ,"Enter"));

    /* Populating the source area for IFrame */
    opArea.src1Area.position.x          = 0;
    opArea.src1Area.position.y          = 0;    
    opArea.src1Area.dimension.width     = width;
    opArea.src1Area.dimension.height    = height;

    blitterOp.parameters = &resizeAreaOperation;

    if (cdiblender_isSDBlenderAvailable())
    {
        /* Populating the destination for displaying on Primary SD surface */
        opArea.dstArea.position.x           = 0;
        opArea.dstArea.position.y           = 0;
        opArea.dstArea.dimension.width      = SURFACE_GFX_PRIMARY_SD_WIDTH;
        opArea.dstArea.dimension.height     = GenUtil_getSDHeight();

        dstPtrBuff = surface_getPointerToPrimarySDBuffEx();
        
        status = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(), NULL, 
                                            dstPtrBuff, &opArea, 0, ALPHA_MAX, 0,
                                            BLITTER_OPERATION_RESIZE_AREA,&blitterOp);
        if (status == ERR_DAVINCI_OK)
        {
            status = blitter_executeOperationList(&blitterOp, 1);
            if (status == ERR_DAVINCI_OK)
            {
                DBG((CVR_MJR, MOD_DAL, "Blit the newly decoded Iframe on SD Surface status %d x %d y %d w %d h %d\n",
                    status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "ERROR: Blitter Execution Operation FAILED for SD Surface status %d x %d y %d w %d h %d\n",
                    status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));            
            }
        }
    }

    if (cdiblender_isHDBlenderAvailable())
    {
        /* Populating the destination for displaying on Primary HD surface */
        opArea.dstArea.position.x           = 0;
        opArea.dstArea.position.y           = 0;
        opArea.dstArea.dimension.width      = osdresolution_getOutputScreenWidth();
        opArea.dstArea.dimension.height     = osdresolution_getOutputScreenHeight();

        dstPtrBuff = surface_getPointerToPrimaryHDBuffEx0();

        status = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(), NULL, 
                        dstPtrBuff, &opArea, 0, ALPHA_MAX, 0,
                        BLITTER_OPERATION_RESIZE_AREA,&blitterOp);
        if (status == ERR_DAVINCI_OK)
        {
            status = blitter_executeOperationList(&blitterOp, 1);
            if (status == ERR_DAVINCI_OK)
            {
                DBG((CVR_MJR, MOD_DAL, "Blit the newly decoded Iframe on HD Surface status %d x %d y %d w %d h %d\n",
                    status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "ERROR: Blitter Execution Operation FAILED for HD Surface status %d x %d y %d w %d h %d\n",
                    status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));            
            }
        }
    }

    /* The I Frame data from I Frame Surface will be copied to Still Plane after 
     * decode. We are doing resize operation from IFrame to StillPlane for the 
     * scenario where IFrame data is SD and stillplane is HD.
     */
    opArea.dstArea.position.x           = 0;
    opArea.dstArea.position.y           = 0;
    opArea.dstArea.dimension.width      = osdresolution_getInputScreenWidth();
    opArea.dstArea.dimension.height     = osdresolution_getInputScreenHeight();

    status = blitter_populateOperations(iframesurface_getSurfaceBlitterBufferEx(), NULL, 
                            stillplane_getPlaneBlitterBufferEx(), &opArea, 0, ALPHA_MAX, 0,
                    BLITTER_OPERATION_RESIZE_AREA,&blitterOp);
    if (status == ERR_DAVINCI_OK)
    {
        status = blitter_executeOperationList(&blitterOp, 1);
        if (status == ERR_DAVINCI_OK)
        {
            DBG((CVR_MJR, MOD_DAL, "Blit the newly decoded Iframe on Still Plane status %d x %d y %d w %d h %d\n",
                status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "ERROR: Blitter Execution Operation FAILED for StillPlane status %d x %d y %d w %d h %d\n",
                status,opArea.src1Area.position.x,opArea.src1Area.position.y,opArea.src1Area.dimension.width,opArea.src1Area.dimension.height));            
        }
    }

    DBG((CVR_API, MOD_DAL ,"Exit: rc = %d", status));
    return status;
}

