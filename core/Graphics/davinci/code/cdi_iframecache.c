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
*  File Name           :  cdi_iframecache.c
*  Description         :  I-frame Caching related functionality in cdi 
*  Author              :  
*  Originated          :  
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author: IshaB    $$Date:     $
*
***************************************************************************************/
#include <fcntl.h>
#include <errno.h>
#include <blitter.h>
#include <surface.h>
#include "cdi.h"
#include "cdi_blitter.h"
#include <iframedecoder.h>
#include <poll.h>
#include <common.h>
#include "apitype.h"
#include "hditype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h" 
#include "davinciconfig.h"
#include "iframecachemgr.h"
#include "davinciheapcache.h"
#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"
#include "davinci_surface.h"
#include "cdi_iframecache.h"
#include "cdi_stillplane.h"
#include "apievent.h"
#include "cdi_surface.h"

static iFrameProp stillplaneIframeProp = {-1, 0 , 0, 0, 0, 0};

int32_t iframecache_updateIframeLocationProperties(DavinciRect *piframeRect)
{
    stillplaneIframeProp.iframeRect = *piframeRect;
    stillplaneIframeProp.lastUsedTime = OSTimeGet();
}

uint32_t iframecache_getCurrentIframeResourceID(void)
{
    return stillplaneIframeProp.resourceID;
}

void iframecache_setCurrentIframeResourceID(uint32_t resourceID)
{
    stillplaneIframeProp.resourceID = resourceID;
}

int32_t iframecache_copyCachedIframeToStillPlane(DecodedIframeCacheEntry *foundCachedIframe, int32_t x, int32_t y)
{
    BlitterOperation blitterOp = {0};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    OperationArea opArea = {{{0}}};
    BlitterBufferEx *srcPtrbuff = NULL;
    BlitterBufferEx dynbuffer = {0};
    int32_t rc = ERR_DAVINCI_FAILED;

   DavinciRect cachedRect = {0};

    DBG((CVR_MJR, MOD_DAL, "In iframecache_copyCachedIframeToStillPlane\n"));

    /* Source Canvas is a cached Dynamic memory canvas */

    dynbuffer.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    dynbuffer.buffer.bitmap.clut = 0;
    dynbuffer.buffer.bitmap.clutPixelFormat = 0;
    dynbuffer.buffer.bitmap.data = (uint8_t *)daVinciHeapCache_Lock(foundCachedIframe->cachedMemoryTag);
    dynbuffer.buffer.bitmap.dimension.width = foundCachedIframe->width;
    dynbuffer.buffer.bitmap.dimension.height = foundCachedIframe->height;
    dynbuffer.buffer.bitmap.numBytesPerLine = foundCachedIframe->width * 4;
    dynbuffer.buffer.bitmap.pixelFormat = ((BlitterBufferEx *)(stillplane_getPlaneBlitterBufferEx()))->buffer.bitmap.pixelFormat;
    srcPtrbuff = &dynbuffer;

    opArea.src1Area.dimension.width = foundCachedIframe->width;
    opArea.src1Area.dimension.height = foundCachedIframe->height;
    opArea.src1Area.position.x = 0;
    opArea.src1Area.position.y = 0;
    opArea.dstArea.position.x = x;
    opArea.dstArea.position.y = y;
    opArea.dstArea.dimension.width = foundCachedIframe->width;
    opArea.dstArea.dimension.height = foundCachedIframe->height;

    cachedRect.x = x;
    cachedRect.y = y;
    cachedRect.width = foundCachedIframe->width;
    cachedRect.height = foundCachedIframe->height;
    iframecache_updateIframeLocationProperties(&cachedRect);
	
    blitterOp.parameters = &copyAreaOp;
    cdi_refreshLock(0);

    if (dynbuffer.buffer.bitmap.data != NULL)
    {
        rc = blitter_populateOperations(srcPtrbuff,NULL, stillplane_getPlaneBlitterBufferEx(),&opArea,0,ALPHA_MAX,0,
                                 BLITTER_OPERATION_COPY_AREA,&blitterOp);
        if (rc == ERR_DAVINCI_OK)
        {
            rc = blitter_executeOperationList(&blitterOp, 1);
        }
    }
    daVinciHeapCache_Unlock(foundCachedIframe->cachedMemoryTag);

    cdi_refreshUnLock();

    /* Update the time for the cached iframe as it is used again*/
    foundCachedIframe->lastUsedTime = OSTimeGet();
    return rc;
}

