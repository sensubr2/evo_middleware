/* ***************************************************************************

    N D S (c) 2010   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            Isha Dave  
  Description       This file is the header file for the Iframe caching feature in Graphics

*************************************************************************** */
#ifndef IFRAMECACHEMGR_H_INCLUDED
#define IFRAMECACHEMGR_H_INCLUDED

#define IFRAME_CACHE_TABLE_SIZE (5) /* Table size for caching iframe */

typedef struct tagDecodedIframeCacheEntry
{
    uint32_t resourceID;/* Resource ID from the respool.c */
    uint16_t width;     /* width of the cached iframe */ 
    uint16_t height;    /* height of the cached iframe */
    uint32_t lastUsedTime ; /* TimeStamp of when the iframe was last used */
    DAVINCI_MEM_HANDLE cachedMemoryTag; /* Bitmap of cached Iframe*/

} DecodedIframeCacheEntry;

typedef struct tagStillPlaneProp
{
    uint32_t resourceID;/* Resource ID of the last decoded iframe on stillplane  */
    uint32_t lastUsedTime ; /* TimeStamp of the last decoded iframe on the stillplane */
    DavinciRect iframeRect;
} iFrameProp;

/* To add the decoded iframe to cache */
extern int32_t IframeCacheMgr_addIframeToCache(iFrameProp *iframeEntryToCache, DAVINCI_MEM_HANDLE bmHandle);

/* To Get the decoded iframe from cache */
extern DecodedIframeCacheEntry* IframeCacheMgr_getCachedIframe(uint32_t resourceID);

/* To free the requested size from the cache by freeing the iframe that is least recently used */
extern int32_t IframeCacheMgr_purgeIframeFromCache(uint32_t freeSize);

/* To check the cached/uncached status of the iframe */
extern BOOLEAN IframeCacheMgr_isCached(uint32_t resourceID);
int32_t iframecache_decode(CDISurface *THIS, int32_t x, int32_t y, void *buffer, uint32_t len, uint32_t resourceID);

#endif

