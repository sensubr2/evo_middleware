/* ***************************************************************************

    N D S (c) 2011   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            JanakiramR  
  Description       This file is the header file for surface functions

*************************************************************************** */
#ifndef DAVINCI_SURFACE_H_INCLUDED
#define DAVINCI_SURFACE_H_INCLUDED

int32_t surface_getInfo(int32_t fd, uint32_t *pPixelFormats, uint32_t *pClutFormats, 
            Dimension *pMaxDimension, uint32_t *functionalityMask, BOOLEAN *pReadWrite);
#endif