int32_t iframecache_cachePreviousIFrame()
{
    BlitterOperation blitterOp = {0};
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    OperationArea opArea = {{{0}}};
    BlitterBufferEx *dstPtrbuff = NULL;
    BlitterBufferEx     dynbuffer = {0};
    int32_t rc = ERR_DAVINCI_FAILED;
    DAVINCI_MEM_HANDLE bmHandle = NULL;
    uint32_t requestedFreeSize = 0;

    if	((stillplaneIframeProp.iframeRect.width != (stillplane_getPlaneBlitterBufferEx())->buffer.bitmap.dimension.width) ||(stillplaneIframeProp.iframeRect.width == 0 ) || 
	 (stillplaneIframeProp.resourceID == INVALID_RESOURCE_ID) ||(IframeCacheMgr_isCached(stillplaneIframeProp.resourceID) ))
    {
    	DBG((CVR_MJR, MOD_DAL, "Previous Iframe will not be cached\n"));
	return ERR_DAVINCI_OK;
    }
	

    DBG((CVR_MJR, MOD_DAL, "iframecache_cachePreviousIFrame\n"));

    requestedFreeSize = (stillplaneIframeProp.iframeRect.width * stillplaneIframeProp.iframeRect.height * 4);

    rc = IframeCacheMgr_purgeIframeFromCache(requestedFreeSize);

    if(rc != ERR_DAVINCI_OK)
       return rc;

    bmHandle = daVinciHeapCache_AllocateMoveableBlock(requestedFreeSize, DAVINCI_HEAP_USER_UNKNOWN);

    if(bmHandle != NULL)
    {
        dynbuffer.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        dynbuffer.buffer.bitmap.clut = 0;
        dynbuffer.buffer.bitmap.clutPixelFormat = 0;
        dynbuffer.buffer.bitmap.data = daVinciHeapCache_Lock(bmHandle);
        dynbuffer.buffer.bitmap.dimension.width = stillplaneIframeProp.iframeRect.width;
        dynbuffer.buffer.bitmap.dimension.height = stillplaneIframeProp.iframeRect.height;
        dynbuffer.buffer.bitmap.numBytesPerLine = stillplaneIframeProp.iframeRect.width * 4;
        dynbuffer.buffer.bitmap.pixelFormat = ((BlitterBufferEx *)(stillplane_getPlaneBlitterBufferEx()))->buffer.bitmap.pixelFormat;
	 dstPtrbuff = &dynbuffer;

        opArea.src1Area.position.x = stillplaneIframeProp.iframeRect.x;
        opArea.src1Area.position.y = stillplaneIframeProp.iframeRect.y;
        opArea.src1Area.dimension.width = stillplaneIframeProp.iframeRect.width;
        opArea.src1Area.dimension.height = stillplaneIframeProp.iframeRect.height;
        opArea.dstArea.position.x = 0;
        opArea.dstArea.position.y = 0;
        opArea.src1Area.dimension.width = stillplaneIframeProp.iframeRect.width;
        opArea.src1Area.dimension.height = stillplaneIframeProp.iframeRect.height;

        blitterOp.parameters = &copyAreaOp;

        if (dynbuffer.buffer.bitmap.data != NULL)
        {
            rc = blitter_populateOperations(stillplane_getPlaneBlitterBufferEx(), NULL, dstPtrbuff, &opArea, 0, ALPHA_MAX, 0,
                                        BLITTER_OPERATION_COPY_AREA, &blitterOp);
            if (rc == ERR_DAVINCI_OK)
            {
               rc = blitter_executeOperationList(&blitterOp, 1);
            }
        }
        daVinciHeapCache_Unlock(bmHandle);
        /* Add the stillplane iframe to cache so that u can decode new one */
        rc = IframeCacheMgr_addIframeToCache(&stillplaneIframeProp, bmHandle);
        if (rc != ERR_DAVINCI_OK)
        {
            daVinciHeapCache_ReleaseMoveableBlock(bmHandle);
        }
    }

    return rc;
}

