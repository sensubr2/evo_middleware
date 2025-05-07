/* ***************************************************************************

    N D S  L t d (c) 2011  

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            JanakiramR  
  Description       This file is the header file for iframe surface functions

*************************************************************************** */
#ifndef DAVINCI_IFRAMESURFACE_H_INCLUDED
#define DAVINCI_IFRAMESURFACE_H_INCLUDED

int32_t iframesurface_open(void);
int32_t iframesurface_reconfigure(uint16_t width, uint16_t height);
void iframesurface_close(void);
int32_t iframesurface_new(CDISurface *THIS, int32_t w, int32_t h, int sidx);
int32_t iframesurface_clear(uint32_t x, uint32_t y, uint32_t width, uint32_t height,uint32_t argb);
int32_t iframesurface_attach(uint16_t width, uint16_t height);
void iframesurface_setSurfaceNumber(int8_t number);
void iframesurface_setSurfaceFD(int32_t fd);
int32_t iframesurface_getSurfaceFD(void);
BlitterBufferEx *iframesurface_getSurfaceBlitterBufferEx(void);
void iframesurface_setSurfaceDimension(int32_t width,int32_t  height);
void iframesurface_getSurfaceDimension(Dimension *iframe_surf_dimension);
#endif

