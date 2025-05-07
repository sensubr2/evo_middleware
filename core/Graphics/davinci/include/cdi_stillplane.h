/* ***************************************************************************

    N D S  L t d (c) 2011  

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            JanakiramR  
  Description       This file is the header file for iframe surface functions

*************************************************************************** */
#ifndef CDI_STILLPLANE_H_INCLUDED
#define CDI_STILLPLANE_H_INCLUDED

extern OS_EVENT *APP_EV_QUEUE;

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
BlitterBufferEx *stillplane_getPlaneBlitterBufferEx(void);
uint8_t* stillplane_getPointer(int32_t dx, int32_t dy);
uint32_t stillplane_getBytesPerPixel(void);

#endif
void stillplane_setIframeDecodedStatus(BOOLEAN decoded);
BOOLEAN stillplane_getIframeDecodedStatus(void);

#endif

