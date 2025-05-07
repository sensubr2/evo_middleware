/* ***************************************************************************

    N D S (c) 2010   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            Isha Dave  
  Description       This file takes care of the Iframe caching in Graphics

*************************************************************************** */

/* Gerneral includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "davinciapi.h"

/* IntraModule includes*/
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciconfig.h"
#include "davinciheap.h"
#include "iframecachemgr.h"
#include "davinciheapcache.h"

static DecodedIframeCacheEntry decodedIframeCache[IFRAME_CACHE_TABLE_SIZE] = {{0, 0, 0, 0 ,NULL}};

/******************************************************************************************************/

/* This function return free slot if present in Cache Entry Table */
static int8_t getFreeCacheEntrySlot();

/**************************************************************************************************************/

/* This function return free slot if present in Cache Entry Table */
static int8_t getFreeCacheEntrySlot()
{
    int8_t index = 0;
    int8_t freeSlot = -1;

    for (index = 0; index < IFRAME_CACHE_TABLE_SIZE; index++)
    {
        if (decodedIframeCache[index].cachedMemoryTag == NULL)
        {
            freeSlot = index;
            break;
        }
    }    
    return freeSlot;
}

/* This function return Least Recently Used Iframe Index */
static uint8_t getLeastRecentlyUsedIFrameIndex()
{
    uint8_t index = 0;
    uint8_t LRUIndex = 0;
    
    for (index = 0; index < IFRAME_CACHE_TABLE_SIZE; index++)
    {
        if (decodedIframeCache[index].cachedMemoryTag != NULL)
        {
            if (decodedIframeCache[LRUIndex].lastUsedTime  > decodedIframeCache[index].lastUsedTime ) 
                LRUIndex = index;
        }
    }
    return LRUIndex;
}
/* The function purge the iframe that is least recently used. The function will purge more than one iframe is the desired freesize is not met */
int32_t IframeCacheMgr_purgeIframeFromCache(uint32_t requestedFreeSize)
{
    uint32_t currentFreeSize = 0;
    uint8_t LRUIndex = 0;
    int32_t status = ERR_DAVINCI_OK;
    int8_t freeCacheEntrySlot = -1;
    uint8_t count = 0;
    BOOLEAN freeSlot = TRUE;
        
    status = daVinciHeapCache_GetUnfragMemory(&currentFreeSize);
    freeSlot = getFreeCacheEntrySlot();

    if (freeCacheEntrySlot == -1)
    {
        freeSlot = FALSE;   
    }
      
    DBG((CVR_MJR, MOD_DV3, "IframeCacheMgr_purgeIframeFromCache requestFreeSize-%d\n",requestedFreeSize));
   
    while (((currentFreeSize < requestedFreeSize) || (freeSlot == FALSE)) && (count < IFRAME_CACHE_TABLE_SIZE))
    {          
        LRUIndex = getLeastRecentlyUsedIFrameIndex();
        
        if (decodedIframeCache[LRUIndex].cachedMemoryTag != NULL)
            status = daVinciHeapCache_ReleaseMoveableBlock(decodedIframeCache[LRUIndex].cachedMemoryTag);

        if (status != ERR_DAVINCI_OK)
        {            
            DBG((CVR_ERR, MOD_DV3, "IframeCacheMgr_purgeIframeFromCache(): ERROR: Release memory failed \n"));
            break;
        }

        /*reset complete*/    
        decodedIframeCache[LRUIndex].cachedMemoryTag = NULL;
        decodedIframeCache[LRUIndex].resourceID = 0; 
        decodedIframeCache[LRUIndex].width = 0; 
        decodedIframeCache[LRUIndex].height = 0; 
        decodedIframeCache[LRUIndex].lastUsedTime  = 0; 

        freeSlot = TRUE;
        
        status = daVinciHeapCache_GetUnfragMemory(&currentFreeSize);             
        count++;        
    }
    return status;
}

/* To add the decoded iframe to cache */
int32_t IframeCacheMgr_addIframeToCache(iFrameProp *iframeEntryToCache, DAVINCI_MEM_HANDLE bmHandle)
{
    int8_t index = -1;        
    int32_t status = ERR_DAVINCI_OK;

    if (iframeEntryToCache->resourceID == -1)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    index = getFreeCacheEntrySlot();    

    if (index != -1)
    {
        decodedIframeCache[index].width = iframeEntryToCache->iframeRect.width;
        decodedIframeCache[index].height = iframeEntryToCache->iframeRect.height;
        decodedIframeCache[index].resourceID = iframeEntryToCache->resourceID;
        decodedIframeCache[index].cachedMemoryTag = bmHandle;
        decodedIframeCache[index].lastUsedTime  = iframeEntryToCache->lastUsedTime ;       
    } 
    else
    {
        DBG((CVR_ERR, MOD_DV3, "IframeCacheMgr_addIframeToCache(): ERROR: No Free Slot to cache\n"));
        status = ERR_DAVINCI_NOMEM;             
    }        
    return status;
}

/* To get the decoded iframe from cache */
DecodedIframeCacheEntry* IframeCacheMgr_getCachedIframe(uint32_t resourceID)
{     
    DecodedIframeCacheEntry *foundCachedIframe = NULL;
    uint8_t index = 0;

    if (resourceID == -1)
    {
        return foundCachedIframe;
    }
    
    for (index = 0; index < IFRAME_CACHE_TABLE_SIZE; index++)
    {
        if (decodedIframeCache[index].resourceID == resourceID)
        {
            foundCachedIframe = &decodedIframeCache[index];
            break;
        }
    }
    return foundCachedIframe;
}
/* To check the cached/uncached status of the iframe */
BOOLEAN IframeCacheMgr_isCached(uint32_t resourceID)
{
    uint8_t index = 0;
    BOOLEAN cacheHit = FALSE;
    
    if (resourceID == -1)
    {
        return cacheHit;
    }    
    
    for (index = 0; index < IFRAME_CACHE_TABLE_SIZE; index++)
    {       
        if (decodedIframeCache[index].resourceID == resourceID)
        { 
           cacheHit = TRUE;
           break;
        }
    }
    return cacheHit;
}

