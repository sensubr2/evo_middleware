/* ***************************************************************************

    N D S  L t d (c) 2011  

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            JanakiramR  
  Description       This file is the header file for iframe cache functions

*************************************************************************** */
#ifndef CDI_IFRAMECACHE_H_INCLUDED
#define CDI_IFRAMECACHE_H_INCLUDED

int32_t iframecache_updateIframeLocationProperties(DavinciRect *piframeRect);
uint32_t iframecache_getCurrentIframeResourceID(void);
void iframecache_setCurrentIframeResourceID(uint32_t resourceID);
int32_t iframecache_copyCachedIframeToStillPlane(DecodedIframeCacheEntry *foundCachedIframe, int32_t x, int32_t y);
int32_t iframecache_cachePreviousIFrame();
BOOLEAN iframecache_isCachingRequired(void);
void iframecache_invalidateIframeProp(void);

#endif
