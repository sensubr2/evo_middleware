/* ***************************************************************************

    N D S (c) 2011   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            JanakiramR  
  Description       This file is the header file for iframe decoder functions

*************************************************************************** */
#ifndef DAVINCI_IFRAMEDECODER_H_INCLUDED
#define DAVINCI_IFRAMEDECODER_H_INCLUDED

#define INVALID_RESOURCE_ID (-1) /* Images with INVALID_RESOURCE_ID shall not be cached */

int32_t iframedecoder_open(void);
int32_t iframedecoder_configure(uint32_t stream_format);
int32_t iframedecoder_close(void);
int32_t iframedecoder_getFD(void);
extern void stillplane_setIframeDecodedStatus(BOOLEAN decoded);
extern int32_t decodeIframeOnClientBuffer(DavinciImageData *imageParams);
#endif