BOOLEAN iframecache_isCachingRequired(void)
{
    if ((stillplaneIframeProp.resourceID != INVALID_RESOURCE_ID) && (!IframeCacheMgr_isCached(stillplaneIframeProp.resourceID)))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

void iframecache_invalidateIframeProp(void)
{
    stillplaneIframeProp.resourceID = INVALID_RESOURCE_ID; /* Invalidate the resourceID if no iframe on stillplane*/
}

/* TODO: This function does logically too many things. Modularization required */
int32_t iframecache_decode(CDISurface *THIS, int32_t x, int32_t y, void *buffer, uint32_t len, uint32_t resourceID)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DecodedIframeCacheEntry *foundCachedIframe = NULL;
    OS_STATUS osStatus = 0;
    PL_DRAW_STILL_PICT_STATUS pict_status = {0};

    DBG((CVR_MJR, MOD_DAL, "iframecache_decode\n"));
    /*Update the iframe_event and length to send the notification in Cache case*/
    pict_status.event_qualifier = len >> 24;
    len &= 0xffffff;

    if ((x < 0) || (y < 0) || (buffer == NULL) || (x >= osdresolution_getInputScreenWidth()) || (y >= osdresolution_getInputScreenHeight()) || (len == 0) || (resourceID == 0))
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        if  (resourceID == INVALID_RESOURCE_ID)
        {
             if  ((stillplaneIframeProp.resourceID != INVALID_RESOURCE_ID) && !(IframeCacheMgr_isCached(stillplaneIframeProp.resourceID) ))
            {
                rc = iframecache_cachePreviousIFrame();  /* If the previous i-frame is valid epg i-frame cache it */ 
            }
             rc = stillplane_decodeIFrame(NULL, x, y, buffer, len); /* regular interactive iframe */
             iframecache_setCurrentIframeResourceID(INVALID_RESOURCE_ID); /* do not reuse this iframe */
        }
        else if (resourceID == stillplaneIframeProp.resourceID)
        {
            rc = ERR_DAVINCI_OK; /* Delay the caching  CQ: ULive00883716 */
        }
        else
        {
            /* Check for the current iframe that came for decoding is present in cache or not */
            foundCachedIframe = IframeCacheMgr_getCachedIframe(resourceID);

            if (foundCachedIframe != NULL) /* Cache hit */
            {
                /* As present in cache copy from cache to stillplane */
                rc = iframecache_copyCachedIframeToStillPlane(foundCachedIframe, x, y);
                DBG((CVR_MJR, MOD_DAL, "CacheHit True --> From cache to stillplane\n"));
		  iframecache_setCurrentIframeResourceID(resourceID);  
            }
            else /* Cache miss - we need to decode afresh */
            {
                /* Check if Some iFrame is present in stillplane */
                if (iframecache_getCurrentIframeResourceID() != INVALID_RESOURCE_ID)
                {
                    /* If valid iframe is present cache it */
                    rc = iframecache_cachePreviousIFrame();
                }

                /* Decode the iframe on stillplane */
                rc = stillplane_decodeIFrame(NULL, x, y, buffer, len);	
                iframecache_setCurrentIframeResourceID(resourceID); 
            }
        }
    }
    pict_status.status = rc;

    /*Sending Iframe event to the application in case of CacheHit or currentIframe same as previous Iframe
      If it is newly decoded iframe stillplane_decodeIFrame function send the notification */
    if ((osStatus = OSQPostPayload(APP_EV_QUEUE, EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status))) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "iframedecoder_decodeIFrame:: EV_DRAW_STILL_PICT_STATUS posting failed OS_Status - %d\n",osStatus));
    }
	
    /*If Iframe decode is success and still plane is already enabled, refresh is done*/   
     if (stillplane_getIframeDecodedStatus() && cdi_isStillPlaneEnabled())   
     {   
         cdi_triggerRefresh();   
     } 

    DBG((CVR_MJR, MOD_DAL, "iframecache_decode return status-%d\n",rc));
    return (rc);
}



